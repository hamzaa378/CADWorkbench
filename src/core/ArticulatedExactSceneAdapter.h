#pragma once
#include "ArticulatedPathNarrowPhase.h"
#include <QByteArray>
#include <QString>
#include <gp_Trsf.hxx>
#include <functional>
namespace cad {
class SceneDocument;
// Read-only OCCT narrow-phase for independently reviewed articulated joint
// trajectories. poseAt MUST return rigid transforms derived from the saved
// joint-solver path (not an interpolated screen location). The supplied pair
// speed bounds must cover all joint/angular velocities including body reach.
using SavedJointPoseAt=std::function<bool(const QString&,double,gp_Trsf*,QString*)>;
bool reviewSavedArticulatedPathExact(const SceneDocument& saved,
    const std::vector<articulated_review::Pair>& pairs,
    const articulated_review::Settings& options,
    const SavedJointPoseAt& poseAt,QByteArray* reportJson,QString* error=nullptr);
}
