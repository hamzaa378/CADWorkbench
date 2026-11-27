#pragma once
// Saved-document, READ-ONLY engineering change review across part, assembly,
// and drawing identities. Deliberately does NOT approve or issue any drawing.
#include <QByteArray>
#include <QString>
#include <QStringList>
#include "OcctTopologyLineageAdapter.h"
#include <vector>
namespace cad {
class SceneDocument;
bool previewEngineeringRevisionCascade(const SceneDocument& previous,
    const SceneDocument& current,const QString& projectIdentity,
    QByteArray* outputJson,QString* error=nullptr);
struct NativePartLineageReview {
    QString bodyId;
    std::vector<lineage28::NativeReference> selectedReferences;
    std::vector<lineage28::NativeStage> retainedOperations;
};
// Closed-loop unissued engineering review. All supplied history must be
// verified against live OCCT builders; missing history is a BLOCKER. Rebuild
// freshness comes from actual SceneDocument flags plus BRepCheck, not caller
// booleans. Never commits a feature, refreshes a sheet, or issues approvals.
bool previewIntegratedEngineeringRevision(const SceneDocument& previous,
    const SceneDocument& current,const QString& projectIdentity,
    const std::vector<NativePartLineageReview>& histories,
    const QStringList& acknowledgedDrawings,const QStringList& acknowledgedAssemblies,
    QByteArray* outputJson,QString* error=nullptr);
}
