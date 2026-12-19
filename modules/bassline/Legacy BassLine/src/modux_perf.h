#pragma once
// MODUX worker policy. Inspired by Open MPC wrapper/fast_cores.h,
// Copyright (c) 2026 sd88me (MIT), commit 71d55de2c893be813ae8f46044b0352295075675.
// Different implementation: restrict only the existing allowed CPU mask, fail open
// if topology is incomplete, never alter scheduling priority.
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <vector>
#include <utility>
#ifdef __linux__
#include <sched.h>
#endif
namespace moduxperf {
using CpuFreq = std::pair<int,long>;
inline std::vector<int> selectFast(const std::vector<CpuFreq>& allowed){
 if(allowed.empty()) return {};
 long top=0,low=allowed.front().second;
 for(auto p:allowed){if(p.second<=0)return {};top=std::max(top,p.second);low=std::min(low,p.second);}
 if(top==low)return {};
 std::vector<int> fast;for(auto p:allowed)if(p.second==top)fast.push_back(p.first);
 std::sort(fast.begin(),fast.end());
 // On MPC Gen2 reserve the last fast core for audio processing.
 if(fast.size()>=3)fast.pop_back();
 // No affinity restriction if only one candidate (preserve scheduler freedom).
 if(fast.size()<2)return {};
 return fast;
}
enum Policy { Unchanged=0, Applied=1, AffinityUnavailable=2, TopologyUnavailable=3, SetRejected=4, Disabled=5 };
struct AffinityResult { unsigned policy=Unchanged; uint64_t mask=0; };
inline AffinityResult configureWorker(){
#ifdef __linux__
 cpu_set_t oldMask;CPU_ZERO(&oldMask);
 if(sched_getaffinity(0,sizeof(oldMask),&oldMask)!=0)return {AffinityUnavailable,0};
 std::vector<CpuFreq> allowed;uint64_t oldBits=0;
 for(int c=0;c<CPU_SETSIZE;++c){
  if(!CPU_ISSET(c,&oldMask))continue;
  if(c>=64)return {TopologyUnavailable,0}; // no truncation of the original mask
  oldBits|=uint64_t(1)<<c;
 }
 for(int c=0;c<64;++c){
  if(!CPU_ISSET(c,&oldMask))continue;
  char path[112];std::snprintf(path,sizeof path,"/sys/devices/system/cpu/cpu%d/cpufreq/cpuinfo_max_freq",c);
  FILE *f=std::fopen(path,"r");if(!f)return {TopologyUnavailable,oldBits};
  long hz=0;const int n=std::fscanf(f,"%ld",&hz);std::fclose(f);
  if(n!=1||hz<=0)return {TopologyUnavailable,oldBits};
  allowed.emplace_back(c,hz);
 }
 auto fast=selectFast(allowed);if(fast.empty())return {Unchanged,oldBits};
 cpu_set_t mask;CPU_ZERO(&mask);uint64_t bits=0;for(int c:fast){CPU_SET(c,&mask);bits|=uint64_t(1)<<c;}
 if(sched_setaffinity(0,sizeof(mask),&mask)!=0)return {SetRejected,oldBits};
 // Kernel confirms effective CPUs, including cpuset constraints.
 cpu_set_t effective;CPU_ZERO(&effective);
 if(sched_getaffinity(0,sizeof(effective),&effective)==0){
  uint64_t actual=0;for(int c=0;c<64;++c)if(CPU_ISSET(c,&effective))actual|=uint64_t(1)<<c;
  return {Applied,actual};
 }
 return {Applied,bits};
#else
 return {AffinityUnavailable,0};
#endif
}
// Worker-only bounded histogram. 500 us bucket width; >= 31.5 ms in final bucket.
struct Histogram {
 static constexpr unsigned N=64,Step=500;
 std::array<uint32_t,N> bins{};uint32_t count=0;
 void add(unsigned us){unsigned bin=std::min(N-1,us/Step);++bins[bin];++count;}
 unsigned percentile(unsigned percent)const{
  if(!count)return 0;
  uint64_t target=(uint64_t(count)*percent+99)/100,acc=0;
  for(unsigned i=0;i<N;++i){acc+=bins[i];if(acc>=target)return (i+1)*Step;}
  return N*Step;
 }
};
}
