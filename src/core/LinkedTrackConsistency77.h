#pragma once
#include <cmath>
#include <algorithm>
#include <initializer_list>
namespace cad::linked77 {
// The equality is affine between the union of both tracks' knots. A valid
// check at every knot and both interval endpoints establishes the relationship
// throughout a piecewise-linear track, up to the stated numerical tolerance.
inline bool follows(double leader,double follower,double leaderAnchor,double followerAnchor,double ratio){
    for(double v:{leader,follower,leaderAnchor,followerAnchor,ratio})if(!std::isfinite(v))return false;
    const double expected=std::fma(leader-leaderAnchor,ratio,followerAnchor);
    if(!std::isfinite(expected))return false;
    return std::abs(follower-expected)<=1e-7+1e-12*std::max(std::abs(follower),std::abs(expected));
}
}
