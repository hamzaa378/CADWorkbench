#include "core/CompleteAssemblyMotionPolicy.h"
#include <iostream>
#include <stdexcept>
using namespace cad::complete_motion;
namespace {int checks=0;void req(bool ok){++checks;if(!ok)throw std::runtime_error("Assembly completeness regression #"+std::to_string(checks));}}
int main(){try{
    std::vector<BodyEnvelope> b={{"fixture","f1",0,0.02},{"arm","a2",5,0.03},{"slider","s3",10,0.05}};
    std::vector<cad::articulated_review::Pair> pairs;
    std::string error;
    req(generateAllPairs(b,&pairs,&error));
    req(pairs.size()==3);
    req(pairs[0].first=="arm"&&pairs[0].second=="fixture");
    req(pairs[1].first=="arm"&&pairs[1].second=="slider");
    req(pairs[2].first=="fixture"&&pairs[2].second=="slider");
    req(pairs[1].maximumRelativeSurfaceSpeedMmPerSecond==15);
    req(std::abs(pairs[0].positionalErrorMm-0.05)<1e-9);
    const auto same=pairs;
    std::reverse(b.begin(),b.end());
    req(generateAllPairs(b,&pairs,&error));
    for(std::size_t i=0;i<pairs.size();++i)
        req(pairs[i].first==same[i].first&&pairs[i].second==same[i].second);
    std::reverse(b.begin(),b.end());
    const auto old=pairs;
    b[1].geometryToken="";req(!generateAllPairs(b,&pairs,&error));req(pairs.size()==old.size());
    b[1].geometryToken="a2";b[1].bodyId="fixture";req(!generateAllPairs(b,&pairs,&error));
    b[1].bodyId="arm";b[1].certifiedAbsoluteSurfaceSpeedMmPerSecond=-1;req(!generateAllPairs(b,&pairs,&error));
    b[1].certifiedAbsoluteSurfaceSpeedMmPerSecond=5;b[2].maximumPositionErrorMm=std::numeric_limits<double>::quiet_NaN();
    req(!generateAllPairs(b,&pairs,&error));b[2].maximumPositionErrorMm=0.05;
    for(int n=2;n<=32;++n){
        std::vector<BodyEnvelope> variants;
        for(int j=0;j<n;++j)variants.push_back({"body-"+std::to_string(j),"rev-"+std::to_string(j),1+double(j),0.01});
        req(generateAllPairs(variants,&pairs,&error));
        req(pairs.size()==std::size_t(n*(n-1)/2));
        std::set<std::pair<std::string,std::string>> coverage;
        for(const auto& p:pairs)req(coverage.emplace(std::minmax(p.first,p.second)).second);
    }
    std::vector<BodyEnvelope> oversized(33,{"foo","r",1,0});req(!generateAllPairs(oversized,&pairs,&error));
    std::cout<<checks<<" complete-assembly pair policy assertions passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
