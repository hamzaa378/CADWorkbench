#include "ReviewedSketchBatch.h"
#include "SketchBatchReviewPolicy.h"
#include <QCryptographicHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>
#include <cmath>
namespace cad {
namespace {
QString digest(const QByteArray& bytes){
    return QString::fromLatin1(QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex());
}
QByteArray proposalBytes(const QMap<QString,SketchExtrusionRevision>& edits){
    QJsonObject proposal;
    for(auto it=edits.cbegin();it!=edits.cend();++it){
        if(!std::isfinite(it.value().depthMm))return {};
        QJsonObject row;
        row.insert("sketch",sketchModelToJson(it.value().sketch));
        row.insert("plane",sketchPlaneToJson(it.value().plane));
        row.insert("depth_mm",it.value().depthMm);
        QJsonArray boundary;
        for(const auto& id:it.value().boundaryPointIds)boundary.append(id);
        row.insert("boundary",boundary);
        proposal.insert(it.key(),row);
    }
    return QJsonDocument(proposal).toJson(QJsonDocument::Compact);
}
std::vector<std::string> toUtf8(const QStringList& strings){
    std::vector<std::string> values;
    values.reserve(strings.size());
    for(const auto& id:strings)values.push_back(id.toUtf8().toStdString());
    return values;
}
QStringList ids(const QJsonObject& source,const QString& key){
    QStringList result;
    for(const auto& entry:source.value(key).toArray())result.append(entry.toString());
    return result;
}
bool policy(const SketchBatchReviewSession& session,sketch_batch::Permit* permit,
    QString* reason){
    if(!permit||session.previewJson.isEmpty()||digest(session.previewJson)!=session.previewSha256){
        if(reason)*reason="Sketch preview hash mismatch.";return false;
    }
    QJsonParseError parse;
    const auto parsed=QJsonDocument::fromJson(session.previewJson,&parse);
    if(parse.error!=QJsonParseError::NoError||!parsed.isObject()){
        if(reason)*reason="Review preview is not valid JSON.";return false;
    }
    const QJsonObject doc=parsed.object();
    if(doc.value("schema").toString()!=QStringLiteral("cad-sketch-batch-preview-v1")||
       doc.value("mode").toString()!=QStringLiteral("READ_ONLY")||
       doc.value("occt_face_edge_names_preserved").toBool(true)){
        if(reason)*reason="Review preview schema or geometry assurance is invalid.";return false;
    }
    sketch_batch::Permit pending;
    pending.design=session.designFingerprint.toUtf8().toStdString();
    pending.documentRevision=session.documentRevision;
    pending.proposalSha256=session.proposalSha256.toStdString();
    pending.previewSha256=session.previewSha256.toStdString();
    for(auto it=session.originalGeometryTokens.cbegin();it!=session.originalGeometryTokens.cend();++it)
        pending.roots.push_back({it.key().toUtf8().toStdString(),it.value().toUtf8().toStdString()});
    pending.changedBodies=toUtf8(ids(doc,"changed_bodies"));
    pending.staleSheets=toUtf8(ids(doc,"newly_stale_sheets"));
    pending.staleAnnotations=toUtf8(ids(doc,"newly_stale_annotations"));
    pending.assemblyReview=toUtf8(ids(doc,"assembly_members_requiring_review"));
    std::string error;
    if(!sketch_batch::valid(pending,&error)){
        if(reason)*reason=QString::fromStdString(error);return false;
    }
    // Exact root IDs in the candidate preview must match the permit. Never
    // accept an arbitrary preview claiming fewer roots than were edited.
    const auto declared=ids(doc,"roots");
    if(declared!=session.originalGeometryTokens.keys()){
        if(reason)*reason="Review root set changed.";return false;
    }
    *permit=std::move(pending);
    if(reason)reason->clear();return true;
}
} // namespace
bool prepareReviewedSketchBatch(const SceneDocument& document,
    const QMap<QString,SketchExtrusionRevision>& edits,
    SketchBatchReviewSession* session,QString* error){
    const auto fail=[&](const QString& why){if(error)*error=why;return false;};
    if(!session||edits.empty()||edits.size()>16)return fail("Invalid multi-sketch review request.");
    SketchBatchReviewSession candidate;
    candidate.documentRevision=document.documentRevisionSerial();
    candidate.designFingerprint=document.designGeometryFingerprint();
    const QByteArray serialized=proposalBytes(edits);
    if(serialized.isEmpty()||candidate.designFingerprint.isEmpty())
        return fail("Invalid or non-finite sketch edit or design identity.");
    candidate.proposalSha256=digest(serialized);
    for(auto it=edits.cbegin();it!=edits.cend();++it){
        const Part* original=document.find(it.key());
        if(!original||original->geometryToken.isEmpty())
            return fail("Edited sketch body or revision missing: "+it.key());
        candidate.originalGeometryTokens.insert(it.key(),original->geometryToken);
    }
    QString issue;
    if(!document.previewConstrainedSketchBatch(edits,&candidate.previewJson,&issue))
        return fail("Native multi-sketch detached preview failed: "+issue);
    candidate.previewSha256=digest(candidate.previewJson);
    sketch_batch::Permit checked;
    if(!policy(candidate,&checked,&issue))return fail("Sketch review policy failed: "+issue);
    if(document.documentRevisionSerial()!=candidate.documentRevision||
       document.designGeometryFingerprint()!=candidate.designFingerprint)
        return fail("Source document changed during the sketch review.");
    *session=std::move(candidate);
    if(error)error->clear();return true;
}
bool commitReviewedSketchBatch(SceneDocument& document,
    const QMap<QString,SketchExtrusionRevision>& edits,
    const SketchBatchReviewSession& session,
    const QStringList& acknowledgedSheets,const QStringList& acknowledgedAnnotations,
    const QStringList& acknowledgedAssemblyMembers,
    SketchBatchCommitReceipt* receipt,QString* error){
    const auto fail=[&](const QString& why){if(error)*error=why;return false;};
    if(!receipt||edits.empty()||edits.size()>16)return fail("Missing sketch commit output or edits.");
    sketch_batch::Permit permit;QString problem;
    if(!policy(session,&permit,&problem))return fail("Sketch review expired: "+problem);
    std::vector<sketch_batch::Revision> current;
    for(auto it=edits.cbegin();it!=edits.cend();++it){
        const Part* root=document.find(it.key());
        if(!root)return fail("Sketch root removed after review.");
        current.push_back({it.key().toUtf8().toStdString(),root->geometryToken.toUtf8().toStdString()});
    }
    QByteArray preview;
    if(!document.previewConstrainedSketchBatch(edits,&preview,&problem))
        return fail("Detached rebuild no longer succeeds: "+problem);
    const QByteArray serialized=proposalBytes(edits);
    std::string issue;
    if(preview!=session.previewJson||!sketch_batch::mayCommit(permit,
        document.designGeometryFingerprint().toUtf8().toStdString(),
        document.documentRevisionSerial(),current,digest(serialized).toStdString(),
        digest(preview).toStdString(),toUtf8(acknowledgedSheets),
        toUtf8(acknowledgedAnnotations),toUtf8(acknowledgedAssemblyMembers),&issue))
        return fail("Sketch edit invalidated or not acknowledged: "+QString::fromStdString(issue));
    const QString before=document.designGeometryFingerprint();
    if(!document.setConstrainedSketchBatch(edits,&problem))
        return fail("Atomic sketch rebuild failed: "+problem);
    const QJsonObject impact=QJsonDocument::fromJson(preview).object();
    SketchBatchCommitReceipt completed;
    completed.beforeFingerprint=before;
    completed.afterFingerprint=document.designGeometryFingerprint();
    completed.impactPreview=preview;
    completed.changedBodies=ids(impact,"changed_bodies");
    completed.newlyStaleSheets=ids(impact,"newly_stale_sheets");
    completed.newlyStaleAnnotations=ids(impact,"newly_stale_annotations");
    completed.assemblyReview=ids(impact,"assembly_members_requiring_review");
    *receipt=std::move(completed);
    if(error)error->clear();return true;
}
} // namespace cad
