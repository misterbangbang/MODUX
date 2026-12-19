#pragma once
#include <cstdint>
#include <cstring>
#include <algorithm>
#include <vector>
#include <string>
#include <array>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

namespace pe32 {
inline uint16_t u16(const uint8_t* b){return uint16_t(b[0])|(uint16_t(b[1])<<8);}
inline uint32_t u32(const uint8_t* b){return uint32_t(b[0])|(uint32_t(b[1])<<8)|(uint32_t(b[2])<<16)|(uint32_t(b[3])<<24);}
inline void put32(uint8_t* b,uint32_t v){for(int i=0;i<4;i++)b[i]=uint8_t(v>>(i*8));}
inline bool bounds(size_t total,uint64_t off,uint64_t n){return off<=total && n<=total-off;}
struct Dir { uint32_t rva=0,size=0; };
struct Section { uint32_t rva=0,size=0,flags=0; };
struct Image {
 std::vector<uint8_t> mem;
 std::vector<Section> sections;
 std::array<Dir,16> dirs{};
 uint32_t preferred=0, entry=0, headers=0, alignment=0;
 uint32_t imports=0, libraries=0, delayLibraries=0, relocations=0, vstEntry=0;
 std::vector<std::string> libraryNames;
 std::string error;
 bool range(uint64_t a,uint64_t n)const{return bounds(mem.size(),a,n);}
 bool fail(const char* msg){error=msg;return false;}
 bool str(uint32_t r,std::string& out,size_t max=256)const{
  out.clear();
  for(size_t i=0;i<max;i++){if(!range(uint64_t(r)+i,1))return false;
   auto c=mem[r+i];if(!c)return true;out.push_back(char(c));}
  return false;
 }
 bool inspectImports(){
  const auto d=dirs[1]; if(!d.rva) return true;
  if(d.size<20||!range(d.rva,d.size))return fail("Import dir");
  for(uint32_t off=0;off+20<=d.size && libraries<256;off+=20){
   const auto* p=&mem[d.rva+off];
   uint32_t oft=u32(p),name=u32(p+12),ft=u32(p+16);
   if(!oft&&!name&&!ft)return true;
   std::string n;if(!name||!ft||!str(name,n))return fail("Import name");
   libraryNames.push_back(n); ++libraries;
   uint32_t thunk=oft?oft:ft;
   bool terminated=false;
   for(uint32_t i=0;i<16384;i++){
    uint64_t a=uint64_t(thunk)+4ull*i;
    if(!range(a,4))return fail("Import thunk");
    uint32_t v=u32(&mem[size_t(a)]);if(!v){terminated=true;break;}
    if(!(v&0x80000000u)){std::string symbol;if(!range(v,2)||!str(v+2,symbol))return fail("Import symbol");}
    if(++imports>65536)return fail("Too many imports");
   }
   if(!terminated)return fail("Import limit");
  }
  return fail("Import terminator");
 }
 bool inspectDelay(){
  auto d=dirs[13];if(!d.rva)return true;
  if(d.size<32||!range(d.rva,d.size))return fail("Delay dir");
  for(uint32_t i=0;i+32<=d.size&&delayLibraries<256;i+=32){
   const auto* p=&mem[d.rva+i];uint32_t attrs=u32(p),name=u32(p+4);
   if(!name)return true;
   if(!(attrs&1)){if(name<preferred)return fail("Delay VA");name-=preferred;}
   std::string n;if(!str(name,n))return fail("Delay name");
   ++delayLibraries;
  }
  return fail("Delay terminator");
 }
 bool inspectExport(){
  auto d=dirs[0];if(!d.rva||d.size<40||!range(d.rva,d.size))return fail("Export dir");
  auto* p=&mem[d.rva];uint32_t nf=u32(p+20),nn=u32(p+24),f=u32(p+28),n=u32(p+32),o=u32(p+36);
  if(!nf||!nn||nf>65536||nn>65536||!range(f,4ull*nf)||!range(n,4ull*nn)||!range(o,2ull*nn))return fail("Export table");
  for(uint32_t i=0;i<nn;i++){
   std::string s;if(!str(u32(&mem[n+4*i]),s))return fail("Export name");
   if(s=="VSTPluginMain"||s=="main"){
    uint16_t ord=u16(&mem[o+2*i]);if(ord>=nf)return fail("Export ordinal");
    uint32_t a=u32(&mem[f+4*ord]);if(!a||!range(a,1)||(a>=d.rva&&uint64_t(a)<uint64_t(d.rva)+d.size))return fail("Forwarded export");
    for(auto sec:sections)if(a>=sec.rva&&uint64_t(a)<uint64_t(sec.rva)+sec.size&&(sec.flags&0x20000000u)){vstEntry=a;return true;}
    return fail("Entry not code");
   }
  }
  return fail("No VST export");
 }
 bool load(const uint8_t* file,size_t size){
  if(!bounds(size,0,64)||u16(file)!=0x5a4d)return fail("DOS header");
  uint32_t off=u32(file+60);
  if(!bounds(size,off,24)||u32(file+off)!=0x4550||u16(file+off+4)!=0x14c||!(u16(file+off+22)&0x2000))return fail("Not x86 DLL");
  uint16_t ns=u16(file+off+6),os=u16(file+off+20);
  uint64_t op=uint64_t(off)+24,so=op+os;
  if(ns==0||ns>96||os<96||!bounds(size,op,os)||!bounds(size,so,40ull*ns)||u16(file+op)!=0x10b)return fail("PE32 headers");
  auto* p=file+op;
  entry=u32(p+16);preferred=u32(p+28);alignment=u32(p+32);
  uint32_t imageSize=u32(p+56);headers=u32(p+60);uint32_t dn=u32(p+92);
  if(!imageSize||imageSize>64u*1024*1024||headers>imageSize||!bounds(size,0,headers)||headers<so+40ull*ns||!alignment||!preferred)return fail("Image size");
  if(entry>=imageSize)return fail("Entry RVA");
  for(unsigned i=0;i<std::min(16u,dn);i++){
   if(96+8*i+8>os)return fail("Directory count");
   dirs[i]={u32(p+96+8*i),u32(p+100+8*i)};
   if(i!=4&&dirs[i].size&&!bounds(imageSize,dirs[i].rva,dirs[i].size))return fail("Directory range");
  }
  mem.assign(imageSize,0);std::memcpy(mem.data(),file,headers);
  for(unsigned i=0;i<ns;i++){
   const auto* q=file+so+40*i;
   uint32_t vs=u32(q+8),rva=u32(q+12),rs=u32(q+16),raw=u32(q+20),flags=u32(q+36);
   uint32_t span=std::max(vs,rs);
   if(!span)continue;
   if(rva<headers||!range(rva,span)||(rs&&!bounds(size,raw,rs)))return fail("Section range");
   for(auto s:sections)if(rva<uint64_t(s.rva)+s.size&&s.rva<uint64_t(rva)+span)return fail("Section overlap");
   sections.push_back({rva,span,flags});
   if(rs)std::memcpy(mem.data()+rva,file+raw,rs);
  }
  return inspectExport()&&inspectImports()&&inspectDelay();
 }
 bool relocate(uint32_t target){
  if(target==preferred)return true;
  auto d=dirs[5];if(!d.rva||!range(d.rva,d.size))return fail("No relocations");
  uint32_t delta=target-preferred;
  // Read relocation directory from a private copy so malformed entries cannot change iteration.
  std::vector<uint8_t> table(mem.begin()+d.rva,mem.begin()+d.rva+d.size);
  for(size_t pos=0;pos<table.size();){
   if(!bounds(table.size(),pos,8))return fail("Reloc header");
   uint32_t page=u32(&table[pos]),block=u32(&table[pos+4]);
   if(block<8||(block&1)||!bounds(table.size(),pos,block))return fail("Reloc block");
   for(size_t i=pos+8;i<pos+block;i+=2){
    uint16_t x=u16(&table[i]);unsigned type=x>>12;
    if(type==0)continue;
    uint64_t r=uint64_t(page)+(x&4095);
    if(type!=3||!range(r,4))return fail("Reloc type");
    put32(&mem[size_t(r)],u32(&mem[size_t(r)])+delta);++relocations;
   }
   pos+=block;
  }
  return true;
 }
};
inline bool readDll(const std::string& path,std::vector<uint8_t>& out){
 int fd=open(path.c_str(),O_RDONLY|O_CLOEXEC|O_NOFOLLOW|O_NONBLOCK);
 if(fd<0)return false;
 struct stat st{};bool ok=fstat(fd,&st)==0&&S_ISREG(st.st_mode)&&st.st_size>0&&st.st_size<=64*1024*1024;
 if(ok){out.resize(size_t(st.st_size));size_t p=0;while(p<out.size()){auto n=read(fd,out.data()+p,out.size()-p);if(n<=0){ok=false;break;}p+=size_t(n);}}
 close(fd);if(!ok)out.clear();return ok;
}
}
