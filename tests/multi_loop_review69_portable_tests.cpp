#include "core/MultiLoopReview69.h"
#include <iostream>
#include <limits>
#include <stdexcept>
#include <random>
using namespace cad::multiloop69;
int main(){
    int n=0;auto check=[&](bool ok){++n;if(!ok)throw std::runtime_error("multi-loop review case failed");};
    const double nan=std::numeric_limits<double>::quiet_NaN(),inf=std::numeric_limits<double>::infinity();
    for(double d:{0.,-1.,1e-7,1e-6,nan,inf})check(!positiveWeb(d));
    for(double d:{1.0001e-6,.001,1.,100.})check(positiveWeb(d));
    check(fullCut(12000,250,11750));check(!fullCut(12000,250,12000));
    check(!fullCut(12000,250,11999));check(!fullCut(12000,250,11700));
    check(!fullCut(12000,1e-10,12000));check(!fullCut(1,1,0));
    check(!fullCut(nan,1,1));check(!fullCut(10,inf,1));check(!fullCut(10,1,nan));
    check(!fullCut(1e16,1e-5,1e16));check(!fullCut(100,1e-8,100-1e-9));
    std::mt19937 rng(69);std::uniform_real_distribution<double> volumes(1.,1e6),fractions(.01,.9);
    for(int i=0;i<2000;++i){const double base=volumes(rng),cut=base*fractions(rng);
        check(fullCut(base,cut,base-cut));check(!fullCut(base,cut,base-cut*.9));check(!fullCut(base,cut,base));
    }
    std::cout<<n<<" multi-loop positive-web and full-cut assertions passed\n";
}
