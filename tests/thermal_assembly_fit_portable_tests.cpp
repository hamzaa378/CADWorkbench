#include "core/ThermalAssemblyFitReview.h"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <vector>
using namespace cad::workshop;
static int checks=0;static void expect(bool ok,const char* msg){++checks;if(!ok)throw std::runtime_error(msg);}
int main(){try{
    std::string error;ThermalFitReview r;
    const std::vector<ThermalToleranceTerm> chain={{{"plate",100, -0.1,0.1,1},12e-6,20},
                                                  {{"pin",99.5,-0.1,0.1,-1},15e-6,20}};
    expect(assessThermalFitRange(chain,20,100,0.3,0.9,&r,&error),"valid thermal chain");
    expect(r.overallWorstMinMm<0.3&&r.overallWorstMaxMm>0.69999999,"temperature dimensional envelope");
    expect(!r.guaranteedAcrossRange,"thermal fit limits correctly rejected");
    expect(assessThermalFitRange(chain,20,100,-1,2,&r,&error),"wide tolerances");
    expect(r.guaranteedAcrossRange,"wide fit accepted");
    const auto old=r;
    expect(!assessThermalFitRange(chain,100,20,0,2,&r,&error),"temperature interval inversion rejected");
    expect(r.overallWorstMinMm==old.overallWorstMinMm,"invalid request atomic");
    expect(!assessThermalFitRange(chain,-274,20,0,2,&r,&error),"below absolute zero rejected");
    auto bad=chain;bad[0].alphaPerKelvin=std::numeric_limits<double>::quiet_NaN();
    expect(!assessThermalFitRange(bad,20,40,0,2,&r,&error),"nonfinite alpha rejected");
    for(int i=0;i<150;++i){
       const double upper=20+i*2.0;
       expect(assessThermalFitRange(chain,20,upper,-1,2,&r,&error),"valid temperature sweep");
       expect(r.overallWorstMinMm<=chain[0].dimension.nominalMm-chain[1].dimension.nominalMm+0.2+1e-8,"hot range cannot exceed max baseline low");
    }
    std::cout<<checks<<" thermal assembly fit assertions passed\n";
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
