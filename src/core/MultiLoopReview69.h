#pragma once
#include <algorithm>
#include <cmath>
namespace cad::multiloop69 {
// All quantities are measured by the B-rep kernel, never inferred from
// sketch coordinates. Require a resolvable removed volume and a strict web.
inline bool positiveWeb(double distance){return std::isfinite(distance)&&distance>1e-6;}
// Compare both solids with their Boolean intersection, not only volume.
inline bool sameVolumeOverlap(double first,double second,double intersection){
    if(!std::isfinite(first)||!std::isfinite(second)||!std::isfinite(intersection)||first<=1e-9||second<=1e-9||intersection<=0)return false;
    const double tolerance=std::min(first,second)*1e-7;
    return std::abs(first-intersection)<=tolerance&&std::abs(second-intersection)<=tolerance;
}
inline bool fullCut(double before,double cutter,double after){
    if(!std::isfinite(before)||!std::isfinite(cutter)||!std::isfinite(after)||
       before<=0||cutter<=1e-9||after<=1e-9||cutter>=before||after>=before)return false;
    const double removed=before-after;
    // A tiny cut relative to the outer body's mass is not accepted merely
    // because subtraction rounded to zero. Fail closed if not resolvable.
    const double tolerance=std::min(cutter*1e-5,std::max(1e-10,cutter*1e-7));
    return std::abs(removed-cutter)<=tolerance;
}
}
