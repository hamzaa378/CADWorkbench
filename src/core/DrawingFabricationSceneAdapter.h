#pragma once
#include "DrawingFabricationTrace.h"
#include <QByteArray>
#include <QStringList>
namespace cad { class SceneDocument;
// Read-only, saved-design preflight. No drawing issue or fabrication approval.
bool inspectDrawingFabricationContinuity(const SceneDocument& previous,
    const SceneDocument& current,
    const std::vector<production::DrawingInspectionEvidence>& inspections,
    const QStringList& acknowledgedAffectedDrawingIds,
    QByteArray* reportJson,QString* error=nullptr);
}
