#pragma once
#include "ArticulatedExactSceneAdapter.h"
#include "CompleteAssemblyMotionPolicy.h"
#include <QByteArray>
#include <QString>
#include <vector>
namespace cad {
class SceneDocument;
// Audit every distinct unordered SOLID-body pair, not just a selection.
// Requires user-certified speeds/envelopes, an authored pose function, and a
// saved clean scene. Surfaces are excluded and explicitly reported.
bool reviewCompleteSavedAssemblyMotionExact(const SceneDocument& document,
    const std::vector<complete_motion::BodyEnvelope>& bodyEnvelopes,
    const articulated_review::Settings& settings,
    const SavedJointPoseAt& poseAt,QByteArray* reportJson,QString* error=nullptr);
} // namespace cad
