// Export actual C++ plan to a simple whitespace-separated reference format.
#include "core/IndustrialShaftLayout35.h"
#include <iomanip>
#include <iostream>
int main(int argc,char** argv){
    using namespace cad::shaft35;Dimensions d;if(argc==6)d={std::stod(argv[1]),std::stod(argv[2]),std::stod(argv[3]),std::stod(argv[4]),std::stoi(argv[5])};else if(argc!=1)return 2;
    Layout p;if(!make(d,&p))return 1;std::cout<<std::setprecision(17);
    for(const auto& def:p.definitions){std::cout<<"DEF "<<def.number<<' '<<def.volume<<'\n';for(const auto& o:def.ops)std::cout<<"OP "<<static_cast<int>(o.kind)<<' '<<o.cut<<' '<<o.at.x<<' '<<o.at.y<<' '<<o.at.z<<' '<<o.a<<' '<<o.b<<' '<<o.c<<'\n';}
    for(const auto& o:p.bodies)std::cout<<"BODY "<<o.definition<<' '<<o.at.x<<' '<<o.at.y<<' '<<o.at.z<<' '<<o.roll<<'\n';
}
