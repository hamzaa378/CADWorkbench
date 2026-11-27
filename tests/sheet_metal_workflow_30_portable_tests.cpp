#include "core/SheetMetalWorkflow30.h"
#include <iostream>
#include <stdexcept>
#include <cmath>
using namespace cad::sheet30;
namespace{int n=0;void check(bool b,const char* why){++n;if(!b)throw std::runtime_error(why);}}
int main(){try{
 Job base;base.id="bracket";base.sourceRevision="B";base.flatRevision="B";
 base.straightFlangesMm={40,25,35,45};base.thicknessMm=2;base.widthMm=80;
 base.bends={{90,3,0.33},{-90,3,0.33},{135,4,0.4}};
 base.minimumStraightMm=5;base.minimumRadiusToThickness=1;
 base.reliefWidthMm=2;base.reliefDepthMm=3;
 Review r;check(inspect({base},&r),"four flange rejected");
 check(r.readyForUnissuedReview&&r.developedLengthsMm.size()==1,"valid shop review blocked");
 const double expected=145+(3+0.66)*M_PI/2*2+(4+0.8)*3*M_PI/4;
 check(std::abs(r.developedLengthsMm.at("bracket")-expected)<1e-9,"bend allowance wrong");
 auto older=r;auto bad=base;bad.flatRevision="A";
 check(inspect({bad},&r)&&!r.readyForUnissuedReview,"stale flat revision accepted");
 bad=base;bad.reliefDepthMm=0;
 check(inspect({bad},&r)&&!r.readyForUnissuedReview,"incomplete relief accepted");
 bad=base;bad.minimumRadiusToThickness=2;
 check(inspect({bad},&r)&&!r.readyForUnissuedReview,"shop radius violation accepted");
 bad=base;bad.bends[1].kFactor=2;
 check(!inspect({bad},&r),"invalid K factor accepted");
 check(r.blockers.size()>0,"invalid calculation overwrote last review");
 std::vector<Job> batch;
 for(int i=0;i<64;++i){auto job=base;job.id="part"+std::to_string(i);batch.push_back(job);}
 check(inspect(batch,&r)&&r.readyForUnissuedReview,"64-part job rejected");
 check(r.developedLengthsMm.size()==64,"incomplete batch review");
 batch[20].flatRevision="different";
 check(inspect(batch,&r)&&!r.readyForUnissuedReview,"mixed revision batch accepted");
 std::cout<<"PASS Sprint30 multi-flange: "<<n<<" assertions, 64-part review\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
