#pragma once
// Sprint 27: two-phase engineering review of actual SceneDocument sketch edits.
// No UI or manufacturing approval is implied. Preview must remain byte-exact
// through commit, and sheet/annotation/assembly impacts must be acknowledged.
#include "SceneDocument.h"
#include <QMap>
#include <QByteArray>
#include <QStringList>
namespace cad {
struct SketchBatchReviewSession {
    QString designFingerprint;
    quint64 documentRevision=0;
    QString proposalSha256,previewSha256;
    QMap<QString,QString> originalGeometryTokens;
    QByteArray previewJson;
};
struct SketchBatchCommitReceipt {
    QString beforeFingerprint,afterFingerprint;
    QByteArray impactPreview;
    QStringList changedBodies,newlyStaleSheets,newlyStaleAnnotations,assemblyReview;
};
bool prepareReviewedSketchBatch(const SceneDocument& document,
    const QMap<QString,SketchExtrusionRevision>& edits,
    SketchBatchReviewSession* session,QString* error=nullptr);
bool commitReviewedSketchBatch(SceneDocument& document,
    const QMap<QString,SketchExtrusionRevision>& edits,
    const SketchBatchReviewSession& session,
    const QStringList& acknowledgedSheets,
    const QStringList& acknowledgedAnnotations,
    const QStringList& acknowledgedAssemblyMembers,
    SketchBatchCommitReceipt* receipt,QString* error=nullptr);
} // namespace cad
