#include "IndustrialDesign41.h"
#include <iostream>
#include <iomanip>
using namespace cad::industrial41;
int main(int argc,char** argv){std::string text=example();if(argc>1)text="R RHS 0 0 0 100 200 300 50 35 3 20 S235 7850\nC CHS 500 0 0 600 200 300 40 40 3 -35 S235 7850\nB RECT 1000 0 0 1100 -200 300 70 30 0 90 S235 7850\nA L 1500 0 0 1500 0 400 60 45 4 45 S235 7850\nI I 2000 0 0 1900 200 -300 100 80 5 -90 S235 7850";std::vector<Member> m;std::string why;if(!parse(text,&m,&why))return 1;std::cout<<std::setprecision(17);for(auto& v:m){Section s;if(!section(v,&s,&why))return 2;std::cout<<v.id<<' '<<v.kind<<' '<<v.width<<' '<<v.height<<' '<<v.wall<<' '<<s.length<<' '<<s.volume;for(auto vec:{v.start,s.x,s.y,s.z})for(double f:vec)std::cout<<' '<<f;std::cout<<'\n';}}
