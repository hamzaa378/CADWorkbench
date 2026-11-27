#pragma once
// Sprint 26: audited two-phase feature editing. A detached preview is checked
// before a separate user acknowledgement; commit then re-previews the exact
// same root parameters and checks the saved source fingerprint and B-rep tokens.
#include "ReviewedFeatureCommit.h"
#include <QByteArray>
#include <QMap>
#include <QString>
namespace cad {
struct FeatureEditReviewSession {
    QString designFingerprint;
    QString proposalSha256;
    QString previewSha256;
    QMap<QString,QString> originalGeometryTokens;
    QByteArray originalPreviewUtf8;
};
bool prepareFeatureEditReviewSession(
    const SceneDocument& doc,const QMap<QString,QVector<ShapeFeatureNode>>& proposals,
    FeatureEditReviewSession* session,QString* error=nullptr);
bool commitFeatureEditReviewSession(
    SceneDocument& doc,const QMap<QString,QVector<ShapeFeatureNode>>& proposals,
    const FeatureEditReviewSession& session,
    const QStringList& acknowledgedStaleSheets,
    const QStringList& acknowledgedStaleAnnotations,
    ReviewedFeatureCommitReceipt* receipt,QString* error=nullptr);
} // namespace cad
