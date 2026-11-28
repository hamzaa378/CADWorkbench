#include "core/ConveyorMachine46.h"
#include <iostream>
#include <iomanip>
int main(int argc,char**){cad::conveyor46::Input d;if(argc>1){d.frame.length=3101;d.frame.width=905;d.frame.height=1001;d.frame.section=65;d.frame.stations=5;d.frame.wall=4;d.rollerDiameter=120;d.shaftDiameter=34;d.beltWidth=650;d.beltThickness=8;d.index=900;}
    cad::conveyor46::Plan p;if(!cad::conveyor46::make(d,&p))return 1;std::cout<<std::setprecision(17);
    for(const auto& m:p.frame.members){cad::industrial41::Section s;if(!cad::industrial41::section(m,&s))return 2;std::cout<<"FRAME "<<m.id<<' '<<m.kind<<' '<<m.width<<' '<<m.height<<' '<<m.wall<<' '<<s.length<<' '<<s.volume;for(auto v:{m.start,s.x,s.y,s.z})for(double x:v)std::cout<<' '<<x;std::cout<<'\n';}
    for(const auto& b:p.bodies){std::cout<<"BODY "<<b.code<<' '<<b.volume<<'\n';for(auto o:b.ops)std::cout<<"OP "<<int(o.kind)<<' '<<o.cut<<' '<<o.x<<' '<<o.y<<' '<<o.z<<' '<<o.a<<' '<<o.b<<' '<<o.c<<'\n';}
    std::cout<<"MOTION "<<p.x0<<' '<<p.x1<<' '<<p.z<<' '<<p.keys.back().travel<<' '<<p.keys.back().angle<<' '<<p.seconds<<' '<<p.beltLength<<' '<<p.addedMassKg<<' '<<p.keys.size()<<'\n';}
