#pragma once
// Sprint 30 manual reference recovery: caller MUST select the successor in
// the actual post-edit B-rep. This is a read-only review, never a silent repair.
#include <QByteArray>
#include <QString>
#include <TopoDS_Shape.hxx>
#include <gp_Pnt.hxx>
#include <array>
#include <vector>
namespace cad {
struct ManualReferenceChoice30 {
    QString stableReferenceId;
    QString sourceBodyId;
    QString expectedGeometryToken;
    bool edge=false;
    TopoDS_Shape chosenSuccessor;
    std::array<gp_Pnt,3> independentlyTransportedWitnesses;
    double maxDistanceMm=0.001;
    bool explicitlySelectedByEngineer=false;
};
class SceneDocument;
bool previewManualTopologyReselection30(const SceneDocument& after,
    const std::vector<ManualReferenceChoice30>& choices,
    QByteArray* resultJson,QString* error=nullptr);
}
