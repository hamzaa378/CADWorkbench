#include "EngineeringHistorySceneAdapter29.h"
#include "SceneDocument.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
namespace cad {
bool previewSavedEngineeringHistory29(
    const std::vector<const SceneDocument*>& savedRevisions,
    const QString& projectIdentity,
    const std::vector<EngineeringHistoryEvidence29>& transitionEvidence,
    QByteArray* resultJson,QString* error){
    const auto fail=[&](const QString& why){if(error)*error=why;return false;};
    if(!resultJson||projectIdentity.trimmed().isEmpty()||
       savedRevisions.size()<2||savedRevisions.size()>128||
       transitionEvidence.size()+1!=savedRevisions.size())
        return fail("Review requires 2-128 saved consecutive engineering snapshots.");
    QSet<QString> fingerprints;
    for(const auto* doc:savedRevisions){
        if(!doc||doc->path().isEmpty()||doc->dirty()||
           doc->designGeometryFingerprint().isEmpty()||
           fingerprints.contains(doc->designGeometryFingerprint()))
            return fail("Missing, dirty, or repeated saved engineering design snapshot.");
        fingerprints.insert(doc->designGeometryFingerprint());
    }
    QJsonArray transitions;int blocked=0;
    for(std::size_t i=0;i<transitionEvidence.size();++i){
        const auto& evidence=transitionEvidence[i];
        QByteArray review;QString detail;
        if(!previewIntegratedEngineeringRevision(*savedRevisions[i],*savedRevisions[i+1],
                projectIdentity,evidence.partLineage,evidence.acknowledgedDrawings,
                evidence.acknowledgedAssemblies,&review,&detail))
            return fail("Revision "+QString::number(i+1)+": "+detail);
        QJsonParseError parsed;
        const auto doc=QJsonDocument::fromJson(review,&parsed);
        if(parsed.error!=QJsonParseError::NoError||!doc.isObject())
            return fail("Engineering revision review returned malformed output.");
        QJsonObject row=doc.object();
        const bool ready=row.value("status").toString()==
                         QStringLiteral("READY_FOR_UNISSUED_REVIEW");
        if(!ready)++blocked;
        row.insert("transition_index",int(i));
        transitions.append(row);
    }
    QJsonObject report;
    report.insert("schema","cad-sprint29-saved-engineering-history-v1");
    report.insert("project_identity",projectIdentity);
    report.insert("read_only",true);
    report.insert("manufacturing_approval_issued",false);
    report.insert("status",blocked?"BLOCKED_FOR_ENGINEERING_REVIEW":
                                "READY_FOR_UNISSUED_INDEPENDENT_REVIEW");
    report.insert("blocked_transitions",blocked);
    report.insert("transitions",transitions);
    *resultJson=QJsonDocument(report).toJson(QJsonDocument::Indented);
    if(error)error->clear();return true;
}
} // namespace cad
