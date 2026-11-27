#include "core/DrawingReassociation30.h"
#include <iostream>
#include <stdexcept>
using namespace cad::drawing30;
namespace{int n=0;void check(bool b,const char* why){++n;if(!b)throw std::runtime_error(why);}}
int main(){try{
 Annotation a;a.id="edgeWidth";a.sourceBody="plate";a.oldReference="E5";
 a.newReference="E17";a.kernelWitnessVerified=true;a.independentlyApproved=true;
 Sheet sheet;sheet.id="D1";sheet.revision="B";sheet.sourceRevision="B";
 sheet.savedSourceCurrent=true;sheet.geometryVerified=true;sheet.annotations={a};
 Result r;check(inspect({sheet},&r),"approved rebind rejected");
 check(r.readyForUnissuedReview&&r.reattachedAnnotations.size()==1,"no approved rebind recorded");
 auto altered=sheet;altered.annotations[0].independentlyApproved=false;
 check(inspect({altered},&r)&&!r.readyForUnissuedReview,"unapproved annotation accepted");
 altered=sheet;altered.annotations[0].kernelWitnessVerified=false;
 check(inspect({altered},&r)&&!r.readyForUnissuedReview,"unverified edge accepted");
 altered=sheet;altered.sourceRevision="C";
 check(inspect({altered},&r)&&!r.readyForUnissuedReview,"stale drawing revision accepted");
 altered=sheet;altered.savedSourceCurrent=false;
 check(inspect({altered},&r)&&!r.readyForUnissuedReview,"stale source accepted");
 altered=sheet;auto duplicate=a;duplicate.id="edgeOther";
 altered.annotations.push_back(duplicate);
 check(inspect({altered},&r)&&!r.readyForUnissuedReview,"many-to-one reassociation accepted");
 altered=sheet;altered.annotations.push_back(a);
 check(!inspect({altered},&r),"duplicate annotation identity accepted");
 std::vector<Sheet> longSet;
 for(int i=0;i<128;++i){auto copy=sheet;copy.id="sheet"+std::to_string(i);longSet.push_back(copy);}
 check(inspect(longSet,&r)&&r.readyForUnissuedReview,"large drawing set rejected");
 check(r.reattachedAnnotations.size()==128,"lost re-selection evidence");
 std::cout<<"PASS Sprint30 drawing reassociation: "<<n<<" assertions, 128 sheets\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
