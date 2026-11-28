#pragma once
// Internal rectangular pocket. Tool centre stays inside the pocket by radius;
// circular cutter leaves radiused corners. Assumes a centre-cutting plunge tool.
// No cutter engagement, holder, fixtures or controller instructions.
#include "NeutralMachining49.h"
#include <algorithm>
namespace cad::machining50 {
using neutral49::Move; using neutral49::Plan;
struct Pocket {
 double width=100,height=80,thickness=10,x=15,y=15,pocketWidth=60,pocketHeight=40;
 double diameter=10,safeZ=10,depth=3,stepDown=1,stepOver=5,feed=200,plunge=100,rapid=1000;
};
inline bool pocket(const Pocket& f,Plan* output,std::string* error=nullptr){
 auto fail=[&](const char* s){if(error)*error=s;return false;};
 auto in=[](double x,double lo,double hi){return std::isfinite(x)&&x>=lo&&x<=hi;};
 if(!output||!in(f.width,1,100000)||!in(f.height,1,100000)||!in(f.thickness,.1,1000)||
    !in(f.diameter,.1,100)||!in(f.x,0,f.width)||!in(f.y,0,f.height)||
    !in(f.pocketWidth,f.diameter+1e-5,f.width-f.x)||!in(f.pocketHeight,f.diameter+1e-5,f.height-f.y)||
    f.x<=0||f.y<=0||f.x+f.pocketWidth>=f.width||f.y+f.pocketHeight>=f.height||
    !in(f.safeZ,1,1000)||!in(f.depth,.01,f.thickness)||f.depth>=f.thickness||
    !in(f.stepDown,.01,f.depth)||!in(f.stepOver,.01,.8*f.diameter)||
    !in(f.feed,1,100000)||!in(f.plunge,1,f.feed)||!in(f.rapid,f.feed,100000))
   return fail("Invalid blind interior pocket, tool, depth, clearance or feed.");
 const double r=f.diameter/2,left=f.x+r,right=f.x+f.pocketWidth-r,bottom=f.y+r,top=f.y+f.pocketHeight-r;
 const double intervals=std::ceil((top-bottom)/f.stepOver),passes=std::ceil(f.depth/f.stepDown);
 if(passes*(2*intervals+9)>20000)return fail("Pocket path exceeds move budget.");
 const int n=int(intervals),layers=int(passes);std::vector<Move> moves;
 for(int i=1;i<=layers;++i){
  const double z=-std::min(f.depth,i*f.stepDown); double x=left,y=bottom;
  moves.push_back({"RAPID_XY",x,y,f.safeZ,f.rapid});moves.push_back({"FEED_Z",x,y,z,f.plunge});
  auto traverse=[&](double xx,double yy){if(xx!=x||yy!=y){moves.push_back({"FEED_XY",xx,yy,z,f.feed});x=xx;y=yy;}};
  for(int j=0;j<=n;++j){traverse(x,j==n?top:bottom+(top-bottom)*double(j)/n);traverse(x==left?right:left,y);}
  // Wall finishing loop at the same layer. Traverse to the start along the top edge.
  traverse(left,top);traverse(left,bottom);traverse(right,bottom);traverse(right,top);traverse(left,top);
  moves.push_back({"RETRACT_Z",x,y,f.safeZ,f.rapid});
 }
 return neutral49::audit(moves,f.safeZ,f.depth,output,error);
}
// Re-audit a shared neutral program as one continuous path. Individual plans
// start at (0,0,safeZ); concatenation recomputes inter-operation rapid distance.
inline bool combine(const std::vector<Plan>& operations,double safeZ,double depth,Plan* output,std::string* error=nullptr){
 auto fail=[&](const char* s){if(error)*error=s;return false;};
 if(!output||operations.empty()||operations.size()>32)return fail("Choose 1-32 reviewed operations.");
 std::vector<Move> moves;for(const auto& p:operations){Plan verified;if(p.moves.empty()||p.moves.front().kind!="RAPID_XY"||p.moves.size()>20000-moves.size()||!neutral49::audit(p.moves,safeZ,depth,&verified,error))return fail("Operation is not a bounded clearance-to-clearance path.");moves.insert(moves.end(),p.moves.begin(),p.moves.end());}
 return neutral49::audit(moves,safeZ,depth,output,error);
}
}
