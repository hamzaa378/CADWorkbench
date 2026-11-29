#include "core/BoundaryLoop64.h"
#include "core/ExactReference68.h"
#include <algorithm>
#include <iostream>
#include <random>
#include <stdexcept>
#include <limits>
static int count=0;
static void check(bool ok){++count;if(!ok)throw std::runtime_error("S66-69 assertion "+std::to_string(count));}
int main(){
    using namespace cad::boundary64;
    std::vector<Ends> rect{{{0,0,0},{10,0,0}},{{10,0,0},{10,8,0}},{{10,8,0},{0,8,0}},{{0,8,0},{0,0,0}}};
    std::vector<EndpointIssue> issues;check(endpointIssues(rect,1e-5,&issues)&&issues.empty());
    auto mixed=rect;mixed[0].start[2]=10;mixed[0].end[2]=10;
    check(endpointIssues(mixed,1e-5,&issues)&&issues.size()==4);
    for(const auto& i:issues)check(i.matches==0&&i.nearest>1e-5);
    auto branch=rect;branch.push_back({{0,0,0},{-10,-10,0}});check(endpointIssues(branch,1e-5,&issues));
    check(std::count_if(issues.begin(),issues.end(),[](auto i){return i.matches>1;})==3);
    const auto old=issues;check(!endpointIssues({},1e-5,&issues)&&issues.size()==old.size());
    check(!endpointIssues(rect,0,&issues));check(!endpointIssues(rect,1e-5,nullptr));
    std::mt19937 rng(6869);
    for(int k=0;k<2000;++k){
        auto edges=rect;std::shuffle(edges.begin(),edges.end(),rng);for(auto& e:edges)if(rng()%2)std::swap(e.start,e.end);
        check(endpointIssues(edges,1e-5,&issues)&&issues.empty());
        edges[0].start[2]=.1;check(endpointIssues(edges,1e-5,&issues)&&issues.size()==2);
    }
    using cad::exact68::Segment;using cad::exact68::Candidate;using cad::exact68::uniqueDirectedMatch;
    Segment prior{{0,0,0},{10,0,0}},rev{prior.end,prior.start};int index=99;
    check(uniqueDirectedMatch(prior,{{7,prior}},&index)&&index==7);
    check(!uniqueDirectedMatch(prior,{{7,rev}},&index)&&index==7);
    check(!uniqueDirectedMatch(prior,{{7,prior},{8,prior}},&index)&&index==7);
    check(!uniqueDirectedMatch(prior,{},&index)&&index==7);
    auto near=prior;near.end[0]+=1e-8;check(uniqueDirectedMatch(prior,{{11,near}},&index)&&index==11);
    near.end[0]+=.01;check(!uniqueDirectedMatch(prior,{{11,near}},&index)&&index==11);
    check(!uniqueDirectedMatch(prior,{{0,prior}},&index));check(!uniqueDirectedMatch(prior,{{1,prior}},nullptr));
    auto invalid=prior;invalid.start[0]=std::numeric_limits<double>::quiet_NaN();check(!uniqueDirectedMatch(invalid,{{1,prior}},&index));
    std::vector<Candidate> tooMany(257,{1,prior});check(!uniqueDirectedMatch(prior,tooMany,&index));
    for(int k=0;k<2000;++k){
        const double p=static_cast<double>(rng()%10000),q=1+static_cast<double>(rng()%1000);
        Segment target{{p,0,0},{p+q,0,0}},changed=target;changed.end[2]=.1;
        std::vector<Candidate> c{{7,target},{8,{target.end,target.start}},{9,changed}};std::shuffle(c.begin(),c.end(),rng);
        check(uniqueDirectedMatch(target,c,&index)&&index==7);c.push_back({12,target});check(!uniqueDirectedMatch(target,c,&index)&&index==7);
    }
    std::cout<<count<<" S66–69 assertions passed\n";
}
