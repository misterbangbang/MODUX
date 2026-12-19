#include "mpc_plugin.h"
#include "guest_session.h"
#include "profile.h"
#include "modux_perf.h"
#include <atomic>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <cmath>
#include <chrono>
#include <cstdio>
#include <unistd.h>
namespace {
constexpr unsigned G=kGuestBlock,B=512,L=B*LatencyBlocks,Q=GuestParams+1;
template<class T,unsigned N> class Ring {
 alignas(64) std::atomic<uint32_t> head_{0},tail_{0};
 std::array<T,N> slots_{};
 public:
 bool push(const T& item){auto h=head_.load(std::memory_order_relaxed);if(h-tail_.load(std::memory_order_acquire)>=N)return false;slots_[h&(N-1)]=item;head_.store(h+1,std::memory_order_release);return true;}
 const T* peek() const {auto t=tail_.load(std::memory_order_relaxed);if(t==head_.load(std::memory_order_acquire))return nullptr;return &slots_[t&(N-1)];}
 void pop(){auto t=tail_.load(std::memory_order_relaxed);tail_.store(t+1,std::memory_order_release);}
 unsigned pending()const {auto t=tail_.load(std::memory_order_acquire);auto h=head_.load(std::memory_order_acquire);return std::min(N,h-t);}
};
struct Request {
 uint32_t epoch=0,seq=0;float hostRate=44100;unsigned quality=0;
 std::array<float,GuestParams> values{};unsigned midiCount=0;std::array<GuestMidi,64> midi{};
};
struct Response {uint32_t epoch=0,seq=0;std::array<float,B> l{},r{};};
unsigned peakCode(float x){return (unsigned)std::min(4000000.f,std::abs(x)*1000000.f);}
void maxStat(std::atomic<unsigned>& a,unsigned x){unsigned y=a.load(std::memory_order_relaxed);if(x>y)a.store(x,std::memory_order_relaxed);}
}
class LegacyBassLine final:public mpc::Plugin {
 static mpc::PluginInfo info(){mpc::PluginInfo i;i.name=ProfileName;i.vendor="MODUX";i.uniqueId=ProfileUid;i.version=1302;i.isInstrument=true;i.numInputs=0;i.numOutputs=2;i.latencySamples=L;return i;}
 Ring<Request,32> requests_;Ring<Response,32> responses_;
 Request building_{};Response playing_{};
 unsigned frame_=0; uint32_t seq_=0,localEpoch_=1; float rate_=44100.f,gain_=0.25f,prevL_=0,prevR_=0;bool haveOutput_=false;
 std::atomic<uint32_t> epoch_{1},misses_{0},overruns_{0},rendered_{0},submitted_{0},matched_{0},calls_{0},rateStat_{0},guestRateStat_{0},guestPeak_{0},outputPeak_{0},maxMicros_{0},avgMicros_{0},qualityStat_{0},paramUpdates_{0},noteOn_{0},noteOff_{0};
 std::atomic<unsigned> affinityPolicy_{0},queuePeak_{0},p95us_{0},p99us_{0},overBudget_{0},deadlineUs_{0};
 std::atomic<uint64_t> affinityMask_{0};
 std::atomic<bool> stop_{false},ready_{false},fault_{false},verified_{false};
 std::thread worker_,logger_;std::mutex startupMutex_;std::condition_variable startupCV_;
 bool startupDone_=false;std::string startupStatus_="No guest DLL",statusPath_,finalDetail_="not started";
 static float db(float x){return std::pow(10.f,x/20.f);}
 void report(const char* detail){
  if(statusPath_.empty())return;
  auto tmp=statusPath_+".tmp";FILE* f=std::fopen(tmp.c_str(),"w");if(!f)return;
  std::fprintf(f,"MODUX Legacy BassLine 0.13.2\nstatus=%s\noriginal=TAL-BassLine.dll\nexpected_sha256=45bd8f468eebde06915614ab088c543a3f22e67dc6d0a05ec236072fac0a7e05\nverified_guest=%d ready=%d fault=%d\nPE32 x86 / Windows VST2 / 90 parameter slots\nhost_sample_rate=%u guest_sample_rate=%u\ncallbacks=%u submitted=%u rendered=%u matched=%u late=%u overruns=%u\nMIDI_note_on=%u MIDI_note_off=%u guest_parameter_updates=%u\nguest_peak=%.6f output_peak=%.6f\nquality=%u (0=Lite,1=Eco,2=Full)\nworker_mean_us=%u worker_max_us=%u\n",
   detail,int(verified_.load()),int(ready_.load()),int(fault_.load()),rateStat_.load(),guestRateStat_.load(),calls_.load(),submitted_.load(),rendered_.load(),matched_.load(),misses_.load(),overruns_.load(),noteOn_.load(),noteOff_.load(),paramUpdates_.load(),guestPeak_.load()/1e6,outputPeak_.load()/1e6,qualityStat_.load(),avgMicros_.load(),maxMicros_.load());
  std::fprintf(f,"worker_affinity_policy=%u (0=unchanged,1=fast cores,2=unavailable,3=no topology,4=rejected,5=disabled)\nworker_cpu_mask=0x%llx\nworker_p95_us=%u worker_p99_us=%u (500us histogram, top bin >=31500us)\nworker_deadline_us=%u worker_over_budget=%u request_queue_peak=%u\n",
   affinityPolicy_.load(),static_cast<unsigned long long>(affinityMask_.load()),p95us_.load(),p99us_.load(),deadlineUs_.load(),overBudget_.load(),queuePeak_.load());
  if(std::fflush(f)==0){::fsync(::fileno(f));if(std::fclose(f)==0){std::rename(tmp.c_str(),statusPath_.c_str());return;}}else std::fclose(f);std::remove(tmp.c_str());
 }
 void signalStartup(const std::string& msg){{std::lock_guard<std::mutex> l(startupMutex_);if(startupDone_)return;startupStatus_=msg;startupDone_=true;}startupCV_.notify_one();}
 void work(const std::string& path){
  // Only the guest worker is eligible for affinity; the audio and logging threads are untouched.
  const auto root=mpc::detail::parentOf(mpc::detail::parentOf(path));
  const bool disable=::access((root+"/MODUX_NO_FAST_CORES.txt").c_str(),F_OK)==0;
  const auto affin=disable?moduxperf::AffinityResult{moduxperf::Disabled,0}:moduxperf::configureWorker();
  affinityPolicy_.store(affin.policy);affinityMask_.store(affin.mask);
  auto callback=[&](Guest& g){
   if(g.parameterCount!=GuestParams||g.inputs!=0||g.outputs!=2){finalDetail_="guest ABI mismatch";return false;}
   std::array<float,GuestParams> last{};
   for(unsigned i=0;i<GuestParams;i++){std::string n;if(!g.name(i,n)||n!=params[i].guest||!g.get(i,last[i])){finalDetail_="guest parameter mismatch";return false;}}
   std::array<float,G> warmL{},warmR{};
   if(!g.rate(11025.f)||!g.process(B/4,nullptr,0,warmL.data(),warmR.data())){finalDetail_="guest warmup failed";return false;}
   for(unsigned i=0;i<GuestParams;i++)if(params[i].active&&!g.get(i,last[i]))return false;
   verified_.store(true,std::memory_order_release);ready_.store(true,std::memory_order_release);signalStartup(ProfileReady);finalDetail_="worker running";
   uint32_t prevEpoch=0,nRendered=0;float prevRate=11025.f,lastL=0,lastR=0;unsigned long long totalMicros=0;moduxperf::Histogram histogram;
   std::array<float,G> wl{},wr{};
   while(!stop_.load(std::memory_order_relaxed)){
    const auto* p=requests_.peek();if(!p){std::this_thread::sleep_for(std::chrono::microseconds(400));continue;}
    maxStat(queuePeak_,requests_.pending());Request req=*p;requests_.pop();
    if(req.epoch!=epoch_.load(std::memory_order_acquire)||fault_.load())continue;
    auto start=std::chrono::steady_clock::now();
    unsigned factor=req.quality==2?1:req.quality==1?2:4;float gr=req.hostRate/float(factor);
    if(gr!=prevRate){if(!g.rate(gr)){finalDetail_="sample rate failed";return false;}prevRate=gr;lastL=lastR=0;last.fill(-1.f);}
    guestRateStat_.store(unsigned(gr));qualityStat_.store(req.quality);
    if(req.epoch!=prevEpoch){if(prevEpoch){if(!g.panic()){finalDetail_="panic failed";return false;}last.fill(-1.f);}prevEpoch=req.epoch;lastL=lastR=0;}
    for(unsigned i=0;i<GuestParams;i++)if(params[i].active&&std::abs(last[i]-req.values[i])>0.000001f){if(!g.set(i,req.values[i])){finalDetail_="guest parameter failed";return false;}last[i]=req.values[i];paramUpdates_.fetch_add(1);}
    Response res;res.epoch=req.epoch;res.seq=req.seq;
    const unsigned n=B/factor;
    for(unsigned offset=0;offset<n;offset+=G){
     const unsigned len=std::min(G,n-offset);std::array<GuestMidi,64> midi{};unsigned count=0;
     for(unsigned i=0;i<req.midiCount;i++){auto m=req.midi[i];m.offset/=factor;if(m.offset>=offset&&m.offset<offset+len){m.offset-=offset;midi[count++]=m;}}
     if(!g.process(len,midi.data(),count,wl.data(),wr.data())){finalDetail_="guest audio or MIDI failed";return false;}
     for(unsigned i=0;i<count;i++){auto m=midi[i];if((m.status&0xf0)==0x90&&m.data2)noteOn_.fetch_add(1);else if((m.status&0xf0)==0x80||((m.status&0xf0)==0x90&&!m.data2))noteOff_.fetch_add(1);}
     for(unsigned i=0;i<len;i++){for(unsigned j=0;j<factor;j++){float t=float(j+1)/factor;unsigned idx=(offset+i)*factor+j;res.l[idx]=lastL+(wl[i]-lastL)*t;res.r[idx]=lastR+(wr[i]-lastR)*t;}lastL=wl[i];lastR=wr[i];}
    }
    unsigned peak=0;for(unsigned i=0;i<B;i++)peak=std::max({peak,peakCode(res.l[i]),peakCode(res.r[i])});maxStat(guestPeak_,peak);
    auto us=unsigned(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-start).count());totalMicros+=us;maxStat(maxMicros_,us);rendered_.store(++nRendered);avgMicros_.store(unsigned(totalMicros/nRendered));
    const unsigned budget=unsigned(B*1000000.0/req.hostRate);
    deadlineUs_.store(budget);if(us>budget)overBudget_.fetch_add(1);
    histogram.add(us);
    if((nRendered&63u)==0){p95us_.store(histogram.percentile(95));p99us_.store(histogram.percentile(99));}
    if(req.epoch==epoch_.load(std::memory_order_acquire)&&!fault_.load()){if(!responses_.push(res)){fault_.store(true);overruns_.fetch_add(1);}}
   }
   p95us_.store(histogram.percentile(95));p99us_.store(histogram.percentile(99));return true;
  };
  auto r=withGuest(path,ProfileCandidate,callback,&stop_);
  if(r.status=="VST not found"&&!stop_.load())r=withGuest(mpc::detail::parentOf(path)+"/"+ProfileAlternate,ProfileCandidate,callback,&stop_);
  signalStartup(r.status);if(!stop_.load()){fault_.store(true);finalDetail_+=" / "+r.status+" / "+r.detail;}else if(finalDetail_!="not started")finalDetail_="closed by host";ready_.store(false);
 }
 void beginBlock(){
  haveOutput_=false;while(const Response* r=responses_.peek()){
   if(r->epoch!=localEpoch_){responses_.pop();continue;}if(seq_<LatencyBlocks)break;uint32_t wanted=seq_-LatencyBlocks;
   if(r->seq<wanted){responses_.pop();continue;}if(r->seq==wanted){playing_=*r;responses_.pop();haveOutput_=true;matched_.fetch_add(1);}break;
  }
  if(seq_>=LatencyBlocks&&!haveOutput_&&ready_.load()&&!fault_.load())misses_.fetch_add(1);
  building_.epoch=localEpoch_;building_.seq=seq_;building_.hostRate=rate_;building_.midiCount=0;
 }
 void addMidi(const mpc::MidiEvent& m){
  if(!(m.isNoteOn()||m.isNoteOff()||m.isController()||m.isPitchBend()))return;
  if(building_.midiCount>=building_.midi.size()){fault_.store(true);overruns_.fetch_add(1);return;}
  building_.midi[building_.midiCount++]={frame_,static_cast<uint8_t>(m.status()),m.data[1],m.data[2]};
 }
 #include "musical_presets.inc"
 public:
 LegacyBassLine():mpc::Plugin(info()){
  addParam(mpc::floatParam("output","Output",-40,0,-12,"dB",1));std::vector<float> def{-12};
  for(auto& d:params){addParam(mpc::floatParam(d.id,d.ui,0,100,d.def,"%",1));def.push_back(d.def);}
  addParam(mpc::choiceParam("quality","Quality",{"Lite","Eco","Full"},0));def.push_back(0);
  auto root=mpc::detail::parentOf(mpc::pluginFolder());
  if(mpc::detail::baseNameOf(root)=="VST2 Plugins"){
   auto usb=mpc::detail::parentOf(root);static std::atomic<unsigned> instance{0};
   statusPath_=usb+"/MODUX_M4BL_0132_STATUS_"+std::to_string(::getpid())+"_"+std::to_string(instance.fetch_add(1)+1)+".txt";
   try{worker_=std::thread([this,usb]{work(usb+"/VST32/"+ProfileCandidate.name);});
    logger_=std::thread([this]{while(!stop_.load()){report(fault_.load()?"silence / worker fault":ready_.load()?"worker running":"starting / no guest");for(unsigned n=0;n<40&&!stop_.load();n++)std::this_thread::sleep_for(std::chrono::milliseconds(100));}});
    std::unique_lock<std::mutex> lock(startupMutex_);if(!startupCV_.wait_for(lock,std::chrono::seconds(15),[&]{return startupDone_;})){stop_.store(true);startupStatus_="VST startup timeout";startupDone_=true;}
   }catch(...){stop_.store(true);startupStatus_="VST worker failed";}
  }
  addProgram(startupStatus_.substr(0,23).c_str(),def);auto eco=def;eco[Q]=1;addProgram("Eco rate test",eco);auto full=def;full[Q]=2;addProgram("Full rate test",full);addMusicalPrograms(def);
 }
 ~LegacyBassLine()override{stop_.store(true);if(worker_.joinable())worker_.join();if(logger_.joinable())logger_.join();report(finalDetail_.c_str());}
 void prepare(double sr,int)override{rate_=float(sr);rateStat_.store(unsigned(sr));reset();}
 void reset()override{localEpoch_=epoch_.fetch_add(1)+1;frame_=seq_=0;haveOutput_=false;prevL_=prevR_=0;gain_=db(get(0));fault_.store(false);}
 void process(mpc::ProcessContext& ctx)override{
  bool usable=ready_.load()&&(rate_==44100.f||rate_==48000.f);float target=db(get(0));unsigned outPeak=0;int k=0;
  for(int i=0;i<ctx.numFrames;i++){if(frame_==0)beginBlock();while(k<ctx.numMidiEvents&&ctx.midi[k].sampleOffset<=i)addMidi(ctx.midi[k++]);gain_+=.002f*(target-gain_);
   if(usable&&haveOutput_&&!fault_.load()){prevL_=std::clamp(playing_.l[frame_]*gain_,-.9f,.9f);prevR_=std::clamp(playing_.r[frame_]*gain_,-.9f,.9f);}else{prevL_*=.9f;prevR_*=.9f;}
   if(ctx.outputs){if(ctx.numOutputs>0&&ctx.outputs[0])ctx.outputs[0][i]=prevL_;if(ctx.numOutputs>1&&ctx.outputs[1])ctx.outputs[1][i]=prevR_;}
   outPeak=std::max({outPeak,peakCode(prevL_),peakCode(prevR_)});
   if(++frame_==B){if(usable&&!fault_.load()){building_.quality=unsigned(std::clamp(std::lround(get(Q)),0l,2l));for(unsigned j=0;j<GuestParams;j++)building_.values[j]=getNormalised(j+1);if(!requests_.push(building_)){fault_.store(true);overruns_.fetch_add(1);}else submitted_.fetch_add(1);}frame_=0;++seq_;}
  }
  calls_.fetch_add(1);maxStat(outputPeak_,outPeak);
 }
};
MPC_PLUGIN_ENTRY(LegacyBassLine)
