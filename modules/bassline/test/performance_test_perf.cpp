#include "modux_perf.h"
#include <cassert>
#include <iostream>
using namespace moduxperf;
int main(){
 assert((selectFast({{0,1800},{1,1800},{2,1800},{3,1800},{4,2400},{5,2400},{6,2400},{7,2400}})==std::vector<int>{4,5,6}));
 assert(selectFast({{0,1800},{1,1800},{2,1800},{3,1800}}).empty());
 assert(selectFast({{4,2400},{5,2400},{6,2400}}).empty());
 assert(selectFast({{0,0},{4,2400},{5,2400}}).empty());
 assert(selectFast({{0,1800},{4,2400}}).empty());
 assert((selectFast({{1,1800},{4,2400},{6,2400}})==std::vector<int>{4,6}));
 Histogram h;for(int i=0;i<95;++i)h.add(1000);for(int i=0;i<4;++i)h.add(5000);h.add(10000);
 assert(h.percentile(95)==1500);assert(h.percentile(99)==5500);
 std::cout<<"topology: mixed/homogeneous/partial/one-fast/allowed intersection PASS\nhistogram: p95/p99 PASS\n";
}
