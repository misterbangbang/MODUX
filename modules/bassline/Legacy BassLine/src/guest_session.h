#pragma once
#include "pe_loader.h"
#include <unicorn/unicorn.h>
#include <cstdio>
#include <iostream>
#include <map>
#include <array>
#include <cmath>
#include <chrono>
#include <sys/mman.h>
#include <functional>
#include <atomic>
#include "candidates.h"
static constexpr uint16_t cp1252[256]={0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,52,53,54,55,56,57,58,59,60,61,62,63,64,65,66,67,68,69,70,71,72,73,74,75,76,77,78,79,80,81,82,83,84,85,86,87,88,89,90,91,92,93,94,95,96,97,98,99,100,101,102,103,104,105,106,107,108,109,110,111,112,113,114,115,116,117,118,119,120,121,122,123,124,125,126,127,8364,129,8218,402,8222,8230,8224,8225,710,8240,352,8249,338,141,381,143,144,8216,8217,8220,8221,8226,8211,8212,732,8482,353,8250,339,157,382,376,160,161,162,163,164,165,166,167,168,169,170,171,172,173,174,175,176,177,178,179,180,181,182,183,184,185,186,187,188,189,190,191,192,193,194,195,196,197,198,199,200,201,202,203,204,205,206,207,208,209,210,211,212,213,214,215,216,217,218,219,220,221,222,223,224,225,226,227,228,229,230,231,232,233,234,235,236,237,238,239,240,241,242,243,244,245,246,247,248,249,250,251,252,253,254,255};
static constexpr uint16_t cp437[256]={0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,52,53,54,55,56,57,58,59,60,61,62,63,64,65,66,67,68,69,70,71,72,73,74,75,76,77,78,79,80,81,82,83,84,85,86,87,88,89,90,91,92,93,94,95,96,97,98,99,100,101,102,103,104,105,106,107,108,109,110,111,112,113,114,115,116,117,118,119,120,121,122,123,124,125,126,127,199,252,233,226,228,224,229,231,234,235,232,239,238,236,196,197,201,230,198,244,246,242,251,249,255,214,220,162,163,165,8359,402,225,237,243,250,241,209,170,186,191,8976,172,189,188,161,171,187,9617,9618,9619,9474,9508,9569,9570,9558,9557,9571,9553,9559,9565,9564,9563,9488,9492,9524,9516,9500,9472,9532,9566,9567,9562,9556,9577,9574,9568,9552,9580,9575,9576,9572,9573,9561,9560,9554,9555,9579,9578,9496,9484,9608,9604,9612,9616,9600,945,223,915,960,931,963,181,964,934,920,937,948,8734,966,949,8745,8801,177,8805,8804,8992,8993,247,8776,176,8729,183,8730,8319,178,9632,160};
struct CharMap {uint16_t c,flags,lower,upper;};
static constexpr CharMap charMap[]={{0,544,0,0},{1,544,1,1},{2,544,2,2},{3,544,3,3},{4,544,4,4},{5,544,5,5},{6,544,6,6},{7,544,7,7},{8,544,8,8},{9,616,9,9},{10,552,10,10},{11,552,11,11},{12,552,12,12},{13,552,13,13},{14,544,14,14},{15,544,15,15},{16,544,16,16},{17,544,17,17},{18,544,18,18},{19,544,19,19},{20,544,20,20},{21,544,21,21},{22,544,22,22},{23,544,23,23},{24,544,24,24},{25,544,25,25},{26,544,26,26},{27,544,27,27},{28,552,28,28},{29,552,29,29},{30,552,30,30},{31,552,31,31},{32,584,32,32},{33,528,33,33},{34,528,34,34},{35,528,35,35},{36,528,36,36},{37,528,37,37},{38,528,38,38},{39,528,39,39},{40,528,40,40},{41,528,41,41},{42,528,42,42},{43,528,43,43},{44,528,44,44},{45,528,45,45},{46,528,46,46},{47,528,47,47},{48,644,48,48},{49,644,49,49},{50,644,50,50},{51,644,51,51},{52,644,52,52},{53,644,53,53},{54,644,54,54},{55,644,55,55},{56,644,56,56},{57,644,57,57},{58,528,58,58},{59,528,59,59},{60,528,60,60},{61,528,61,61},{62,528,62,62},{63,528,63,63},{64,528,64,64},{65,897,97,65},{66,897,98,66},{67,897,99,67},{68,897,100,68},{69,897,101,69},{70,897,102,70},{71,769,103,71},{72,769,104,72},{73,769,105,73},{74,769,106,74},{75,769,107,75},{76,769,108,76},{77,769,109,77},{78,769,110,78},{79,769,111,79},{80,769,112,80},{81,769,113,81},{82,769,114,82},{83,769,115,83},{84,769,116,84},{85,769,117,85},{86,769,118,86},{87,769,119,87},{88,769,120,88},{89,769,121,89},{90,769,122,90},{91,528,91,91},{92,528,92,92},{93,528,93,93},{94,528,94,94},{95,528,95,95},{96,528,96,96},{97,898,97,65},{98,898,98,66},{99,898,99,67},{100,898,100,68},{101,898,101,69},{102,898,102,70},{103,770,103,71},{104,770,104,72},{105,770,105,73},{106,770,106,74},{107,770,107,75},{108,770,108,76},{109,770,109,77},{110,770,110,78},{111,770,111,79},{112,770,112,80},{113,770,113,81},{114,770,114,82},{115,770,115,83},{116,770,116,84},{117,770,117,85},{118,770,118,86},{119,770,119,87},{120,770,120,88},{121,770,121,89},{122,770,122,90},{123,528,123,123},{124,528,124,124},{125,528,125,125},{126,528,126,126},{127,544,127,127},{129,544,129,129},{141,544,141,141},{143,544,143,143},{144,544,144,144},{157,544,157,157},{160,584,160,160},{161,528,161,161},{162,528,162,162},{163,528,163,163},{164,528,164,164},{165,528,165,165},{166,528,166,166},{167,528,167,167},{168,528,168,168},{169,528,169,169},{170,770,170,170},{171,528,171,171},{172,528,172,172},{173,512,173,173},{174,528,174,174},{175,528,175,175},{176,528,176,176},{177,528,177,177},{178,512,178,178},{179,512,179,179},{180,528,180,180},{181,770,181,924},{182,528,182,182},{183,528,183,183},{184,528,184,184},{185,512,185,185},{186,770,186,186},{187,528,187,187},{188,512,188,188},{189,512,189,189},{190,512,190,190},{191,528,191,191},{192,769,224,192},{193,769,225,193},{194,769,226,194},{195,769,227,195},{196,769,228,196},{197,769,229,197},{198,769,230,198},{199,769,231,199},{200,769,232,200},{201,769,233,201},{202,769,234,202},{203,769,235,203},{204,769,236,204},{205,769,237,205},{206,769,238,206},{207,769,239,207},{208,769,240,208},{209,769,241,209},{210,769,242,210},{211,769,243,211},{212,769,244,212},{213,769,245,213},{214,769,246,214},{215,528,215,215},{216,769,248,216},{217,769,249,217},{218,769,250,218},{219,769,251,219},{220,769,252,220},{221,769,253,221},{222,769,254,222},{223,770,223,223},{224,770,224,192},{225,770,225,193},{226,770,226,194},{227,770,227,195},{228,770,228,196},{229,770,229,197},{230,770,230,198},{231,770,231,199},{232,770,232,200},{233,770,233,201},{234,770,234,202},{235,770,235,203},{236,770,236,204},{237,770,237,205},{238,770,238,206},{239,770,239,207},{240,770,240,208},{241,770,241,209},{242,770,242,210},{243,770,243,211},{244,770,244,212},{245,770,245,213},{246,770,246,214},{247,528,247,247},{248,770,248,216},{249,770,249,217},{250,770,250,218},{251,770,251,219},{252,770,252,220},{253,770,253,221},{254,770,254,222},{255,770,255,376},{338,769,339,338},{339,770,339,338},{352,769,353,352},{353,770,353,352},{376,769,255,376},{381,769,382,381},{382,770,382,381},{402,770,402,401},{710,768,710,710},{732,528,732,732},{915,769,947,915},{920,769,952,920},{931,769,963,931},{934,769,966,934},{937,769,969,937},{945,770,945,913},{948,770,948,916},{949,770,949,917},{960,770,960,928},{963,770,963,931},{964,770,964,932},{966,770,966,934},{8211,528,8211,8211},{8212,528,8212,8212},{8216,528,8216,8216},{8217,528,8217,8217},{8218,528,8218,8218},{8220,528,8220,8220},{8221,528,8221,8221},{8222,528,8222,8222},{8224,528,8224,8224},{8225,528,8225,8225},{8226,528,8226,8226},{8230,528,8230,8230},{8240,528,8240,8240},{8249,528,8249,8249},{8250,528,8250,8250},{8319,770,8319,8319},{8359,528,8359,8359},{8364,528,8364,8364},{8482,528,8482,8482},{8729,528,8729,8729},{8730,528,8730,8730},{8734,528,8734,8734},{8745,528,8745,8745},{8776,528,8776,8776},{8801,528,8801,8801},{8804,528,8804,8804},{8805,528,8805,8805},{8976,528,8976,8976},{8992,528,8992,8992},{8993,528,8993,8993},{9472,528,9472,9472},{9474,528,9474,9474},{9484,528,9484,9484},{9488,528,9488,9488},{9492,528,9492,9492},{9496,528,9496,9496},{9500,528,9500,9500},{9508,528,9508,9508},{9516,528,9516,9516},{9524,528,9524,9524},{9532,528,9532,9532},{9552,528,9552,9552},{9553,528,9553,9553},{9554,528,9554,9554},{9555,528,9555,9555},{9556,528,9556,9556},{9557,528,9557,9557},{9558,528,9558,9558},{9559,528,9559,9559},{9560,528,9560,9560},{9561,528,9561,9561},{9562,528,9562,9562},{9563,528,9563,9563},{9564,528,9564,9564},{9565,528,9565,9565},{9566,528,9566,9566},{9567,528,9567,9567},{9568,528,9568,9568},{9569,528,9569,9569},{9570,528,9570,9570},{9571,528,9571,9571},{9572,528,9572,9572},{9573,528,9573,9573},{9574,528,9574,9574},{9575,528,9575,9575},{9576,528,9576,9576},{9577,528,9577,9577},{9578,528,9578,9578},{9579,528,9579,9579},{9580,528,9580,9580},{9600,528,9600,9600},{9604,528,9604,9604},{9608,528,9608,9608},{9612,528,9612,9612},{9616,528,9616,9616},{9617,528,9617,9617},{9618,528,9618,9618},{9619,528,9619,9619},{9632,528,9632,9632}};
static const CharMap* lookupChar(uint16_t c){for(auto& x:charMap)if(x.c==c)return &x;return nullptr;}
struct Trace{
 std::map<uint32_t,std::string> imports;std::string stopped;
 uint32_t blocksLeft=0;bool limit=false;
 std::chrono::steady_clock::time_point deadline{};
 const std::atomic<bool>* stop=nullptr;
};
static void onBlock(uc_engine* e,uint64_t,uint32_t,void* user){
 auto& t=*static_cast<Trace*>(user);
 if(t.blocksLeft==0||(--t.blocksLeft%1024==0&&((t.stop&&t.stop->load(std::memory_order_relaxed))||std::chrono::steady_clock::now()>t.deadline))){
  t.limit=true;uc_emu_stop(e);
 }
}
static void onCode(uc_engine* e,uint64_t addr,uint32_t,void* user){
 auto& t=*static_cast<Trace*>(user);
 auto it=t.imports.find(uint32_t(addr));if(it!=t.imports.end()){t.stopped=it->second;uc_emu_stop(e);}
}
static bool onMem(uc_engine*,uc_mem_type tp,uint64_t addr,int size,int64_t,void*){
 (void)tp;(void)addr;(void)size;return false;
}
constexpr unsigned kGuestBlock=256;
struct GuestMidi {uint32_t offset=0;uint8_t status=0,data1=0,data2=0;};
struct GuestResult {std::string status="VST not found",detail="No audio";};
struct Guest {
 std::function<bool(uint32_t,const GuestMidi*,unsigned,float*,float*)> process;
 std::function<bool(uint32_t,const float*,const float*,float*,float*)> effect;
 std::function<bool(unsigned,float)> set;
 std::function<bool(unsigned,float&)> get;
 std::function<bool(unsigned,std::string&)> name;
 std::function<bool()> panic;
 std::function<bool(float)> rate;
 unsigned parameterCount=0, inputs=0, outputs=0, flags=0;
};
template<class Callback> GuestResult withGuest(const std::string& path,const Candidate& candidate,Callback callback,const std::atomic<bool>* stop=nullptr){
 GuestResult result;
 try {
 std::vector<uint8_t>b;pe32::Image im;
 if(!pe32::readDll(path,b))return result;
 result.status="VST hash mismatch";
 if(!matchesHash(b.data(),b.size(),candidate.size,candidate.hash))return result;
 result.status="VST PE failed";
 if(!im.load(b.data(),b.size())||!im.relocate(0x30000000)||!im.entry)return result;
 Trace trace;trace.stop=stop;
 const uint32_t base=0x30000000,stub=0x60000000,stack=0x500000,ret=stub+0x10000;
 auto fastApi=[&](const std::string& symbol,uint32_t addr){if(symbol=="KERNEL32.dll!TlsGetValue")return stub+0x11600;if(symbol=="KERNEL32.dll!GetLastError")return stub+0x11636;if(symbol=="KERNEL32.dll!SetLastError")return stub+0x1163c;return addr;};
 auto d=im.dirs[1];
 for(uint32_t off=0;off+20<=d.size;off+=20){
  auto* p=&im.mem[d.rva+off];uint32_t orig=pe32::u32(p),name=pe32::u32(p+12),ft=pe32::u32(p+16);
  if(!name&&!ft&&!orig)break;
  std::string lib;im.str(name,lib);
  std::string lowerLib=lib;for(char& c:lowerLib)if(c>='A'&&c<='Z')c=char(c+32);
  if(lowerLib=="kernel32.dll")lib="KERNEL32.dll";else if(lowerLib=="msvcrt.dll")lib="MSVCRT.dll";else if(lowerLib=="ole32.dll")lib="ole32.dll";else if(lowerLib=="user32.dll")lib="USER32.dll";else if(lowerLib=="gdi32.dll")lib="GDI32.dll";else if(lowerLib=="shell32.dll")lib="SHELL32.dll";
  for(unsigned i=0;i<16384;++i){uint64_t ia=uint64_t(orig?orig:ft)+4ull*i,oa=uint64_t(ft)+4ull*i;
   if(!im.range(ia,4)||!im.range(oa,4)||trace.imports.size()>=4080)return result;
   uint32_t v=pe32::u32(&im.mem[size_t(ia)]);if(!v)break;
   std::string symbol;if(v&0x80000000u)symbol="#"+std::to_string(v&65535);else im.str(v+2,symbol);
   uint32_t addr=stub+uint32_t(trace.imports.size())*16; trace.imports[addr]=lib+"!"+symbol;
   if(lib=="MSVCRT.dll"&&symbol=="_CIpow")addr=stub+0x11200;
   else if(lib=="MSVCRT.dll"&&symbol=="_CIfmod")addr=stub+0x11300;
   else if(lib=="MSVCRT.dll"&&symbol=="floor")addr=stub+0x11400;
   else if(lib=="MSVCRT.dll"&&symbol=="_ftol")addr=stub+0x11100;
   pe32::put32(&im.mem[ft+i*4],fastApi(lib+"!"+symbol,addr));
  }
 }
 result.status="JIT not permitted";
 constexpr size_t cacheSize=4u<<20;
 void* check=mmap(nullptr,cacheSize,PROT_READ|PROT_WRITE|PROT_EXEC,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
 if(check==MAP_FAILED)return result;munmap(check,cacheSize);
 result.status="CPU init failed";
 uc_engine* e=nullptr; if(uc_open(UC_ARCH_X86,UC_MODE_32,&e)!=UC_ERR_OK)return result;
 struct Cleanup{uc_engine* e;~Cleanup(){uc_close(e);}} closer{e};
 auto ck=[&](uc_err r){if(r!=UC_ERR_OK){result.detail=uc_strerror(r);throw int(r);}};
 ck(uc_ctl_set_tcg_buffer_size(e,uint32_t(cacheSize)));
 ck(uc_mem_map(e,base,(im.mem.size()+4095)&~4095,UC_PROT_READ|UC_PROT_WRITE));
 ck(uc_mem_write(e,base,im.mem.data(),im.mem.size()));
 ck(uc_mem_protect(e,base,(im.mem.size()+4095)&~4095,UC_PROT_READ));
 for(auto s:im.sections){unsigned p=UC_PROT_READ;if(s.flags&0x80000000)p|=UC_PROT_WRITE;if(s.flags&0x20000000)p|=UC_PROT_EXEC;if((p&UC_PROT_WRITE)&&(p&UC_PROT_EXEC))return result;ck(uc_mem_protect(e,base+s.rva,(s.size+4095)&~4095,p));}
 ck(uc_mem_map(e,stub,0x20000,UC_PROT_READ|UC_PROT_WRITE));
 std::vector<uint8_t> trap(0x20000,0xcc);// _initterm: execute the real non-null CRT initializer pointers in guest address space.
 const uint8_t initcode[]={0x56,0x57,0x8b,0x74,0x24,0x0c,0x8b,0x7c,0x24,0x10,0x39,0xfe,0x73,0x09,0xad,0x85,0xc0,0x74,0x02,0xff,0xd0,0xeb,0xf3,0x5f,0x5e,0xc3};
 std::memcpy(trap.data()+0x11000,initcode,sizeof initcode);
 const uint8_t ftol[]={131,236,16,217,60,36,102,139,4,36,102,13,0,12,102,137,68,36,2,217,108,36,2,223,124,36,4,217,44,36,139,68,36,4,139,84,36,8,131,196,16,195};std::memcpy(trap.data()+0x11100,ftol,sizeof ftol);const uint8_t mathcode[]={217,201,217,241,217,192,217,252,217,201,216,225,217,240,217,232,222,193,217,253,221,217,195,233,228,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,141,116,38,0,217,201,217,248,223,224,102,169,0,4,117,246,221,217,195,233,236,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,46,141,180,38,0,0,0,0,141,116,38,0,221,68,36,4,131,236,4,217,60,36,102,139,4,36,102,37,255,243,102,13,0,4,102,137,68,36,2,217,108,36,2,217,252,217,44,36,131,196,4,195};std::memcpy(trap.data()+0x11200,mathcode,sizeof mathcode);// x86 cdecl wrapper returning an ST0 float via a guest memory cell.
 const uint8_t getFloat[]={0x8b,0x44,0x24,0x04,0xff,0x74,0x24,0x0c,0xff,0x74,0x24,0x0c,0xff,0xd0,0x83,0xc4,0x08,0xd9,0x1d,0x00,0x30,0x90,0x00,0xc3};
 std::memcpy(trap.data()+0x11500,getFloat,sizeof getFloat);
 const uint8_t fastCode[]={139,68,36,4,131,248,64,115,30,131,60,133,0,17,129,0,0,116,20,139,4,133,0,16,129,0,199,5,52,0,129,0,0,0,0,0,194,4,0,49,192,199,5,52,0,129,0,87,0,0,0,194,4,0,161,52,0,129,0,195,139,68,36,4,163,52,0,129,0,194,4,0};std::memcpy(trap.data()+0x11600,fastCode,sizeof fastCode);
 ck(uc_mem_write(e,stub,trap.data(),trap.size()));ck(uc_mem_protect(e,stub,0x20000,UC_PROT_READ|UC_PROT_EXEC));
 ck(uc_mem_map(e,stack,0x10000,UC_PROT_READ|UC_PROT_WRITE));
 // Windows-style FS segment with a synthetic thread environment block.
 const uint32_t gdt=0x800000,teb=0x810000;
 ck(uc_mem_map(e,gdt,0x20000,UC_PROT_READ|UC_PROT_WRITE));
 uint64_t desc=0x00cf93000000ffffULL; // flat writable 32-bit segment
 auto make_desc=[](uint32_t bs){return uint64_t(0xffff)|(uint64_t(bs&0xffffff)<<16)|(uint64_t(0x93)<<40)|(uint64_t(0xcf)<<48)|(uint64_t(bs>>24)<<56);};
 uint64_t entries[4]={0,0x00cf9b000000ffffULL,desc,make_desc(teb)};
 ck(uc_mem_write(e,gdt,entries,sizeof entries));
 uc_x86_mmr gdtr{};gdtr.base=gdt;gdtr.limit=sizeof(entries)-1;ck(uc_reg_write(e,UC_X86_REG_GDTR,&gdtr));
 uint32_t seg=0x10,cs=8,fs=0x18;ck(uc_reg_write(e,UC_X86_REG_DS,&seg));ck(uc_reg_write(e,UC_X86_REG_ES,&seg));ck(uc_reg_write(e,UC_X86_REG_SS,&seg));ck(uc_reg_write(e,UC_X86_REG_CS,&cs));ck(uc_reg_write(e,UC_X86_REG_FS,&fs));uint32_t cw0=0x37f;ck(uc_reg_write(e,UC_X86_REG_FPCW,&cw0));
 uint32_t seh=0xffffffff,top=stack+0x10000;ck(uc_mem_write(e,teb,&seh,4));ck(uc_mem_write(e,teb+4,&top,4));ck(uc_mem_write(e,teb+8,&stack,4));ck(uc_mem_write(e,teb+0x18,&teb,4));
 uint32_t args[]={ret,base,1,0},sp=top-64;ck(uc_mem_write(e,sp,args,sizeof args));ck(uc_reg_write(e,UC_X86_REG_ESP,&sp));
 uc_hook h1,h2,h3;ck(uc_hook_add(e,&h1,UC_HOOK_CODE,(void*)onCode,&trace,stub,stub+0xffff));ck(uc_hook_add(e,&h2,UC_HOOK_MEM_INVALID,(void*)onMem,nullptr,1,0));ck(uc_hook_add(e,&h3,UC_HOOK_BLOCK,(void*)onBlock,&trace,1,0));
 const uint32_t heap=0x1000000,heapTop=heap+0x4000000;
 ck(uc_mem_map(e,heap,0x4000000,UC_PROT_READ|UC_PROT_WRITE));
 const char cmd[]="C:\\MODUX\\modux.exe";ck(uc_mem_write(e,heap,cmd,sizeof(cmd)));
 const uint16_t envW[]={ 'P','A','T','H','=','C',':','\\','M','O','D','U','X',0,0 };ck(uc_mem_write(e,heap+256,envW,sizeof envW));
 uint32_t bump=heap+4096;std::map<uint32_t,uint32_t> allocations;
 std::map<uint32_t,uint32_t> globals;
 std::vector<uint16_t> cmdW;for(char c:cmd)cmdW.push_back(uint8_t(c));ck(uc_mem_write(e,heap+512,cmdW.data(),cmdW.size()*2));
 std::map<std::string,uint32_t> modules;std::map<uint32_t,std::string> modnames;
 auto lower=[](std::string v){for(char& c:v)if(c>='A'&&c<='Z')c=char(c+32);return v;};
 for(auto& kv:trace.imports){auto lib=lower(kv.second.substr(0,kv.second.find('!')));if(!modules.count(lib)){uint32_t h=0x42000000+uint32_t(modules.size())*0x10000;modules[lib]=h;modnames[h]=lib;}}
 auto gueststr=[&](uint32_t a,std::string& n){n.clear();for(int i=0;i<256;i++){char c;if(uc_mem_read(e,a+i,&c,1)!=UC_ERR_OK)return false;if(!c)return true;n+=c;}return false;};
 std::vector<std::pair<uint32_t,uint32_t>> committed;
 auto writable=[&](uint32_t a,size_t n){
  if(uint64_t(a)+n>0x100000000ull)return false;
  if(a>=stack&&uint64_t(a)+n<=top)return true;
  if(a>=heap&&uint64_t(a)+n<=heapTop)return true;
  for(auto& it:committed)if(a>=it.first&&uint64_t(a)+n<=uint64_t(it.first)+it.second)return true;
  for(auto sec:im.sections)if((sec.flags&0x80000000u)&&a>=base+sec.rva&&uint64_t(a)+n<=uint64_t(base)+sec.rva+sec.size)return true;
  return false;
 };
 uint32_t virtualNext=0x18000000;
 std::map<uint32_t,uint32_t> vm;
 uint32_t lastError=0,exceptionFilter=0;
 std::map<uint32_t,uint32_t> locks;
 std::map<std::string,uint32_t> atoms;uint32_t atomNext=0xc000;std::map<uint32_t,uint32_t> tls;uint32_t tlsNext=0;
 uint32_t randState=1;const uint32_t host=stub+0xff00;trace.imports[host]="HOST";
 float currentRate=44100.f;
 bool initializing=true,maintenance=false;
 const auto startupDeadline=std::chrono::steady_clock::now()+std::chrono::seconds(12);
 auto run=[&](uint32_t fn,std::initializer_list<uint32_t> vals,uint32_t& val){
 uint32_t words[20]={ret};std::copy(vals.begin(),vals.end(),words+1);
 uint32_t sp=top-128;ck(uc_mem_write(e,sp,words,4*(vals.size()+1)));ck(uc_reg_write(e,UC_X86_REG_ESP,&sp));
 uint32_t ip=fn;
 const auto deadline=initializing?startupDeadline:std::chrono::steady_clock::now()+std::chrono::milliseconds(maintenance?2000:100);
 int calls=0;for(;calls<((initializing||maintenance)?65536:8192);calls++){
  if((stop&&stop->load(std::memory_order_relaxed))||std::chrono::steady_clock::now()>deadline){result.detail="Time/call budget";return false;}
  // Block-level guard avoids the overhead of a per-instruction hook and per-call timer thread.
  trace.stopped.clear();trace.blocksLeft=(initializing||maintenance)?4000000:250000;trace.limit=false;trace.deadline=deadline;
  auto err=uc_emu_start(e,ip,ret,0,0);ck(uc_reg_read(e,UC_X86_REG_EIP,&ip));
  if(trace.limit){result.detail="Guest block/time limit";return false;}
  if(err!=UC_ERR_OK){result.detail=uc_strerror(err);return false;}
  if(trace.stopped.empty()) {ck(uc_reg_read(e,UC_X86_REG_EAX,&val));if(ip!=ret){result.detail="Instruction limit";return false;}return true;}
  result.detail=trace.stopped;ck(uc_mem_read(e,teb+0x34,&lastError,4));
  uint32_t sp=0,args[9]={},eax=0;ck(uc_reg_read(e,UC_X86_REG_ESP,&sp));
  if(sp<stack||uint64_t(sp)+sizeof(args)>top||uc_mem_read(e,sp,args,sizeof(args))!=UC_ERR_OK)break;
  unsigned pop=0;
  if(trace.stopped=="HOST"){
   if(args[2]==1)eax=2400;
   else if(args[2]==16)eax=uint32_t(currentRate);
   else if(args[2]==17)eax=256;
   else if(args[2]==2)eax=0;else if(args[2]==6)eax=1;
   pop=0;
  }else if(trace.stopped=="ole32.dll!OleInitialize"){if(args[1])break;eax=0;pop=4;
  }else if(trace.stopped=="USER32.dll!GetKeyboardType"){eax=args[1]==0?4:args[1]==2?12:0;pop=4;
  }else if(trace.stopped=="KERNEL32.dll!FindAtomA"||trace.stopped=="KERNEL32.dll!AddAtomA"){std::string atom;if(!gueststr(args[1],atom))break;auto it=std::find_if(atoms.begin(),atoms.end(),[&](const auto& pair){return lower(pair.first)==lower(atom);});if(it!=atoms.end())eax=it->second;else if(trace.stopped=="KERNEL32.dll!AddAtomA"&&atomNext<=0xffff){eax=atomNext++;atoms[atom]=eax;}else lastError=2;pop=4;
  }else if(trace.stopped=="KERNEL32.dll!GetAtomNameA"){for(auto& it:atoms)if(it.second==args[1]&&args[3]&&writable(args[2],std::min<size_t>(it.first.size()+1,args[3]))){auto n=std::min<size_t>(it.first.size(),args[3]-1);std::string value=it.first.substr(0,n);ck(uc_mem_write(e,args[2],value.c_str(),n+1));eax=n;break;}if(!eax)lastError=6;pop=12;
  }else if(trace.stopped=="SHELL32.dll!SHGetFolderPathA"){
   const char vpath[]="C:\\MODUX\\AppData";if(!writable(args[5],sizeof(vpath)))break;ck(uc_mem_write(e,args[5],vpath,sizeof(vpath)));eax=0;pop=20;
  }else if(trace.stopped=="USER32.dll!GetSystemMetrics"){switch(args[1]){case 0:eax=1280;break;case 1:eax=720;break;case 2:case 3:eax=16;break;case 4:eax=20;break;case 5:case 6:eax=1;break;case 15:eax=20;break;case 16:eax=1280;break;case 17:eax=720;break;default:eax=0;break;}pop=4;
  }else if(trace.stopped=="KERNEL32.dll!GetTickCount"){eax=1000;pop=0;
  }else if(trace.stopped=="MSVCRT.dll!rand"){randState=randState*214013u+2531011u;eax=(randState>>16)&32767;pop=0;
  }else if(trace.stopped=="USER32.dll!LoadBitmapA"||trace.stopped=="USER32.dll!LoadBitmapW"){lastError=1814;eax=0;pop=8;
  }else if(trace.stopped=="GDI32.dll!GetObjectA"||trace.stopped=="GDI32.dll!GetObjectW"){if(args[1])break;eax=0;pop=12;
  }else if(trace.stopped=="GDI32.dll!DeleteObject"){if(args[1])break;eax=0;pop=4;
  }else if(trace.stopped=="KERNEL32.dll!GetVersionExA"){
   uint32_t n=0;if(uc_mem_read(e,args[1],&n,4)!=UC_ERR_OK||(n!=148&&n!=156)){std::cerr<<"VERSION SIZE "<<n<<"\n";break;}
   bool writable=args[1]>=stack&&uint64_t(args[1])+n<=top;
   for(auto sec:im.sections)if((sec.flags&0x80000000u)&&args[1]>=base+sec.rva&&uint64_t(args[1])+n<=uint64_t(base)+sec.rva+sec.size)writable=true;
   if(!writable && !(args[1]>=heap&&uint64_t(args[1])+n<=heapTop))break;
   std::array<uint8_t,156> info{};pe32::put32(info.data(),n);pe32::put32(info.data()+4,5);pe32::put32(info.data()+8,1);pe32::put32(info.data()+12,2600);pe32::put32(info.data()+16,2);
   std::memcpy(info.data()+20,"Service Pack 3",15);
   if(n==156){info[148]=3;info[154]=1;}
   if(uc_mem_write(e,args[1],info.data(),n)!=UC_ERR_OK)break;
   eax=1;pop=4;
  }else if(trace.stopped=="KERNEL32.dll!GetVersion"){eax=0x0a280105;pop=0;}
  else if(trace.stopped=="KERNEL32.dll!GetCurrentThreadId"||trace.stopped=="KERNEL32.dll!GetCurrentProcessId"){eax=1;pop=0;}
  else if(trace.stopped=="KERNEL32.dll!HeapCreate"){eax=0x40000001;pop=12;}
  else if(trace.stopped=="KERNEL32.dll!GetProcessHeap"){eax=0x40000001;pop=0;}
  else if(trace.stopped=="KERNEL32.dll!HeapAlloc"){
   if(args[1]!=0x40000001||args[3]>0x4000000){std::cerr<<"HEAP "<<std::hex<<args[1]<<" flags "<<args[2]<<" size "<<args[3]<<std::dec<<"\n";break;}
   uint32_t n=std::max(1u,args[3]);if(uint64_t(bump)+n<=heapTop){eax=bump;allocations[bump]=n;bump=(bump+n+15)&~15u;}pop=12;
  }else if((trace.stopped=="KERNEL32.dll!GlobalAlloc"||trace.stopped=="KERNEL32.dll!LocalAlloc")){
   if(args[1]&~0x42u||args[2]>0x4000000)break;
   uint32_t n=std::max(1u,args[2]);if(uint64_t(bump)+n<=heapTop){eax=bump;globals[eax]=n;bump=(bump+n+15)&~15u;}pop=8;
  }else if((trace.stopped=="KERNEL32.dll!GlobalLock"||trace.stopped=="KERNEL32.dll!LocalLock")){
   if(globals.count(args[1]))eax=args[1];pop=4;
  }else if((trace.stopped=="KERNEL32.dll!GlobalUnlock"||trace.stopped=="KERNEL32.dll!LocalUnlock")){if(!globals.count(args[1]))break;eax=0;lastError=0;pop=4;
  }else if(trace.stopped=="KERNEL32.dll!GlobalSize"){auto it=globals.find(args[1]);if(it!=globals.end())eax=it->second;pop=4;
  }else if((trace.stopped=="KERNEL32.dll!GlobalFree"||trace.stopped=="KERNEL32.dll!LocalFree")){eax=globals.erase(args[1])?0:args[1];pop=4;
  }else if(trace.stopped=="KERNEL32.dll!HeapFree"){
   if(args[1]!=0x40000001)break;eax=allocations.erase(args[3])?1:0;pop=12;
  }else if(trace.stopped=="KERNEL32.dll!HeapSize"){
   if(args[1]!=0x40000001)break;auto it=allocations.find(args[3]);eax=it==allocations.end()?0xffffffffu:it->second;pop=12;
  }else if(trace.stopped=="KERNEL32.dll!GetLastError"){eax=lastError;pop=0;}
  else if(trace.stopped=="KERNEL32.dll!SetLastError"){lastError=args[1];pop=4;}
  else if(trace.stopped=="KERNEL32.dll!TlsAlloc"){if(tlsNext>=64){eax=0xffffffffu;}else{eax=tlsNext++;tls[eax]=0;uint32_t flag=1;ck(uc_mem_write(e,teb+0x1100+eax*4,&flag,4));}pop=0;}
  else if(trace.stopped=="KERNEL32.dll!TlsSetValue"){auto it=tls.find(args[1]);if(it!=tls.end()){it->second=args[2];ck(uc_mem_write(e,teb+0x1000+args[1]*4,&args[2],4));eax=1;}pop=8;}
  else if(trace.stopped=="KERNEL32.dll!TlsGetValue"){auto it=tls.find(args[1]);if(it!=tls.end()){eax=it->second;lastError=0;}else lastError=87;pop=4;}
  else if(trace.stopped=="KERNEL32.dll!TlsFree"){eax=tls.erase(args[1])?1:0;if(eax){uint32_t zero=0;ck(uc_mem_write(e,teb+0x1100+args[1]*4,&zero,4));ck(uc_mem_write(e,teb+0x1000+args[1]*4,&zero,4));}pop=4;}
  else if(trace.stopped=="KERNEL32.dll!GetCommandLineA"){eax=heap;pop=0;}
  else if(trace.stopped=="KERNEL32.dll!GetCommandLineW"){eax=heap+512;pop=0;}
  else if(trace.stopped=="KERNEL32.dll!GetEnvironmentStringsW"){eax=heap+256;pop=0;}
  else if(trace.stopped=="KERNEL32.dll!FreeEnvironmentStringsW"){eax=args[1]==heap+256?1:0;pop=4;}
  else if(trace.stopped=="KERNEL32.dll!WideCharToMultiByte"){
   if(args[1]!=0&&args[1]!=1252&&args[1]!=65001)break;
   int32_t count=int32_t(args[4]);if(count<-1||count==0||count>16384)break;
   std::vector<uint8_t> result;
   bool ended=false,usedDefault=false;uint8_t defaultChar='?';
   if(args[7]&&uc_mem_read(e,args[7],&defaultChar,1)!=UC_ERR_OK)break;
   for(int i=0;i<(count<0?16384:count);++i){
    uint16_t ch=0;if(uc_mem_read(e,uint64_t(args[3])+2ull*i,&ch,2)!=UC_ERR_OK)break;
    if(args[1]==65001&&ch>127)break;
    unsigned encoded=256;for(unsigned j=0;j<256;j++)if(cp1252[j]==ch){encoded=j;break;}
    if(encoded==256){encoded=defaultChar;usedDefault=true;}result.push_back(uint8_t(encoded));if(count<0&&ch==0){ended=true;break;}
   }
   if((count<0&&!ended)||(count>0&&result.size()!=unsigned(count)))break;
   if(args[6]){
    if(args[6]<result.size())break;
    if(!writable(args[5],result.size())||uc_mem_write(e,args[5],result.data(),result.size())!=UC_ERR_OK)break;
   }
   if(args[8]){uint32_t used=usedDefault;if(!writable(args[8],4))break;ck(uc_mem_write(e,args[8],&used,4));}
   eax=uint32_t(result.size());pop=32;
  }
  else if(trace.stopped=="KERNEL32.dll!GetStringTypeW"){
   if(args[1]!=1)break;
   int32_t count=int32_t(args[3]);if(count<-1||count==0||count>16384)break;
   std::vector<uint16_t> flags;bool ended=false;
   for(int i=0;i<(count<0?16384:count);++i){
    uint16_t c=0;if(uc_mem_read(e,uint64_t(args[2])+2ull*i,&c,2)!=UC_ERR_OK)break;
    auto* mapped=lookupChar(c);if(!mapped)break;uint16_t f=mapped->flags;
    flags.push_back(f);if(count<0&&c==0){ended=true;break;}
   }
   if((count<0&&!ended)||(count>0&&flags.size()!=unsigned(count))||!writable(args[4],flags.size()*2))break;
   ck(uc_mem_write(e,args[4],flags.data(),flags.size()*2));eax=1;pop=16;
  }else if(trace.stopped=="KERNEL32.dll!MultiByteToWideChar"){
   if(args[1]!=0&&args[1]!=1252&&args[1]!=65001&&args[1]!=437)break;
   int32_t count=int32_t(args[4]);if(count<-1||count==0||count>16384)break;
   std::vector<uint16_t> out;bool ended=false;
   for(int i=0;i<(count<0?16384:count);i++){
    uint8_t c=0;if(uc_mem_read(e,uint64_t(args[3])+i,&c,1)!=UC_ERR_OK)break;
    // CP1252 0x80..0x9f requires a different mapping; reject rather than fake.
    if(args[1]==65001&&c>=128)break;out.push_back(args[1]==437?cp437[c]:cp1252[c]);if(count<0&&!c){ended=true;break;}
   }
   if((count<0&&!ended)||(count>0&&out.size()!=unsigned(count)))break;
   if(args[6]){if(args[6]<out.size()||!writable(args[5],out.size()*2))break;ck(uc_mem_write(e,args[5],out.data(),out.size()*2));}
   eax=uint32_t(out.size());pop=24;
  }else if(trace.stopped=="KERNEL32.dll!LCMapStringW"){
   if(args[2]!=0x100&&args[2]!=0x200)break;
   int32_t count=int32_t(args[4]);if(count<-1||!count||count>16384)break;
   std::vector<uint16_t> out;bool ended=false;
   for(int i=0;i<(count<0?16384:count);++i){
    uint16_t c=0;if(uc_mem_read(e,uint64_t(args[3])+2ull*i,&c,2)!=UC_ERR_OK)break;
    auto* m=lookupChar(c);if(!m)break;out.push_back(args[2]==0x100?m->lower:m->upper);
    if(count<0&&!c){ended=true;break;}
   }
   if((count<0&&!ended)||(count>0&&out.size()!=unsigned(count)))break;
   if(args[6]){if(args[6]<out.size()||!writable(args[5],out.size()*2))break;ck(uc_mem_write(e,args[5],out.data(),out.size()*2));}
   eax=uint32_t(out.size());pop=24;
  }else if(trace.stopped=="KERNEL32.dll!QueryPerformanceCounter"||trace.stopped=="KERNEL32.dll!QueryPerformanceFrequency"){
   if(!writable(args[1],8))break;
   uint64_t value=trace.stopped=="KERNEL32.dll!QueryPerformanceFrequency"?1000000ull:uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
   ck(uc_mem_write(e,args[1],&value,8));eax=1;pop=4;
  }else if(trace.stopped=="advapi32.dll!RegOpenKeyExA"||trace.stopped=="ADVAPI32.dll!RegOpenKeyExA"){
   if(!writable(args[5],4))break;uint32_t zero=0;ck(uc_mem_write(e,args[5],&zero,4));eax=2;pop=20;
  }else if(trace.stopped=="KERNEL32.dll!GetSystemTimeAsFileTime"){
   uint64_t ticks=132223104000000000ull;if(!writable(args[1],8))break;ck(uc_mem_write(e,args[1],&ticks,8));pop=4;
  }else if(trace.stopped=="KERNEL32.dll!GetModuleFileNameA"||trace.stopped=="KERNEL32.dll!GetModuleFileNameW"){
   std::string name=args[1]==base?"C:\\MODUX\\instrument.dll":args[1]==0?"C:\\MODUX\\modux.exe":"";
   if(name.empty()||!args[3]||args[3]>32768)break;
   bool wide=trace.stopped.back()=='W';unsigned count=std::min<unsigned>(args[3],name.size()+1);
   if(!writable(args[2],count*(wide?2:1)))break;
   if(wide){std::vector<uint16_t> v;for(char c:name)v.push_back(uint8_t(c));v.push_back(0);ck(uc_mem_write(e,args[2],v.data(),count*2));}
   else ck(uc_mem_write(e,args[2],name.c_str(),count));
   eax=std::min<unsigned>(args[3],name.size());pop=12;
  }else if(trace.stopped=="KERNEL32.dll!VirtualAlloc"){
   // Guest-only anonymous memory. No native Windows or Linux mapping forwarded.
   if(!args[2]||args[2]>32u*1024*1024||(args[3]&~0x3000u)||!(args[3]&0x3000)||args[4]!=4)break;
   uint32_t bytes=(args[2]+4095)&~4095u;
   if(args[1]){
    bool reserved=false;for(auto& it:vm)if(args[1]>=it.first&&uint64_t(args[1])+bytes<=uint64_t(it.first)+it.second)reserved=true;
    if(!reserved||args[3]!=0x1000||args[1]%4096)break;
    ck(uc_mem_protect(e,args[1],bytes,UC_PROT_READ|UC_PROT_WRITE));eax=args[1];committed.emplace_back(eax,bytes);
   }else{
    if(uint64_t(virtualNext)+bytes>0x20000000)break;
    if(uc_mem_map(e,virtualNext,bytes,(args[3]&0x1000)?UC_PROT_READ|UC_PROT_WRITE:UC_PROT_NONE)!=UC_ERR_OK)break;
    eax=virtualNext;vm[eax]=bytes;virtualNext+=bytes;if(args[3]&0x1000)committed.emplace_back(eax,bytes);
   }
   pop=16;
  }else if(trace.stopped=="KERNEL32.dll!VirtualFree"){
   auto it=vm.find(args[1]);if(it==vm.end()||args[2]||args[3]!=0x8000)break;
   ck(uc_mem_unmap(e,it->first,it->second));committed.erase(std::remove_if(committed.begin(),committed.end(),[&](auto& x){return x.first>=it->first&&uint64_t(x.first)<uint64_t(it->first)+it->second;}),committed.end());vm.erase(it);eax=1;pop=12;
  }
  else if(trace.stopped=="KERNEL32.dll!IsProcessorFeaturePresent"){eax=(args[1]==6||args[1]==10)?1:0;pop=4;}
  else if(trace.stopped=="KERNEL32.dll!IsDebuggerPresent"){eax=0;pop=0;}
  else if(trace.stopped=="KERNEL32.dll!EncodePointer"||trace.stopped=="KERNEL32.dll!DecodePointer"){eax=args[1]^0x83a7be51u;pop=4;}
  else if(trace.stopped=="KERNEL32.dll!InitializeSListHead"){if(!writable(args[1],8))break;uint64_t zero=0;ck(uc_mem_write(e,args[1],&zero,8));pop=4;}
  else if(trace.stopped=="KERNEL32.dll!GetThreadLocale"||trace.stopped=="KERNEL32.dll!GetUserDefaultLCID"||trace.stopped=="KERNEL32.dll!GetSystemDefaultLCID"){eax=0x0409;pop=0;}
  else if(trace.stopped=="KERNEL32.dll!LoadLibraryExW"||trace.stopped=="KERNEL32.dll!LoadLibraryExA"||trace.stopped=="KERNEL32.dll!LoadLibraryW"||trace.stopped=="KERNEL32.dll!LoadLibraryA"){
   std::string n;
   if(trace.stopped.back()=='W'){bool ended=false;for(unsigned i=0;i<256;i++){uint16_t ch=0;if(uc_mem_read(e,uint64_t(args[1])+i*2ull,&ch,2)!=UC_ERR_OK||ch>127)break;if(!ch){ended=true;break;}n+=char(ch);}if(!ended)break;}
   else if(!gueststr(args[1],n))break;
   n=lower(n);auto it=modules.find(n);eax=it==modules.end()?0:it->second;if(!eax)lastError=126;
   pop=(trace.stopped=="KERNEL32.dll!LoadLibraryExW"||trace.stopped=="KERNEL32.dll!LoadLibraryExA")?12:4;
  }
  else if(trace.stopped=="KERNEL32.dll!lstrcpyA"){std::string text;if(!gueststr(args[2],text)||!writable(args[1],text.size()+1))break;ck(uc_mem_write(e,args[1],text.c_str(),text.size()+1));eax=args[1];pop=8;}
  else if(trace.stopped=="KERNEL32.dll!lstrlenA"){std::string text;if(!gueststr(args[1],text))break;eax=uint32_t(text.size());pop=4;}
  else if(trace.stopped=="KERNEL32.dll!SetUnhandledExceptionFilter"){eax=exceptionFilter;exceptionFilter=args[1];pop=4;}
  else if(trace.stopped=="KERNEL32.dll!InterlockedIncrement"||trace.stopped=="KERNEL32.dll!InterlockedDecrement"||trace.stopped=="KERNEL32.dll!InterlockedExchange"||trace.stopped=="KERNEL32.dll!InterlockedCompareExchange"){
   if(!writable(args[1],4))break;uint32_t old=0;ck(uc_mem_read(e,args[1],&old,4));uint32_t value=old;
   if(trace.stopped=="KERNEL32.dll!InterlockedIncrement"){value=old+1;eax=value;pop=4;}
   else if(trace.stopped=="KERNEL32.dll!InterlockedDecrement"){value=old-1;eax=value;pop=4;}
   else if(trace.stopped=="KERNEL32.dll!InterlockedExchange"){value=args[2];eax=old;pop=8;}
   else {if(old==args[3])value=args[2];eax=old;pop=12;}
   ck(uc_mem_write(e,args[1],&value,4));
  }else if(trace.stopped=="KERNEL32.dll!GetLocaleInfoA"){
   if(args[1]!=0x0409&&args[1]!=0x0400&&args[1]!=0x0800)break;
   std::string v;switch(args[2]){
    case 1:v="0409";break;case 2:v="English (United States)";break;case 3:v="ENU";break;case 4:v="English";break;
    case 5:v="1";break;case 6:v="United States";break;case 7:v="USA";break;case 8:v="United States";break;
    case 0x0e:v=".";break;case 0x0f:v=",";break;case 0x10:v="3;0";break;case 0x14:v="$";break;
    case 0x1d:v="/";break;case 0x1e:v=":";break;case 0x1f:v="M/d/yyyy";break;case 0x20:v="dddd, MMMM d, yyyy";break;
    case 0x28:v="AM";break;case 0x29:v="PM";break;case 0x1003:v="1252";break;default:break;
   }
   if(v.empty())break;unsigned size=v.size()+1;if(args[4]){if(args[4]<size||!writable(args[3],size))break;ck(uc_mem_write(e,args[3],v.c_str(),size));}eax=size;pop=16;
  }else if(trace.stopped=="KERNEL32.dll!GetStartupInfoA"||trace.stopped=="KERNEL32.dll!GetStartupInfoW"){
   std::array<uint8_t,68> info{};pe32::put32(info.data(),68);
   bool writable=args[1]>=stack&&uint64_t(args[1])+info.size()<=top;
   for(auto sec:im.sections)if((sec.flags&0x80000000u)&&args[1]>=base+sec.rva&&uint64_t(args[1])+info.size()<=uint64_t(base)+sec.rva+sec.size)writable=true;
   for(auto& a:allocations)if(args[1]>=a.first&&uint64_t(args[1])+info.size()<=uint64_t(a.first)+a.second)writable=true;
   if(!writable||uc_mem_write(e,args[1],info.data(),info.size())!=UC_ERR_OK)break;
   pop=4;
  }else if(trace.stopped=="KERNEL32.dll!GetStdHandle"){eax=0xffffffffu;pop=4;}
  else if(trace.stopped=="KERNEL32.dll!GetFileType"){if(args[1]!=0xffffffffu&&args[1]!=0)break;eax=0;pop=4;}
  else if(trace.stopped=="KERNEL32.dll!SetHandleCount"){eax=args[1];pop=4;}
  else if(trace.stopped=="KERNEL32.dll!IsValidCodePage"){eax=(args[1]==1252||args[1]==437||args[1]==65001);pop=4;}
  else if(trace.stopped=="KERNEL32.dll!GetACP"){eax=1252;pop=0;}
  else if(trace.stopped=="KERNEL32.dll!GetOEMCP"){eax=437;pop=0;}
  else if(trace.stopped=="KERNEL32.dll!GetCPInfo"){
   if(args[1]!=0&&args[1]!=1&&args[1]!=1252&&args[1]!=437)break;
   uint8_t cpi[20]={1,0,0,0,'?',0};bool writable=args[2]>=stack&&uint64_t(args[2])+sizeof cpi<=top;
   for(auto sec:im.sections)if((sec.flags&0x80000000u)&&args[2]>=base+sec.rva&&uint64_t(args[2])+sizeof cpi<=uint64_t(base)+sec.rva+sec.size)writable=true;
   for(auto& a:allocations)if(args[2]>=a.first&&uint64_t(args[2])+sizeof cpi<=uint64_t(a.first)+a.second)writable=true;
   if(!writable||uc_mem_write(e,args[2],cpi,sizeof cpi)!=UC_ERR_OK)break;eax=1;pop=8;
  }
  else if(trace.stopped=="KERNEL32.dll!GetModuleHandleA"||trace.stopped=="KERNEL32.dll!GetModuleHandleW"){
   if(!args[1])eax=base;
   else {std::string n;
    if(trace.stopped.back()=='W'){bool ended=false;for(unsigned j=0;j<256;j++){uint16_t ch=0;if(uc_mem_read(e,uint64_t(args[1])+2ull*j,&ch,2)!=UC_ERR_OK||ch>127)break;if(!ch){ended=true;break;}n+=char(ch);}if(!ended)break;}
    else if(!gueststr(args[1],n))break;
    n=lower(n);auto it=modules.find(n);eax=it==modules.end()?0:it->second;}
   pop=4;
  }else if(trace.stopped=="KERNEL32.dll!GetProcAddress"){
   std::string sym;if(args[2]<65536)sym="#"+std::to_string(args[2]);else if(!gueststr(args[2],sym))break;
   auto m=modnames.find(args[1]);if(m==modnames.end())break;
   for(auto& kv:trace.imports){auto delim=kv.second.find('!');if(lower(kv.second.substr(0,delim))==m->second&&kv.second.substr(delim+1)==sym){eax=fastApi(kv.second,kv.first);break;}}
   if(!eax&&m->second=="kernel32.dll"&&(sym=="InitializeCriticalSectionAndSpinCount"||sym=="EncodePointer"||sym=="DecodePointer")&&trace.imports.size()<4080){
    eax=stub+uint32_t(trace.imports.size())*16;trace.imports[eax]="KERNEL32.dll!"+sym;
   }
   if(!eax&&m->second=="kernel32.dll"&&(sym=="FlsAlloc"||sym=="FlsFree"||sym=="FlsGetValue"||sym=="FlsSetValue")){pop=8;}
   else if(!eax){std::cerr<<"DYNAMIC "<<m->second<<"!"<<sym<<"\n";lastError=127;pop=8;}else pop=8;
  }else if(trace.stopped=="KERNEL32.dll!EncodePointer"||trace.stopped=="KERNEL32.dll!DecodePointer"){eax=args[1];pop=4;
  }else if(trace.stopped=="KERNEL32.dll!InitializeCriticalSectionAndSpinCount"||trace.stopped=="KERNEL32.dll!InitializeCriticalSection"){
   bool spin=trace.stopped=="KERNEL32.dll!InitializeCriticalSectionAndSpinCount";
   uint32_t cs[6]={0,0xffffffff,0,0,0,spin?args[2]:0u};
   if(!writable(args[1],sizeof(cs))||uc_mem_write(e,args[1],cs,sizeof(cs))!=UC_ERR_OK)break;
   locks[args[1]]=0;eax=spin?1:0;pop=spin?8:4;
  }else if(trace.stopped=="KERNEL32.dll!DeleteCriticalSection"){if(!locks.erase(args[1]))break;pop=4;
  }else if(trace.stopped=="KERNEL32.dll!EnterCriticalSection"||trace.stopped=="KERNEL32.dll!LeaveCriticalSection"||trace.stopped=="KERNEL32.dll!TryEnterCriticalSection"){
   auto it=locks.find(args[1]);if(it==locks.end())break;
   bool enter=trace.stopped!="KERNEL32.dll!LeaveCriticalSection";if(trace.stopped=="KERNEL32.dll!TryEnterCriticalSection")eax=1;
   if(!enter&&!it->second)break;
   if(enter)++it->second;else --it->second;
   uint32_t fields[3]={it->second-1,it->second,it->second?1u:0u};
   if(uc_mem_write(e,args[1]+4,fields,sizeof fields)!=UC_ERR_OK)break;pop=4;
  }else if(trace.stopped=="MSVCRT.dll!memmove"){
   if(args[3]>0x4000000)break;
   bool writable=(args[1]>=heap&&uint64_t(args[1])+args[3]<=heapTop)||(args[1]>=stack&&uint64_t(args[1])+args[3]<=top)||(args[1]>=0x900000&&uint64_t(args[1])+args[3]<=0x910000);
   for(auto sec:im.sections)if((sec.flags&0x80000000u)&&args[1]>=base+sec.rva&&uint64_t(args[1])+args[3]<=uint64_t(base)+sec.rva+sec.size)writable=true;
   if(!writable)break;std::vector<uint8_t> v(args[3]);if(uc_mem_read(e,args[2],v.data(),v.size())!=UC_ERR_OK||uc_mem_write(e,args[1],v.data(),v.size())!=UC_ERR_OK)break;eax=args[1];pop=0;
  }else if(trace.stopped=="MSVCRT.dll!_controlfp"){
   uint32_t cw=0;ck(uc_reg_read(e,UC_X86_REG_FPCW,&cw));
   uint32_t old=0;const uint32_t em[6]={0x10,0x80000,8,4,2,1};for(int i=0;i<6;i++)if(cw&(1u<<i))old|=em[i];
   old|=(cw>>2)&0x300;unsigned pc=(cw>>8)&3;old|=pc==0?0x20000:pc==2?0x10000:0;
   uint32_t n=(old&~args[2])|(args[1]&args[2]);if((n&~0x000b031fu)!=0)break;
   uint32_t next=cw&~0xf3fu;for(int i=0;i<6;i++)if(n&em[i])next|=1u<<i;
   next|=(n&0x300)<<2;next|=(n&0x30000)==0x20000?0:(n&0x30000)==0x10000?0x200:0x300;
   ck(uc_reg_write(e,UC_X86_REG_FPCW,&next));eax=n;pop=0;
  }else if(trace.stopped=="MSVCRT.dll!_CIpow"){ip=stub+0x11200;continue;
  }else if(trace.stopped=="MSVCRT.dll!_CIfmod"){ip=stub+0x11300;continue;
  }else if(trace.stopped=="MSVCRT.dll!floor"){ip=stub+0x11400;continue;
  }else if(trace.stopped=="MSVCRT.dll!_ftol"){ip=stub+0x11100;continue;
  }else if(trace.stopped=="MSVCRT.dll!_initterm"){
   if(args[2]<args[1]||args[2]-args[1]>4096)break;ip=stub+0x11000;continue;
  }else if(trace.stopped=="MSVCRT.dll!malloc"||trace.stopped=="MSVCRT.dll!??2@YAPAXI@Z"){
   if(args[1]>0x4000000)break;
   uint32_t n=std::max(1u,args[1]);if(uint64_t(bump)+n<=heapTop){eax=bump;allocations[bump]=n;bump=(bump+n+15)&~15u;}pop=0;
  }else if(trace.stopped=="MSVCRT.dll!free"||trace.stopped=="MSVCRT.dll!??3@YAXPAX@Z"){
   if(args[1]&&!allocations.erase(args[1]))break;pop=0;
  }else break;
  ck(uc_mem_write(e,teb+0x34,&lastError,4));ip=args[0];sp+=4+pop;ck(uc_reg_write(e,UC_X86_REG_EAX,&eax));ck(uc_reg_write(e,UC_X86_REG_ESP,&sp));
 }
 if(calls==((initializing||maintenance)?65536:8192))result.detail="API call budget";return false;};
 uint32_t val=0,effect=0;
 result.status="VST DllMain failed";
 if(!run(base+im.entry,{base,1,0},val)||val!=1)return result;
 result.status="VST entry failed";
 if(!run(base+im.vstEntry,{host},effect)||!effect)return result;
 uint32_t ae[36]={};ck(uc_mem_read(e,effect,ae,sizeof ae));
 auto code=[&](uint32_t a){for(auto sec:im.sections)if((sec.flags&0x20000000u)&&a>=base+sec.rva&&uint64_t(a)<uint64_t(base)+sec.rva+sec.size)return true;return false;};
 result.status="VST ABI failed";
 result.detail="AEffect in="+std::to_string(ae[7])+", out="+std::to_string(ae[8])+", params="+std::to_string(ae[6])+", flags="+std::to_string(ae[9]);
 if(ae[0]!=0x56737450||ae[6]>512||!(ae[9]&16)||!code(ae[1])||!code(ae[3])||!code(ae[4])||!code(ae[20]))return result;
 auto dispatch=[&](uint32_t op,uint32_t idx,uint32_t v,uint32_t p,uint32_t f){return run(ae[1],{effect,op,idx,v,p,f},val);};
 uint32_t sr=0;std::memcpy(&sr,&currentRate,4);
 if(ae[7]>2||ae[8]!=2)return result;
 result.status="VST setup failed";
 if(!dispatch(0,0,0,0,0)||!dispatch(10,0,0,0,sr)||!dispatch(11,0,kGuestBlock,0,0)||!dispatch(12,0,1,0,0))return result;
 const uint32_t data=0x900000;ck(uc_mem_map(e,data,65536,UC_PROT_READ|UC_PROT_WRITE));
 const uint32_t outs[]={data+0x1000,data+0x2000},ins[]={data+0x5000,data+0x6000};ck(uc_mem_write(e,data,outs,sizeof outs));ck(uc_mem_write(e,data+0x20,ins,sizeof ins));
 Guest g;
 g.parameterCount=ae[6];g.inputs=ae[7];g.outputs=ae[8];g.flags=ae[9];
 g.name=[&](unsigned idx,std::string& name){
  if(idx>=ae[6])return false;std::array<char,64> buf{};
  ck(uc_mem_write(e,data+0x3040,buf.data(),buf.size()));
  if(!dispatch(8,idx,0,data+0x3040,0))return false;
  ck(uc_mem_read(e,data+0x3040,buf.data(),buf.size()));
  buf.back()=0;name=buf.data();return true;
 };
 g.get=[&](unsigned idx,float& f){
  if(idx>=ae[6]||!run(stub+0x11500,{ae[4],effect,idx},val))return false;
  ck(uc_mem_read(e,data+0x3000,&f,4));return std::isfinite(f)&&f>=-0.0001f&&f<=1.0001f;
 };
 g.set=[&](unsigned idx,float f){
  if(idx>=ae[6]||!std::isfinite(f)||f<0||f>1)return false;
  uint32_t word;std::memcpy(&word,&f,4);
  return run(ae[3],{effect,idx,word},val);
 };
 g.rate=[&](float f){
  if(f==currentRate)return true;
  maintenance=true;struct Guard{bool& v;~Guard(){v=false;}} guard{maintenance};
  if(f!=11025.f&&f!=12000.f&&f!=22050.f&&f!=24000.f&&f!=44100.f&&f!=48000.f)return false;
  uint32_t word;std::memcpy(&word,&f,4);currentRate=f;
  return dispatch(12,0,0,0,0)&&dispatch(10,0,0,0,word)&&dispatch(11,0,kGuestBlock,0,0)&&dispatch(12,0,1,0,0);
 };
 auto sendMidi=[&](const GuestMidi* midi,unsigned n){
  if(!n)return true;if(n>64)return false;
  std::array<uint32_t,66> list{};list[0]=n;
  std::array<std::array<uint32_t,8>,64> events{};
  for(unsigned i=0;i<n;++i){
   if(midi[i].offset>=kGuestBlock)return false;
   list[2+i]=data+0x4000+32*i;
   events[i]={1,32,midi[i].offset,0,0,0,uint32_t(midi[i].status)|(uint32_t(midi[i].data1)<<8)|(uint32_t(midi[i].data2)<<16),0};
  }
  ck(uc_mem_write(e,data+0x80,list.data(),(n+2)*4));
  ck(uc_mem_write(e,data+0x4000,events.data(),n*32));
  return dispatch(25,0,0,data+0x80,0)&&val==1;
 };
 g.panic=[&](){
  maintenance=true;struct Guard {bool& v;~Guard(){v=false;}} guard{maintenance};
  // MainsChanged off/on clears engine state; also issue all-notes-off.
  if(!dispatch(12,0,0,0,0)||!dispatch(12,0,1,0,0))return false;
  if(ae[7])return true;
  // Claw is monophonic; explicitly send note-offs for every possible pitch.
  for(unsigned j=0;j<2;++j){std::array<GuestMidi,64> off{};for(unsigned i=0;i<64;i++)off[i]={0,0x80,uint8_t(j*64+i),0};if(!sendMidi(off.data(),64))return false;}
  return true;
 };
 g.process=[&](uint32_t n,const GuestMidi* midi,unsigned count,float* l,float* r){
  if(!n||n>kGuestBlock||!sendMidi(midi,count))return false;
  std::fill(l,l+n,0.f);std::fill(r,r+n,0.f);
  ck(uc_mem_write(e,outs[0],l,n*4));ck(uc_mem_write(e,outs[1],r,n*4));
  if(!run(ae[20],{effect,ae[7]?data+0x20:0,data,n},val))return false;
  ck(uc_mem_read(e,outs[0],l,n*4));ck(uc_mem_read(e,outs[1],r,n*4));
  for(unsigned i=0;i<n;++i)if(!std::isfinite(l[i])||!std::isfinite(r[i])||std::abs(l[i])>16.f||std::abs(r[i])>16.f)return false;
  return true;
 };
 g.effect=[&](uint32_t n,const float* inL,const float* inR,float* l,float* r){
  if(ae[7]!=2||ae[8]!=2||!n||n>kGuestBlock)return false;
  ck(uc_mem_write(e,ins[0],inL,n*4));ck(uc_mem_write(e,ins[1],inR,n*4));
  return g.process(n,nullptr,0,l,r);
 };
 initializing=false;
 result.status="VST session ready";result.detail="Live guest";
 if(!callback(g)){result.status="VST session failed";}
 return result;
 } catch(...) {return result;}
}
