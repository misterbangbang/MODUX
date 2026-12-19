#include "mpc_plugin.h"
#include "guest_session.h"
#include "profile.h"
#include <atomic>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <cmath>
#include <chrono>
#include <cstdio>
#include <unistd.h>

namespace {
constexpr unsigned G=kGuestBlock, B=G*2, L=B*LatencyBlocks;
static_assert(B==512 && L==4096);
constexpr unsigned MixIndex=GuestParams+1, QualityIndex=GuestParams+2;
template<class T,unsigned N> class Ring {
 alignas(64) std::atomic<uint32_t> head_{0},tail_{0};
 std::array<T,N> slots_{};
 public:
 bool push(const T& item){auto h=head_.load(std::memory_order_relaxed);if(h-tail_.load(std::memory_order_acquire)>=N)return false;slots_[h&(N-1)]=item;head_.store(h+1,std::memory_order_release);return true;}
 const T* peek() const {auto t=tail_.load(std::memory_order_relaxed);if(t==head_.load(std::memory_order_acquire))return nullptr;return &slots_[t&(N-1)];}
 void pop(){auto t=tail_.load(std::memory_order_relaxed);tail_.store(t+1,std::memory_order_release);}
};
struct Request {
 uint32_t epoch=0,seq=0;float hostRate=44100;unsigned quality=0;
 std::array<float,GuestParams> values{};
 std::array<float,B> l{},r{};
};
struct Response {
 uint32_t epoch=0,seq=0;
 std::array<float,B> l{},r{};
};
unsigned peakCode(float x){return (unsigned)std::min(4000000.f,std::abs(x)*1000000.f);}
void maxStat(std::atomic<unsigned>& a,unsigned x){unsigned y=a.load(std::memory_order_relaxed);if(x>y)a.store(x,std::memory_order_relaxed);}
}

class LegacySafe final: public mpc::Plugin {
 static mpc::PluginInfo info(){
  mpc::PluginInfo i;i.name=ProfileName;i.vendor="MODUX";i.uniqueId=ProfileUid;i.version=1201;i.isInstrument=false;i.numInputs=2;i.numOutputs=2;i.latencySamples=L;return i;
 }
 Ring<Request,32> requests_;
 Ring<Response,32> responses_;
 Request building_{};
 Response playing_{};
 std::array<float,L> dryL_{},dryR_{};
 unsigned frame_=0,dryPos_=0;
 uint32_t seq_=0,localEpoch_=1;
 float rate_=44100.f,blend_=0.f,previousWetL_=0.f,previousWetR_=0.f;
 bool haveOutput_=false;
 std::atomic<uint32_t> epoch_{1},misses_{0},overruns_{0},rendered_{0},submitted_{0},matched_{0},calls_{0},rateStat_{0},guestRateStat_{0},inputPeak_{0},guestPeak_{0},outputPeak_{0},maxMicros_{0},avgMicros_{0},channels_{0},qualityStat_{0},paramUpdates_{0},mixStat_{0};
 std::atomic<bool> stop_{false},ready_{false},fault_{false};
 std::thread worker_, logger_;
 std::mutex startupMutex_;
 std::condition_variable startupCV_;
 bool startupDone_=false;
 std::string startupStatus_="Dry (no DLL)", statusPath_;
 // Written only by the worker or by destructor, never by audio callback.
 std::string finalDetail_="not started";
 static float db(float x){return std::pow(10.f,x/20.f);}
 void report(const char* detail) {
  if(statusPath_.empty())return;
  const std::string tmp=statusPath_+".tmp";
  FILE* f=std::fopen(tmp.c_str(),"w");
  if(!f)return;
  std::fprintf(f,"MODUX Legacy Flanger Lite 0.12.1\nstatus=%s\nready=%d fault=%d\nhost_sample_rate=%u guest_sample_rate=%u\ncallbacks=%u input_channels_seen=%u\nsubmitted=%u rendered=%u matched=%u late=%u overruns=%u\ninput_peak=%.6f guest_peak=%.6f output_peak=%.6f\nworker_mean_us=%u worker_max_us=%u\n",
   detail,int(ready_.load()),int(fault_.load()),rateStat_.load(),guestRateStat_.load(),calls_.load(),channels_.load(),submitted_.load(),rendered_.load(),matched_.load(),misses_.load(),overruns_.load(),inputPeak_.load()/1e6,guestPeak_.load()/1e6,outputPeak_.load()/1e6,avgMicros_.load(),maxMicros_.load());
  std::fprintf(f,"quality=%u (0=Lite,1=Eco,2=Full)\nbridge_mix_percent=%u\nparameter_updates=%u\n",qualityStat_.load(),mixStat_.load(),paramUpdates_.load());
  bool written=std::fflush(f)==0; if(written)written=::fsync(::fileno(f))==0; if(std::fclose(f)!=0)written=false;
  if(written){if(std::rename(tmp.c_str(),statusPath_.c_str())!=0)std::remove(tmp.c_str());}else std::remove(tmp.c_str());
 }
 void signalStartup(const std::string& msg){
  {std::lock_guard<std::mutex> l(startupMutex_);if(startupDone_)return;startupStatus_=msg;startupDone_=true;}
  startupCV_.notify_one();
 }
 void work(const std::string& path){
  auto callback=[&](Guest& g){
   if(g.parameterCount!=GuestParams||g.inputs!=2u||g.outputs!=2u){finalDetail_="guest interface mismatch";return false;}
   std::array<float,GuestParams> last{};
   for(unsigned i=0;i<GuestParams;i++){
    std::string n;
    if(!g.name(i,n)){finalDetail_="cannot read parameter name";return false;}
    size_t fi=n.find_first_not_of(" \t\r\n"),la=n.find_last_not_of(" \t\r\n");
    n=fi==std::string::npos?"":n.substr(fi,la-fi+1);
    if(n!=params[i].guest||!g.get(i,last[i])){finalDetail_="parameter profile mismatch";return false;}
   }
   ready_.store(true,std::memory_order_release);signalStartup(ProfileReady);
   finalDetail_="worker running";
   uint32_t prevEpoch=0,nRendered=0;
   float prevRate=44100.f,lastEcoL=0.f,lastEcoR=0.f;
   unsigned long long totalMicros=0;

   std::array<float,G> dl{},dr{},wl{},wr{};
   while(!stop_.load(std::memory_order_relaxed)){

    const auto* p=requests_.peek();
    if(!p){std::this_thread::sleep_for(std::chrono::microseconds(400));continue;}
    Request req=*p;requests_.pop();
    if(req.epoch!=epoch_.load(std::memory_order_acquire)||fault_.load(std::memory_order_acquire))continue;
    auto start=std::chrono::steady_clock::now();
    const unsigned factor=req.quality==2?1:req.quality==1?2:4;
    float guestRate=req.hostRate/float(factor);
    qualityStat_.store(req.quality,std::memory_order_relaxed);
    if(guestRate!=prevRate){
     if(!g.rate(guestRate)){finalDetail_="guest rejected sample rate";return false;}
     prevRate=guestRate;last.fill(-1.f);lastEcoL=lastEcoR=0.f;
    }
    guestRateStat_.store(static_cast<unsigned>(guestRate),std::memory_order_relaxed);
    if(req.epoch!=prevEpoch){
     if(prevEpoch){if(!g.panic()){finalDetail_="guest reset failed";return false;}last.fill(-1.f);}
     prevEpoch=req.epoch;lastEcoL=lastEcoR=0.f;
    }
    for(unsigned i=0;i<GuestParams;i++)if(params[i].active && std::abs(last[i]-req.values[i])>0.000001f){
     if(!g.set(i,req.values[i])){finalDetail_="guest parameter failed";return false;}
     last[i]=req.values[i];paramUpdates_.fetch_add(1,std::memory_order_relaxed);
    }
    Response res;res.epoch=req.epoch;res.seq=req.seq;
    if(factor==1){
     for(unsigned offset=0;offset<B;offset+=G)
      if(!g.effect(G,req.l.data()+offset,req.r.data()+offset,res.l.data()+offset,res.r.data()+offset)){finalDetail_="full guest audio failed";return false;}
    }else{
     // Low-CPU rate conversion: box low-pass before decimation; linear interpolation
     // back to host rate. This intentionally reduces guest bandwidth.
     const unsigned n=B/factor;
     for(unsigned i=0;i<n;i++){
      float l=0.f,r=0.f;
      for(unsigned j=0;j<factor;j++){l+=req.l[i*factor+j];r+=req.r[i*factor+j];}
      dl[i]=l/float(factor);dr[i]=r/float(factor);
     }
     if(!g.effect(n,dl.data(),dr.data(),wl.data(),wr.data())){finalDetail_="low rate guest audio failed";return false;}
     for(unsigned i=0;i<n;i++){
      for(unsigned j=0;j<factor;j++){float t=float(j+1)/float(factor);res.l[i*factor+j]=lastEcoL+(wl[i]-lastEcoL)*t;res.r[i*factor+j]=lastEcoR+(wr[i]-lastEcoR)*t;}
      lastEcoL=wl[i];lastEcoR=wr[i];
     }
    }
    unsigned peak=0;for(unsigned i=0;i<B;i++)peak=std::max({peak,peakCode(res.l[i]),peakCode(res.r[i])});maxStat(guestPeak_,peak);
    auto us=(unsigned)std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-start).count();
    totalMicros+=us;maxStat(maxMicros_,us);rendered_.store(++nRendered,std::memory_order_relaxed);avgMicros_.store(unsigned(totalMicros/nRendered),std::memory_order_relaxed);
    if(req.epoch==epoch_.load(std::memory_order_acquire)&&!fault_.load(std::memory_order_acquire)){
     if(!responses_.push(res)){fault_.store(true,std::memory_order_release);overruns_.fetch_add(1,std::memory_order_relaxed);}
    }
   }
   return true;
  };
  auto r=withGuest(path,ProfileCandidate,callback,&stop_);
  if(r.status=="VST not found"&&!stop_.load())r=withGuest(mpc::detail::parentOf(path)+"/"+ProfileAlternate,ProfileCandidate,callback,&stop_);
  signalStartup(r.status);
  if(!stop_.load()){
   fault_.store(true,std::memory_order_release);finalDetail_+=" / "+r.status+" / "+r.detail;
   mpc::log("MODUX FX fail: %s",finalDetail_.c_str());
  }
  else if(finalDetail_!="not started"){finalDetail_="closed by host";}
  ready_.store(false,std::memory_order_release);
 }
 void beginBlock(){
  haveOutput_=false;
  while(const Response* r=responses_.peek()){
   if(r->epoch!=localEpoch_){responses_.pop();continue;}
   if(seq_<LatencyBlocks)break;
   uint32_t wanted=seq_-LatencyBlocks;
   if(r->seq<wanted){responses_.pop();continue;}
   if(r->seq==wanted){playing_=*r;responses_.pop();haveOutput_=true;matched_.fetch_add(1,std::memory_order_relaxed);}
   break;
  }
  if(seq_>=LatencyBlocks&&!haveOutput_&&ready_.load(std::memory_order_acquire)&&!fault_.load(std::memory_order_relaxed))misses_.fetch_add(1,std::memory_order_relaxed);
  building_.epoch=localEpoch_;building_.seq=seq_;building_.hostRate=rate_;
 }
public:
 LegacySafe():mpc::Plugin(info()){
  addParam(mpc::floatParam("output","Output",-40.f,0.f,-3.f,"dB",1));
  std::vector<float> def{-3.f};
  for(unsigned i=0;i<GuestParams;i++){auto& d=params[i];float v=d.def;addParam(mpc::floatParam(d.id,d.ui,0.f,100.f,v,"%",1));def.push_back(v);}
  addParam(mpc::floatParam("bridge_mix","Bridge Mix",0.f,75.f,60.f,"%",1));def.push_back(60.f);
  addParam(mpc::choiceParam("quality","Quality",{"Lite","Eco","Full"},0));def.push_back(0.f);
  const auto root=mpc::detail::parentOf(mpc::pluginFolder());
  if(mpc::detail::baseNameOf(root)=="VST2 Plugins"){
   auto usb=mpc::detail::parentOf(root);
   statusPath_=usb+"/MODUX_M4FQ_0121_STATUS.txt";
   try{
    auto path=usb+"/VST32/"+ProfileCandidate.name;
    worker_=std::thread([this,path]{work(path);});
    // File writes are isolated from the guest-rendering thread.
    logger_=std::thread([this]{while(!stop_.load(std::memory_order_acquire)){
      report(fault_.load()?"dry fallback / worker fault":ready_.load()?"worker running":"starting / no guest");
      for(unsigned n=0;n<40&&!stop_.load(std::memory_order_relaxed);n++)std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }});
    std::unique_lock<std::mutex> lock(startupMutex_);
    if(!startupCV_.wait_for(lock,std::chrono::seconds(13),[&]{return startupDone_;})){
     stop_.store(true,std::memory_order_release);startupStatus_="VST startup timeout";startupDone_=true;
    }
   }catch(...){stop_.store(true,std::memory_order_release);startupStatus_="VST worker failed";}
  }
  addProgram(startupStatus_.substr(0,23).c_str(),def);
  auto direct=def;direct[MixIndex]=0.f;addProgram("Dry path test",direct);
  auto eco=def;eco[QualityIndex]=1.f;addProgram("Eco rate test",eco);
  auto full=def;full[QualityIndex]=2.f;addProgram("Full rate test",full);
  mpc::log("MODUX 0.12.1: %s",startupStatus_.c_str());
 }
 ~LegacySafe() override {
  stop_.store(true,std::memory_order_release);
  if(worker_.joinable())worker_.join();
  if(logger_.joinable())logger_.join();
  report(finalDetail_.c_str());
 }
 void prepare(double sr,int) override{rate_=float(sr);rateStat_.store(unsigned(sr));reset();}
 void reset() override{
  localEpoch_=epoch_.fetch_add(1,std::memory_order_acq_rel)+1;
  frame_=seq_=dryPos_=0;haveOutput_=false;blend_=0.f;previousWetL_=previousWetR_=0.f;
  dryL_.fill(0.f);dryR_.fill(0.f);
  fault_.store(false,std::memory_order_release);
 }
 void process(mpc::ProcessContext& ctx) override{
  const float target=std::clamp(get(MixIndex)*0.01f,0.f,0.75f);
  const float gain=db(get(0));
  mixStat_.store(unsigned(target*100.f),std::memory_order_relaxed);
  bool usable=ready_.load(std::memory_order_acquire)&&(rate_==44100.f||rate_==48000.f);
  unsigned inPeak=0,outPeak=0,channels=0;
  if(ctx.inputs){if(ctx.numInputs>0&&ctx.inputs[0])channels++;if(ctx.numInputs>1&&ctx.inputs[1])channels++;}
  maxStat(channels_,channels);
  for(int i=0;i<ctx.numFrames;i++){
   if(frame_==0)beginBlock();
   float l=(ctx.numInputs>0&&ctx.inputs&&ctx.inputs[0])?ctx.inputs[0][i]:0.f;
   float r=(ctx.numInputs>1&&ctx.inputs&&ctx.inputs[1])?ctx.inputs[1][i]:l;
   l=std::isfinite(l)?std::clamp(l,-4.f,4.f):0.f;r=std::isfinite(r)?std::clamp(r,-4.f,4.f):0.f;
   inPeak=std::max({inPeak,peakCode(l),peakCode(r)});
   building_.l[frame_]=l;building_.r[frame_]=r;
   float dl=dryL_[dryPos_],dr=dryR_[dryPos_];dryL_[dryPos_]=l;dryR_[dryPos_]=r;
   if(++dryPos_==L)dryPos_=0;
   // Latency-matched dry always available after L samples. Smooth success/fallback transitions.
   bool active=usable&&haveOutput_&&!fault_.load(std::memory_order_relaxed);
   blend_+=0.02f*((active?target:0.f)-blend_);
   if(active){previousWetL_=std::clamp(playing_.l[frame_]*gain,-0.9f,0.9f);previousWetR_=std::clamp(playing_.r[frame_]*gain,-0.9f,0.9f);}
   else{previousWetL_*=0.90f;previousWetR_*=0.90f;}
   float ol=dl*(1.f-blend_)+previousWetL_*blend_;
   float orr=dr*(1.f-blend_)+previousWetR_*blend_;
   // At least 25% of latency-matched dry retained, even if guest deliberately returns zero.
   outPeak=std::max({outPeak,peakCode(ol),peakCode(orr)});
   if(ctx.outputs){if(ctx.numOutputs>0&&ctx.outputs[0])ctx.outputs[0][i]=ol;if(ctx.numOutputs>1&&ctx.outputs[1])ctx.outputs[1][i]=orr;}
   if(++frame_==B){
    if(usable&&!fault_.load(std::memory_order_relaxed)){
     building_.quality=unsigned(std::clamp(std::lround(get(QualityIndex)),0l,2l));
     for(unsigned j=0;j<GuestParams;j++)building_.values[j]=getNormalised(j+1);
     if(!requests_.push(building_)){fault_.store(true,std::memory_order_release);overruns_.fetch_add(1,std::memory_order_relaxed);}
     else submitted_.fetch_add(1,std::memory_order_relaxed);
    }
    frame_=0;++seq_;
   }
  }
  calls_.fetch_add(1,std::memory_order_relaxed);maxStat(inputPeak_,inPeak);maxStat(outputPeak_,outPeak);
 }
};
MPC_PLUGIN_ENTRY(LegacySafe)
