#include "core/RobotPoseIK39.h"
#include <iostream>
#include <stdexcept>
#include <random>
using namespace cad::robot39;
int checks=0;void req(bool b){++checks;if(!b)throw std::runtime_error("pose assertion "+std::to_string(checks));}
int main(){
    Layout p;req(make({},&p));State home;req(state(p,{},&home));req(norm(rotationError(targetOrientation(0,0,0),home.toolFrame.r))<1e-10);
    for(double angle:{0.,1e-9,1.,90.,179.99999,180.}){auto a=targetOrientation(angle,0,0);req(std::abs(norm(rotationError(a,home.toolFrame.r))*180/std::numbers::pi-angle)<1e-5);}
    std::mt19937 gen(39);std::uniform_real_distribution<double> qdist(-40,40),noise(-3,3);
    int converged=0;
    for(Dimensions dims: {Dimensions{},Dimensions{120,120,.25},Dimensions{450,450,.05}}){req(make(dims,&p));for(int i=0;i<90;++i){Angles q{},seed{};for(int j=0;j<6;++j){q[j]=qdist(gen);seed[j]=q[j]+noise(gen);}State target;req(state(p,q,&target));PoseIK ik;std::string issue;bool ok=solve(p,target.toolFrame,seed,&ik,&issue);if(!ok){std::cerr<<"nonconvergence: "<<issue<<"\n";continue;}++converged;State got;req(state(p,ik.degrees,&got));req(norm(sub(target.tool,got.tool))<=.05+1e-9);req(norm(rotationError(target.toolFrame.r,got.toolFrame.r))*180/std::numbers::pi<=.05+1e-9);for(int j=0;j<6;++j)req(std::abs(ik.degrees[j])<=p.limit[j]);}}
    req(converged>=265);req(make({},&p));int fromHome=0;for(Angles q: {Angles{4,5,-8,3,4,5},Angles{-5,8,7,4,-5,8},Angles{10,15,-20,10,8,-7},Angles{0,0,0,0,0,15}}){State target;req(state(p,q,&target));PoseIK ik;if(solve(p,target.toolFrame,{},&ik)){++fromHome;req(ik.positionMm<=.05&&ik.orientationDeg<=.05);}}req(fromHome>=3);
    PoseIK out;out.iterations=999;auto invalid=home.toolFrame;invalid.r[0]=3;req(!solve(p,invalid,{},&out));req(out.iterations==999);invalid=home.toolFrame;invalid.t={2000,2000,2000};req(!solve(p,invalid,{},&out));req(out.iterations==999);req(!solve(p,home.toolFrame,Angles{200,0,0,0,0,0},&out));
    std::cout<<checks<<" full-pose IK assertions passed; near-seed converged "<<converged<<"/270, home seed "<<fromHome<<"/4\n";
}
