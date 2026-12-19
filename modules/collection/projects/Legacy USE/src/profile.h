#pragma once
enum { GuestParams=21, LatencyBlocks=8 };
constexpr const char* ProfileName="Legacy USE";
constexpr const char* ProfileReady="USE DLL READY";
constexpr uint32_t ProfileUid=MPC_FOURCC('M','4','E','Q');
constexpr Candidate ProfileCandidate={"TAL-USE.dll",1896448,{0x4b304e63u, 0x2b0ec19eu, 0xe9c99478u, 0xd4b11a28u, 0xda68b81fu, 0x9d1d0555u, 0xf47c50c6u, 0xabbaef3eu}};
constexpr const char* ProfileAlternate="TAL-USE(1).dll";
struct ParamDesc {const char* id;const char* ui;const char* guest;float def;bool active;};
constexpr ParamDesc params[GuestParams]={
 {"vst_0","Reserved 0","Param",0.00000000f,false},
 {"vst_1","Shelf Intensity","SHELFINTESTITY",50.00000000f,true},
 {"vst_2","Q","QVALUE",50.00000000f,true},
 {"vst_3","Bass Lift","BASSLIFT",50.00000000f,true},
 {"vst_4","VST Mix","DRYWET",0.00000000f,true},
 {"vst_5","VST Volume","VOLUME",50.00000000f,true},
 {"vst_6","On / Off","ONOFF",100.00000000f,true},
 {"vst_7","Center Freq","CENTER FREQ",43.24000000f,true},
 {"vst_8","Reserved 8","Param",0.00000000f,false},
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
};
