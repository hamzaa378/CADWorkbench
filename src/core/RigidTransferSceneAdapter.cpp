#include "RigidTransferSceneAdapter.h"
#include "SceneDocument.h"
#include <BRepAlgoAPI_Common.hxx>
#include <BRepBuilderAPI_Transform.hxx>
#include <BRepExtrema_DistShapeShape.hxx>
#include <BRepGProp.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopExp_Explorer.hxx>
#include <GProp_GProps.hxx>
#include <Standard_Failure.hxx>
#include <gp_Trsf.hxx>
#include <gp_Vec.hxx>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <map>
#include <algorithm>
#include <exception>
#include <cmath>

namespace cad {
namespace {
TopoDS_Shape atTranslation(const TopoDS_Shape& source,const std::array<double,3>& shift){
    gp_Trsf xform;
    xform.SetTranslation(gp_Vec(shift[0],shift[1],shift[2]));
    BRepBuilderAPI_Transform transformed(source,xform,true);
    transformed.Build();
    return transformed.Shape();
}
}
bool reviewSavedRigidTransferClearance(const SceneDocument& saved,
    const std::vector<transfer::BodyPath>& paths,
    const transfer::Options& options,QByteArray* reportJson,QString* error){
    const auto fail=[&](const QString& why){if(error)*error=why;return false;};
    if(!reportJson||saved.path().isEmpty()||saved.dirty())
        return fail("Save the current CAD document before reviewing rigid transfers.");
    std::map<std::string,TopoDS_Shape> solids;
    for(const auto& p:paths){
        const auto* part=saved.find(QString::fromStdString(p.id));
        if(!part||part->isSurfaceBody||part->shape.IsNull())
            return fail("Rigid-transfer review requires saved solid bodies.");
        try {
            TopExp_Explorer solidsInShape(part->shape,TopAbs_SOLID);
            BRepCheck_Analyzer integrity(part->shape);
            if(!solidsInShape.More()||!integrity.IsValid())
                return fail("The saved transfer body must contain valid OpenCascade solid geometry.");
        }catch(const Standard_Failure&){
            return fail("OpenCascade could not validate the saved transfer solid.");
        }
        if(!solids.emplace(p.id,part->shape).second)
            return fail("Duplicate saved transfer body identifier.");
    }
    const auto evaluator=[&](const std::string& a,const std::string& b,
             const std::array<double,3>& deltaA,const std::array<double,3>& deltaB,
             double /*seconds*/,double* distance,double* overlap,std::string* why)->bool{
        try{
            // Copy-on-transform: NEVER mutate SceneDocument B-reps or placements.
            const TopoDS_Shape x=atTranslation(solids.at(a),deltaA);
            const TopoDS_Shape y=atTranslation(solids.at(b),deltaB);
            if(x.IsNull()||y.IsNull()){
                if(why)*why="OpenCascade produced a null translated solid.";return false;
            }
            BRepExtrema_DistShapeShape measurement(x,y);
            measurement.Perform();
            if(!measurement.IsDone()){
                if(why)*why="OpenCascade minimum shape distance failed.";return false;
            }
            *distance=measurement.Value();
            *overlap=0;
            if(*distance<=options.requiredClearanceMm+1e-6){
                BRepAlgoAPI_Common common(x,y);
                common.Build();
                if(!common.IsDone()){
                    if(why)*why="OpenCascade overlap Boolean failed.";return false;
                }
                if(!common.Shape().IsNull()){
                    GProp_GProps props;
                    BRepGProp::VolumeProperties(common.Shape(),props);
                    *overlap=std::abs(props.Mass());
                }
            }
            return std::isfinite(*distance)&&*distance>=0&&
                   std::isfinite(*overlap)&&*overlap>=0;
        }catch(const Standard_Failure& failure){
            if(why)*why=std::string("OpenCascade exception: ")+failure.GetMessageString();
            return false;
        }catch(const std::exception& failure){
            if(why)*why=std::string("Rigid transfer evaluator exception: ")+failure.what();
            return false;
        }
    };
    transfer::Report result;std::string issue;
    if(!transfer::reviewRigidTransfer(paths,options,evaluator,&result,&issue))
        return fail(QString::fromStdString(issue));
    QJsonObject report;
    report.insert("schema","cad-sprint24-rigid-transfer-narrowphase-v1");
    report.insert("status",result.hasObservedConflict?"OBSERVED_CONTACT_OR_CLEARANCE_VIOLATION":
        result.allPairsCertifiedClear?"CONDITIONALLY_CERTIFIED_CLEAR":"INDETERMINATE_REVIEW_REQUIRED");
    report.insert("scope","PIECEWISE_LINEAR_RIGID_TRANSLATIONS_ONLY");
    report.insert("source_geometry_mutated",false);
    report.insert("manufacturing_approval_issued",false);
    report.insert("relative_speed_proof", "EXACT_FROM_AUTHORED_TRANSLATIONS");
    report.insert("required_clearance_mm",options.requiredClearanceMm);
    report.insert("evaluations",result.totalGeometryEvaluations);
    QJsonArray pairs;
    for(const auto& p:result.pairs){
        QJsonObject row;
        row.insert("first",QString::fromStdString(p.first));
        row.insert("second",QString::fromStdString(p.second));
        row.insert("status",p.verdict==transfer::Verdict::CertifiedClear?"CONDITIONALLY_CERTIFIED_CLEAR":
            p.verdict==transfer::Verdict::ObservedConflict?"OBSERVED_CONTACT_OR_CLEARANCE_VIOLATION":"REVIEW_REQUIRED");
        row.insert("smallest_sample_distance_mm",p.smallestObservedDistanceMm);
        row.insert("conservative_minimum_clearance_mm",p.lowerBoundMm);
        row.insert("unresolved_time_intervals",p.unresolvedIntervals);
        row.insert("sampled_solid_overlap",p.observedSolidOverlap);
        row.insert("geometry_evaluations",p.geometryEvaluations);
        if(p.earliestObservedConflictSeconds>=0)
            row.insert("earliest_sampled_conflict_seconds",p.earliestObservedConflictSeconds);
        pairs.append(row);
    }
    report.insert("pairs",pairs);
    *reportJson=QJsonDocument(report).toJson(QJsonDocument::Indented);
    if(error)error->clear();
    return true;
}
} // namespace cad
