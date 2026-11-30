#pragma once
// General pocket entry: circular and tool-rounded rectangular profiles.
// No sharp internal corners, arbitrary island profiles, or CNC certification.
#include "PocketFinishing89.h"
namespace cad::pocket90 {
struct Input { pocket88::Input common; double halfX=10,halfY=6; bool rectangular=false; double allowance=0; };
struct Result { job85::Job job; std::vector<job85::Prepared> stages; int rows=0,layers=0; };
inline bool build(const Input& input,const std::vector<review78::Box>& fixtures,Result* out,std::string* error=nullptr){
 auto fail=[&](const char* why){if(error)*error=why;return false;};
 if(!out)return fail("Missing pocket output.");
 const auto& f=input.common; Result result;
 if(!input.rectangular){
  if(input.allowance>0){pocket89::Result two;if(!pocket89::build(f,input.allowance,fixtures,&two,error))return false;result.job=std::move(two.job);result.stages=std::move(two.stages);}
  else {if(input.allowance!=0)return fail("Invalid finishing allowance.");pocket88::Result one;if(!pocket88::build(f,&one,error))return false;result.job=std::move(one.job);result.job.fixtures=fixtures;if(!job85::preflight(result.job,&result.stages,error))return false;result.layers=one.layers;}
 }else{
  using job85::bounded;
  if(input.allowance!=0)return fail("Separate wall finishing currently supports circular pockets only.");
  if(!bounded(f.width,1,1000)||!bounded(f.length,1,1000)||!bounded(f.thickness,.001,1000)||!bounded(f.radius,.01,100)||!bounded(input.halfX,f.radius+.001,500)||!bounded(input.halfY,f.radius+.001,500)||!bounded(f.cx,0,f.width)||!bounded(f.cy,0,f.length)||f.cx-input.halfX<=1e-6||f.cy-input.halfY<=1e-6||f.cx+input.halfX>=f.width-1e-6||f.cy+input.halfY>=f.length-1e-6||!bounded(f.depth,.001,f.thickness-.001)||!bounded(f.stepDown,.001,f.depth)||!bounded(f.stepOver,.001,f.radius)||!bounded(f.feed,1,100000)||!bounded(f.plunge,1,f.feed)||!bounded(f.rapid,f.feed,100000))return fail("Require an internal tool-rounded rectangular blind pocket and bounded tool/steps/feed.");
  const double x0=f.cx-input.halfX+f.radius,x1=f.cx+input.halfX-f.radius,y0=f.cy-input.halfY+f.radius,y1=f.cy+input.halfY-f.radius;
  const double intervals=std::ceil((y1-y0)/f.stepOver),layers=std::ceil(f.depth/f.stepDown);
  if(intervals>128||layers>128||layers*(2*intervals+9)>511)return fail("Rectangular pocket exceeds bounded move budget.");
  result.rows=int(intervals)+1;result.layers=int(layers);
  job85::Operation op{"rectangular_pocket",f.safe,f.depth,f.radius,f.flute,f.envelopeRadius,f.envelopeHeight,f.margin,f.rapid,{}};
  for(int layer=1;layer<=result.layers;++layer){const double z=-std::min(f.depth,layer*f.stepDown);double x=x0,y=y0;
   op.moves.push_back({"RAPID_XY",x,y,f.safe,f.rapid});op.moves.push_back({"FEED_Z",x,y,z,f.plunge});
   auto feed=[&](double nx,double ny){if(nx!=x||ny!=y){op.moves.push_back({"FEED_XY",nx,ny,z,f.feed});x=nx;y=ny;}};
   for(int row=0;row<result.rows;++row){const double yy=row==result.rows-1?y1:y0+(y1-y0)*row/(result.rows-1);feed(x,yy);feed(row%2==0?x1:x0,yy);}
   // Complete the perimeter along the inset centre-line rectangle. Swept disk
   // leaves internal corner radius equal to the tool radius.
   feed(x0,y1);feed(x0,y0);feed(x1,y0);feed(x1,y1);feed(x0,y1);
   op.moves.push_back({"RETRACT_Z",x,y,f.safe,f.rapid});
  }
  result.job={f.width,f.length,f.thickness,fixtures,{std::move(op)}};
  if(!job85::preflight(result.job,&result.stages,error))return false;
 }
 *out=std::move(result);if(error)error->clear();return true;
}
}
