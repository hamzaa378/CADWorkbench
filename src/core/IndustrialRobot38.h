#pragma once
// Nominal serial 6R arm: shared coaxial modules, machined solid recipes,
// kinematics and static gravity estimates. mm, kg, N, radians internally.
#include "IndustrialShaftLayout35.h"
#include "AssemblyJointPosePlanner29.h"
#include <limits>
#include <numeric>
namespace cad::robot38 {
using shaft35::Definition;using shaft35::Operation;using shaft35::Kind;using shaft35::Point;
using pose29::Vec;using pose29::Rigid;
using Angles=std::array<double,6>;
struct Dimensions {double upper=200,fore=180,clearance=.10;};
struct Body {size_t definition,parent;std::string name;Vec origin;int axis=0,joint=-1;};
struct Layout {std::vector<Definition> defs;std::vector<Vec> centroids;std::vector<int> orientations;std::vector<Body> bodies;std::array<size_t,6> rotor{};std::array<Vec,6> pivot{},axes{};Angles limit{170,90,120,180,110,180};Vec tool;};
inline Vec add(Vec a,Vec b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline Vec sub(Vec a,Vec b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline Vec scale(Vec a,double s){return {a.x*s,a.y*s,a.z*s};}
inline double dot(Vec a,Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline Vec cross(Vec a,Vec b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline double norm(Vec v){return std::hypot(v.x,v.y,v.z);}
// Z -> Z, Y, X. These are proper right handed rotations.
inline Vec orient(int a,Vec v){if(a==1)return {v.x,v.z,-v.y};if(a==2)return {v.z,v.y,-v.x};return v;}
inline bool make(const Dimensions& d,Layout* out,std::string* error=nullptr){
    auto fail=[&](const char* m){if(error)*error=m;return false;};
    if(!out||!std::isfinite(d.upper)||!std::isfinite(d.fore)||!std::isfinite(d.clearance)||d.upper<120||d.upper>450||d.fore<120||d.fore>450||d.clearance<.05||d.clearance>.25)return fail("Links 120-450 mm; radial clearance 0.05-0.25 mm.");
    Layout p;constexpr double pi=std::numbers::pi;const double cl=d.clearance;
    auto cyl=[](Point at,double r,double l,bool cut=false){return Operation{Kind::CylinderZ,cut,at,r,l};};
    auto box=[](Point at,double x,double y,double z){return Operation{Kind::Box,false,at,x,y,z};};
    auto ring=[&](double a,double b,double l){return pi*(a*a-b*b)*l;};
    auto def=[&](Definition f,Vec center,int a=0){size_t id=p.defs.size();p.defs.push_back(std::move(f));p.centroids.push_back(orient(a,center));p.orientations.push_back(a);return id;};
    auto body=[&](size_t k,size_t par,std::string name,Vec at,int j=-1){size_t i=p.bodies.size();p.bodies.push_back({k,par,std::move(name),at,p.orientations[k],j});return i;};
    Definition base{"Drilled robot foundation","BASE","Foundation","Four through mounting holes",false,{box({-60,-60,0},120,120,12)},120*120*12};
    for(double x:{-45.,45.})for(double y:{-45.,45.}){base.ops.push_back(cyl({x,y,-1},4.5,14,true));base.volume-=pi*4.5*4.5*12;}
    body(def(base,{0,0,6}),0,"Foundation",{});
    std::array<std::array<size_t,3>,3> module{};
    for(int a=0;a<3;++a){const auto suffix=std::to_string(a);Definition housing{"Bored joint housing","HOUSING-"+suffix,"Joint hardware","Annular housing, four through pilot holes",false,{cyl({},30,36),cyl({0,0,-1},18+cl,38,true)},ring(30,18+cl,36)};
        for(int k=0;k<4;++k){double t=k*pi/2;housing.ops.push_back(cyl({25*std::cos(t),25*std::sin(t),-1},2.5,38,true));housing.volume-=pi*2.5*2.5*36;}
        Definition sleeve{"Plain bearing sleeve","SLEEVE-"+suffix,"Joint hardware","Nominal plain sleeve, no bearing rating",true,{cyl({},18,32),cyl({0,0,-1},12+cl,34,true)},ring(18,12+cl,32)};
        const double journal=pi*144*36.25,flange=pi*(22*22-4*2.2*2.2)*8;
        Definition rotor{"Integral flanged journal","ROTOR-"+suffix,"Joint hardware","Integral shaft and output flange with four pilot bores",false,{cyl({},12,36.45),cyl({0,0,36.25},22,8)},journal+flange};
        for(int k=0;k<4;++k){double t=k*pi/2;rotor.ops.push_back(cyl({17*std::cos(t),17*std::sin(t),35.25},2.2,10,true));}
        module[a]={def(housing,{0,0,18},a),def(sleeve,{0,0,16},a),def(rotor,{0,0,(journal*18.125+flange*40.25)/(journal+flange)},a)};
    }
    auto joint=[&](int j,int a,size_t par,Vec at){const auto prefix="J"+std::to_string(j+1)+" ";p.pivot[j]=at;p.axes[j]=orient(a,{0,0,1});const auto h=body(module[a][0],par,prefix+"housing",at);body(module[a][1],h,prefix+"bearing sleeve",add(at,scale(p.axes[j],2)));return p.rotor[j]=body(module[a][2],h,prefix+"output shaft",at,j);};
    auto link=[&](size_t par,const std::string& name,const std::string& number,Vec at,double x,double y,double z){Definition f{name,number,"Structural links","Solid structural link; nominal contact interfaces",false,{box({},x,y,z)},x*y*z};return body(def(f,{x/2,y/2,z/2}),par,name,at);};
    const double u=d.upper,f=d.fore,w=u+f;
    auto r=joint(0,0,0,{0,0,12});
    auto l=link(r,"Shoulder bracket","SHOULDER",{-10,0,56.25},20,20,53.75);
    r=joint(1,1,l,{0,20,100});
    l=link(r,"Upper arm","UPPER",{0,64.25,90},u,12,20);
    r=joint(2,1,l,{u,76.25,100});
    l=link(r,"Forearm","FORE",{u,120.5,90},f,12,20);
    r=joint(3,2,l,{w,126.5,100});
    l=link(r,"Wrist offset bracket","WRIST-A",{w+44.25,116.5,90},46,30,20);
    r=joint(4,1,l,{w+80.25,146.5,100});
    l=link(r,"Tool roll bracket","WRIST-B",{w+80.25,190.75,90},32,12,20);
    r=joint(5,2,l,{w+112.25,196.75,100});
    Definition plate{"Tool interface flange","TOOL","Tooling","Four through mounting holes, nominal tool interface",false,{cyl({},24,12)},pi*24*24*12};
    for(int k=0;k<4;++k){double t=k*pi/2;plate.ops.push_back(cyl({17*std::cos(t),17*std::sin(t),-1},2.2,14,true));plate.volume-=pi*2.2*2.2*12;}
    body(def(plate,{0,0,6},2),r,"Tool interface",{w+156.5,196.75,100});p.tool={w+168.5,196.75,100};
    *out=std::move(p);if(error)error->clear();return true;
}
inline bool validLayout(const Layout& p){
    if(p.bodies.size()!=25||p.defs.size()!=16||p.centroids.size()!=16||p.orientations.size()!=16||!std::isfinite(norm(p.tool)))return false;
    for(size_t i=0;i<p.defs.size();++i)if(!std::isfinite(p.defs[i].volume)||p.defs[i].volume<=0||!std::isfinite(norm(p.centroids[i]))||p.orientations[i]<0||p.orientations[i]>2)return false;
    std::array<int,6> counts{};for(size_t i=0;i<p.bodies.size();++i){const auto& b=p.bodies[i];if(b.definition>=p.defs.size()||(i?b.parent>=i:b.parent!=0)||!std::isfinite(norm(b.origin))||b.joint<-1||b.joint>=6||(!i&&b.joint!=-1))return false;if(b.joint>=0){if(p.rotor[b.joint]!=i)return false;++counts[b.joint];}}
    for(int j=0;j<6;++j)if(counts[j]!=1||!std::isfinite(p.limit[j])||p.limit[j]<=0||p.limit[j]>180||!std::isfinite(norm(p.pivot[j]))||std::abs(norm(p.axes[j])-1)>1e-7||!std::isfinite(norm(p.axes[j])))return false;
    return true;
}
inline bool replay(const Layout& p,const Angles& deg,pose29::Replay* out,std::string* error=nullptr){
    auto fail=[&](const char* m){if(error)*error=m;return false;};if(!out||!validLayout(p))return fail("Invalid robot inventory/output.");
    std::vector<std::string> ids;std::vector<pose29::Joint> joints;for(size_t i=0;i<p.bodies.size();++i)ids.push_back(std::to_string(i));
    for(size_t i=1;i<p.bodies.size();++i){const auto& b=p.bodies[i];if(b.parent>=i||b.joint<-1||b.joint>=6)return fail("Invalid joint tree.");pose29::Joint j;j.parent=ids[b.parent];j.child=ids[i];const auto at=p.bodies[b.parent].origin;j.zeroChildInParent.t=sub(b.origin,at);double q=0;
        if(b.joint>=0){const int k=b.joint;if(!std::isfinite(deg[k])||std::abs(deg[k])>p.limit[k])return fail("Joint target outside nominal range.");j.kind=pose29::JointType::Revolute;j.pivotParent=sub(p.pivot[k],at);j.axisParent=p.axes[k];j.minimum=-p.limit[k]*std::numbers::pi/180;j.maximum=-j.minimum;q=deg[k]*std::numbers::pi/180;}
        j.keyframes={{0,q},{1,q}};joints.push_back(j);}
    Rigid root;root.t=p.bodies[0].origin;return pose29::plan(ids,ids[0],root,joints,{0,1},out,error);
}
struct State {Vec tool;Rigid toolFrame;std::array<Vec,6> pivots{},axes{},jacobian{};std::vector<Rigid> poses;};
inline bool state(const Layout& p,const Angles& deg,State* out,std::string* error=nullptr){
    if(!out){if(error)*error="Missing state output.";return false;}pose29::Replay r;if(!replay(p,deg,&r,error))return false;State s;
    for(size_t i=0;i<p.bodies.size();++i)s.poses.push_back(r.samples.front().world.at(std::to_string(i)));
    // The flange is along the last joint's +X home axis. TCP local +Z
    // is its outward normal; home tool orientation is therefore not identity.
    Rigid local;local.r={{0,0,1,0,1,0,-1,0,0}};local.t=sub(p.tool,p.bodies.back().origin);s.toolFrame=pose29::compose(s.poses.back(),local);s.tool=s.toolFrame.t;
    for(int j=0;j<6;++j){const auto& par=p.bodies[p.rotor[j]].parent;const auto& t=s.poses[par];s.pivots[j]=pose29::apply(t,sub(p.pivot[j],p.bodies[par].origin));s.axes[j]=sub(pose29::apply(t,p.axes[j]),t.t);s.jacobian[j]=cross(s.axes[j],sub(s.tool,s.pivots[j]));}
    *out=std::move(s);return true;
}
// Damped least squares position-only IK with bounded step, joint clamp and
// monotonic line search. Failure never returns a supposedly usable pose.
struct IK {Angles degrees{};double errorMm=0;int iterations=0;};
inline bool solvePosition(const Layout& p,Vec target,const Angles& seed,IK* out,std::string* error=nullptr){
    auto fail=[&](const char* m){if(error)*error=m;return false;};if(!out||!std::isfinite(norm(target))||norm(target)>5000)return fail("Invalid target/output.");Angles q=seed;State s;
    for(int n=0;n<=160;++n){if(!state(p,q,&s,error))return false;Vec e=sub(target,s.tool);double residual=norm(e);if(residual<=.05){*out={q,residual,n};if(error)error->clear();return true;}if(n==160)break;
        double a[3][4]={{25,0,0,e.x},{0,25,0,e.y},{0,0,25,e.z}};
        for(auto col:s.jacobian){double v[3]={col.x,col.y,col.z};for(int i=0;i<3;++i)for(int j=0;j<3;++j)a[i][j]+=v[i]*v[j];}
        for(int i=0;i<3;++i){int pivot=i;for(int k=i+1;k<3;++k)if(std::abs(a[k][i])>std::abs(a[pivot][i]))pivot=k;for(int j=0;j<4;++j)std::swap(a[i][j],a[pivot][j]);const double v=a[i][i];if(!std::isfinite(v)||std::abs(v)<1e-12)return fail("Numerical IK failure.");for(int j=i;j<4;++j)a[i][j]/=v;for(int k=0;k<3;++k)if(k!=i){const double f=a[k][i];for(int j=i;j<4;++j)a[k][j]-=f*a[i][j];}}
        Vec y{a[0][3],a[1][3],a[2][3]};Angles delta{};for(int j=0;j<6;++j)delta[j]=std::clamp(dot(s.jacobian[j],y)*180/std::numbers::pi,-12.,12.);
        bool improved=false;for(double alpha=1;alpha>=1./64;alpha/=2){Angles candidate=q;for(int j=0;j<6;++j)candidate[j]=std::clamp(q[j]+alpha*delta[j],-p.limit[j],p.limit[j]);State t;if(state(p,candidate,&t)&&norm(sub(target,t.tool))<residual-1e-9){q=candidate;improved=true;break;}}if(!improved)break;
    }return fail("No converged position solution from this seed; try another seed or target. Not proof of unreachability.");
}
struct BodyMass {double kg=0;Vec centerMm;};
struct Gravity {double totalKg=0;Vec centerMm;Angles jointNm{},movingKg{};std::vector<BodyMass> bodies;};
inline bool gravity(const Layout& p,const Angles& q,double manufacturedDensity,double purchasedDensity,double payload,Gravity* out,std::string* error=nullptr){
    auto fail=[&](const char* m){if(error)*error=m;return false;};if(!out||!std::isfinite(manufacturedDensity)||manufacturedDensity<=0||manufacturedDensity>30000||!std::isfinite(purchasedDensity)||purchasedDensity<=0||purchasedDensity>30000||!std::isfinite(payload)||payload<0||payload>1000)return fail("Invalid mass assumptions/output.");State s;if(!state(p,q,&s,error))return false;Gravity g;Vec weighted{};
    auto accumulate=[&](size_t i,double kg,Vec center){g.totalKg+=kg;weighted=add(weighted,scale(center,kg));while(i){const auto& b=p.bodies[i];if(b.joint>=0){int j=b.joint;g.movingKg[j]+=kg;g.jointNm[j]+=dot(s.axes[j],cross(scale(sub(center,s.pivots[j]),.001),{0,0,-kg*9.80665}));}i=b.parent;}};
    for(size_t i=0;i<p.bodies.size();++i){const auto k=p.bodies[i].definition;const auto& d=p.defs[k];const double kg=d.volume*(d.purchased?purchasedDensity:manufacturedDensity)*1e-9;const auto center=pose29::apply(s.poses[i],p.centroids[k]);g.bodies.push_back({kg,center});accumulate(i,kg,center);}
    accumulate(p.bodies.size()-1,payload,s.tool);g.centerMm=scale(weighted,1/g.totalKg);*out=g;if(error)error->clear();return true;
}
} // namespace cad::robot38
