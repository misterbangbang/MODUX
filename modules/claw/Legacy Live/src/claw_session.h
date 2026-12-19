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
#include "fingerprint.h"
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
struct GuestResult {std::string status="Claw not found",detail="No audio";};
struct Guest {
 std::function<bool(uint32_t,const GuestMidi*,unsigned,float*,float*)> process;
 std::function<bool(unsigned,float)> set;
 std::function<bool(unsigned,float&)> get;
 std::function<bool(unsigned,std::string&)> name;
 std::function<bool()> panic;
 std::function<bool(float)> rate;
 unsigned parameterCount=0;
};
template<class Callback> GuestResult withClaw(const std::string& path,Callback callback,const std::atomic<bool>* stop=nullptr){
 GuestResult result;
 try {
 std::vector<uint8_t>b;pe32::Image im;
 if(!pe32::readDll(path,b))return result;
 result.status="Claw hash mismatch";
 if(!matchesClaw(b.data(),b.size()))return result;
 result.status="Claw PE failed";
 if(!im.load(b.data(),b.size())||!im.relocate(0x30000000)||!im.entry)return result;
 Trace trace;trace.stop=stop;
 const uint32_t base=0x30000000,stub=0x60000000,stack=0x500000,ret=stub+0x10000;
 auto d=im.dirs[1];
 for(uint32_t off=0;off+20<=d.size;off+=20){
  auto* p=&im.mem[d.rva+off];uint32_t orig=pe32::u32(p),name=pe32::u32(p+12),ft=pe32::u32(p+16);
  if(!name&&!ft&&!orig)break;
  std::string lib;im.str(name,lib);
  for(unsigned i=0;i<16384;++i){uint64_t ia=uint64_t(orig?orig:ft)+4ull*i,oa=uint64_t(ft)+4ull*i;
   if(!im.range(ia,4)||!im.range(oa,4)||trace.imports.size()>=4080)return result;
   uint32_t v=pe32::u32(&im.mem[size_t(ia)]);if(!v)break;
   std::string symbol;if(v&0x80000000u)symbol="#"+std::to_string(v&65535);else im.str(v+2,symbol);
   uint32_t addr=stub+uint32_t(trace.imports.size())*16; trace.imports[addr]=lib+"!"+symbol;
   if(lib=="MSVCRT.dll"&&symbol=="_CIpow")addr=stub+0x11200;
   else if(lib=="MSVCRT.dll"&&symbol=="_CIfmod")addr=stub+0x11300;
   else if(lib=="MSVCRT.dll"&&symbol=="floor")addr=stub+0x11400;
   else if(lib=="MSVCRT.dll"&&symbol=="_ftol")addr=stub+0x11100;
   pe32::put32(&im.mem[ft+i*4],addr);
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
 const uint32_t heap=0x1000000,heapTop=heap+0x1000000;
 ck(uc_mem_map(e,heap,0x1000000,UC_PROT_READ|UC_PROT_WRITE));
 const char cmd[]="C:\\MODUX\\modux.exe";ck(uc_mem_write(e,heap,cmd,sizeof(cmd)));
 const uint16_t envW[]={ 'P','A','T','H','=','C',':','\\','M','O','D','U','X',0,0 };ck(uc_mem_write(e,heap+256,envW,sizeof envW));
 uint32_t bump=heap+4096;std::map<uint32_t,uint32_t> allocations;
 std::map<std::string,uint32_t> modules;std::map<uint32_t,std::string> modnames;
 auto lower=[](std::string v){for(char& c:v)if(c>='A'&&c<='Z')c=char(c+32);return v;};
 for(auto& kv:trace.imports){auto lib=lower(kv.second.substr(0,kv.second.find('!')));if(!modules.count(lib)){uint32_t h=0x42000000+uint32_t(modules.size())*0x10000;modules[lib]=h;modnames[h]=lib;}}
 auto gueststr=[&](uint32_t a,std::string& n){n.clear();for(int i=0;i<256;i++){char c;if(uc_mem_read(e,a+i,&c,1)!=UC_ERR_OK)return false;if(!c)return true;n+=c;}return false;};
 std::map<uint32_t,uint32_t> locks;
 std::map<uint32_t,uint32_t> tls;uint32_t tlsNext=0;
 uint32_t randState=1;const uint32_t host=stub+0xff00;trace.imports[host]="HOST";
 float currentRate=44100.f;
 bool initializing=true;
 const auto startupDeadline=std::chrono::steady_clock::now()+std::chrono::seconds(12);
 auto run=[&](uint32_t fn,std::initializer_list<uint32_t> vals,uint32_t& val){
 uint32_t words[20]={ret};std::copy(vals.begin(),vals.end(),words+1);
 uint32_t sp=top-128;ck(uc_mem_write(e,sp,words,4*(vals.size()+1)));ck(uc_reg_write(e,UC_X86_REG_ESP,&sp));
 uint32_t ip=fn;
 const auto deadline=initializing?startupDeadline:std::chrono::steady_clock::now()+std::chrono::milliseconds(100);
 for(int calls=0;calls<512;calls++){
  if((stop&&stop->load(std::memory_order_relaxed))||std::chrono::steady_clock::now()>deadline){result.detail="Time/call budget";return false;}
  // Block-level guard avoids the overhead of a per-instruction hook and per-call timer thread.
  trace.stopped.clear();trace.blocksLeft=initializing?2000000:250000;trace.limit=false;trace.deadline=deadline;
  auto err=uc_emu_start(e,ip,ret,0,0);ck(uc_reg_read(e,UC_X86_REG_EIP,&ip));
  if(trace.limit){result.detail="Guest block/time limit";return false;}
  if(err!=UC_ERR_OK){result.detail=uc_strerror(err);return false;}
  if(trace.stopped.empty()) {ck(uc_reg_read(e,UC_X86_REG_EAX,&val));if(ip!=ret){result.detail="Instruction limit";return false;}return true;}
  result.detail=trace.stopped;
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
  }else if(trace.stopped=="KERNEL32.dll!GetTickCount"){eax=1000;pop=0;
  }else if(trace.stopped=="MSVCRT.dll!rand"){randState=randState*214013u+2531011u;eax=(randState>>16)&32767;pop=0;
  }else if(trace.stopped=="KERNEL32.dll!GetVersionExA"){
   uint32_t n=0;if(uc_mem_read(e,args[1],&n,4)!=UC_ERR_OK||(n!=148&&n!=156))break;
   bool writable=args[1]>=stack&&uint64_t(args[1])+n<=top;
   for(auto sec:im.sections)if((sec.flags&0x80000000u)&&args[1]>=base+sec.rva&&uint64_t(args[1])+n<=uint64_t(base)+sec.rva+sec.size)writable=true;
   if(!writable)break;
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
   if(args[1]!=0x40000001||args[3]>0x1000000)break;
   uint32_t n=std::max(1u,args[3]);if(uint64_t(bump)+n<=heapTop){eax=bump;allocations[bump]=n;bump=(bump+n+15)&~15u;}pop=12;
  }else if(trace.stopped=="KERNEL32.dll!HeapFree"){
   if(args[1]!=0x40000001)break;eax=allocations.erase(args[3])?1:0;pop=12;
  }else if(trace.stopped=="KERNEL32.dll!HeapSize"){
   if(args[1]!=0x40000001)break;auto it=allocations.find(args[3]);eax=it==allocations.end()?0xffffffffu:it->second;pop=12;
  }else if(trace.stopped=="KERNEL32.dll!GetLastError"){eax=0;pop=0;}
  else if(trace.stopped=="KERNEL32.dll!TlsAlloc"){if(tlsNext>=64){eax=0xffffffffu;}else{eax=tlsNext++;tls[eax]=0;}pop=0;}
  else if(trace.stopped=="KERNEL32.dll!TlsSetValue"){auto it=tls.find(args[1]);if(it!=tls.end()){it->second=args[2];eax=1;}pop=8;}
  else if(trace.stopped=="KERNEL32.dll!TlsGetValue"){auto it=tls.find(args[1]);if(it!=tls.end())eax=it->second;pop=4;}
  else if(trace.stopped=="KERNEL32.dll!TlsFree"){eax=tls.erase(args[1])?1:0;pop=4;}
  else if(trace.stopped=="KERNEL32.dll!GetCommandLineA"){eax=heap;pop=0;}
  else if(trace.stopped=="KERNEL32.dll!GetEnvironmentStringsW"){eax=heap+256;pop=0;}
  else if(trace.stopped=="KERNEL32.dll!FreeEnvironmentStringsW"){eax=args[1]==heap+256?1:0;pop=4;}
  else if(trace.stopped=="KERNEL32.dll!WideCharToMultiByte"){
   if(args[1]!=0&&args[1]!=1252&&args[1]!=65001)break;
   int32_t count=int32_t(args[4]);if(count<-1||count==0||count>16384)break;
   std::vector<uint8_t> result;
   bool ended=false;
   for(int i=0;i<(count<0?16384:count);++i){
    uint16_t ch=0;if(uc_mem_read(e,uint64_t(args[3])+2ull*i,&ch,2)!=UC_ERR_OK||ch>127)break;
    result.push_back(uint8_t(ch));if(count<0&&ch==0){ended=true;break;}
   }
   if((count<0&&!ended)||(count>0&&result.size()!=unsigned(count)))break;
   if(args[6]){
    if(args[6]<result.size())break;
    bool writable=args[5]>=stack&&uint64_t(args[5])+result.size()<=top;
    for(auto sec:im.sections)if((sec.flags&0x80000000u)&&args[5]>=base+sec.rva&&uint64_t(args[5])+result.size()<=uint64_t(base)+sec.rva+sec.size)writable=true;
    for(auto& a:allocations)if(args[5]>=a.first&&uint64_t(args[5])+result.size()<=uint64_t(a.first)+a.second)writable=true;
    if(!writable||uc_mem_write(e,args[5],result.data(),result.size())!=UC_ERR_OK)break;
   }
   if(args[8])break;
   eax=uint32_t(result.size());pop=32;
  }
  else if(trace.stopped=="KERNEL32.dll!GetStartupInfoA"){
   std::array<uint8_t,68> info{};pe32::put32(info.data(),68);
   bool writable=args[1]>=stack&&uint64_t(args[1])+info.size()<=top;
   for(auto sec:im.sections)if((sec.flags&0x80000000u)&&args[1]>=base+sec.rva&&uint64_t(args[1])+info.size()<=uint64_t(base)+sec.rva+sec.size)writable=true;
   for(auto& a:allocations)if(args[1]>=a.first&&uint64_t(args[1])+info.size()<=uint64_t(a.first)+a.second)writable=true;
   if(!writable||uc_mem_write(e,args[1],info.data(),info.size())!=UC_ERR_OK)break;
   pop=4;
  }else if(trace.stopped=="KERNEL32.dll!GetStdHandle"){eax=0xffffffffu;pop=4;}
  else if(trace.stopped=="KERNEL32.dll!GetFileType"){if(args[1]!=0xffffffffu&&args[1]!=0)break;eax=0;pop=4;}
  else if(trace.stopped=="KERNEL32.dll!SetHandleCount"){eax=args[1];pop=4;}
  else if(trace.stopped=="KERNEL32.dll!GetACP"){eax=1252;pop=0;}
  else if(trace.stopped=="KERNEL32.dll!GetOEMCP"){eax=437;pop=0;}
  else if(trace.stopped=="KERNEL32.dll!GetCPInfo"){
   if(args[1]!=0&&args[1]!=1&&args[1]!=1252&&args[1]!=437)break;
   uint8_t cpi[20]={1,0,0,0,'?',0};bool writable=args[2]>=stack&&uint64_t(args[2])+sizeof cpi<=top;
   for(auto sec:im.sections)if((sec.flags&0x80000000u)&&args[2]>=base+sec.rva&&uint64_t(args[2])+sizeof cpi<=uint64_t(base)+sec.rva+sec.size)writable=true;
   for(auto& a:allocations)if(args[2]>=a.first&&uint64_t(args[2])+sizeof cpi<=uint64_t(a.first)+a.second)writable=true;
   if(!writable||uc_mem_write(e,args[2],cpi,sizeof cpi)!=UC_ERR_OK)break;eax=1;pop=8;
  }
  else if(trace.stopped=="KERNEL32.dll!GetModuleHandleA"){
   if(!args[1])eax=base;
   else {std::string n;if(!gueststr(args[1],n))break;n=lower(n);auto it=modules.find(n);eax=it==modules.end()?0:it->second;}
   pop=4;
  }else if(trace.stopped=="KERNEL32.dll!GetProcAddress"){
   std::string sym;if(args[2]<65536)sym="#"+std::to_string(args[2]);else if(!gueststr(args[2],sym))break;
   auto m=modnames.find(args[1]);if(m==modnames.end())break;
   for(auto& kv:trace.imports){auto delim=kv.second.find('!');if(lower(kv.second.substr(0,delim))==m->second&&kv.second.substr(delim+1)==sym){eax=kv.first;break;}}
   if(!eax&&m->second=="kernel32.dll"&&sym=="InitializeCriticalSectionAndSpinCount"&&trace.imports.size()<4080){
    eax=stub+uint32_t(trace.imports.size())*16;trace.imports[eax]="KERNEL32.dll!InitializeCriticalSectionAndSpinCount";
   }
   if(!eax&&m->second=="kernel32.dll"&&(sym=="FlsAlloc"||sym=="FlsFree"||sym=="FlsGetValue"||sym=="FlsSetValue")){pop=8;}
   else if(!eax)break;else pop=8;
  }else if(trace.stopped=="KERNEL32.dll!InitializeCriticalSectionAndSpinCount"){
   uint32_t cs[6]={0,0xffffffff,0,0,0,args[2]};
   bool writable=args[1]>=stack&&uint64_t(args[1])+sizeof(cs)<=top;
   for(auto sec:im.sections)if((sec.flags&0x80000000u)&&args[1]>=base+sec.rva&&uint64_t(args[1])+sizeof(cs)<=uint64_t(base)+sec.rva+sec.size)writable=true;
   if(args[1]>=heap&&uint64_t(args[1])+sizeof(cs)<=bump)writable=true;
   if(!writable||uc_mem_write(e,args[1],cs,sizeof(cs))!=UC_ERR_OK)break;
   locks[args[1]]=0;eax=1;pop=8;
  }else if(trace.stopped=="KERNEL32.dll!EnterCriticalSection"||trace.stopped=="KERNEL32.dll!LeaveCriticalSection"){
   auto it=locks.find(args[1]);if(it==locks.end())break;
   bool enter=trace.stopped=="KERNEL32.dll!EnterCriticalSection";
   if(!enter&&!it->second)break;
   if(enter)++it->second;else --it->second;
   uint32_t fields[3]={it->second-1,it->second,it->second?1u:0u};
   if(uc_mem_write(e,args[1]+4,fields,sizeof fields)!=UC_ERR_OK)break;pop=4;
  }else if(trace.stopped=="MSVCRT.dll!memmove"){
   if(args[3]>0x1000000)break;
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
   if(args[1]>0x1000000)break;
   uint32_t n=std::max(1u,args[1]);if(uint64_t(bump)+n<=heapTop){eax=bump;allocations[bump]=n;bump=(bump+n+15)&~15u;}pop=0;
  }else if(trace.stopped=="MSVCRT.dll!free"||trace.stopped=="MSVCRT.dll!??3@YAXPAX@Z"){
   if(args[1]&&!allocations.erase(args[1]))break;pop=0;
  }else break;
  ip=args[0];sp+=4+pop;ck(uc_reg_write(e,UC_X86_REG_EAX,&eax));ck(uc_reg_write(e,UC_X86_REG_ESP,&sp));
 }
 return false;};
 uint32_t val=0,effect=0;
 result.status="Claw DllMain failed";
 if(!run(base+im.entry,{base,1,0},val)||val!=1)return result;
 result.status="Claw entry failed";
 if(!run(base+im.vstEntry,{host},effect)||!effect)return result;
 uint32_t ae[36]={};ck(uc_mem_read(e,effect,ae,sizeof ae));
 auto code=[&](uint32_t a){for(auto sec:im.sections)if((sec.flags&0x20000000u)&&a>=base+sec.rva&&uint64_t(a)<uint64_t(base)+sec.rva+sec.size)return true;return false;};
 result.status="Claw ABI failed";
 if(ae[0]!=0x56737450||ae[7]!=0||ae[8]!=2||ae[6]!=22||!(ae[9]&16)||!code(ae[1])||!code(ae[3])||!code(ae[4])||!code(ae[20]))return result;
 auto dispatch=[&](uint32_t op,uint32_t idx,uint32_t v,uint32_t p,uint32_t f){return run(ae[1],{effect,op,idx,v,p,f},val);};
 uint32_t sr=0;std::memcpy(&sr,&currentRate,4);
 result.status="Claw setup failed";
 if(!dispatch(0,0,0,0,0)||!dispatch(10,0,0,0,sr)||!dispatch(11,0,kGuestBlock,0,0)||!dispatch(12,0,1,0,0))return result;
 const uint32_t data=0x900000;ck(uc_mem_map(e,data,65536,UC_PROT_READ|UC_PROT_WRITE));
 const uint32_t outs[]={data+0x1000,data+0x2000};ck(uc_mem_write(e,data,outs,sizeof outs));
 Guest g;
 g.parameterCount=ae[6];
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
  if(f!=44100.f&&f!=48000.f&&f!=96000.f)return false;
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
  // MainsChanged off/on clears engine state; also issue all-notes-off.
  if(!dispatch(12,0,0,0,0)||!dispatch(12,0,1,0,0))return false;
  // Claw is monophonic; explicitly send note-offs for every possible pitch.
  for(unsigned j=0;j<2;++j){std::array<GuestMidi,64> off{};for(unsigned i=0;i<64;i++)off[i]={0,0x80,uint8_t(j*64+i),0};if(!sendMidi(off.data(),64))return false;}
  return true;
 };
 g.process=[&](uint32_t n,const GuestMidi* midi,unsigned count,float* l,float* r){
  if(!n||n>kGuestBlock||!sendMidi(midi,count))return false;
  std::fill(l,l+n,0.f);std::fill(r,r+n,0.f);
  ck(uc_mem_write(e,outs[0],l,n*4));ck(uc_mem_write(e,outs[1],r,n*4));
  if(!run(ae[20],{effect,0,data,n},val))return false;
  ck(uc_mem_read(e,outs[0],l,n*4));ck(uc_mem_read(e,outs[1],r,n*4));
  for(unsigned i=0;i<n;++i)if(!std::isfinite(l[i])||!std::isfinite(r[i])||std::abs(l[i])>16.f||std::abs(r[i])>16.f)return false;
  return true;
 };
 initializing=false;
 result.status="Claw session ready";result.detail="Live guest";
 if(!callback(g)){result.status="Claw session failed";}
 return result;
 } catch(...) {return result;}
}
