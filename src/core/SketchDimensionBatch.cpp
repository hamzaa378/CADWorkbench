#include "SketchDimensionBatch.h"
#include <cmath>
namespace cad {
namespace {
bool isDimensionType(SketchConstraintType type){
    switch(type){
    case SketchConstraintType::Distance:
    case SketchConstraintType::HorizontalDistance:
    case SketchConstraintType::VerticalDistance:
    case SketchConstraintType::Radius:
    case SketchConstraintType::SegmentLength:
    case SketchConstraintType::Angle:
    case SketchConstraintType::SegmentAngleFromX:
    case SketchConstraintType::SignedPointLineDistance:
    case SketchConstraintType::SignedPointCircleDistance:
        return true;
    default:return false;
    }
}
}
bool prepareSketchConstraintDimensionBatch(const SceneDocument& document,
    const QMap<QString,QMap<int,double>>& constraintValues,
    QMap<QString,SketchExtrusionRevision>* proposals,QString* error){
    const auto fail=[&](const QString& reason){if(error)*error=reason;return false;};
    if(!proposals||constraintValues.empty()||constraintValues.size()>16)
        return fail("Dimension update needs 1-16 editable sketches and an output.");
    QMap<QString,SketchExtrusionRevision> pending;
    for(auto it=constraintValues.cbegin();it!=constraintValues.cend();++it){
        const Part* part=document.find(it.key());
        if(!part||!part->hasConstrainedPolygonDefinition||
           part->geometryToken!=part->constrainedPolygonGeometryToken||it.value().empty()||
           it.value().size()>256)
            return fail("Missing/stale constrained sketch or empty dimension changes: "+it.key());
        SketchModel sketch=part->constrainedPolygonSketch;
        for(auto dimension=it.value().cbegin();dimension!=it.value().cend();++dimension){
            if(dimension.key()<0||dimension.key()>=sketch.constraints.size())
                return fail("Sketch dimension index not found in saved constraints: "+it.key());
            auto& constraint=sketch.constraints[dimension.key()];
            if(!isDimensionType(constraint.type)||!std::isfinite(dimension.value())||
               std::abs(dimension.value())>1000000.0)
                return fail("Only bounded finite geometric dimension constraints may be edited.");
            if((constraint.type==SketchConstraintType::Distance||
                constraint.type==SketchConstraintType::Radius||
                constraint.type==SketchConstraintType::SegmentLength)&&dimension.value()<=1e-5)
                return fail("Length/radius dimension must remain positive.");
            constraint.value=dimension.value();
        }
        const SketchSolveResult solution=SketchSolver::solve(sketch);
        if(!solution.success||!solution.converged||solution.degreesOfFreedom!=0||
           solution.solvedPoints.size()!=sketch.points.size()||
           solution.solvedCircleRadii.size()!=sketch.circles.size()||
           !std::isfinite(solution.maximumResidual)||solution.maximumResidual>1e-6)
            return fail("Edited sketch is not a unique fully constrained solution: "+it.key()+
                        " ("+solution.message+")");
        for(int index=0;index<sketch.points.size();++index){
            sketch.points[index].x=solution.solvedPoints[index].x();
            sketch.points[index].y=solution.solvedPoints[index].y();
        }
        for(int index=0;index<sketch.circles.size();++index)
            sketch.circles[index].radius=solution.solvedCircleRadii[index];
        pending.insert(it.key(),{sketch,part->constrainedPolygonBoundary,
                                 part->constrainedPolygonDepthMm,part->constrainedPolygonPlane});
    }
    *proposals=std::move(pending);
    if(error)error->clear();return true;
}
} // namespace cad
