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
 uint32_t epoch=0,seq=0;float hostRate=44100;bool full=false;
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
  mpc::PluginInfo i;i.name=ProfileName;i.vendor="MODUX";i.uniqueId=ProfileUid;i.version=1200;i.isInstrument=false;i.numInputs=2;i.numOutputs=2;i.latencySamples=L;return i;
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
 std::atomic<uint32_t> epoch_{1},misses_{0},overruns_{0},rendered_{0},submitted_{0},matched_{0},calls_{0},rateStat_{0},guestRateStat_{0},inputPeak_{0},guestPeak_{0},outputPeak_{0},maxMicros_{0},avgMicros_{0},channels_{0};
 std::atomic<bool> stop_{false},ready_{false},fault_{false};
 std::thread worker_;
 std::mutex startupMutex_;
 std::condition_variable startupCV_;
 bool startupDone_=false;
 std::string startupStatus_="Dry (no DLL)", statusPath_;
 // Written only by the worker or by destructor, never by audio callback.
 std::string finalDetail_="not started";
 static float db(float x){return std::pow(10.f,x/20.f);}
 void report(const char* detail) {
  if(statusPath_.empty())return;
  FILE* f=std::fopen(statusPath_.c_str(),"w");
  if(!f)return;
  std::fprintf(f,"MODUX Legacy Flanger 0.12\nstatus=%s\nready=%d fault=%d\nhost_sample_rate=%u guest_sample_rate=%u\ncallbacks=%u input_channels_seen=%u\nsubmitted=%u rendered=%u matched=%u late=%u overruns=%u\ninput_peak=%.6f guest_peak=%.6f output_peak=%.6f\nworker_mean_us=%u worker_max_us=%u\n",
   detail,int(ready_.load()),int(fault_.load()),rateStat_.load(),guestRateStat_.load(),calls_.load(),channels_.load(),submitted_.load(),rendered_.load(),matched_.load(),misses_.load(),overruns_.load(),inputPeak_.load()/1e6,guestPeak_.load()/1e6,outputPeak_.load()/1e6,avgMicros_.load(),maxMicros_.load());
  std::fclose(f);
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
   auto reportAt=std::chrono::steady_clock::now();
   std::array<float,G> dl{},dr{},wl{},wr{};
   while(!stop_.load(std::memory_order_relaxed)){
    auto now=std::chrono::steady_clock::now();
    if(now>=reportAt){report(fault_.load()?"dry fallback / queue fault":"worker running");reportAt=now+std::chrono::seconds(2);}
    const auto* p=requests_.peek();
    if(!p){std::this_thread::sleep_for(std::chrono::microseconds(400));continue;}
    Request req=*p;requests_.pop();
    if(req.epoch!=epoch_.load(std::memory_order_acquire)||fault_.load(std::memory_order_acquire))continue;
    auto start=std::chrono::steady_clock::now();
    float guestRate=req.hostRate*(req.full?1.f:0.5f);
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
     last[i]=req.values[i];
    }
    Response res;res.epoch=req.epoch;res.seq=req.seq;
    if(req.full){
     for(unsigned offset=0;offset<B;offset+=G)
      if(!g.effect(G,req.l.data()+offset,req.r.data()+offset,res.l.data()+offset,res.r.data()+offset)){finalDetail_="full guest audio failed";return false;}
    }else{
     // Half-rate diagnostic: two-sample average and linear interpolation back to stereo host rate.
     for(unsigned i=0;i<G;i++){dl[i]=0.5f*(req.l[2*i]+req.l[2*i+1]);dr[i]=0.5f*(req.r[2*i]+req.r[2*i+1]);}
     if(!g.effect(G,dl.data(),dr.data(),wl.data(),wr.data())){finalDetail_="eco guest audio failed";return false;}
     for(unsigned i=0;i<G;i++){res.l[2*i]=0.5f*(lastEcoL+wl[i]);res.r[2*i]=0.5f*(lastEcoR+wr[i]);res.l[2*i+1]=lastEcoL=wl[i];res.r[2*i+1]=lastEcoR=wr[i];}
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
  ready_.store(false,std::memory_order_release);report(finalDetail_.c_str());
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
  addParam(mpc::choiceParam("quality","Quality",{"Eco","Full"},0));def.push_back(0.f);
  const auto root=mpc::detail::parentOf(mpc::pluginFolder());
  if(mpc::detail::baseNameOf(root)=="VST2 Plugins"){
   auto usb=mpc::detail::parentOf(root);
   statusPath_=usb+"/MODUX_M4FL_012_STATUS.txt";
   try{
    auto path=usb+"/VST32/"+ProfileCandidate.name;
    worker_=std::thread([this,path]{work(path);});
    std::unique_lock<std::mutex> lock(startupMutex_);
    if(!startupCV_.wait_for(lock,std::chrono::seconds(13),[&]{return startupDone_;})){
     stop_.store(true,std::memory_order_release);startupStatus_="VST startup timeout";startupDone_=true;
    }
   }catch(...){stop_.store(true,std::memory_order_release);startupStatus_="VST worker failed";}
  }
  addProgram(startupStatus_.substr(0,23).c_str(),def);
  auto direct=def;direct[MixIndex]=0.f;addProgram("Dry path test",direct);
  auto full=def;full[QualityIndex]=1.f;addProgram("Full rate test",full);
  mpc::log("MODUX 0.12: %s",startupStatus_.c_str());
 }
 ~LegacySafe() override {
  stop_.store(true,std::memory_order_release);
  if(worker_.joinable())worker_.join();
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
     building_.full=get(QualityIndex)>0.5f;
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
