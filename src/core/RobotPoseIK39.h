#pragma once
// Full TCP pose numerical IK, bounded and collision-agnostic. Native callers
// must separately review sampled geometry before moving the document.
#include "IndustrialRobot38.h"
namespace cad::robot39 {
using namespace robot38;
using Matrix=std::array<double,9>;
inline Matrix multiply(const Matrix& a,const Matrix& b){Matrix r{};for(int i=0;i<3;++i)for(int j=0;j<3;++j)for(int k=0;k<3;++k)r[i*3+j]+=a[i*3+k]*b[k*3+j];return r;}
inline Matrix transpose(const Matrix& a){return {a[0],a[3],a[6],a[1],a[4],a[7],a[2],a[5],a[8]};}
inline Matrix targetOrientation(double roll,double pitch,double yaw){
    const double k=std::numbers::pi/180;roll*=k;pitch*=k;yaw*=k;
    const double a=cos(roll),b=sin(roll),c=cos(pitch),d=sin(pitch),e=cos(yaw),f=sin(yaw);
    Matrix x{1,0,0,0,a,-b,0,b,a},y{c,0,d,0,1,0,-d,0,c},z{e,-f,0,f,e,0,0,0,1};
    return multiply(multiply(multiply(z,y),x),Matrix{0,0,1,0,1,0,-1,0,0});
}
// Log of target * actual^T in world coordinates. Near pi use a diagonal
// eigenvector construction instead of dividing by sin(theta).
inline Vec rotationError(const Matrix& target,const Matrix& actual){
    auto r=multiply(target,transpose(actual));
    Vec v{(r[7]-r[5])*.5,(r[2]-r[6])*.5,(r[3]-r[1])*.5};
    const double sn=norm(v),cs=std::clamp((r[0]+r[4]+r[8]-1)*.5,-1.,1.),angle=std::atan2(sn,cs);
    if(cs>=0&&sn<1e-10)return v;
    if(cs<0&&sn<1e-5){
        int k=0;if(r[4]>r[0])k=1;if(r[8]>r[4*k])k=2;
        double a[3]{};a[k]=std::sqrt(std::max(0.,(r[4*k]+1)*.5));
        if(a[k]<1e-10)return {};
        for(int j=0;j<3;++j)if(j!=k)a[j]=(r[3*k+j]+r[3*j+k])/(4*a[k]);
        Vec axis{a[0],a[1],a[2]};if(dot(axis,v)<0)axis=scale(axis,-1);
        return scale(axis,angle/norm(axis));
    }
    return scale(v,angle/sn);
}
struct PoseIK {Angles degrees{};double positionMm=0,orientationDeg=0;int iterations=0;};
inline bool solve(const Layout& p,const Rigid& target,const Angles& seed,PoseIK* out,std::string* error=nullptr){
    auto fail=[&](const char* m){if(error)*error=m;return false;};
    if(!out||!pose29::rigid(target)||norm(target.t)>5000)return fail("Invalid rigid target or output.");
    constexpr double weight=100,radToDeg=180/std::numbers::pi;
    Angles q=seed;State s;
    auto cost=[&](const State& t){return std::hypot(norm(sub(target.t,t.tool)),weight*norm(rotationError(target.r,t.toolFrame.r)));};
    for(int n=0;n<=200;++n){
        if(!state(p,q,&s,error))return false;
        const Vec ep=sub(target.t,s.tool),er=rotationError(target.r,s.toolFrame.r);
        const double pos=norm(ep),ang=norm(er)*radToDeg,residual=cost(s);
        if(pos<=.05&&ang<=.05){*out={q,pos,ang,n};if(error)error->clear();return true;}if(n==200)break;
        // World spatial Jacobian. Damped normal equations, bounded step and
        // strictly decreasing merit function. No global convergence claim.
        double j[6][6]{};for(int k=0;k<6;++k){const auto a=s.jacobian[k],b=s.axes[k];j[0][k]=a.x;j[1][k]=a.y;j[2][k]=a.z;j[3][k]=weight*b.x;j[4][k]=weight*b.y;j[5][k]=weight*b.z;}
        const double e[6]={ep.x,ep.y,ep.z,weight*er.x,weight*er.y,weight*er.z};
        bool improved=false;
        for(double damping:{1.,5.,20.}){
            double a[6][7]{};for(int i=0;i<6;++i){for(int k=0;k<6;++k){for(int l=0;l<6;++l)a[i][k]+=j[l][i]*j[l][k];a[i][6]+=j[k][i]*e[k];}a[i][i]+=damping*damping;}
            bool valid=true;for(int i=0;i<6;++i){int pivot=i;for(int k=i+1;k<6;++k)if(std::abs(a[k][i])>std::abs(a[pivot][i]))pivot=k;for(int k=0;k<7;++k)std::swap(a[i][k],a[pivot][k]);const double v=a[i][i];if(!std::isfinite(v)||std::abs(v)<1e-12){valid=false;break;}for(int k=i;k<7;++k)a[i][k]/=v;for(int k=0;k<6;++k)if(k!=i){const double f=a[k][i];for(int l=i;l<7;++l)a[k][l]-=f*a[i][l];}}
            if(!valid)continue;Angles delta{};for(int k=0;k<6;++k)delta[k]=std::clamp(a[k][6]*radToDeg,-10.,10.);
            for(double alpha=1;alpha>=1./128;alpha*=.5){Angles candidate=q;for(int k=0;k<6;++k)candidate[k]=std::clamp(q[k]+alpha*delta[k],-p.limit[k],p.limit[k]);State t;if(state(p,candidate,&t)&&cost(t)<residual-1e-10){q=candidate;improved=true;break;}}
            if(improved)break;
        }
        if(!improved)break;
    }
    return fail("No converged full-pose solution from this seed. Try a different seed or target; failure is not proof of unreachability.");
}
} // namespace cad::robot39
