#pragma once
// Sprint 27: convert bounded numerical constraint-value edits on persisted,
// fully-constrained sketches into real rebuilt extrusion proposals. No live
// geometry changes here. The returned proposals are reviewed and committed
// using prepareReviewedSketchBatch / commitReviewedSketchBatch.
#include "SceneDocument.h"
namespace cad {
bool prepareSketchConstraintDimensionBatch(const SceneDocument& document,
    const QMap<QString,QMap<int,double>>& constraintValues,
    QMap<QString,SketchExtrusionRevision>* proposals,QString* error=nullptr);
} // namespace cad
