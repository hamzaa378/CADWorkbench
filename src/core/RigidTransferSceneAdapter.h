#pragma once
#include "RigidTransferNarrowPhase.h"
#include <QByteArray>
#include <QString>
namespace cad {
class SceneDocument;
// Evaluate the actual saved CAD solids along user-authored RIGID linear
// transfer paths. The source SceneDocument remains unchanged; no approvals
// or manufacturing permissions are issued. Rotations and shape changes are
// not supported by this adapter. No Windows-native build has yet verified it.
bool reviewSavedRigidTransferClearance(const SceneDocument& saved,
    const std::vector<transfer::BodyPath>& paths,
    const transfer::Options& options,QByteArray* reportJson,QString* error=nullptr);
}
