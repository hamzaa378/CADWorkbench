#pragma once
#include "ManufacturingHandoff.h"
#include "ManufacturingReleaseReview.h"
#include <QString>
#include <vector>
namespace cad {
class SceneDocument;
// Uses exact body and drawing identity from the saved document, validates all
// cross-discipline evidence, then stages the UNISSUED review JSON inside the
// existing transactional STEP/BOM/manufacturing handoff package.
bool createRevisionBoundUnissuedHandoff(
    const SceneDocument& saved,
    const production::WorkOrderEvidence& sourceEvidence,
    const std::vector<production::MeasurementProvenance>& provenance,
    const std::vector<production::IndependentReview>& reviewers,
    const QString& outputParent,ManufacturingHandoffResult* out,
    QString* error=nullptr);
} // namespace cad
