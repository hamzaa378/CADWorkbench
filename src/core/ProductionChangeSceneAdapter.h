#pragma once
#include <QByteArray>
#include <QString>
#include <vector>
#include "ProductionChangeImpact.h"
namespace cad {
class SceneDocument;
// Native data extraction reused by the release-adapter for exact source identity.
bool collectProductionRevisionInventories(const SceneDocument& document,
    std::vector<production::BodyRecord>* bodies,
    std::vector<production::SheetRecord>* sheets,QString* error=nullptr);
// Compare saved, UNISSUED CAD documents using actual Part body IDs,
// revision/metadata data and saved dependency/drawing links. Read-only.
// The output is an actionable CSV review register, NOT a released drawing.
bool buildProductionChangeRegister(const SceneDocument& baseline,
    const SceneDocument& proposed,QByteArray* csv,QString* error=nullptr);
}
