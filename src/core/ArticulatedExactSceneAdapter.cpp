#include "ArticulatedExactSceneAdapter.h"
#include "SceneDocument.h"
#include <BRepAlgoAPI_Common.hxx>
#include <BRepBuilderAPI_Transform.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepExtrema_DistShapeShape.hxx>
#include <BRepGProp.hxx>
#include <GProp_GProps.hxx>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <Standard_Failure.hxx>
#include <TopoDS_Shape.hxx>
#include <cmath>
#include <map>
namespace cad {
bool reviewSavedArticulatedPathExact(const SceneDocument& doc,
    const std::vector<articulated_review::Pair>& pairs,
    const articulated_review::Settings& options,
    const SavedJointPoseAt& poseAt,QByteArray* reportJson,QString* error){
    const auto fail=[&](const QString& why){if(error)*error=why;return false;};
    if(!reportJson||!poseAt||doc.path().isEmpty()||doc.dirty())
        return fail("Exact joint-motion review needs a saved, clean model and authored pose callback.");
    std::map<std::string,TopoDS_Shape> solid;
    for(const auto& p:pairs)for(const auto& id:{p.first,p.second}){
        if(solid.contains(id))continue;
        const Part* part=doc.find(QString::fromStdString(id));
        if(!part||part->shape.IsNull()||part->isSurfaceBody)
            return fail("Missing, empty or non-solid articulated body: "+QString::fromStdString(id));
        try{
            if(!BRepCheck_Analyzer(part->shape).IsValid())
                return fail("Invalid source OCCT solid: "+QString::fromStdString(id));
        }catch(const Standard_Failure&){return fail("OCCT source validation failed.");}
        solid.emplace(id,part->shape);
    }
    const auto exact=[&](const std::string& first,const std::string& second,double t,
        double* distance,double* intersection,std::string* errorText)->bool{
        gp_Trsf a,b;QString issue;
        if(!poseAt(QString::fromStdString(first),t,&a,&issue)||
           !poseAt(QString::fromStdString(second),t,&b,&issue)){
            if(errorText)*errorText="Joint solver failed at selected time: "+issue.toStdString();
            return false;
        }
        // Reject scale/shear/reflection-like CAD transformations. Only rigid
        // poses with unit scale have the certified motion-bound semantics.
        if(!std::isfinite(a.ScaleFactor())||!std::isfinite(b.ScaleFactor())||
           std::abs(a.ScaleFactor()-1.)>1e-8||
           std::abs(b.ScaleFactor()-1.)>1e-8){
            if(errorText)*errorText="Joint pose transform includes unsupported scale.";
            return false;
        }
        try{
            BRepBuilderAPI_Transform movedA(solid.at(first),a,true);
            BRepBuilderAPI_Transform movedB(solid.at(second),b,true);
            if(!movedA.IsDone()||!movedB.IsDone())return false;
            TopoDS_Shape shapeA=movedA.Shape(),shapeB=movedB.Shape();
            BRepExtrema_DistShapeShape gap(shapeA,shapeB);gap.Perform();
            if(!gap.IsDone())return false;
            BRepAlgoAPI_Common intersectionShape(shapeA,shapeB);intersectionShape.Build();
            if(!intersectionShape.IsDone())return false;
            GProp_GProps volume;
            if(!intersectionShape.Shape().IsNull())
                BRepGProp::VolumeProperties(intersectionShape.Shape(),volume);
            *distance=gap.Value();*intersection=std::max(0.,volume.Mass());
            return std::isfinite(*distance)&&std::isfinite(*intersection);
        }catch(const Standard_Failure&){
            if(errorText)*errorText="OCCT exact transformed-solid intersection failed.";
            return false;
        }
    };
    articulated_review::Report reviewed;
    std::string why;
    if(!articulated_review::assessExactArticulatedPath(pairs,options,exact,&reviewed,&why))
        return fail(QString::fromStdString(why));
    QJsonObject report;
    report.insert("schema","cad-sprint25-articulated-exact-review-v1");
    report.insert("all_pairs_certified_clear",reviewed.everyPairClear);
    report.insert("independent_speed_bounds_required",true);
    report.insert("native_build_and_user_review_pending",true);
    report.insert("observation_count",reviewed.totalObservations);
    QJsonArray findings;
    for(const auto& p:reviewed.findings){
        QJsonObject row;
        row.insert("first",QString::fromStdString(p.first));
        row.insert("second",QString::fromStdString(p.second));
        row.insert("verdict",p.verdict==articulated_review::Verdict::CertifiedClear?
            "CERTIFIED_UNDER_ASSUMPTIONS":
            (p.verdict==articulated_review::Verdict::ObservedConflict?
              "OBSERVED_CONFLICT":"REVIEW_REQUIRED"));
        row.insert("smallest_observed_gap_mm",p.smallestObservedDistanceMm);
        row.insert("conservative_lower_clearance_mm",p.conservativeLowerClearanceMm);
        row.insert("unresolved_intervals",p.unresolvedIntervals);
        findings.append(row);
    }
    report.insert("pairs",findings);
    *reportJson=QJsonDocument(report).toJson(QJsonDocument::Indented);
    if(error)error->clear();
    return true;
}
}
