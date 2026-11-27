#pragma once
#include "ManufacturingReleaseSceneAdapter.h"
#include <QStringList>
namespace cad {
// Validate a manufacturing job against BOTH saved CAD revisions. Cross-check
// every drawing acknowledgement and body dependency; then delegate to the
// SHA-256-inventoried, UNISSUED handoff of Sprint 22. No approvals generated.
bool createChangeReviewedUnissuedHandoff(
    const SceneDocument& previous,const SceneDocument& current,
    const production::WorkOrderEvidence& currentEvidence,
    const std::vector<production::MeasurementProvenance>& measurements,
    const std::vector<production::IndependentReview>& reviewers,
    const QStringList& acknowledgedAffectedDrawingIds,
    const QString& outputParent,ManufacturingHandoffResult* out,
    QString* error=nullptr);
}
