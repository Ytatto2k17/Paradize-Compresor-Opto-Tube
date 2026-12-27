#pragma once
struct Preset { const char* name; int peak, gain, mix, drive, warm; bool limit, rms; };
// Valores de partida: ajusta Peak Reduction según el nivel de tu pista.
static const Preset factory[] = {
 {"Vocal Smooth",42,22,100,15,25,false,true}, {"Vintage Vocal",50,27,100,40,55,false,true},
 {"Warm Lead Vocal",48,25,100,28,48,false,true}, {"Modern Lead Vocal",55,28,100,18,15,false,false},
 {"Vocal Presence",45,24,100,35,10,false,false}, {"Soft Vocal Compression",30,15,100,10,20,false,true},
 {"Female Vocal",44,23,100,16,18,false,true}, {"Male Vocal",47,24,100,22,32,false,true},
 {"Rap Vocal",62,32,100,30,22,false,false}, {"Dancehall Vocal",60,31,100,36,30,false,false},
 {"Reggae Vocal",50,26,100,30,50,false,true}, {"Afrobeats Vocal",53,27,100,24,28,false,true},
 {"R&B Vocal",46,24,100,20,40,false,true}, {"Pop Vocal",56,29,100,22,20,false,true},
 {"Hip-Hop Vocal",58,30,100,32,35,false,false}, {"Aggressive Vocal",72,38,100,60,35,true,false},
 {"Vocal Thickener",55,30,70,55,65,false,true}, {"Vocal Leveling",52,26,100,8,15,false,true},
 {"Airy Vocal",36,19,100,12,0,false,true}, {"Intimate Vocal",40,24,100,20,45,false,true},
 {"Vocal Parallel",80,45,40,45,35,true,false}, {"Background Vocals",58,28,100,18,30,false,true},
 {"Vocal Bus",35,18,100,16,28,false,true}, {"Vocal Glue",28,14,100,14,30,false,true},
 {"Classic Tube Vocal",50,27,100,50,50,false,true},
 {"Drum Bus Glue",30,15,100,20,30,false,true}, {"Vintage Drums",45,23,100,50,60,false,true},
 {"Punchy Drums",48,24,70,30,20,false,false}, {"Soft Drum Compression",25,12,100,10,20,false,true},
 {"Aggressive Drums",70,36,100,65,40,true,false}, {"Parallel Drums",85,48,35,55,40,true,false},
 {"Tight Kick",42,20,100,22,18,false,false}, {"Punchy Snare",50,26,100,32,15,false,false},
 {"Snare Body",55,28,85,40,55,false,true}, {"Room Drums",68,35,80,45,45,true,true},
 {"Overhead Control",32,16,100,8,8,false,true}, {"Drum Saturation",20,8,100,80,60,false,true},
 {"Classic Drum Bus",38,19,100,35,42,false,true} };
static constexpr int numFactory = (int) (sizeof(factory) / sizeof(factory[0]));
static constexpr int numVocal = 25;
