#pragma once
#include "ManufacturingReleaseReview.h"
#include <QByteArray>
#include <QString>
#include <QStringList>
namespace cad {
class SceneDocument;
// Read-only preflight before the existing UNISSUED manufacturing exporter.
// Returns actionable blockers and exact affected part/drawing IDs as JSON.
// No files, approvals, scene revisions, or geometry are written.
bool previewChangeReviewedUnissuedHandoff(
     const SceneDocument& previous,const SceneDocument& current,
     const production::WorkOrderEvidence& currentEvidence,
     const std::vector<production::MeasurementProvenance>& measurements,
     const std::vector<production::IndependentReview>& reviewers,
     const QStringList& acknowledgedAffectedDrawingIds,
     QByteArray* reportJson,QString* error=nullptr);
} // namespace cad
