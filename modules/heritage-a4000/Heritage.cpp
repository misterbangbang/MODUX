// MODUX Heritage A4000 experimental MPC adaptor, GPL-3.0-only.
// Uses the unmodified A-Series emulation core (sneak-thief, GPL-3.0).
// The worker owns the emulated board; the realtime host callback only moves fixed-size
// audio / MIDI packets. No proprietary firmware or Yamaha artwork is distributed; PCM bank is original.
#include "mpc_plugin.h"
#include "a4000.hpp"
#include <thread>
#include <atomic>
#include <array>
#include <chrono>
#include <fstream>
#include <algorithm>
#include <cstdio>
#include <sstream>
#include <functional>
#include <unistd.h>
namespace {
constexpr unsigned B=256,D=8, Q=32, NKEY=19;
constexpr int NWAVE=5, NINST=10, NPROGRAM=NWAVE+NINST;
constexpr const char* instruments[NINST]={"BASS","BELLS","EPKEYS","FMKEYS","MARIMBA","ORGAN","PAD","PLUCK","STRINGS","SUBBASS"};
constexpr const char* instLabels[NINST]={"Analog Bass","Glass Bells","Electric Keys","FM Keys","Marimba","Drawbar Organ","Soft Pad","String Pluck","Slow Strings","Sub Bass"};
constexpr const char* waveNames[NWAVE]={"Sine", "Saw Up", "Square", "Triangle", "Pulse 3"};
constexpr const char* sampleNames[NWAVE]={"sine wave", "saw up", "square", "triangle", "pulse 3"};
// Yamaha native Object Link protocol, as documented by A-Series EditorModel.
// Link the already-resident factory waves to five separate original programs.
void linkWave(a4000::Board& b,int i) {
 std::string msg="\xf0\x43\x10\x58\x04";
 char no[8];std::snprintf(no,sizeof(no),"%03d",i+1);std::string name=no;name.resize(16,' ');msg+=name;msg+=char(20);
 name=i<NWAVE?sampleNames[i]:instruments[i-NWAVE];name.resize(16,' ');msg+=name;msg+=char(16);msg+=char(1);msg+=char(0xf7);
 b.serial_input(msg);
}
void selectWave(a4000::Board& b,int i){std::string msg;msg+=char(0xc0);msg+=char(i);b.serial_input(msg);}

template<class T> struct Ring {
 std::array<T,Q> a{};std::atomic<unsigned> h{0},t{0};
 bool push(const T& v){unsigned k=h.load(std::memory_order_relaxed);if(k-t.load(std::memory_order_acquire)>=Q)return false;a[k%Q]=v;h.store(k+1,std::memory_order_release);return true;}
 const T* peek(){unsigned k=t.load(std::memory_order_relaxed);return k==h.load(std::memory_order_acquire)?nullptr:&a[k%Q];}
 void pop(){t.fetch_add(1,std::memory_order_release);}
};
struct Audio{unsigned generation=0,seq=0;std::array<float,B> l{},r{};};
struct Req{unsigned generation=0,seq=0;double sr=44100;std::array<int,5> enc{};std::array<bool,NKEY> keys{};bool panic=false;int wave=0,requestedInst=0,requestedWave=0,requestedSource=0;unsigned count=0;std::array<mpc::MidiEvent,128> midi{};};
constexpr const char* keys[NKEY]={"F1","F2","F3","F4","F5","F6","Command","Assignable","Audition","Play","Edit","Rec","Disk","Utility","Push 1","Push 2","Push 3","Push 4","Push 5"};
void key(a4000::Board& b,unsigned i,bool pressed){b.set_key(i<8?0:i<14?1:2,i<8?i:i<14?i-8:i-14,pressed);}
void advance(a4000::Board& b,double seconds){std::array<int16_t,2048> tmp{};for(unsigned i=0;i<unsigned(seconds*100+.5);++i){b.run_cycles(280000);while(b.audio_available())b.audio_take(tmp.data(),std::min<size_t>(1024,b.audio_available()));}}
// LCD match tables and protocol derived from A-Series EditorModel / PluginProcessor (GPL-3.0).
bool lcd_rows(const rs7000lcd::Frame& f, const char* const* rows, int n, int x0, int y0, int w)
{
    if (f.width < x0 + w || f.height < y0 + n) return false;
    for (int r = 0; r < n; r++)
        for (int x = 0; x < w; x++) {
            const char c = rows[r][x / 4];
            const int nib = std::isdigit(uint8_t(c)) ? c - '0' : c - 'a' + 10;
            if (((nib >> (3 - x % 4)) & 1) != (f.at(x0 + x, y0 + r) != 0)) return false;
        }
    return true;
}

bool screen(a4000::Board& b,int what){
    static const char* const disk[9] = {"c21c880f08020000", "2222900880020000", "2220900888020000", "2220a008887a4000", "221cc3e888828000",
                                        "2202a00888730000", "22029008880b0000", "22229008880a8000", "c21c880f08f24000"};
    static const char* const import[9] = {"c21c880200000000", "2222900200000010", "2220900200000010", "2220a00234f1cb38", "221cc3e22a8a2c90",
                                          "2202a0022a8a2810", "220290022af22810", "222290022a822810", "c21c88022a81c80c"};
    static const char* const ask[10] = {"ffffffffffffffffffffffffffffffffffffffff", "c000000000000000000000000000000000000000",
        "dfffffffffffffffffffffffffffffffffffffff", "ddf7ffffffdff0779ff8ffffffffffffffffffff", "ddf7ffffffdff7ffdff77fffffffffffffffffff",
        "ddf70c38d38ff7f7de3f7fffffffffffffffffff", "ddf755d74ddff0f7dddeffffffffffffffffffff", "ddf754375fdff7f7dc1dffffffffffffffffffff",
        "dff755f75fdff7f7ddffffffffffffffffffffff", "ddf755f8dfe7f7f7de1dffffffffffffffffffff"};
    static const char* const label[8] = {"0000000000", "fc7fffffff", "ee6dd1cc63", "cf6c96b5b7", "afed51b477", "876dd7b5b7", "ee6dd7cdb7", "fc7fffffff"};

 const auto f=b.lcd_frame();
 switch(what){case 0:return lcd_rows(f,disk,9,26,3,64);case 1:return lcd_rows(f,import,9,26,3,64);
 case 2:return lcd_rows(f,ask,10,0,57,160);case 3:return lcd_rows(f,label,8,200,72,40);}
 return false;
}
void press(a4000::Board& b,int k){key(b,k,true);advance(b,.15);key(b,k,false);advance(b,.45);}
void turn(a4000::Board& b,int k,int n){for(int i=0;i<std::abs(n);i++){b.encoder(k,n>0?1:-1);advance(b,.04);}advance(b,.25);}
bool page(a4000::Board& b,int want,int k){for(int i=0;i<5;i++){if(screen(b,want))return true;press(b,k);}return screen(b,want);}
bool waitScreen(a4000::Board& b,int want,bool match,std::atomic<bool>& stop,int ticks=80){
 for(int i=0;i<ticks&&!stop;i++){if(screen(b,want)==match)return true;advance(b,.05);}return false;
}
std::string padded(std::string s,int n){s.resize(n,' ');return s;}
std::string objectList(a4000::Board& b,std::atomic<bool>& stop){
 b.take_midi_out();std::string req="\xf0\x43\x20\x7a";req+=padded("LM  0474OL",10);req+=padded("Object List",16);req+=char(0xf7);b.serial_input(req);
 std::string wire;
 for(int k=0;k<120&&!stop;k++){advance(b,.05);wire+=b.take_midi_out();if(!wire.empty()&&wire.back()==char(0xf7))break;}
 // Decode the official nibble-packed bulk-dump frames.
 auto start=wire.find(std::string("\xf0\x43",2));if(start==std::string::npos||wire.size()<start+6)return {};
 wire.erase(0,start);
 std::string nib;size_t i=4;bool first=true;
 while(i+2<wire.size()&&uint8_t(wire[i])<128){size_t cnt=(uint8_t(wire[i])<<7)|uint8_t(wire[i+1]);size_t b0=i+2,b1=b0+cnt;if(b1>=wire.size())break;
  size_t off=first?26:0;if(cnt>=off)nib+=wire.substr(b0+off,cnt-off);first=false;i=b1+1;}
 std::string data;for(size_t k=0;k+1<nib.size();k+=2)data+=char((uint8_t(nib[k])<<4)|(uint8_t(nib[k+1])&15));
 return data;
}
void tune(a4000::Board& b,const char* sample){
 std::string msg="\xf0\x43\x10\x58\x00";msg+=padded(sample,16);msg+=char(16);msg+=char(0xf7);
 auto edit=[&](int p2,int p3,int value){msg+="\xf0\x43\x10\x58\x01";msg+=char(2);msg+=char(p2);msg+=char(p3);msg+=std::string(3,'\0');msg+=char(value>>4);msg+=char(value&15);msg+=char(0xf7);};
 edit(6,0,60);edit(6,1,60);edit(11,0,0);edit(10,0,127);
 b.serial_input(msg);
}
bool importBank(a4000::Board& b,std::atomic<bool>& stop,std::string& err,const std::function<void(const std::string&)>& trace){
 trace("Opening disk page");
 press(b,12);if(!page(b,0,4)){err="Disk page";return false;}
 turn(b,1,-24);turn(b,1,5);turn(b,2,-1);advance(b,.5);turn(b,2,1);advance(b,2.5);
 trace("Mount attempted at SCSI 5");
 if(!page(b,1,5)){err="Import page";return false;}
 trace("Import page reached");
 turn(b,1,8);turn(b,3,-40);
 if(!screen(b,3))turn(b,3,1);
 for(int i=0;i<NINST&&!stop;i++){
   trace(std::string("Importing ")+instruments[i]);
   if(i)turn(b,3,1);
   if(!screen(b,3)){err=std::string("File selection: ")+instruments[i];return false;}
   press(b,17);
   if(!waitScreen(b,2,true,stop)){err=std::string("Import dialog: ")+instruments[i];return false;}
   press(b,18);advance(b,2.5);
   if(!waitScreen(b,2,false,stop,160)){err=std::string("Import completion: ")+instruments[i];return false;}
 }
 if(stop)return false;
 press(b,9);
 trace("Verifying imported sample names");
 std::string objects;
 for(int attempt=0;attempt<3&&!stop;attempt++){objects=objectList(b,stop);bool all=true;for(auto n:instruments)if(objects.find(n)==std::string::npos)all=false;if(all)break;advance(b,.5);}
 for(auto n:instruments)if(objects.find(n)==std::string::npos){err=std::string("Object missing: ")+n;return false;}
 trace("All 10 samples verified");
 for(int i=0;i<NINST&&!stop;i++){linkWave(b,NWAVE+i);advance(b,.6);tune(b,instruments[i]);advance(b,.6);}
 return !stop;
}

}
class HeritageDiagnostic : public mpc::Plugin {
 static mpc::PluginInfo info(){mpc::PluginInfo n;n.name="A4000 Diagnostic";n.vendor="MODUX Heritage";n.uniqueId=MPC_FOURCC('H','4','D','1');n.version=222;n.isInstrument=true;n.numInputs=0;n.numOutputs=2;n.latencySamples=B*D;return n;}
 Ring<Req> requests;Ring<Audio> responses;Req building;Audio current;unsigned frame=0,seq=0,gen=1;bool valid=false,started=false;
 std::atomic<unsigned> generation{1},late{0},dropped{0},rendered{0},maxus{0};
 std::atomic<bool> stop{false},ready{false},fault{false},bankReady{false};
 double rate=44100;float gain=0;std::thread thread;std::string status,tracePath,rootTracePath,bankError,diskPath,locInfo;
 void trace(const std::string& msg,bool durable=false){
  for(const auto& path:{tracePath,rootTracePath}){
   if(path.empty())continue;
   if(auto* f=std::fopen(path.c_str(),"ab")){
    std::fprintf(f,"%s\n",msg.c_str());std::fflush(f);if(durable)::fsync(::fileno(f));std::fclose(f);
   }
  }
 }
 void report(const char* msg){
  if(status.empty())return;
  std::ostringstream o;o<<"MODUX Heritage A4000 0.2.2.2 instruments first\n"<<msg<<"\nbank_error="<<bankError<<"\nready="<<ready.load()<<" bank_ready="<<bankReady.load()<<" fault="<<fault.load()<<" rendered="<<rendered.load()<<" late="<<late.load()<<" dropped="<<dropped.load()<<" max_worker_us="<<maxus.load()<<"\n";
  const auto txt=o.str(); auto tmp=status+".tmp";
  if(auto* f=std::fopen(tmp.c_str(),"wb")){auto n=std::fwrite(txt.data(),1,txt.size(),f);int fl=std::fflush(f);if(n==txt.size()&&fl==0)::fsync(::fileno(f));int cl=std::fclose(f);if(n==txt.size()&&fl==0&&cl==0)std::rename(tmp.c_str(),status.c_str());}
  trace(txt,true);
 }
 void work(std::string firmware){
  try {
   std::vector<uint8_t> file,image;uint32_t load=0;std::string err;
   trace("=== NEW INSTANCE 0.2.2.2 INSTRUMENTS FIRST ===",true);trace(locInfo,true);report("Loading user firmware");
   if(!mpc::readFile(firmware,file)||!a4000::decode_pgm(file,image,load,err)){fault=true;report("Firmware missing or invalid: Content/0475mst1.pgm");return;}
   a4000::Options opt;opt.dip=0;opt.console_to_stdout=false;opt.sample_ram_mb=32;
#if defined(__aarch64__) || defined(__x86_64__)
   opt.jit=true;
#endif
   a4000::Board board(opt);
   if(!board.load_app(image,load)){fault=true;report("Firmware image did not fit");return;}
   std::vector<uint8_t> disk;bool diskOK=mpc::readFile(diskPath,disk)&&disk.size()==8*1024*1024&&board.attach_scsi(5,std::move(disk));
   trace(std::string("SCSI image attached: ")+(diskOK?"yes":"no"),true);
   board.reset();file.clear();image.clear();report("Booting A4000, please wait");
   // 12 seconds emulated time, then the authentic factory wave in PLAY-SmpSel.
   for(int i=0;i<180&&!stop;i++) advance(board,.1);
   if(stop)return;
   if(board.lcd_frame().width==0){fault=true;report("No LCD frame after boot");return;}
   for(int i=0;i<NWAVE&&!stop;i++){linkWave(board,i);advance(board,1.25);}
   if(stop)return;
   if(diskOK){report("Importing original Heritage instruments; please wait");std::string error;bankReady=importBank(board,stop,error,[&](const std::string& msg){trace(msg,true);});if(!bankReady){bankError=error;report(("Bank import failed: "+error).c_str());press(board,9);}}
   if(!diskOK)bankError="HERITAGE.img absent or invalid";
   if(stop)return;
   int selected=desiredProgram();
   if(selected>=0)selectWave(board,selected);advance(board,1.5);
   if(stop)return;
   ready=true;report(bankReady?"Original DSP ready; 5 waves and 10 instruments":"Original DSP ready; waveform fallback only");
   std::array<int,5> enc{};enc.fill(50);std::array<bool,NKEY> old{};
   std::array<int,NKEY> release{};bool lastPanic=false;
   unsigned prevGen=0;double phase=0;float prevL=0,prevR=0;
   int loggedInst=-1,loggedWave=-1,loggedSource=-1;
   auto midi=[&](const mpc::MidiEvent& e){if(e.size<1||e.size>3||e.data[0]<0x80||e.data[0]>=0xf0||(e.data[0]&0xf0)==0xc0)return;std::string s; s+=char(e.data[0]&0xf0);for(unsigned i=1;i<e.size;i++)s+=char(e.data[i]);board.serial_input(s);};
   auto panic=[&]{ std::string s; for(int n=0;n<128;n++){s+=char(0x80);s+=char(n);s+=char(0);}board.serial_input(s);};
   while(!stop){
    const Req* p=requests.peek();if(!p){std::this_thread::sleep_for(std::chrono::microseconds(250));continue;}
    Req r=*p;requests.pop();if(r.generation!=generation.load())continue;
    auto t0=std::chrono::steady_clock::now();
    if(prevGen&&prevGen!=r.generation){panic();phase=0;prevL=prevR=0;for(unsigned k=0;k<NKEY;k++){key(board,k,false);release[k]=0;}old={};enc.fill(50);}
    prevGen=r.generation;
    if(r.requestedInst!=loggedInst||r.requestedWave!=loggedWave||r.requestedSource!=loggedSource){loggedInst=r.requestedInst;loggedWave=r.requestedWave;loggedSource=r.requestedSource;trace("Selection source="+std::to_string(loggedSource)+" sound="+std::to_string(loggedInst)+" wave="+std::to_string(loggedWave)+" target_program="+std::to_string(r.wave+1)+" bank_ready="+std::to_string(bankReady.load()));}
    if(r.wave!=selected){panic();selected=std::clamp(r.wave,-1,NPROGRAM-1);if(selected>=0){selectWave(board,selected);trace("MIDI program change sent="+std::to_string(selected+1),true);}}
    if(r.panic!=lastPanic){panic();lastPanic=r.panic;}
    for(unsigned k=0;k<5;k++)if(r.enc[k]!=enc[k]){int delta=r.enc[k]>enc[k]?1:-1;board.encoder(k,delta);enc[k]+=delta;}
    for(unsigned k=0;k<NKEY;k++){
      if(k==8){ if(old[k]!=r.keys[k])key(board,k,r.keys[k]); }
      else { if(release[k]>0&&--release[k]==0)key(board,k,false); if(old[k]!=r.keys[k]){key(board,k,true);release[k]=std::max(1,int(.12*r.sr/B));} }
      old[k]=r.keys[k];
    }
    // Render one host block, preserving fractional ratio from 44.1 kHz.
    // Send each MIDI event at its position (within the 44.1k source-block granularity).
    Audio a;a.generation=r.generation;a.seq=r.seq;
    double ratio=44100.0/r.sr;
    unsigned srcN=unsigned(std::floor(phase+B*ratio));
    srcN=std::min(srcN,2048u);
    std::array<int16_t,4096> raw{};
    unsigned at=0,event=0,taken=0;uint64_t cyc0=board.cycles();
    auto runTo=[&](unsigned target){auto cycles=cyc0+uint64_t(std::llround(target*28000000.0/44100.0));if(cycles>board.cycles())board.run_cycles(cycles-board.cycles());size_t n=board.audio_take(raw.data()+2*taken,std::min<size_t>(srcN-taken,board.audio_available()));taken+=unsigned(n);};
    for(;event<r.count;event++){unsigned k=std::min(srcN,unsigned(std::max(0,r.midi[event].sampleOffset)*ratio));if(k>at){runTo(k);at=k;}midi(r.midi[event]);}
    runTo(srcN);
    // Source samples carry the prior sample across block boundaries. Linear for the prototype.
    for(unsigned i=0;i<B;i++){double pos=phase+i*ratio;int j=int(pos);float f=float(pos-j);
      auto val=[&](int n,int ch){if(n<0)return ch?prevR:prevL;if(unsigned(n)>=taken)return taken?raw[2*(taken-1)+ch]/32768.f:(ch?prevR:prevL);return raw[2*n+ch]/32768.f;};
      a.l[i]=val(j-1,0)+(val(j,0)-val(j-1,0))*f;a.r[i]=val(j-1,1)+(val(j,1)-val(j-1,1))*f;
    }
    if(taken){prevL=raw[2*(taken-1)]/32768.f;prevR=raw[2*(taken-1)+1]/32768.f;}
    phase=phase+B*ratio-srcN;
    if(selected<0){a.l.fill(0);a.r.fill(0);}
    if(!responses.push(a))dropped++;
    rendered++;unsigned us=unsigned(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-t0).count());unsigned m=maxus.load();while(m<us&&!maxus.compare_exchange_weak(m,us)){}

   }
   ready=false;report("Stopped");
  } catch(...){ready=false;fault=true;report("Exception in emulator worker");}
 }
 // Five independent banks. Only the active bank's selector affects the DSP.
 int desiredProgram(){
   int src=std::clamp(getInt(28),0,4);
   if(src==0)return std::clamp(getInt(26),0,NWAVE-1);
   if(!bankReady.load(std::memory_order_acquire))return -1;
   constexpr int keys[]={2,3,5},bass[]={0,9},mallets[]={4,1},textures[]={6,8,7};
   switch(src){
    case 1:return NWAVE+keys[std::clamp(getInt(29),0,2)];
    case 2:return NWAVE+bass[std::clamp(getInt(30),0,1)];
    case 3:return NWAVE+mallets[std::clamp(getInt(31),0,1)];
    case 4:return NWAVE+textures[std::clamp(getInt(32),0,2)];
   }
   return -1;
 }
 void begin(){
   building={};building.generation=gen;building.seq=seq;building.sr=rate;
   for(unsigned k=0;k<5;k++)building.enc[k]=getInt(1+k);
   for(unsigned k=0;k<NKEY;k++)building.keys[k]=getBool(6+k);
   building.panic=getBool(6+NKEY);building.wave=desiredProgram();building.requestedSource=getInt(28);building.requestedInst=building.requestedSource>0?getInt(28+building.requestedSource):0;building.requestedWave=getInt(26);
   valid=false;while(auto p=responses.peek()){if(p->generation!=gen||(seq>=D&&p->seq<seq-D)){responses.pop();continue;}if(seq>=D&&p->seq==seq-D){current=*p;valid=true;responses.pop();}break;}
   if(seq>=D&&!valid)late++;
 }
public:
 HeritageDiagnostic():mpc::Plugin(info()){
   addParam(mpc::floatParam("master","Master",0,100,75,"%",0));
   for(unsigned i=0;i<5;i++){auto s=std::to_string(i+1);addParam(mpc::intParam(("enc"+s).c_str(),("Encoder "+s).c_str(),0,100,50,""));}
   for(unsigned i=0;i<NKEY;i++)addParam(mpc::boolParam(("panel"+std::to_string(i)).c_str(),keys[i],false));
   addParam(mpc::boolParam("panic","Panic",false));
   addParam(mpc::choiceParam("wave","Wave",{"Sine","Saw Up","Square","Triangle","Pulse 3"},0));
   std::vector<std::string> labels={"Factory Waves"};for(auto n:instLabels)labels.push_back(n);addParam(mpc::choiceParam("instrument","Legacy Instrument",labels,0));
   addParam(mpc::choiceParam("source","Bank",{"Waves","Keys","Bass","Mallets","Textures"},1));
   addParam(mpc::choiceParam("keys","Keys",{"Electric Keys","FM Keys","Drawbar Organ"},0));
   addParam(mpc::choiceParam("bass","Bass",{"Analog Bass","Sub Bass"},0));
   addParam(mpc::choiceParam("mallets","Mallets",{"Marimba","Glass Bells"},0));
   addParam(mpc::choiceParam("textures","Textures",{"Soft Pad","Slow Strings","String Pluck"},0));
   // Symbols are hidden at link time, preventing other VSTs from supplying our resource path.
   const std::string folder=mpc::pluginFolder();
   const std::string parent=mpc::detail::parentOf(folder);
   std::string content=mpc::contentFolder();
   if(mpc::detail::baseNameOf(parent)=="VST2 Plugins"){
    rootTracePath=mpc::detail::parentOf(parent)+"/MODUX_HERITAGE_DIAG.txt";
    const std::string sibling=parent+"/MODUX Heritage - VST - A4000/Content";
    if(mpc::detail::fileExists(sibling+"/0475mst1.pgm"))content=sibling;
   }
   auto path=content+"/0475mst1.pgm";diskPath=content+"/HERITAGE.img";
   status=content+"/A4000_DIAG_STATUS.txt";tracePath=content+"/HERITAGE_DIAG_TRACE.txt";
   locInfo="Library="+mpc::detail::libraryPath()+" | plugin="+folder+" | firmware="+path+" | disk="+diskPath;
   thread=std::thread([this,path]{work(path);});
 }
 ~HeritageDiagnostic()override{stop=true;if(thread.joinable())thread.join();}
 void prepare(double sr,int)override{rate=sr;reset();}
 void reset()override{gen=generation.fetch_add(1)+1;frame=seq=0;valid=false;started=false;}
 bool formatValue(int i,float v,std::string& out)override{
   if(i>0&&i<=5){out=std::to_string(int(v)-50);return true;}return false;
 }
 void process(mpc::ProcessContext& c)override{
  bool run=ready.load(std::memory_order_acquire)&&!fault.load()&&rate>=32000&&rate<=96000;
  if(run&&!started){started=true;frame=seq=0;}
  unsigned event=0;
  for(int i=0;i<c.numFrames;i++){
   if(run){
    if(frame==0)begin();
    while(event<unsigned(c.numMidiEvents)&&c.midi[event].sampleOffset<=i){if(building.count<building.midi.size()){auto e=c.midi[event];e.sampleOffset=frame;building.midi[building.count++]=e;}else dropped++;event++;}
   }
   gain+=.005f*(getNormalised(0)-gain);float l=run&&valid?current.l[frame]*gain:0,r=run&&valid?current.r[frame]*gain:0;
   if(c.outputs&&c.numOutputs>0&&c.outputs[0])c.outputs[0][i]=std::clamp(l,-.98f,.98f);
   if(c.outputs&&c.numOutputs>1&&c.outputs[1])c.outputs[1][i]=std::clamp(r,-.98f,.98f);
   if(run&&++frame==B){if(!requests.push(building))dropped++;frame=0;seq++;}
  }
 }
};
MPC_PLUGIN_ENTRY(HeritageDiagnostic)
