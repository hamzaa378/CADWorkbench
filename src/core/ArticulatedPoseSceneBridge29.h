#pragma once
// Connects a saved SceneDocument and authored parent-local joint trajectories
// to the existing exact OCCT articulated collision-review callback. All poses
// are evaluated at the ACTUAL requested time: no nearest-sample substitution.
// The caller must independently certify the speed and reach bounds passed to
// reviewSavedArticulatedPathExact. This bridge itself NEVER certifies motion.
#include "AssemblyJointPosePlanner29.h"
#include "ArticulatedExactSceneAdapter.h"
#include <QMap>
#include <QString>
#include <string>
#include <vector>
namespace cad {
class SceneDocument;
bool makeSavedJointPoseCallback29(const SceneDocument& saved,
    const std::vector<std::string>& bodyIds,const std::string& grounded,
    const pose29::Rigid& groundedPose,const std::vector<pose29::Joint>& joints,
    const QMap<QString,QString>& expectedGeometryTokens,
    double startSeconds,double endSeconds,
    bool sourceFrameAlignmentIndependentlyVerified,
    SavedJointPoseAt* callback,QString* error=nullptr);
} // namespace cad
