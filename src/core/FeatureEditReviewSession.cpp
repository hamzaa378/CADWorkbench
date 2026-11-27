#include "FeatureEditReviewSession.h"
#include "FeatureEditSessionPolicy.h"
#include "SceneDocument.h"
#include <QCryptographicHash>
#include <QByteArray>
#include <cmath>
namespace cad {
namespace {
QString sha256(const QByteArray& data){
    return QString::fromLatin1(QCryptographicHash::hash(data,QCryptographicHash::Sha256).toHex());
}
// Length-prefixing prevents ambiguous concatenations; map iteration is sorted
// by QMap. The digest binds every supplied node ID, type, parameter and input.
QString proposalDigest(const QMap<QString,QVector<ShapeFeatureNode>>& proposals){
    QCryptographicHash hash(QCryptographicHash::Sha256);
    const auto add=[&](const QByteArray& value){
        hash.addData(QByteArray::number(value.size()));hash.addData(":",1);
        hash.addData(value);hash.addData(";",1);
    };
    add("CAD_FEATURE_PROPOSAL_V1");add(QByteArray::number(proposals.size()));
    for(auto it=proposals.cbegin();it!=proposals.cend();++it){
        add(it.key().toUtf8());add(QByteArray::number(it.value().size()));
        for(const auto& node:it.value()){
            add(node.id.toUtf8());add(node.type.toUtf8());
            add(node.suppressed?"1":"0");
            add(QByteArray::number(node.inputs.size()));
            for(const auto& input:node.inputs)add(input.toUtf8());
            add(QByteArray::number(node.parameters.size()));
            for(auto pit=node.parameters.cbegin();pit!=node.parameters.cend();++pit){
                add(pit.key().toUtf8());
                // Reject non-finite inputs before relying on this identity.
                if(!std::isfinite(pit.value()))return {};
                add(QByteArray::number(pit.value(),'g',17));
            }
        }
    }
    return QString::fromLatin1(hash.result().toHex());
}
std::vector<std::string> utf8List(const QStringList& input){
    std::vector<std::string> values;
    values.reserve(input.size());
    for(const auto& id:input){const auto bytes=id.toUtf8();values.emplace_back(bytes.constData(),std::size_t(bytes.size()));}
    return values;
}
bool buildPolicy(const FeatureEditReviewSession& session,
                 edit_session::Permit* out,std::string* error){
    edit_session::Permit p;
    p.designFingerprint=session.designFingerprint.toUtf8().toStdString();
    p.proposalDigest=session.proposalSha256.toStdString();
    p.previewDigest=session.previewSha256.toStdString();
    for(auto it=session.originalGeometryTokens.cbegin();it!=session.originalGeometryTokens.cend();++it)
        p.roots.push_back({it.key().toUtf8().toStdString(),it.value().toUtf8().toStdString()});
    if(!reviewed_edit::parsePreview(session.originalPreviewUtf8.toStdString(),&p.impact,error)||
       !edit_session::validatePermit(p,error))return false;
    *out=std::move(p);return true;
}
}
bool prepareFeatureEditReviewSession(const SceneDocument& doc,
    const QMap<QString,QVector<ShapeFeatureNode>>& proposals,
    FeatureEditReviewSession* session,QString* error){
    const auto fail=[&](const QString& why){if(error)*error=why;return false;};
    if(!session||proposals.isEmpty()||proposals.size()>128)
        return fail("Feature-edit session requires one to 128 roots and an output.");
    FeatureEditReviewSession candidate;
    candidate.designFingerprint=doc.designGeometryFingerprint();
    if(candidate.designFingerprint.isEmpty())return fail("Source geometry fingerprint unavailable.");
    candidate.proposalSha256=proposalDigest(proposals);
    if(candidate.proposalSha256.isEmpty())return fail("Non-finite or invalid proposed feature parameters.");
    for(auto it=proposals.cbegin();it!=proposals.cend();++it){
        const auto* part=doc.find(it.key());
        if(!part||part->geometryToken.isEmpty())
            return fail("Missing root or geometry revision: "+it.key());
        candidate.originalGeometryTokens.insert(it.key(),part->geometryToken);
    }
    QString preview,issue;
    if(!doc.previewShapeFeatureTreesBatch(proposals,&preview,&issue))
        return fail("Detached feature preview failed: "+issue);
    candidate.originalPreviewUtf8=preview.toUtf8();
    candidate.previewSha256=sha256(candidate.originalPreviewUtf8);
    edit_session::Permit validated;std::string reason;
    if(!buildPolicy(candidate,&validated,&reason))
        return fail("Incomplete review preview: "+QString::fromStdString(reason));
    if(doc.designGeometryFingerprint()!=candidate.designFingerprint)
        return fail("Source changed during preview.");
    *session=std::move(candidate);
    if(error)error->clear();return true;
}
bool commitFeatureEditReviewSession(SceneDocument& doc,
    const QMap<QString,QVector<ShapeFeatureNode>>& proposals,
    const FeatureEditReviewSession& session,const QStringList& acknowledgedStaleSheets,
    const QStringList& acknowledgedStaleAnnotations,
    ReviewedFeatureCommitReceipt* receipt,QString* error){
    const auto fail=[&](const QString& why){if(error)*error=why;return false;};
    if(!receipt||proposals.isEmpty())return fail("Missing feature commit receipt or feature proposals.");
    edit_session::Permit permit;std::string reason;
    if(!buildPolicy(session,&permit,&reason))
        return fail("Original review permit invalid: "+QString::fromStdString(reason));
    if(doc.designGeometryFingerprint()!=session.designFingerprint)
        return fail("Source design changed after the reviewed preview.");
    std::vector<edit_session::BodyRevision> current;
    for(auto it=proposals.cbegin();it!=proposals.cend();++it){
        const auto* part=doc.find(it.key());
        if(!part)return fail("Source root removed since review.");
        current.push_back({it.key().toUtf8().toStdString(),part->geometryToken.toUtf8().toStdString()});
    }
    QString preview,issue;
    if(!doc.previewShapeFeatureTreesBatch(proposals,&preview,&issue))
        return fail("Review expired: detached feature preview failed: "+issue);
    const QByteArray newPreview=preview.toUtf8();
    if(newPreview!=session.originalPreviewUtf8)
        return fail("Review expired: exact preview changed.");
    if(!edit_session::mayCommit(permit,doc.designGeometryFingerprint().toUtf8().toStdString(),
            current,proposalDigest(proposals).toStdString(),sha256(newPreview).toStdString(),
            utf8List(acknowledgedStaleSheets),utf8List(acknowledgedStaleAnnotations),&reason))
        return fail("Engineering review is no longer current: "+QString::fromStdString(reason));
    // The existing transaction remains the ONLY code mutating saved geometry.
    // It independently stages BRep geometry and makes ONE undo checkpoint.
    return commitReviewedFeatureTreesBatch(doc,proposals,session.designFingerprint,
        session.originalGeometryTokens,acknowledgedStaleSheets,
        acknowledgedStaleAnnotations,receipt,error);
}
} // namespace cad
