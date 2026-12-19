#pragma once
enum { GuestParams=21, LatencyBlocks=8 };
constexpr const char* ProfileName="Legacy Tube";
constexpr const char* ProfileReady="Tube DLL READY";
constexpr uint32_t ProfileUid=MPC_FOURCC('M','4','T','U');
constexpr Candidate ProfileCandidate={"TAL-Tube.dll",1073152,{0x95749b66u, 0x8682a812u, 0x354a6776u, 0x01f3d6b9u, 0x7c462f80u, 0x33ae588cu, 0xc1878834u, 0xd93caa63u}};
constexpr const char* ProfileAlternate="TAL-Tube(1).dll";
struct ParamDesc {const char* id;const char* ui;const char* guest;float def;bool active;};
constexpr ParamDesc params[GuestParams]={
 {"vst_0","Reserved 0","Param",0.00000000f,false},
 {"vst_1","Input","INPUT",32.67040000f,true},
 {"vst_2","Drive","DRIVE",31.88870000f,true},
 {"vst_3","VST Mix","DRYWET",49.56700000f,true},
 {"vst_4","VST Volume","VOLUME",66.68550000f,true},
 {"vst_5","Reserved 5","Param",0.00000000f,false},
 {"vst_6","Reserved 6","Param",100.00000000f,false},
 {"vst_7","Reserved 7","Param",0.00000000f,false},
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
