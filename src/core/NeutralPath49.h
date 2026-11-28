#pragma once
// Neutral move vocabulary and a shared safety-envelope audit; no machine code.
#include <cmath>
#include <string>
#include <vector>
#include <utility>
namespace cad::neutral49 {
struct Move {std::string kind;double x=0,y=0,z=0,rate=0;};
struct Plan {std::vector<Move> moves;double seconds=0,distance=0;};
inline bool audit(const std::vector<Move>& moves,double safeZ,double depth,Plan* output,std::string* error=nullptr){
 auto fail=[&](const char* s){if(error)*error=s;return false;};
 if(!output||!std::isfinite(safeZ)||safeZ<1||safeZ>1000||!std::isfinite(depth)||depth<=0||depth>1000||moves.empty()||moves.size()>20000)return fail("Invalid path envelope or budget.");
 double x=0,y=0,z=safeZ;Plan result;bool cut=false;
 for(const auto& m:moves){if(!std::isfinite(m.x)||!std::isfinite(m.y)||!std::isfinite(m.z)||!std::isfinite(m.rate)||std::abs(m.x)>1e6||std::abs(m.y)>1e6||m.z < -depth||m.z>safeZ||m.rate<1||m.rate>100000)return fail("Invalid move coordinate/rate.");
  const bool sameXY=m.x==x&&m.y==y;
  if(m.kind=="RAPID_XY"){if(z!=safeZ||m.z!=safeZ)return fail("XY rapid must stay at clearance.");}
  else if(m.kind=="FEED_Z"){if(!sameXY||m.z>=z||m.z>=0)return fail("Feed descent must be vertical and below stock top.");cut=true;}
  else if(m.kind=="RETRACT_Z"){if(!sameXY||m.z!=safeZ||z>=safeZ)return fail("Retract must be vertical to clearance.");}
  else if(m.kind=="FEED_XY"){if(m.z!=z||z>=0)return fail("Cutting traverse must remain at cutting depth.");}
  else return fail("Unknown neutral move type.");
  const double d=std::hypot(std::hypot(m.x-x,m.y-y),m.z-z);result.distance+=d;result.seconds+=60*d/m.rate;x=m.x;y=m.y;z=m.z;
 }
 if(!cut||z!=safeZ||!std::isfinite(result.distance)||!std::isfinite(result.seconds))return fail("Path must include a feed descent and finish at clearance with finite metrics.");result.moves=moves;*output=std::move(result);if(error)error->clear();return true;
}
}
