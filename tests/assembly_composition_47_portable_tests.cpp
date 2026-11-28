#include "core/AssemblyComposition47.h"
#include <iostream>
#include <random>
#include <stdexcept>
#include <limits>
using namespace cad::composition47;
static int checks=0;
void check(bool b,const char* msg){++checks;if(!b)throw std::runtime_error(msg);}
bool close(double a,double b){return std::abs(a-b)<1e-8;}
int main(){try{
    Forest f;std::string err;check(forest({{"base","","d"},{"a","base","x"},{"b","base","x"},{"loose","",""}},&f,&err),"valid forest");check(f.roots==2&&f.definitions==3&&f.order.size()==4,"root and definition inventory");auto original=f.order;
    for(const auto& bad:std::vector<std::vector<Body>>{{{"a","b","d"},{"b","a","e"}},{{"a","missing","d"}},{{"a","","d"},{"a","","e"}},{{"a","",""},{"b","a","d"}},{{"a","a","d"}}}){check(!forest(bad,&f,&err)&&f.order==original,"bad tree rollback");}
    const Placement transform{{100,200,300},90};auto p=apply({30,0,2},transform);check(close(p.x,100)&&close(p.y,230)&&close(p.z,302),"global transform");p=rotate({1,0,0},90);check(close(p.x,0)&&close(p.y,1)&&close(p.z,0),"axis transformation ignores translation");check(!validPlacement({{1e6,0,0},0})&&!validPlacement({{},std::numeric_limits<double>::infinity()}),"bounds");
    const std::vector<Drive> d{{"a",Unit::Degrees,0,-180,180,{{0,0},{2,30}}},{"b",Unit::Millimetres,5,-20,100,{}},{"c",Unit::Degrees,10,-180,180,{{0,10},{1,12}}}};
    Schedule s;check(schedule(d,{{"a",1,2}},{{"a","b",.5},{"b","c",-2}},&s,&err),"chain schedule");check(s.duration==5&&s.tracks.at("a").front().timeSeconds==1&&s.tracks.at("b").back().coordinate==20&&s.tracks.at("c").back().coordinate==-20,"mixed units chain");check(s.reviewTimes==std::vector<double>({0,.5,1,3,5}),"all knots and midpoint");
    const auto retained=s.reviewTimes;
    for(auto bad:std::vector<std::vector<Relation>>{{{"a","b",.5},{"b","a",2}},{{"a","b",.5},{"c","b",1}},{{"a","b",1e6}},{{"b","c",1}},{{"a","b",0}},{{"unknown","b",1}},{{"a","b",std::numeric_limits<double>::quiet_NaN()}}})check(!schedule(d,{},bad,&s,&err)&&s.reviewTimes==retained,"bad relation rollback");
    check(!schedule(d,{{"a",3599,2}},{},&s,&err)&&s.reviewTimes==retained,"time horizon rollback");check(!schedule(d,{{"c",0,1}},{{"a","c",1}},&s,&err),"conflicting edit");
    auto many=d;many[0].keys.clear();for(int i=0;i<62;i++)many[0].keys.push_back({double(i),double(i)});check(!schedule(many,{{"a",0,1}},{},&s,&err),"sample budget must fail closed");
    std::mt19937_64 rng(47);std::uniform_real_distribution<double> angle(-80,80),ratio(-2,2),base(-10,10),offset(0,10),scale(.1,3),coord(-1000,1000);
    for(int i=0;i<2000;i++){
        auto v=angle(rng),r=ratio(rng),r2=ratio(rng),c1=base(rng),c2=base(rng),t=offset(rng),k=scale(rng);if(std::abs(r)<1e-8)r=.5;if(std::abs(r2)<1e-8)r2=.5;
        std::vector<Drive> ds{{"leader",Unit::Degrees,0,-180,180,{{0,0},{1,v},{2,0}}},{"linear",Unit::Millimetres,c1,-1000,1000,{}},{"rotary",Unit::Degrees,c2,-1000,1000,{}}};
        check(schedule(ds,{{"leader",t,k}},{{"leader","linear",r},{"linear","rotary",r2}},&s,&err),"random valid schedule");const auto& a=s.tracks.at("leader");const auto& b=s.tracks.at("linear");const auto& c=s.tracks.at("rotary");
        for(int j=0;j<3;j++){check(close(a[j].timeSeconds,t+j*k)&&a[j].timeSeconds==b[j].timeSeconds&&a[j].timeSeconds==c[j].timeSeconds,"synchronized keys");check(close(b[j].coordinate,c1+a[j].coordinate*r)&&close(c[j].coordinate,c2+(b[j].coordinate-c1)*r2),"chain affine oracle");}
        Point q{coord(rng),coord(rng),coord(rng)},u{coord(rng),coord(rng),coord(rng)};Placement tr{{coord(rng),coord(rng),coord(rng)},angle(rng)};auto q2=apply(q,tr),u2=apply(u,tr);check(close(std::hypot(q.x-u.x,q.y-u.y,q.z-u.z),std::hypot(q2.x-u2.x,q2.y-u2.y,q2.z-u2.z)),"rigid distance invariant");
    }
    std::cout<<"PASS: "<<checks<<" assertions; 2000 randomized schedules and rigid transforms; forest, limits, cycle, horizon and budget rejection\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}
