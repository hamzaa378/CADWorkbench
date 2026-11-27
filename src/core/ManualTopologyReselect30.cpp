#include "ManualTopologyReselect30.h"
#include "SceneDocument.h"
#include <BRepExtrema_DistShapeShape.hxx>
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopExp_Explorer.hxx>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <Standard_Failure.hxx>
#include <cmath>
namespace cad {
namespace {
bool member(const TopoDS_Shape& solid,const TopoDS_Shape& sub){
    for(TopExp_Explorer exp(solid,sub.ShapeType());exp.More();exp.Next())
        if(exp.Current().IsSame(sub))return true;
    return false;
}
}
bool previewManualTopologyReselection30(const SceneDocument& after,
    const std::vector<ManualReferenceChoice30>& choices,
    QByteArray* output,QString* error){
    const auto fail=[&](const QString& why){if(error)*error=why;return false;};
    if(!output||choices.empty()||choices.size()>128||after.path().isEmpty()||after.dirty())
        return fail("Manual reference review needs 1-128 selected references in a saved scene.");
    QJsonArray rows;QSet<QString> keys;
    for(const auto& choice:choices){
        if(choice.stableReferenceId.isEmpty()||choice.sourceBodyId.isEmpty()||
           choice.expectedGeometryToken.isEmpty()||!choice.explicitlySelectedByEngineer||
           !std::isfinite(choice.maxDistanceMm)||choice.maxDistanceMm<=0||choice.maxDistanceMm>1||
           choice.chosenSuccessor.IsNull()||keys.contains(choice.stableReferenceId))
            return fail("Missing engineer selection, reference ID, or safe tolerance.");
        keys.insert(choice.stableReferenceId);
        const auto* part=after.find(choice.sourceBodyId);
        if(!part||part->geometryToken!=choice.expectedGeometryToken||part->shape.IsNull())
            return fail("Saved reference source is missing or changed.");
        if(choice.chosenSuccessor.ShapeType()!=(choice.edge?TopAbs_EDGE:TopAbs_FACE)||
           !member(part->shape,choice.chosenSuccessor))
            return fail("Selected replacement is not an edge/face of the target saved B-rep.");
        try{
            if(!BRepCheck_Analyzer(part->shape,true).IsValid())
                return fail("Saved candidate B-rep is invalid.");
            for(int i=0;i<3;++i){
                for(int j=i+1;j<3;++j)
                    if(!std::isfinite(choice.independentlyTransportedWitnesses[i].Distance(
                            choice.independentlyTransportedWitnesses[j]))||
                       choice.independentlyTransportedWitnesses[i].Distance(
                            choice.independentlyTransportedWitnesses[j])<1e-8)
                        return fail("Manual reassociation requires three distinct witnesses.");
                BRepExtrema_DistShapeShape query(
                    BRepBuilderAPI_MakeVertex(choice.independentlyTransportedWitnesses[i]).Shape(),
                    choice.chosenSuccessor);
                query.Perform();
                if(!query.IsDone()||query.NbSolution()==0||!std::isfinite(query.Value())||
                   query.Value()>choice.maxDistanceMm)
                    return fail("Chosen successor fails independent OCCT witness validation.");
            }
        }catch(const Standard_Failure&){return fail("OCCT failed during manual reference verification.");}
        QJsonObject row;
        row.insert("stable_reference",choice.stableReferenceId);
        row.insert("source_body",choice.sourceBodyId);
        row.insert("geometry_token",choice.expectedGeometryToken);
        row.insert("kind",choice.edge?"EDGE":"FACE");
        row.insert("status","MANUALLY_SELECTED_WITNESS_VERIFIED_REVIEW_ONLY");
        rows.append(row);
    }
    QJsonObject result;
    result.insert("schema","cad-sprint30-manual-topology-reselection-v1");
    result.insert("selection_review",rows);
    result.insert("live_feature_references_changed",false);
    result.insert("dependent_rebuild_required",true);
    result.insert("drawing_annotations_approved",false);
    *output=QJsonDocument(result).toJson(QJsonDocument::Indented);
    if(error)error->clear();return true;
}
} // namespace cad
