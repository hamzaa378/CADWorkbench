#include "core/FoldedManufacture79.h"
#include "core/CylinderJointAnchor71.h"
#include <iostream>
#include <cstdlib>
#include <limits>
#include <fstream>
using namespace cad;
int checks=0;void ck(bool v,const char* why){++checks;if(!v){std::cerr<<why<<'\n';std::exit(1);}}
bool close(double a,double b){return std::abs(a-b)<1e-8;}
int main(int argc,char** argv){using namespace review78;const std::vector<double> f{60,70,60};const std::vector<Bend> b{{90,3,.4},{-90,3,.4}};Layout l;std::string e,dxf;ck(develop(f,b,60,2,&l,&e),"layout");std::vector<FlatHole> mapped;
 for(int a=-180;a<=180;++a){const std::vector<Hole> cuts{{0,30,30,6,20,double(a)},{1,35,30,4,8,double(a)},{2,30,30,4}};sheet79::Plan p;
 ck(holes(l,cuts,2,3,2,&mapped,&e)&&mapped.size()==3,"mixed slots");ck(sheet79::plan(f,b,60,2,cuts,2,3,2,&p,&e),"folded slots");ck(close(p.removedVolume,2*(cutArea(6,20)+cutArea(4,8)+cutArea(4,0))),"analytical area");
 for(const auto& c:p.folded){ck(close(norm(c.direction),1),"unit tangent");ck(close(c.direction[0]*c.normal[0]+c.direction[1]*c.normal[1]+c.direction[2]*c.normal[2],0),"tangent plane");}
 ck(flatDxf(l,cuts,2,3,2,&dxf,&e)&&dxf.find("ARC\n8\nREVIEW_HOLES")!=std::string::npos,"slot DXF");}
 // Parallel capsules can have adequate web even when their circumscribed disks overlap.
 ck(holes(l,{{0,30,25,6,20,0},{0,30,34,6,20,0}},2,3,2,&mapped),"parallel slots with 3 mm web");
 ck(!holes(l,{{0,30,25,6,20,0},{0,30,32,6,20,0}},2,3,2,&mapped),"parallel slots with 1 mm web rejected");
 ck(!holes(l,{{0,30,30,6,20,0},{0,30,30,6,20,90}},2,3,2,&mapped),"crossing slots rejected");
 ck(holes(l,{{0,30,25,6,20,180},{0,30,34,6,20,0}},2,3,2,&mapped),"reversed parallel slots");
 ck(!holes(l,{{0,30,25,6,20,0},{0,40,25,6,20,0}},2,3,2,&mapped),"collinear overlapping slots");
 const auto saved=dxf;ck(!flatDxf(l,{{0,2,30,6,20,0}},2,3,2,&dxf,&e)&&dxf==saved,"edge rollback");
 ck(!holes(l,{{0,56,30,6,20,0}},2,3,2,&mapped),"bend guard");ck(!holes(l,{{0,30,5,6,20,90}},2,3,2,&mapped),"width guard");ck(!holes(l,{{0,30,30,6,20,0},{0,35,30,4}},2,3,2,&mapped),"web guard");
 for(double v:{-1.,1e-8,std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity()})ck(!holes(l,{{0,30,30,6,v,0}},2,3,2,&mapped),"invalid span");
 ck(!holes(l,{{0,30,30,6,10,std::numeric_limits<double>::quiet_NaN()}},2,3,2,&mapped),"invalid angle");
 joint71::Cylinder a{{0,0,0},{0,0,1},5},c{{0,0,10000},{1e-8,0,std::sqrt(1-1e-16)},5};ck(joint71::coaxial(a,c)&&!joint71::coaxial(c,a)&&!joint71::matches(a,c),"mutual direct witness");
 if(argc==2){ck(flatDxf(l,{{0,30,30,6,20,35},{1,35,30,4}},2,3,2,&dxf,&e),"sample mixed DXF");std::ofstream out(argv[1]);out<<dxf;ck(bool(out),"write sample");}
 std::cout<<checks<<" assertions passed\n";
}
