#pragma once
enum { GuestParams=22, LatencyBlocks=8 };
constexpr const char* ProfileName="Legacy Flanger Lite";
constexpr const char* ProfileReady="Flanger Lite READY";
constexpr uint32_t ProfileUid=MPC_FOURCC('M','4','F','Q');
constexpr Candidate ProfileCandidate={"TAL-Flanger.dll",1122304,{0xb062c5fbu, 0xadb738acu, 0x961f7064u, 0xef5a9a28u, 0x0ce67524u, 0x9601d1bbu, 0x1a8468a1u, 0xb2cad73au}};
constexpr const char* ProfileAlternate="TAL-Flanger(1).dll";
struct ParamDesc {const char* id;const char* ui;const char* guest;float def;bool active;};
constexpr ParamDesc params[GuestParams]={
 {"vst_0","Reserved 0","Param",0.00000000f,false},
 {"vst_1","Speed","SPEED",33.77540000f,true},
 {"vst_2","Sync Speed","SYNC_SPEED",0.00000000f,true},
 {"vst_3","Depth","DEPTH",80.00000000f,true},
 {"vst_4","Delay","DELAY",4.76851000f,true},
 {"vst_5","Phase","PHASE",100.00000000f,true},
 {"vst_6","Feedback","FEEDBACK",42.94160000f,true},
 {"vst_7","VST Mix","DRYWET",80.00000000f,true},
 {"vst_8","VST Volume","VOLUME",75.89060000f,true},
 {"vst_9","Reserved 9","Param",0.00000000f,false},
 {"vst_10","Reserved 10","Param",0.00000000f,false},
 {"vst_11","Reserved 11","Param",0.00000000f,false},
 {"vst_12","Reserved 12","Param",0.00000000f,false},
 {"vst_13","Reserved 13","Param",0.00000000f,false},
 {"vst_14","Reserved 14","Param",0.00000000f,false},
 {"vst_15","Reserved 15","Param",0.00000000f,false},
 {"vst_16","Reserved 16","Param",0.00000000f,false},
 {"vst_17","Reserved 17","Param",0.00000000f,false},
 {"vst_18","Reserved 18","Param",0.00000000f,false},
 {"vst_19","Reserved 19","Param",0.00000000f,false},
 {"vst_20","Reserved 20","Param",0.00000000f,false},
 {"vst_21","Reserved 21","Param",0.00000000f,false},
};
