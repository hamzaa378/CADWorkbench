#pragma once
#include <QByteArray>
#include <QMap>
#include <QString>
#include <QStringList>
namespace cad {
class SceneDocument;
// Read-only safety screen between TWO saved CAD scene snapshots. Uses the
// ACTUAL OCCT world-axis bounding boxes; the engineer must attest that every
// chosen body follows piecewise pure linear translation between snapshots.
// Output is conservative, not an exact solid collision certificate.
bool buildSceneStraightLineMotionRiskCsv(const SceneDocument& start,
    const SceneDocument& end,const QStringList& bodyIds,
    const QMap<QString,double>& maxPositionDeviationMm,
    double travelSeconds,double requiredClearanceMm,
    bool pureTranslationConfirmed,QByteArray* csv,QString* error=nullptr);
}
