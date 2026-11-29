#include "core/BoundaryLoop64.h"
#include "core/RigidPattern64.h"
#include <random>
#include <numbers>
#include <iostream>
#include <stdexcept>
#include <limits>
static int count=0;
static void check(bool result){++count;if(!result)throw std::runtime_error("S64 assertion "+std::to_string(count));}
int main(){
 using namespace cad::boundary64;
 std::mt19937 random(64);std::uniform_real_distribution<double> u(0,1);
 for(int i=0;i<2000;++i){size_t n=3+random()%14;std::vector<Point> points;double radius=2+100*u(random);
  for(size_t j=0;j<n;++j){double theta=2*std::numbers::pi*j/n;points.push_back({radius*std::cos(theta),radius*std::sin(theta),u(random)});}
  std::vector<Ends> loop;std::vector<bool> expected;
  for(size_t j=0;j<n;++j){bool flip=random()%2;expected.push_back(flip);loop.push_back(flip?Ends{points[(j+1)%n],points[j]}:Ends{points[j],points[(j+1)%n]});}
  std::vector<bool> actual;check(orient(loop,1e-5,&actual));check(actual==expected);for(size_t j=0;j<n;++j)if(actual[j])std::swap(loop[j].start,loop[j].end);check(closed(loop,1e-5));
  auto old=actual;loop.back().end[0]+=0.01;check(!orient(loop,1e-5,&actual)&&actual==old);
  using cad::pattern64::Placement;std::vector<Placement> moves{{360*u(random)-180,{10*u(random)+1,0,0}}};check(cad::pattern64::valid({0,0,0},{0,1,0},moves));check(!cad::pattern64::valid({0,0,0},{0,0,0},moves));moves[0]={360,{0,0,0}};check(!cad::pattern64::valid({0,0,0},{0,1,0},moves));moves[0]={0,{0,1,0}};check(cad::pattern64::valid({0,0,0},{0,1,0},moves));moves[0].angle=std::numeric_limits<double>::quiet_NaN();check(!cad::pattern64::valid({0,0,0},{0,1,0},moves));
 }
 // Every permutation of the recorded rectangular endpoint inventory.
 const std::vector<Ends> rectangle{{{60,80,10},{60,40,10}},{{0,40,10},{0,80,10}},{{60,40,10},{0,40,10}},{{0,80,10},{60,80,10}}};
 std::vector<size_t> indices{0,1,2,3};
 do {for(unsigned mask=0;mask<16;++mask){std::vector<Ends> input;for(size_t i=0;i<4;++i){auto e=rectangle[indices[i]];if(mask&(1u<<i))std::swap(e.start,e.end);input.push_back(e);}std::vector<size_t> order;check(orderSimpleLoop(input,1e-5,&order));auto sorted=order;std::sort(sorted.begin(),sorted.end());check(sorted==std::vector<size_t>({0,1,2,3}));std::vector<Ends> ordered;for(auto i:order)ordered.push_back(input[i]);std::vector<bool> flips;check(orient(ordered,1e-5,&flips));}}while(std::next_permutation(indices.begin(),indices.end()));
 for(int i=0;i<2000;++i){size_t n=3+random()%14;std::vector<Point> points;for(size_t j=0;j<n;++j){double theta=2*std::numbers::pi*j/n;points.push_back({100*std::cos(theta),100*std::sin(theta),u(random)});}std::vector<Ends> loop;for(size_t j=0;j<n;++j){Ends e{points[j],points[(j+1)%n]};if(random()%2)std::swap(e.start,e.end);loop.push_back(e);}std::shuffle(loop.begin(),loop.end(),random);std::vector<size_t> order;check(orderSimpleLoop(loop,1e-5,&order));check(order.size()==n);auto old=order;loop[0].start[0]+=0.01;check(!orderSimpleLoop(loop,1e-5,&order)&&order==old);}
 std::vector<size_t> unchangedOrder{99};auto bad=rectangle;bad.pop_back();check(!orderSimpleLoop(bad,1e-5,&unchangedOrder)&&unchangedOrder==std::vector<size_t>{99});bad=rectangle;bad.push_back(rectangle[0]);check(!orderSimpleLoop(bad,1e-5,&unchangedOrder));bad=rectangle;for(auto e:rectangle){e.start[2]+=10;e.end[2]+=10;bad.push_back(e);}check(!orderSimpleLoop(bad,1e-5,&unchangedOrder));bad=rectangle;bad[0].start[0]=std::numeric_limits<double>::quiet_NaN();check(!orderSimpleLoop(bad,1e-5,&unchangedOrder));bad=rectangle;bad.push_back({rectangle[0].start,{100,100,100}});check(!orderSimpleLoop(bad,1e-5,&unchangedOrder));check(!orderSimpleLoop(rectangle,0,&unchangedOrder));check(!orderSimpleLoop(rectangle,1e-5,nullptr));check(unchangedOrder==std::vector<size_t>{99});
 std::vector<bool> out{true};check(!orient({},1e-5,&out)&&out==std::vector<bool>{true});check(!orient({},0,&out));check(!cad::pattern64::valid({0,0,0},{0,0,1},{}));
 std::cout<<count<<" S64 assertions passed (2000 randomized ordered loops and placement inputs)\n";
}
