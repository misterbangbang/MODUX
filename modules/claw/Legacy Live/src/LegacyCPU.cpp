#include "mpc_plugin.h"
#include "claw_session.h"
#include <atomic>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <cmath>
#include <chrono>
// Original Claw VST2 runs in a persistent, worker-owned x86/Win32 guest.
// The host thread queues MIDI and real guest parameter values, consumes timestamped
// audio, never runs guest code, waits, allocates, or substitutes samples.
namespace {
constexpr unsigned B=kGuestBlock, LatencyBlocks=8, GuestParams=22;
struct ParamDesc {const char* id;const char* ui;const char* guest;float def;};
constexpr ParamDesc params[GuestParams]={
 {"portamento","Portamento","PORTAMENTO_SPEED",72.71f},{"octave","Octave","OCTAVE",50.f},
 {"tune","Tune","TUNE",50.f},{"wave","Wave","WAVE",19.07f},
 {"pwm","PWM","PWM",44.68f},{"cutoff","Cutoff","CUTOFF",89.03f},
 {"resonance","Resonance","RESONANCE",57.43f},{"envmod","Env Mod","ENVMOD",2.88f},
 {"decay","Decay","DECAY",99.52f},{"accent","Accent","ACCENT",0.f},
 {"drive","Drive","DRIVE",61.92f},{"vstvolume","VST Volume","VOLUME",78.74f},
 {"pan","Pan","PAN",50.98f},{"pwmmode","PWM Mode","PWM_MODE",11.61f},
 {"filtertype","Filter Type","FLT_TYPE",23.15f},{"cutoffvel","Cutoff Vel","CUTOFF_VEL",49.49f},
 {"accentvel","Accent Vel","ACCENT_VEL",0.f},{"drivevel","Drive Vel","DRIVE_VEL",4.93f},
 {"panmode","Pan Mode","PAN_MODE",0.f},{"delaylevel","Delay Level","DELAY_LEVEL",33.77f},
 {"delaytime","Delay Time","DELAY_TIME",27.97f},{"delayfeedback","Delay Feed","DELAY_FEEDBACK",51.55f}};
template<class T,unsigned N> class Ring {
 static_assert((N&(N-1))==0,"power of two");
 alignas(64) std::atomic<uint32_t> head_{0},tail_{0};
 std::array<T,N> slots_{};
public:
 bool push(const T& item){auto h=head_.load(std::memory_order_relaxed);if(h-tail_.load(std::memory_order_acquire)>=N)return false;slots_[h&(N-1)]=item;head_.store(h+1,std::memory_order_release);return true;}
 const T* peek() const {auto t=tail_.load(std::memory_order_relaxed);if(t==head_.load(std::memory_order_acquire))return nullptr;return &slots_[t&(N-1)];}
 void pop(){auto t=tail_.load(std::memory_order_relaxed);tail_.store(t+1,std::memory_order_release);}
};
struct Request {
 uint32_t epoch=0,seq=0;float rate=44100;
 std::array<float,GuestParams> values{};
 unsigned midiCount=0;std::array<GuestMidi,64> midi{};
};
struct Response {
 uint32_t epoch=0,seq=0;std::array<float,B> l{},r{};
};
}
class LegacyLive final: public mpc::Plugin {
 static mpc::PluginInfo info(){
  mpc::PluginInfo i;i.name="Legacy Live";i.vendor="MODUX";i.uniqueId=MPC_FOURCC('M','3','9','L');i.version=901;i.isInstrument=true;i.numInputs=0;i.numOutputs=2;i.latencySamples=B*LatencyBlocks;return i;
 }
 Ring<Request,32> requests_;
 Ring<Response,32> responses_;
 Request building_{};
 Response playing_{};
 unsigned frame_=0;
 uint32_t seq_=0,localEpoch_=1;
 float rate_=44100,gain_=0.25f;
 bool haveOutput_=false;
 std::atomic<uint32_t> epoch_{1},misses_{0},overruns_{0},rendered_{0};
 std::atomic<bool> stop_{false},ready_{false},fault_{false};
 std::thread worker_;
 std::mutex startupMutex_;
 std::condition_variable startupCV_;
 bool startupDone_=false;
 std::string startupStatus_="Claw not found";
 static float db(float x){return std::pow(10.f,x/20.f);}
 void signalStartup(const std::string& msg){
  {std::lock_guard<std::mutex> l(startupMutex_);if(startupDone_)return;startupStatus_=msg;startupDone_=true;}
  startupCV_.notify_one();
 }
 void work(const std::string& path){
  auto callback=[&](Guest& g){
   std::array<float,GuestParams> last{};
   for(unsigned i=0;i<GuestParams;i++){
    std::string n;
    if(!g.name(i,n)||n!=params[i].guest||!g.get(i,last[i]))return false;
   }
   ready_.store(true,std::memory_order_release);
   signalStartup("Claw LIVE READY");
   uint32_t prevEpoch=0;
   float prevRate=44100.f;
   uint32_t nRendered=0;
   auto total=std::chrono::nanoseconds::zero(),worst=std::chrono::nanoseconds::zero();
   while(!stop_.load(std::memory_order_relaxed)){
    const auto* p=requests_.peek();
    if(!p){std::this_thread::sleep_for(std::chrono::microseconds(400));continue;}
    Request req=*p;requests_.pop();
    if(req.epoch!=epoch_.load(std::memory_order_acquire)||fault_.load(std::memory_order_acquire))continue;
    auto start=std::chrono::steady_clock::now();
    if(req.rate!=prevRate){if(!g.rate(req.rate))return false;prevRate=req.rate;last.fill(-1.f);}
    if(req.epoch!=prevEpoch){
     if(prevEpoch){if(!g.panic())return false;last.fill(-1.f);}
     prevEpoch=req.epoch;
    }
    for(unsigned i=0;i<GuestParams;i++)if(std::abs(last[i]-req.values[i])>0.000001f){
     if(!g.set(i,req.values[i]))return false;
     last[i]=req.values[i];
    }
    Response res;res.epoch=req.epoch;res.seq=req.seq;
    if(!g.process(B,req.midi.data(),req.midiCount,res.l.data(),res.r.data()))return false;
    auto elapsed=std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-start);
    total+=elapsed;worst=std::max(worst,elapsed);
    ++nRendered;rendered_.store(nRendered,std::memory_order_relaxed);
    if(req.epoch==epoch_.load(std::memory_order_acquire)&&!fault_.load(std::memory_order_acquire)){
     if(!responses_.push(res)){fault_.store(true,std::memory_order_release);overruns_.fetch_add(1,std::memory_order_relaxed);}
    }
   }
   if(nRendered)mpc::log("MODUX LIVE blocks=%u avgWorkerMs=%.3f maxWorkerMs=%.3f missing=%u overrun=%u",nRendered,std::chrono::duration<double,std::milli>(total).count()/nRendered,std::chrono::duration<double,std::milli>(worst).count(),misses_.load(),overruns_.load());
   return true;
  };
  auto r=withClaw(path,callback,&stop_);
  if(r.status=="Claw not found"&&!stop_.load()){
   const auto dir=mpc::detail::parentOf(path);
   r=withClaw(dir+"/Claw(1).dll",callback,&stop_);
  }
  signalStartup(r.status);
  if(!stop_.load()){fault_.store(true,std::memory_order_release);mpc::log("MODUX LIVE ended: %s / %s (late=%u)",r.status.c_str(),r.detail.c_str(),misses_.load());}
  ready_.store(false,std::memory_order_release);
 }
 void beginBlock(){
  haveOutput_=false;
  // Drain stale responses, keeping a future response in the ring.
  while(const Response* r=responses_.peek()){
   if(r->epoch!=localEpoch_){responses_.pop();continue;}
   if(seq_<LatencyBlocks)break;
   uint32_t wanted=seq_-LatencyBlocks;
   if(r->seq<wanted){responses_.pop();continue;}
   if(r->seq==wanted){playing_=*r;responses_.pop();haveOutput_=true;}
   break;
  }
  if(seq_>=LatencyBlocks&&!haveOutput_&&ready_.load(std::memory_order_acquire)&&!fault_.load(std::memory_order_relaxed))misses_.fetch_add(1,std::memory_order_relaxed);
  building_.epoch=localEpoch_;building_.seq=seq_;building_.rate=rate_;building_.midiCount=0;
 }
 void addMidi(const mpc::MidiEvent& m){
  if(!(m.isNoteOn()||m.isNoteOff()||m.isController()||m.isPitchBend()))return;
  if(building_.midiCount>=building_.midi.size()){
   fault_.store(true,std::memory_order_release);overruns_.fetch_add(1,std::memory_order_relaxed);return;
  }
  building_.midi[building_.midiCount++]={frame_,static_cast<uint8_t>(m.status()),m.data[1],m.data[2]};
 }
 #include "musical_presets.inc"
public:
 LegacyLive():mpc::Plugin(info()){
  addParam(mpc::floatParam("output","Output",-40.f,0.f,-12.f,"dB",1));
  std::vector<float> def{-12.f};
  for(auto& d:params){addParam(mpc::floatParam(d.id,d.ui,0.f,100.f,d.def,"%",1));def.push_back(d.def);}
  const auto root=mpc::detail::parentOf(mpc::pluginFolder());
  if(mpc::detail::baseNameOf(root)=="VST2 Plugins"){
   try{
    auto path=mpc::detail::parentOf(root)+"/VST32/Claw.dll";
    worker_=std::thread([this,path]{work(path);});
    std::unique_lock<std::mutex> lock(startupMutex_);
    if(!startupCV_.wait_for(lock,std::chrono::seconds(13),[&]{return startupDone_;})){
     stop_.store(true,std::memory_order_release);startupStatus_="Claw startup timeout";startupDone_=true;
    }
   }catch(...){stop_.store(true,std::memory_order_release);startupStatus_="Claw worker failed";}
  }
  addProgram(startupStatus_.substr(0,23).c_str(),def);
  addProgram("22 original controls",def);
  addProgram("Buffer 2048 frames",def);
  addMusicalPrograms(def);
  mpc::log("MODUX Legacy Live 0.9.1 %s",startupStatus_.c_str());
 }
 ~LegacyLive() override {
  stop_.store(true,std::memory_order_release);
  if(worker_.joinable())worker_.join();
  mpc::log("MODUX LIVE close: rendered=%u missing=%u overrun=%u",rendered_.load(),misses_.load(),overruns_.load());
 }
 void prepare(double sr,int) override{
  rate_=float(sr);reset();
 }
 void reset() override{
  localEpoch_=epoch_.fetch_add(1,std::memory_order_acq_rel)+1;
  frame_=seq_=0;building_.midiCount=0;haveOutput_=false;
  fault_.store(false,std::memory_order_release);
  gain_=db(get(0));
 }
 void process(mpc::ProcessContext& ctx) override{
  float target=db(get(0));
  bool usable=ready_.load(std::memory_order_acquire)&&(rate_==44100.f||rate_==48000.f||rate_==96000.f);
  int k=0;
  for(int i=0;i<ctx.numFrames;i++){
   if(frame_==0)beginBlock();
   while(k<ctx.numMidiEvents&&ctx.midi[k].sampleOffset<=i)addMidi(ctx.midi[k++]);
   gain_+=0.002f*(target-gain_);
   const bool active=usable&&haveOutput_&&!fault_.load(std::memory_order_relaxed);
   float l=active?std::clamp(playing_.l[frame_]*gain_*0.5f,-0.9f,0.9f):0.f;
   float r=active?std::clamp(playing_.r[frame_]*gain_*0.5f,-0.9f,0.9f):0.f;
   if(ctx.numOutputs>0&&ctx.outputs[0])ctx.outputs[0][i]=l;
   if(ctx.numOutputs>1&&ctx.outputs[1])ctx.outputs[1][i]=r;
   if(++frame_==B){
    if(usable&&!fault_.load(std::memory_order_relaxed)){
     for(unsigned j=0;j<GuestParams;j++)building_.values[j]=getNormalised(j+1);
     if(!requests_.push(building_)){fault_.store(true,std::memory_order_release);overruns_.fetch_add(1,std::memory_order_relaxed);}
    }
    frame_=0;++seq_;
   }
  }
 }
};
MPC_PLUGIN_ENTRY(LegacyLive)
