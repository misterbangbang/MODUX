// MODUX original patch settings; all stored as plain values.
// Program IDs 0-2 remain unchanged; musical presets start at 3.
void addMusicalPrograms(const std::vector<float>& def){
 {auto v=def;
  v[8]=20.0f; // Saw Level
  v[9]=100.0f; // Sub Level
  v[7]=0.0f; // Pulse Level
  v[19]=30.0f; // Cutoff
  v[20]=8.0f; // Resonance
  v[21]=30.0f; // Filter Env
  v[27]=38.0f; // Decay
  v[4]=0.0f; // Portamento
  addProgram("Deep Sub",v);}
 {auto v=def;
  v[8]=100.0f; // Saw Level
  v[9]=12.0f; // Sub Level
  v[19]=28.0f; // Cutoff
  v[20]=80.0f; // Resonance
  v[21]=87.0f; // Filter Env
  v[27]=34.0f; // Decay
  v[30]=22.0f; // Filter Drive
  v[4]=12.0f; // Portamento
  addProgram("Acid Bite",v);}
 {auto v=def;
  v[8]=24.0f; // Saw Level
  v[7]=90.0f; // Pulse Level
  v[9]=65.0f; // Sub Level
  v[17]=43.0f; // Pulse Width
  v[19]=37.0f; // Cutoff
  v[20]=43.0f; // Resonance
  v[21]=62.0f; // Filter Env
  v[27]=44.0f; // Decay
  v[4]=15.0f; // Portamento
  addProgram("Rubber Bass",v);}
 {auto v=def;
  v[8]=85.0f; // Saw Level
  v[7]=40.0f; // Pulse Level
  v[9]=90.0f; // Sub Level
  v[17]=22.0f; // Pulse Width
  v[19]=61.0f; // Cutoff
  v[20]=17.0f; // Resonance
  v[21]=82.0f; // Filter Env
  v[27]=20.0f; // Decay
  v[4]=0.0f; // Portamento
  v[30]=13.0f; // Filter Drive
  addProgram("Analog Punch",v);}
 {auto v=def;
  v[8]=82.0f; // Saw Level
  v[9]=70.0f; // Sub Level
  v[19]=22.0f; // Cutoff
  v[20]=50.0f; // Resonance
  v[21]=52.0f; // Filter Env
  v[27]=33.0f; // Decay
  v[30]=25.0f; // Filter Drive
  v[4]=0.0f; // Portamento
  addProgram("Dark Techno",v);}
 {auto v=def;
  v[8]=0.0f; // Saw Level
  v[7]=100.0f; // Pulse Level
  v[9]=48.0f; // Sub Level
  v[17]=0.0f; // Pulse Width
  v[19]=67.0f; // Cutoff
  v[20]=15.0f; // Resonance
  v[21]=50.0f; // Filter Env
  v[27]=47.0f; // Decay
  v[4]=0.0f; // Portamento
  addProgram("Electro Square",v);}
 {auto v=def;
  v[8]=65.0f; // Saw Level
  v[7]=40.0f; // Pulse Level
  v[9]=40.0f; // Sub Level
  v[17]=30.0f; // Pulse Width
  v[19]=48.0f; // Cutoff
  v[20]=21.0f; // Resonance
  v[21]=49.0f; // Filter Env
  v[27]=65.0f; // Decay
  v[4]=20.0f; // Portamento
  addProgram("Warm Vintage",v);}
 {auto v=def;
  v[8]=0.0f; // Saw Level
  v[7]=100.0f; // Pulse Level
  v[9]=18.0f; // Sub Level
  v[17]=40.0f; // Pulse Width
  v[18]=50.0f; // PWM Mode
  v[12]=34.0f; // LFO Rate
  v[19]=66.0f; // Cutoff
  v[20]=25.0f; // Resonance
  v[21]=55.0f; // Filter Env
  v[27]=58.0f; // Decay
  v[4]=5.0f; // Portamento
  addProgram("PWM Motion",v);}
 {auto v=def;
  v[8]=100.0f; // Saw Level
  v[7]=35.0f; // Pulse Level
  v[9]=0.0f; // Sub Level
  v[19]=84.0f; // Cutoff
  v[20]=46.0f; // Resonance
  v[21]=38.0f; // Filter Env
  v[27]=54.0f; // Decay
  v[4]=30.0f; // Portamento
  v[30]=20.0f; // Filter Drive
  addProgram("Rave Lead",v);}
 {auto v=def;
  v[8]=80.0f; // Saw Level
  v[9]=0.0f; // Sub Level
  v[19]=46.0f; // Cutoff
  v[20]=85.0f; // Resonance
  v[21]=75.0f; // Filter Env
  v[27]=16.0f; // Decay
  v[4]=0.0f; // Portamento
  v[30]=10.0f; // Filter Drive
  addProgram("Laser Resonance",v);}
 {auto v=def;
  v[8]=45.0f; // Saw Level
  v[7]=60.0f; // Pulse Level
  v[9]=78.0f; // Sub Level
  v[11]=18.0f; // Noise Level
  v[19]=40.0f; // Cutoff
  v[20]=30.0f; // Resonance
  v[21]=64.0f; // Filter Env
  v[27]=27.0f; // Decay
  v[4]=0.0f; // Portamento
  addProgram("Retro Noise Bass",v);}
 {auto v=def;
  v[8]=85.0f; // Saw Level
  v[9]=60.0f; // Sub Level
  v[7]=35.0f; // Pulse Level
  v[17]=28.0f; // Pulse Width
  v[19]=55.0f; // Cutoff
  v[20]=35.0f; // Resonance
  v[21]=64.0f; // Filter Env
  v[27]=46.0f; // Decay
  v[4]=80.0f; // Portamento
  addProgram("Glide Bass",v);}
}
