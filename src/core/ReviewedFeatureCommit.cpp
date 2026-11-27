#include "ReviewedFeatureCommit.h"
#include "ReviewedFeatureCommitPolicy.h"
#include <QString>
namespace cad {
namespace {
std::vector<std::string> utf8(const QStringList& list){
    std::vector<std::string> result;
    result.reserve(list.size());
    for(const auto& x:list)result.push_back(x.toStdString());
    return result;
}
}
bool commitReviewedFeatureTreesBatch(
    SceneDocument& document,const QMap<QString,QVector<ShapeFeatureNode>>& proposals,
    const QString& expectedDesignFingerprint,
    const QMap<QString,QString>& expectedBodyGeometryTokens,
    const QStringList& acknowledgedNewlyStaleSheets,
    const QStringList& acknowledgedNewlyStaleAnnotations,
    ReviewedFeatureCommitReceipt* receipt,QString* error){
    const auto fail=[&](const QString& message){if(error)*error=message;return false;};
    if(!receipt||proposals.isEmpty()||expectedDesignFingerprint.isEmpty())
        return fail("Missing reviewed-edit output, proposals or source identity.");
    const QString before=document.designGeometryFingerprint();
    if(before!=expectedDesignFingerprint)
        return fail("Source design revision changed since preview.");
    if(expectedBodyGeometryTokens.size()!=proposals.size())
        return fail("Every edited part needs an exact expected geometry revision.");
    for(auto it=proposals.cbegin();it!=proposals.cend();++it){
        const Part* part=document.find(it.key());
        if(!part||!expectedBodyGeometryTokens.contains(it.key())||
           part->geometryToken!=expectedBodyGeometryTokens.value(it.key()))
            return fail("Changed or missing body revision: "+it.key());
    }
    QString preview,issue;
    if(!document.previewShapeFeatureTreesBatch(proposals,&preview,&issue))
        return fail("Detached geometry preview failed: "+issue);
    reviewed_edit::Preview parsed;
    std::string detail;
    if(!reviewed_edit::parsePreview(preview.toStdString(),&parsed,&detail))
        return fail("Detached preview structure invalid: "+QString::fromStdString(detail));
    if(parsed.roots!=static_cast<std::size_t>(proposals.size()))
        return fail("Detached preview root count changed.");
    if(!reviewed_edit::requireExactDrawingAcknowledgement(parsed,
          utf8(acknowledgedNewlyStaleSheets),utf8(acknowledgedNewlyStaleAnnotations),&detail))
        return fail(QString::fromStdString(detail));
    if(document.designGeometryFingerprint()!=before)
        return fail("Design changed between preflight and commit.");
    // The existing public API repeats full staging, BRep validity and
    // dependency checks. It commits only once and creates exactly one Undo.
    if(!document.setShapeFeatureTreesBatch(proposals,&issue))
        return fail("Atomic feature commit rejected: "+issue);
    ReviewedFeatureCommitReceipt completed;
    completed.beforeFingerprint=before;
    completed.afterFingerprint=document.designGeometryFingerprint();
    completed.detachedPreview=preview;
    for(const auto& id:parsed.staleSheets)
        completed.affectedSheets.push_back(QString::fromStdString(id));
    for(const auto& id:parsed.staleAnnotations)
        completed.affectedAnnotations.push_back(QString::fromStdString(id));
    completed.geometryChanged=(completed.afterFingerprint!=before);
    *receipt=std::move(completed);
    if(error)error->clear();return true;
}
} // namespace cad
