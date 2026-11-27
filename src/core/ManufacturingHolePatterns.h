#pragma once
#include <cmath>
#include <algorithm>
#include <limits>
#include <cstddef>
#include <numbers>
#include <string>
#include <utility>
#include <vector>

// Face-local coordinates in millimetres. Deliberately independent of Qt/OCCT
// so layout validity is testable without the CAD GUI or geometric kernel.
namespace cad::hole_patterns {
struct Point2 {double u=0.0,v=0.0;};
inline bool grid(double centerU,double centerV,double holeRadius,
                 int columns,int rows,double pitchU,double pitchV,
                 double rotationDegrees,std::vector<Point2>* positions,
                 std::string* error=nullptr) {
    const auto fail=[&](const char* message){if(error)*error=message;return false;};
    if(!positions)return fail("Hole-pattern destination is missing.");
    if(!std::isfinite(centerU)||!std::isfinite(centerV)||
       !std::isfinite(holeRadius)||holeRadius<1e-5||holeRadius>1e6||
       !std::isfinite(pitchU)||!std::isfinite(pitchV)||
       !std::isfinite(rotationDegrees)||std::abs(rotationDegrees)>180.0||
       columns<1||rows<1||columns>10||rows>10||columns*rows<2)
        return fail("Grid needs 2-100 holes, 1-10 rows and columns, and finite dimensions.");
    if((columns>1&&pitchU<=2*holeRadius+1e-6)||
       (rows>1&&pitchV<=2*holeRadius+1e-6)||
       (columns==1&&pitchU<0)||(rows==1&&pitchV<0)||
       pitchU>1e6||pitchV>1e6)
        return fail("Grid hole pitch must exceed bore diameter on each repeated axis.");
    const double theta=rotationDegrees*std::numbers::pi/180.0;
    const double cosine=std::cos(theta),sine=std::sin(theta);
    std::vector<Point2> result;result.reserve(static_cast<std::size_t>(columns*rows));
    for(int j=0;j<rows;++j)for(int i=0;i<columns;++i){
        const double du=(i-(columns-1)*0.5)*pitchU;
        const double dv=(j-(rows-1)*0.5)*pitchV;
        Point2 at{centerU+du*cosine-dv*sine,centerV+du*sine+dv*cosine};
        if(!std::isfinite(at.u)||!std::isfinite(at.v)||
           std::abs(at.u)>1e9||std::abs(at.v)>1e9)
            return fail("Grid coordinates exceed safe modeling limits.");
        result.push_back(at);
    }
    *positions=std::move(result);if(error)error->clear();return true;
}
inline bool boltCircle(double centerU,double centerV,double holeRadius,
                      int count,double pitchCircleDiameter,double firstAngleDegrees,
                      std::vector<Point2>* positions,std::string* error=nullptr) {
    const auto fail=[&](const char* message){if(error)*error=message;return false;};
    if(!positions)return fail("Bolt-circle destination is missing.");
    if(!std::isfinite(centerU)||!std::isfinite(centerV)||
       !std::isfinite(holeRadius)||holeRadius<1e-5||holeRadius>1e6||
       count<2||count>24||!std::isfinite(pitchCircleDiameter)||
       pitchCircleDiameter<=0||pitchCircleDiameter>1e6||
       !std::isfinite(firstAngleDegrees)||std::abs(firstAngleDegrees)>360)
        return fail("Bolt circle requires 2-24 holes, valid PCD and angle.");
    // Closest adjacent centers must be farther apart than the bore diameter.
    const double chord=pitchCircleDiameter*std::sin(std::numbers::pi/count);
    if(chord<=2*holeRadius+1e-6)
        return fail("Bolt-circle holes overlap or touch: increase PCD or reduce diameter.");
    std::vector<Point2> result;result.reserve(static_cast<std::size_t>(count));
    for(int k=0;k<count;++k){
        const double radians=(firstAngleDegrees+k*360.0/count)*std::numbers::pi/180.0;
        Point2 at{centerU+0.5*pitchCircleDiameter*std::cos(radians),
                  centerV+0.5*pitchCircleDiameter*std::sin(radians)};
        if(!std::isfinite(at.u)||!std::isfinite(at.v)||
           std::abs(at.u)>1e9||std::abs(at.v)>1e9)
            return fail("Bolt-circle coordinates exceed safe modeling limits.");
        result.push_back(at);
    }
    *positions=std::move(result);if(error)error->clear();return true;
}
// Sprint 19: read-only 2-D manufacturability screening for the locations
// generated above. Millimetres in the *same face-local plane*. This does not
// check B-rep cuts, thickness, tool reach, bending, or a particular standard.
struct KeepOutCircle {Point2 center; double radiusMm=0;};
struct PatternClearance {
    bool accepted=false;
    double minimumEdgeLigamentMm=0;
    double minimumHoleWebMm=0;
    double minimumKeepOutGapMm=0;
    std::size_t rejectedEdges=0, rejectedPairs=0, rejectedKeepOuts=0;
};
namespace detail {
inline bool bounded(const Point2& p){
    return std::isfinite(p.u)&&std::isfinite(p.v)&&
           std::abs(p.u)<=1e6&&std::abs(p.v)<=1e6;
}
inline double distance(Point2 a,Point2 b){return std::hypot(a.u-b.u,a.v-b.v);}
inline double cross(Point2 a,Point2 b,Point2 c){
    return (b.u-a.u)*(c.v-a.v)-(b.v-a.v)*(c.u-a.u);
}
inline bool onSegment(Point2 a,Point2 b,Point2 p){
    return p.u>=std::min(a.u,b.u)-1e-9&&p.u<=std::max(a.u,b.u)+1e-9&&
           p.v>=std::min(a.v,b.v)-1e-9&&p.v<=std::max(a.v,b.v)+1e-9;
}
inline bool intersects(Point2 a,Point2 b,Point2 c,Point2 d){
    const double x=cross(a,b,c),y=cross(a,b,d);
    const double z=cross(c,d,a),w=cross(c,d,b);
    if(((x>1e-9&&y< -1e-9)||(x< -1e-9&&y>1e-9))&&
       ((z>1e-9&&w< -1e-9)||(z< -1e-9&&w>1e-9)))return true;
    return (std::abs(x)<=1e-9&&onSegment(a,b,c))||
           (std::abs(y)<=1e-9&&onSegment(a,b,d))||
           (std::abs(z)<=1e-9&&onSegment(c,d,a))||
           (std::abs(w)<=1e-9&&onSegment(c,d,b));
}
inline double distanceToSegment(Point2 p,Point2 a,Point2 b){
    const double dx=b.u-a.u,dy=b.v-a.v;
    const double t=std::clamp(((p.u-a.u)*dx+(p.v-a.v)*dy)/(dx*dx+dy*dy),0.0,1.0);
    return std::hypot(p.u-a.u-t*dx,p.v-a.v-t*dy);
}
inline bool insidePolygon(const std::vector<Point2>& poly,Point2 p){
    bool inside=false;
    for(std::size_t i=0,j=poly.size()-1;i<poly.size();j=i++){
        const Point2 a=poly[i],b=poly[j];
        if(((a.v>p.v)!=(b.v>p.v))&&
            p.u<(b.u-a.u)*(p.v-a.v)/(b.v-a.v)+a.u)
            inside=!inside;
    }
    return inside;
}
}
// Geometric invalidity returns false without changing result. A valid layout
// that violates shop-specific edge/web/keep-out clearances returns true with
// accepted=false and counts of independent violations.
inline bool inspectPatternOnPlate(const std::vector<Point2>& holeCenters,
        double holeRadiusMm,const std::vector<Point2>& outerBoundary,
        const std::vector<KeepOutCircle>& keepOuts,double minimumEdgeMm,
        double minimumWebMm,double minimumKeepOutMm,
        PatternClearance* result,std::string* error=nullptr){
    const auto fail=[&](const char* message){if(error)*error=message;return false;};
    if(!result||holeCenters.empty()||holeCenters.size()>100||
       outerBoundary.size()<3||outerBoundary.size()>128||keepOuts.size()>100||
       !std::isfinite(holeRadiusMm)||holeRadiusMm<=0||holeRadiusMm>1e5||
       !std::isfinite(minimumEdgeMm)||minimumEdgeMm<0||minimumEdgeMm>1e5||
       !std::isfinite(minimumWebMm)||minimumWebMm<0||minimumWebMm>1e5||
       !std::isfinite(minimumKeepOutMm)||minimumKeepOutMm<0||minimumKeepOutMm>1e5)
        return fail("Hole screening needs a valid destination, plate, radius and shop limits.");
    for(const auto& p:holeCenters)if(!detail::bounded(p))
        return fail("Hole centers must be finite, bounded face-local points.");
    double signedDoubleArea=0;
    for(std::size_t i=0;i<outerBoundary.size();++i){
        const auto a=outerBoundary[i],b=outerBoundary[(i+1)%outerBoundary.size()];
        if(!detail::bounded(a)||!detail::bounded(b)||detail::distance(a,b)<1e-7)
            return fail("Plate has invalid or degenerate boundary edges.");
        signedDoubleArea+=a.u*b.v-b.u*a.v;
    }
    if(!std::isfinite(signedDoubleArea)||std::abs(signedDoubleArea)<1e-7)
        return fail("Plate must have a nonzero enclosed area.");
    // Reject self-intersecting outlines: point containment would be ambiguous.
    const auto n=outerBoundary.size();
    for(std::size_t i=0;i<n;++i)for(std::size_t j=i+1;j<n;++j){
        if(j==i+1||(i==0&&j==n-1))continue;
        if(detail::intersects(outerBoundary[i],outerBoundary[(i+1)%n],
                              outerBoundary[j],outerBoundary[(j+1)%n]))
            return fail("Plate boundary intersects itself.");
    }
    for(const auto& zone:keepOuts)if(!detail::bounded(zone.center)||
        !std::isfinite(zone.radiusMm)||zone.radiusMm<0||zone.radiusMm>1e5)
        return fail("Keep-out zones must have finite nonnegative radii.");
    PatternClearance staged;
    staged.minimumEdgeLigamentMm=std::numeric_limits<double>::infinity();
    staged.minimumHoleWebMm=std::numeric_limits<double>::infinity();
    staged.minimumKeepOutGapMm=std::numeric_limits<double>::infinity();
    // A center outside the material is rejected even if it is far from every
    // edge; distance to the boundary alone cannot prove containment.
    for(const auto& center:holeCenters){
        double nearest=std::numeric_limits<double>::infinity();
        for(std::size_t j=0;j<n;++j)
            nearest=std::min(nearest,detail::distanceToSegment(center,
                outerBoundary[j],outerBoundary[(j+1)%n]));
        const bool inside=detail::insidePolygon(outerBoundary,center);
        const double edgeLigament=inside?nearest-holeRadiusMm:-nearest-holeRadiusMm;
        staged.minimumEdgeLigamentMm=std::min(staged.minimumEdgeLigamentMm,edgeLigament);
        if(edgeLigament+1e-9<minimumEdgeMm)++staged.rejectedEdges;
        for(const auto& zone:keepOuts){
            const double gap=detail::distance(center,zone.center)-holeRadiusMm-zone.radiusMm;
            staged.minimumKeepOutGapMm=std::min(staged.minimumKeepOutGapMm,gap);
            if(gap+1e-9<minimumKeepOutMm)++staged.rejectedKeepOuts;
        }
    }
    for(std::size_t i=0;i<holeCenters.size();++i)
        for(std::size_t j=i+1;j<holeCenters.size();++j){
            const double web=detail::distance(holeCenters[i],holeCenters[j])-2*holeRadiusMm;
            staged.minimumHoleWebMm=std::min(staged.minimumHoleWebMm,web);
            if(web+1e-9<minimumWebMm)++staged.rejectedPairs;
        }
    staged.accepted=!staged.rejectedEdges&&!staged.rejectedPairs&&!staged.rejectedKeepOuts;
    *result=staged;
    if(error)error->clear();
    return true;
}
} // namespace cad::hole_patterns
