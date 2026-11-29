#include "core/FoldedManufacture79.h"
#include "core/JointReassociation75.h"
#include <iostream>
#include <cstdlib>
#include <algorithm>
using namespace cad;
int n=0;void ck(bool b,const char* why){++n;if(!b){std::cerr<<why<<'\n';std::exit(1);}}
bool close(double a,double b){return std::abs(a-b)<1e-8;}
int main(){using namespace sheet79;Plan p;std::string e;
 const std::vector<double> f{30,40,50};const std::vector<review78::Bend> b{{90,3,.33},{-90,3,.33}};const std::vector<review78::Hole> h{{0,15,20,6},{1,20,30,8},{2,25,40,10}};
 ck(plan(f,b,60,2,h,2,3,2,&p,&e),"valid perforated Z sheet");ck(p.outline.size()==12&&p.folded.size()==3&&p.developed.size()==3,"inventory");
 ck(close(p.folded[0].center[0],15)&&close(p.folded[1].center[0],34)&&close(p.folded[1].center[1],24)&&close(p.folded[2].center[0],63)&&close(p.folded[2].center[1],48),"three flange stations");
 ck(close(p.folded[1].normal[0],-1)&&close(p.folded[2].normal[1],1),"signed normals");ck(close(p.removedVolume,100*std::numbers::pi),"cut volume");
 ck(close(p.foldedVolume,120*(120+4*std::numbers::pi)),"exact midline volume");
 for(size_t i=0;i<p.outline.size();++i){auto a=p.outline[i].b,b=p.outline[(i+1)%p.outline.size()].a;ck(close(a[0],b[0])&&close(a[1],b[1]),"wire closure");}
 auto saved=p;ck(!plan(f,b,60,2,{{0,1,20,6}},2,3,2,&p,&e)&&p.removedVolume==saved.removedVolume,"rollback edge rejection");
 ck(!plan(f,b,60,2,{{0,15,20,6},{0,15,20,6}},2,3,2,&p,&e),"overlap rejection");
 for(int a=15;a<=165;++a){for(int sign:{-1,1}){Plan q;ck(plan({50,60},{{double(a*sign),5,.4}},40,2,{{0,20,20,4},{1,30,20,4}},2,2,2,&q),"signed angle");for(size_t i=0;i<q.outline.size();++i){auto u=q.outline[i].b,v=q.outline[(i+1)%q.outline.size()].a;ck(close(u[0],v[0])&&close(u[1],v[1]),"continuous outline");}for(auto c:q.folded)ck(close(review78::norm(c.normal),1),"unit normal");}}
 using namespace anchor75;Cylinder prior{{0,0,0},{0,0,1},5},out;std::vector<Cylinder> chain{{{0,0,0},{0,0,1},4},{{0,0,1},{0,0,1},4+0.75e-7},{{0,0,2},{0,0,1},4+1.5e-7}};do{ck(!uniqueSameAxis(prior,chain,&out),"nontransitive tolerance must reject");}while(std::next_permutation(chain.begin(),chain.end(),[](auto a,auto b){return a.radius<b.radius;}));
 chain.push_back(prior);ck(uniqueSameAxis(prior,chain,&out)&&out.radius==5,"exact radius preserved");
 std::cout<<n<<" assertions passed\n";
}
