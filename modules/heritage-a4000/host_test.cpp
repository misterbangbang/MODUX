#include "mpc_vst2_abi.h"
#include <dlfcn.h>
#include <chrono>
#include <thread>
#include <cstdio>
#include <cmath>
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>
static VstIntPtr host(AEffect*,VstInt32 op,VstInt32,VstIntPtr,void*,float){return op==audioMasterVersion?2400:0;}
int main(int argc,char**argv){
 if(argc<4)return 2;auto dll=dlopen(argv[1],RTLD_NOW);if(!dll){puts(dlerror());return 2;}auto entry=(AEffect*(*)(audioMasterCallback))dlsym(dll,"VSTPluginMain");auto e=entry(host);
 if(!e)return 2;float sr=argc>4?std::atof(argv[4]):44100;
 e->dispatcher(e,effOpen,0,0,nullptr,0);e->dispatcher(e,effSetSampleRate,0,0,nullptr,sr);e->dispatcher(e,effSetBlockSize,0,256,nullptr,0);e->dispatcher(e,effMainsChanged,0,1,nullptr,0);
 bool ready=false;for(int i=0;i<1800;i++){
  std::ifstream f(argv[2]);std::string log{std::istreambuf_iterator<char>(f),{}};
  if(log.find("ready=1")!=std::string::npos){ready=true;break;}if(log.find("fault=1")!=std::string::npos){puts(log.c_str());break;}
  std::this_thread::sleep_for(std::chrono::milliseconds(100));
 }
 printf("READY %d delay %d at %.0f Hz\n",ready,e->initialDelay,sr);fflush(stdout);
 if(!ready){e->dispatcher(e,effClose,0,0,nullptr,0);return 1;}
 auto note=[&](int on,int n){VstMidiEvent m{};m.type=kVstMidiType;m.byteSize=sizeof(m);m.midiData[0]=on?0x90:0x80;m.midiData[1]=n;m.midiData[2]=on?100:0;VstEvents events{};events.numEvents=1;events.events[0]=reinterpret_cast<VstEvent*>(&m);e->dispatcher(e,effProcessEvents,0,0,&events,0);};
 float ol[256],orr[256];float* out[]={ol,orr};auto start=std::chrono::steady_clock::now();double sum=0,sil=0,peak=0;std::vector<float> audio;
 unsigned N=unsigned(sr*15/256);
 printf("PROGRAMS %d\n",e->numPrograms);
 unsigned period=unsigned(sr*2/256);
 for(unsigned b=0;b<period*16;b++){
  unsigned k=b%period, pr=b/period;
  if(k==0 && pr==0){printf("DEFAULT Bank normalised=%f\n",e->getParameter(e,28));fflush(stdout);}
  if(k==0 && pr>0){pr--;// Sequentially select all 15 programs in bank order. Change other banks too to prove independence.
  e->setParameter(e,26,pr<5?float(pr)/4.f:1.f);
  e->setParameter(e,29,0);e->setParameter(e,30,0);e->setParameter(e,31,0);e->setParameter(e,32,0);
  if(pr<5){e->setParameter(e,28,0);e->setParameter(e,29,1);}
  else if(pr<8){e->setParameter(e,28,.25f);e->setParameter(e,29,float(pr-5)/2);}
  else if(pr<10){e->setParameter(e,28,.5f);e->setParameter(e,30,float(pr-8));}
  else if(pr<12){e->setParameter(e,28,.75f);e->setParameter(e,31,float(pr-10));}
  else {e->setParameter(e,28,1.f);e->setParameter(e,32,float(pr-12)/2);}
  printf("program %u\n",pr);fflush(stdout);}
  if(k==unsigned(sr*.6/256))note(1,60);
  if(k==unsigned(sr*1.6/256))note(0,60);
  e->processReplacing(e,nullptr,out,256);
  for(unsigned i=0;i<256;i++){audio.push_back(ol[i]);audio.push_back(orr[i]);peak=std::max(peak,double(std::abs(ol[i])));if(k>=unsigned(sr*.9/256)&&k<unsigned(sr*1.5/256))sum+=ol[i]*ol[i];}
  std::this_thread::sleep_until(start+std::chrono::microseconds((b+1)*256*1000000ull/unsigned(sr)));
 }
 std::ifstream f(argv[2]);std::string log{std::istreambuf_iterator<char>(f),{}};puts(log.c_str());printf("RMS-note=%.6f RMS-silence=%.6f peak=%.6f\n",sqrt(sum/(170*256)),sqrt(sil/(29*256)),peak);
 std::ofstream a(argv[3],std::ios::binary);a.write((char*)audio.data(),audio.size()*sizeof(float));
 e->dispatcher(e,effMainsChanged,0,0,nullptr,0);e->dispatcher(e,effClose,0,0,nullptr,0);dlclose(dll);
 return sum>1&&peak<.99?0:1;
}
