#pragma once
// Bounded, unissued multi-operation machining replay. No machine certification.
#include "ManufacturingStock80.h"
#include <set>
namespace cad::job85 {
struct Operation {
    std::string id;
    double safe=0,depth=0,radius=0,flute=0,envelopeRadius=0,envelopeHeight=0,margin=0,homeRate=0;
    std::vector<neutral49::Move> moves;
};
struct Prepared { Operation operation; neutral49::Plan travel; stock80::Plan cuts; };
struct Job { double width=0,length=0,thickness=0; std::vector<review78::Box> fixtures; std::vector<Operation> operations; };
inline bool bounded(double v,double lo,double hi){return std::isfinite(v)&&v>=lo&&v<=hi;}
inline bool preflight(const Job& job,std::vector<Prepared>* out,std::string* error=nullptr){
    auto fail=[&](const std::string& reason){if(error)*error=reason;return false;};
    if(!out||job.operations.empty()||job.operations.size()>16||job.fixtures.size()>64)return fail("Invalid job inventory (1–16 operations, 0–64 fixture boxes).");
    for(double d:{job.width,job.length,job.thickness})if(!bounded(d,1e-4,1000))return fail("Invalid stock dimensions.");
    for(const auto& b:job.fixtures)for(int i=0;i<3;++i)if(!bounded(b.lo[i],-1e6,1e6)||!bounded(b.hi[i],-1e6,1e6)||b.lo[i]>=b.hi[i])return fail("Invalid fixture bounds.");
    std::set<std::string> ids;std::vector<Prepared> prepared;size_t total=0;
    const double safe=job.operations.front().safe;
    for(auto op:job.operations){
        std::string key;
        for(char c:op.id){if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'))return fail("Invalid operation ID.");key+=c>='A'&&c<='Z'?char(c-'A'+'a'):c;}
        if(key.empty()||key.size()>48||!ids.insert(key).second)return fail("Missing or duplicate operation ID.");
        auto reject=[&](const std::string& reason){return fail(op.id+": "+reason);};
        if(!bounded(op.safe,1,1000)||op.safe!=safe||!bounded(op.depth,1e-4,1000)||!bounded(op.radius,1e-4,1000)||!bounded(op.flute,1e-4,1000)||!bounded(op.envelopeRadius,op.radius,1000)||!bounded(op.envelopeHeight,op.flute,1000)||!bounded(op.margin,0,1000)||!bounded(op.homeRate,1,100000))return reject("Require a shared clearance plane, valid cutter/holder envelopes and home rate.");
        if(op.moves.empty()||op.moves.size()>511)return reject("Require 1–511 authored moves; one move is reserved for the checked return home.");
        neutral49::Plan authored;std::string why;
        if(!neutral49::audit(op.moves,op.safe,op.depth,&authored,&why))return reject(why);
        // Each operation finishes at the common clearance plane, returning to
        // the same nominal XY home. This explicitly screens the return segment.
        // Tool exchange at home and actual machine kinematics are NOT modelled.
        const auto last=op.moves.back();if(last.x!=0||last.y!=0)op.moves.push_back({"RAPID_XY",0,0,op.safe,op.homeRate});
        Prepared p;p.operation=op;
        if(!neutral49::audit(op.moves,op.safe,op.depth,&p.travel,&why)||!stock80::plan(op.moves,op.safe,op.depth,job.width,job.length,job.thickness,op.radius,op.flute,&p.cuts,&why))return reject(why);
        total+=p.cuts.cuts.size();if(total>512)return reject("Whole-job cutting sweep budget exceeded.");
        if(!job.fixtures.empty()){
            std::vector<review78::Hit> hits;
            if(!review78::fixtures(op.moves,op.safe,op.depth,op.envelopeRadius,op.envelopeHeight,op.margin,job.fixtures,&hits,&why))return reject(why);
            if(!hits.empty())return reject("Potential fixture contact at move "+std::to_string(hits.front().move)+", fixture "+std::to_string(hits.front().fixture)+".");
        }
        prepared.push_back(std::move(p));
    }
    *out=std::move(prepared);if(error)error->clear();return true;
}
}
