#pragma once
#include <QByteArray>
#include <QMap>
#include <QString>
#include <QStringList>
namespace cad {
class SceneDocument;
// Uses actual saved part/joint identities, B-rep endpoint bounding spheres and
// authored/cross-checked joint speed limits. NO GUI mutation or collision
// certification. Validates every joint/ancestor used by each selected body.
bool buildSavedArticulatedMotionReview(
    const SceneDocument& start,const SceneDocument& end,
    const QStringList& bodyIds,
    const QMap<QString,double>& certifiedBodyRadiusMm,
    const QMap<QString,double>& maxPositionErrorMm,
    const QMap<QString,double>& maxRootSpeedMmPerSecond,
    const QMap<QString,double>& jointSpeedDegreesOrMmPerSecond,
    const QMap<QString,double>& certifiedJointReachMm,
    double travelSeconds,double requiredClearanceMm,
    bool boundAssumptionsIndependentlyConfirmed,
    QByteArray* reportJson,QString* error=nullptr);
}
