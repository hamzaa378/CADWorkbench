#include "core/NominalDatum86.h"
#include <cstdlib>
#include <iostream>
#include <limits>
using namespace cad::datum86;
int main(){int n=0;const auto check=[&](bool ok){++n;if(!ok){std::cerr<<"Failed "<<n<<'\n';std::exit(1);}};
 const auto near=[](Vec a,Vec b){return norm(sub(a,b))<1e-6;};Frame f;std::string why;
 check(build({{0,0,3},{0,0,1}},{{2,0,0},{1,0,0}},{{0,-4,0},{0,-1,0}},&f,&why));
 check(near(f.origin,{2,-4,3}));check(f.tertiarySense==-1);check(near(coordinates(f,{5,-2,7}),{3,2,4}));
 check(!build({{0,0,0},{0,0,1}},{{0,0,0},{0,0,1}},{{0,0,0},{0,1,0}},&f));check(near(f.origin,{2,-4,3}));
 check(!build({{0,0,0},{0,0,0}},{{0,0,0},{1,0,0}},{{0,0,0},{0,1,0}},&f));
 check(!build({{0,0,0},{0,0,1}},{{0,0,0},{1,0,.01}},{{0,0,0},{0,1,0}},&f));
 check(!build({{std::numeric_limits<double>::quiet_NaN(),0,0},{0,0,1}},{{0,0,0},{1,0,0}},{{0,0,0},{0,1,0}},&f));
 for(int i=0;i<720;++i){double a=i*.017453292519943295;Vec x{std::cos(a),std::sin(a),0},y{-std::sin(a),std::cos(a),0},z{0,0,1},o{10000.+i,-20000.+i,30000.-i};
   check(build({add(o,mul(x,30)),mul(z,3)},{add(o,mul(y,-15)),mul(x,2)},{add(o,mul(z,80)),mul(y,-7)},&f));
   check(near(f.origin,o));check(near(f.x,x));check(near(f.y,y));check(near(f.z,z));check(f.tertiarySense==-1);check(f.residual<1e-6);
   check(near(coordinates(f,add(o,add(mul(x,7),add(mul(y,-3),mul(z,5))))),{7,-3,5}));
 }
 std::cout<<n<<" assertions passed\n";
}
