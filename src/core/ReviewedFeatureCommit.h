#pragma once
#include "SceneDocument.h"
#include <QStringList>
namespace cad {
struct ReviewedFeatureCommitReceipt {
    QString beforeFingerprint,afterFingerprint;
    QString detachedPreview;
    QStringList affectedSheets,affectedAnnotations;
    bool geometryChanged=false;
    // No claim of drawing approval or manufacturing release.
    QString status=QStringLiteral("UNISSUED_REVIEW_ONLY");
};
// The existing SceneDocument batch transaction performs the actual OCCT rebuild,
// downstream linked-body regeneration and single undo checkpoint. This gate
// adds stale-revision checks and exact drawing-impact acknowledgement. No
// geometry is mutated if either precondition fails. Native compilation pending.
bool commitReviewedFeatureTreesBatch(
    SceneDocument& document,
    const QMap<QString,QVector<ShapeFeatureNode>>& proposals,
    const QString& expectedDesignFingerprint,
    const QMap<QString,QString>& expectedBodyGeometryTokens,
    const QStringList& acknowledgedNewlyStaleSheets,
    const QStringList& acknowledgedNewlyStaleAnnotations,
    ReviewedFeatureCommitReceipt* receipt,QString* error=nullptr);
} // namespace cad
