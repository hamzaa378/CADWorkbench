#include "core/EngineeringEquation39.h"
#include <iostream>
#include <stdexcept>
#include <algorithm>
#include <limits>
using namespace cad::equation39;
int checks=0;void req(bool b){++checks;if(!b)throw std::runtime_error("equation assertion "+std::to_string(checks));}
int main(){
    std::vector<Row> rows{{"p_1_width","a","width","120 mm",40},{"p_2_width","b","width","p_1_width + 1 cm",50},{"p_3_depth","c","depth","p_2_width/2",10},{"p_1_count","a","hole_pattern_count","p_1_width/(20 mm)",2},{"p_2_origin","b","origin_x","-p_1_width/2",0}};
    Plan p;std::string issue;req(plan(rows,&p,&issue));req(p.changes.at("a").at("width")==120);req(p.changes.at("b").at("width")==130);req(p.changes.at("c").at("depth")==65);req(p.changes.at("a").at("hole_pattern_count")==6);req(p.changes.at("b").at("origin_x")==-60);
    auto saved=p;auto reject=[&](std::vector<Row> r){req(!plan(r,&p,&issue));req(!issue.empty());req(p.changes==saved.changes&&p.values==saved.values);};
    for(const auto& expr:{"p_2_width","10 N","10","0 mm","-5 mm","p_missing","1 mm/0","p_1_width+1 mm","1e999 mm"}){auto r=rows;r[0].expression=expr;reject(r);}
    auto r=rows;r[3].expression="2.5";reject(r);r=rows;r[3].expression="101";reject(r);r=rows;r[3].expression="4 mm";reject(r);r=rows;r[0].alias="mm";reject(r);r=rows;r[0].alias=r[1].alias;reject(r);r=rows;r[0].body=r[1].body;reject(r);r=rows;r[0].current=std::numeric_limits<double>::quiet_NaN();reject(r);r=rows;r[0].expression=std::string(257,'a');reject(r);r=rows;for(auto& a:r)a.expression.clear();reject(r);
    r={{"p_1_width","a","width","40 mm",40}};req(plan(r,&p));req(p.changes.empty());
    for(int i=1;i<=500;++i){double a=i+20,b=i+10;r={{"p_a","a","width",std::to_string(a)+" mm",3},{"p_b","b","width","p_a + "+std::to_string(b)+" mm",5},{"p_c","c","depth","p_b/2",1}};req(plan(r,&p));req(p.values.at("p_b").value==a+b);req(p.values.at("p_c").value==(a+b)/2);auto expected=p;std::reverse(r.begin(),r.end());req(plan(r,&p));req(p.changes==expected.changes&&p.values==expected.values);}
    std::cout<<checks<<" equation worksheet assertions passed\n";
}
