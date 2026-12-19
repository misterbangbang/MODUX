// Presets originales MODUX; 0-2 permanecen tal como en 0.9.
void addMusicalPrograms(const std::vector<float>& def){
 {auto v=def;
  v[4]=18.0f; // Wave
  v[6]=32.0f; // Cutoff
  v[7]=82.0f; // Resonance
  v[8]=65.0f; // Env Mod
  v[9]=36.0f; // Decay
  v[10]=35.0f; // Accent
  v[11]=48.0f; // Drive
  v[1]=20.0f; // Portamento
  v[20]=8.0f; // Delay Level
  v[22]=25.0f; // Delay Feed
  addProgram("Acid Claw",v);}
 {auto v=def;
  v[4]=10.0f; // Wave
  v[2]=25.0f; // Octave
  v[6]=24.0f; // Cutoff
  v[7]=12.0f; // Resonance
  v[8]=16.0f; // Env Mod
  v[9]=70.0f; // Decay
  v[11]=20.0f; // Drive
  v[1]=0.0f; // Portamento
  v[20]=0.0f; // Delay Level
  addProgram("Sub Claw",v);}
 {auto v=def;
  v[4]=46.0f; // Wave
  v[5]=37.0f; // PWM
  v[6]=39.0f; // Cutoff
  v[7]=55.0f; // Resonance
  v[8]=37.0f; // Env Mod
  v[9]=50.0f; // Decay
  v[11]=37.0f; // Drive
  v[1]=12.0f; // Portamento
  v[20]=0.0f; // Delay Level
  addProgram("Rubber Bass",v);}
 {auto v=def;
  v[4]=64.0f; // Wave
  v[5]=27.0f; // PWM
  v[6]=67.0f; // Cutoff
  v[7]=34.0f; // Resonance
  v[8]=48.0f; // Env Mod
  v[9]=43.0f; // Decay
  v[10]=22.0f; // Accent
  v[11]=60.0f; // Drive
  v[1]=0.0f; // Portamento
  v[20]=9.0f; // Delay Level
  addProgram("Electro Bite",v);}
 {auto v=def;
  v[4]=20.0f; // Wave
  v[6]=22.0f; // Cutoff
  v[7]=50.0f; // Resonance
  v[8]=30.0f; // Env Mod
  v[9]=55.0f; // Decay
  v[11]=70.0f; // Drive
  v[1]=0.0f; // Portamento
  v[20]=13.0f; // Delay Level
  v[22]=24.0f; // Delay Feed
  addProgram("Dark Techno",v);}
 {auto v=def;
  v[4]=20.0f; // Wave
  v[6]=75.0f; // Cutoff
  v[7]=22.0f; // Resonance
  v[8]=25.0f; // Env Mod
  v[9]=65.0f; // Decay
  v[11]=34.0f; // Drive
  v[1]=5.0f; // Portamento
  v[20]=0.0f; // Delay Level
  addProgram("Classic Mono",v);}
 {auto v=def;
  v[4]=60.0f; // Wave
  v[5]=55.0f; // PWM
  v[14]=45.0f; // PWM Mode
  v[6]=62.0f; // Cutoff
  v[7]=25.0f; // Resonance
  v[8]=30.0f; // Env Mod
  v[9]=65.0f; // Decay
  v[11]=32.0f; // Drive
  v[1]=12.0f; // Portamento
  v[20]=15.0f; // Delay Level
  addProgram("PWM Pulse",v);}
 {auto v=def;
  v[2]=65.0f; // Octave
  v[4]=35.0f; // Wave
  v[6]=84.0f; // Cutoff
  v[7]=47.0f; // Resonance
  v[8]=29.0f; // Env Mod
  v[9]=78.0f; // Decay
  v[11]=48.0f; // Drive
  v[1]=32.0f; // Portamento
  v[20]=21.0f; // Delay Level
  v[22]=30.0f; // Delay Feed
  addProgram("Claw Lead",v);}
 {auto v=def;
  v[4]=18.0f; // Wave
  v[6]=65.0f; // Cutoff
  v[7]=35.0f; // Resonance
  v[8]=20.0f; // Env Mod
  v[9]=68.0f; // Decay
  v[11]=35.0f; // Drive
  v[1]=20.0f; // Portamento
  v[20]=52.0f; // Delay Level
  v[21]=43.0f; // Delay Time
  v[22]=42.0f; // Delay Feed
  addProgram("Space Echo",v);}
 {auto v=def;
  v[4]=32.0f; // Wave
  v[6]=45.0f; // Cutoff
  v[7]=80.0f; // Resonance
  v[8]=75.0f; // Env Mod
  v[9]=19.0f; // Decay
  v[11]=40.0f; // Drive
  v[1]=0.0f; // Portamento
  v[20]=7.0f; // Delay Level
  addProgram("Laser Cut",v);}
 {auto v=def;
  v[4]=52.0f; // Wave
  v[6]=52.0f; // Cutoff
  v[7]=30.0f; // Resonance
  v[8]=55.0f; // Env Mod
  v[9]=45.0f; // Decay
  v[11]=84.0f; // Drive
  v[12]=65.0f; // VST Volume
  v[1]=0.0f; // Portamento
  v[20]=0.0f; // Delay Level
  addProgram("Grit Bass",v);}
 {auto v=def;
  v[4]=24.0f; // Wave
  v[6]=58.0f; // Cutoff
  v[7]=42.0f; // Resonance
  v[8]=35.0f; // Env Mod
  v[9]=70.0f; // Decay
  v[11]=48.0f; // Drive
  v[1]=85.0f; // Portamento
  v[20]=25.0f; // Delay Level
  v[21]=31.0f; // Delay Time
  v[22]=28.0f; // Delay Feed
  addProgram("Retro Glide",v);}
}
