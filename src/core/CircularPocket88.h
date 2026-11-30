#pragma once
// Nominal blind circular pocket for an ideal vertical flat-end cutter.
// Inscribed tool-centre polygons never intentionally overcut the requested
// wall. Chord sagitta is explicitly bounded; no controller or machine approval.
#include "ManufacturingJob85.h"
#include <numbers>
namespace cad::pocket88 {
struct Input {
    double width=50,length=40,thickness=10,cx=25,cy=20,pocketRadius=10;
    double radius=3,depth=2,stepDown=2,stepOver=3,chordTolerance=.1;
    double safe=5,flute=5,envelopeRadius=3,envelopeHeight=10,margin=1;
    double feed=200,plunge=100,rapid=1000;
};
struct Result { job85::Job job; neutral49::Plan path; int layers=0,rings=0; double wallSagitta=0; };
inline bool build(const Input& f,Result* out,std::string* error=nullptr){
    auto fail=[&](const char* s){if(error)*error=s;return false;};
    using job85::bounded;
    if(!out||!bounded(f.width,1,1000)||!bounded(f.length,1,1000)||!bounded(f.thickness,.001,1000)||
       !bounded(f.radius,.01,100)||!bounded(f.pocketRadius,f.radius+.001,500)||
       !bounded(f.cx,0,f.width)||!bounded(f.cy,0,f.length)||
       f.cx-f.pocketRadius<=1e-6||f.cy-f.pocketRadius<=1e-6||f.cx+f.pocketRadius>=f.width-1e-6||f.cy+f.pocketRadius>=f.length-1e-6||
       !bounded(f.depth,.001,f.thickness-.001)||!bounded(f.stepDown,.001,f.depth)||!bounded(f.stepOver,.001,f.radius)||
       !bounded(f.chordTolerance,.0001,std::min(f.radius/4,.5))||!bounded(f.feed,1,100000)||!bounded(f.plunge,1,f.feed)||!bounded(f.rapid,f.feed,100000))
        return fail("Require an internal blind circular pocket, bounded cutter, positive wall tolerance and valid step/feed values.");
    const double outer=f.pocketRadius-f.radius;
    const double nr=std::ceil(outer/f.stepOver),nl=std::ceil(f.depth/f.stepDown);
    if(nr>128||nl>128||nr*nl>128)return fail("Circular pocket exceeds bounded ring/layer budget.");
    Result result;result.rings=int(nr);result.layers=int(nl);
    job85::Operation op{"circular_pocket",f.safe,f.depth,f.radius,f.flute,f.envelopeRadius,f.envelopeHeight,f.margin,f.rapid,{}};
    constexpr double pi=std::numbers::pi;
    for(int layer=1;layer<=result.layers;++layer){
        const double z=-std::min(f.depth,f.stepDown*layer);
        op.moves.push_back({"RAPID_XY",f.cx,f.cy,f.safe,f.rapid});
        op.moves.push_back({"FEED_Z",f.cx,f.cy,z,f.plunge});
        for(int ring=1;ring<=result.rings;++ring){
            const double r=outer*ring/result.rings;
            // Sagitta = 2*r*sin(pi/(2*n))^2, stable even for fine chords.
            const double half=std::asin(std::sqrt(std::min(1.,f.chordTolerance/(2*r))));
            const double wanted=std::ceil(pi/(2*half));
            if(!std::isfinite(wanted)||wanted>256)return fail("Circular pocket chord budget exceeded.");
            const int n=std::max(8,int(wanted));
            if(op.moves.size()+size_t(n)+3>511)return fail("Circular pocket move budget exceeded.");
            const double sag=2*r*std::pow(std::sin(pi/(2*n)),2);
            if(sag>f.chordTolerance+1e-10)return fail("Chord tolerance cannot be resolved.");
            if(ring==result.rings)result.wallSagitta=sag;
            op.moves.push_back({"FEED_XY",f.cx+r,f.cy,z,f.feed});
            for(int j=1;j<=n;++j){const double theta=2*pi*j/n;
                op.moves.push_back({"FEED_XY",j==n?f.cx+r:f.cx+r*std::cos(theta),j==n?f.cy:f.cy+r*std::sin(theta),z,f.feed});}
        }
        op.moves.push_back({"RETRACT_Z",f.cx+outer,f.cy,f.safe,f.rapid});
    }
    result.job={f.width,f.length,f.thickness,{}, {std::move(op)}};
    std::vector<job85::Prepared> checked;
    if(!job85::preflight(result.job,&checked,error))return false;
    result.path=checked.front().travel;*out=std::move(result);if(error)error->clear();return true;
}
}
