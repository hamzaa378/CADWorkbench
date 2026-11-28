#include "core/ConveyorEngineering45.h"
#include <iostream>
#include <iomanip>
int main(int argc,char**){
    cad::conveyor45::FrameInput input;
    if(argc>1){input.length=3101;input.width=905;input.height=1001;input.section=65;input.stations=5;input.wall=4;}
    cad::conveyor45::FramePlan plan;if(!cad::conveyor45::frame(input,&plan))return 1;
    std::cout<<std::setprecision(17);
    for(const auto& m:plan.members){cad::industrial41::Section s;if(!cad::industrial41::section(m,&s))return 2;std::cout<<m.id<<' '<<m.kind<<' '<<m.width<<' '<<m.height<<' '<<m.wall<<' '<<s.length<<' '<<s.volume;for(auto p:{m.start,s.x,s.y,s.z})for(double v:p)std::cout<<' '<<v;std::cout<<'\n';}
}
