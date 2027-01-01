#pragma once
#include <stdint.h>
#include <string.h>

// ============================================================================
// Paramètres partagés du Studio Stylophone ESP32-S3
// Miroir 1:1 de l'interface WebAudio (web/index.html) -> Moteur DSP natif C++
// ============================================================================

enum SynthEngine : uint8_t {
    ENGINE_STYLO   = 0,
    ENGINE_MOOG    = 1,
    ENGINE_JUNO    = 2,
    ENGINE_ODYSSEY = 3,
    ENGINE_PROONE  = 4
};

enum OscWave : uint8_t {
    WAVE_TRIANGLE     = 0,
    WAVE_SAW          = 1,
    WAVE_SQUARE       = 2,
    WAVE_PULSE_WIDE   = 3, // 30% duty (Model D Pls L)
    WAVE_PULSE_NARROW = 4  // 12% duty (Model D Pls E)
};

enum DriveMode : uint8_t {
    DRIVE_OFF    = 0,
    DRIVE_CRUNCH = 1,
    DRIVE_DISTO  = 2,
    DRIVE_FUZZ   = 3
};

enum JunoPwmMode : uint8_t {
    PWM_LFO = 0,
    PWM_MAN = 1,
    PWM_ENV = 2
};

enum JunoKeyMode : uint8_t {
    JUNO_POLY1  = 0,
    JUNO_POLY2  = 1,
    JUNO_UNISON = 2
};

// --- Minimoog / Behringer Model D ---
struct MoogParams {
    int8_t  o1Range = -1; OscWave o1Wave = WAVE_SAW;    uint8_t o1Vol = 85; bool o1On = true;
    int8_t  o2Range = -1; OscWave o2Wave = WAVE_SAW;    uint8_t o2Vol = 75; bool o2On = true; int16_t o2Detune = 8;
    int8_t  o3Range = -2; OscWave o3Wave = WAVE_SQUARE; uint8_t o3Vol = 65; bool o3On = true; int16_t o3Detune = -6;
    bool    o3KbCtrl = true;

    uint8_t noiseVol = 10;
    bool    noiseOn = false;
    bool    noisePink = false;
    uint8_t overload = 15;   // 0..100 (Ext In / Overload feedback + saturation asymétrique)

    uint16_t glide = 20;     // ms
    float    lfoRate = 5.5f; // 0.10 .. 200 Hz
    bool     lfoSquare = false;
    uint8_t  lfoDepth = 15;
    bool     oscMod = true;
    bool     modSrcFeg = false;   // false=OSC3, true=Filter EG
    bool     modSrcNoise = false; // false=LFO, true=Noise
    uint8_t  modMix = 100;        // 0=100% Src A .. 100=100% Src B

    bool     filterHp = false;    // false=LO (LPF), true=HI (HPF)
    bool     filterMod = false;
    bool     kbCtrl1 = true;      // 1/3
    bool     kbCtrl2 = false;     // 2/3
    bool     fDecayOn = true;
    bool     lDecayOn = true;

    float    cutoff = 1150.0f;    // Hz
    uint8_t  reso = 30;           // 0..100
    uint8_t  contour = 55;        // 0..100
    uint16_t fAttack = 12;        // ms
    uint16_t fDecay = 280;        // ms
    uint8_t  fSustain = 20;       // 0..100

    uint16_t attack = 12;         // ms
    uint16_t decay = 220;         // ms
    uint8_t  sustain = 75;        // 0..100
};

// --- Roland Juno-6 / 106 ---
struct JunoParams {
    int8_t      range = 0;        // -1 (16'), 0 (8'), +1 (4')
    bool        sqr = true;
    bool        saw = true;
    JunoPwmMode pwmMode = PWM_LFO;
    uint8_t     pwm = 45;         // 0..100
    uint8_t     sub = 55;         // 0..100
    uint8_t     noise = 5;        // 0..100

    float       lfoRate = 4.2f;   // Hz
    uint16_t    lfoDelay = 150;   // ms
    uint8_t     lfoDepth = 10;    // 0..100

    uint8_t     hpf = 1;          // 0=Bass+6dB, 1=Flat, 2=240Hz, 3=700Hz
    float       cutoff = 1800.0f; // Hz
    uint8_t     reso = 25;        // 0..100
    int8_t      envPol = 1;       // +1 ou -1
    uint8_t     envMod = 55;      // 0..100
    uint8_t     vcfLfo = 10;      // 0..100
    uint8_t     kybd = 70;        // 0..100

    bool        vcaGate = false;  // false=ENV, true=GATE
    uint8_t     chorus = 1;       // 0=OFF, 1=I, 2=II, 3=I+II
    uint16_t    a = 35;           // ms
    uint16_t    d = 350;          // ms
    uint8_t     s = 70;           // 0..100
    uint16_t    r = 280;          // ms

    JunoKeyMode keyMode = JUNO_POLY1;
    uint16_t    porta = 0;        // ms
    uint8_t     bendDco = 2;      // 0..12 demi-tons (Bender -> DCO)
    uint8_t     bendVcf = 25;     // 0..100% (Bender -> VCF cutoff)
    uint8_t     modDco = 45;      // 0..100% (Mod Wheel -> DCO LFO pitch)
    uint8_t     modVcf = 40;      // 0..100% (Mod Wheel -> VCF LFO)
    uint8_t     modPwm = 0;       // 0..100% (Mod Wheel -> PWM)
};

// --- ARP Odyssey Rev 3 / Behringer (Miroir 1:1 de la façade complète · défaut = Herbie Funk) ---
struct OdysseyParams {
    // LFO · S/H Mixer · Sample/Hold · Noise Gen
    float    lfoRate = 5.4f;       // 0.2 .. 20.0 Hz (ou division BPM si lfoTempoSync)
    bool     lfoKeySync = false;   // false=libre, true=reset phase par note
    bool     lfoTempoSync = false; // false=Hz libre, true=verrouillé BPM
    uint8_t  sh1 = 0;              // 0..100 (VCO-1 into S/H Mixer)
    bool     sh1Sqr = false;       // false=VCO1 Saw, true=VCO1 Sqr
    uint8_t  sh2 = 85;             // 0..100 (Noise/VCO-2 into S/H Mixer)
    bool     sh2Vco2 = false;      // false=Noise Gen, true=VCO2 Sqr
    bool     shTrigKybd = false;   // false=LFO Trig, true=KYBD Trig
    uint16_t lag = 10;             // ms (0..400)
    bool     noisePink = false;    // false=WHITE, true=PINK

    // Performance
    uint16_t porta = 22;           // ms (0..300)
    bool     duo = false;          // false=MONO, true=DUO (VCO1 grave / VCO2 aiguë)

    // VCO-1
    int8_t   v1Coarse = 0;         // -24..+24 st
    int16_t  v1Fine = 0;           // -400..+400 ct
    bool     v1Kybd = true;        // true=AUDIO KYBD ON, false=LF KYBD OFF (0.2-25 Hz)
    OscWave  v1Wav = WAVE_SAW;     // WAVE_SAW ou WAVE_PULSE_WIDE (PWM continu)
    uint8_t  v1Fm1 = 4;            // 0..100
    bool     v1Fm1Sqr = false;     // false=LFO Sine, true=LFO Square
    uint8_t  v1Fm2 = 0;            // 0..100
    bool     v1Fm2Adsr = false;    // false=S/H, true=ADSR
    uint8_t  v1Pw = 0;             // 0..100 (50% -> 6% duty)
    uint8_t  v1Pwm = 0;            // 0..100
    bool     v1PwmAdsr = false;    // false=LFO, true=ADSR

    // VCO-2
    int8_t   v2Coarse = 0;         // -24..+24 st
    int16_t  v2Fine = 7;           // -400..+400 ct
    bool     sync = false;         // Hard Sync VCO-2 <- VCO-1
    OscWave  v2Wav = WAVE_PULSE_WIDE; // WAVE_SAW ou WAVE_PULSE_WIDE (PWM continu)
    uint8_t  v2Fm1 = 0;            // 0..100
    bool     v2Fm1ShMix = false;   // false=LFO Sine, true=S/H Mixer (Cross-FM audio-rate)
    uint8_t  v2Fm2 = 0;            // 0..100
    bool     v2Fm2Adsr = true;     // false=S/H, true=ADSR (Sync Sweep)
    uint8_t  v2Pw = 28;            // 0..100 (50% -> 6% duty)
    uint8_t  v2Pwm = 35;           // 0..100
    bool     v2PwmAdsr = false;    // false=LFO, true=ADSR

    // Audio Mixer · VCF (4023/4035/4075) · HPF · VCA
    uint8_t  mV1 = 90;             // 0..100
    uint8_t  mV2 = 85;             // 0..100
    uint8_t  mAux = 0;             // 0..100
    bool     auxRing = true;       // true=RING MOD, false=NOISE
    uint8_t  vcfRev = 1;           // 1=2P-4023 (12dB), 2=4P-4035 (24dB chaud), 3=4P-4075 (24dB)
    float    cut = 480.0f;         // 16..16000 Hz
    uint8_t  res = 48;             // 0..95
    bool     vcfM0ShMix = false;   // false=KYBD CV, true=S/H MIXER (Filter FM)
    uint8_t  kybd = 85;            // 0..100
    uint8_t  vcfM1Src = 1;         // 0=S/H, 1=LFO
    uint8_t  vcfM1 = 0;            // 0..100
    bool     vcfM2Ar = false;      // false=ADSR, true=AR
    uint8_t  vcfM2 = 72;           // 0..100
    float    hpf = 65.0f;          // 16..16000 Hz
    bool     drive = true;         // VCA Drive OFF/ON
    uint8_t  vcaGain = 0;          // 0..100 (Initial Gain -> Drone continu)
    uint8_t  vcaLvl = 88;          // 0..100 (VCA EG Level)

    // Envelope Generators (AR + ADSR + LFO/Auto Repeat)
    bool     vcaAr = true;         // true=AR, false=ADSR
    bool     adsrLfoRpt = false;   // false=KYBD GATE, true=LFO REPEAT
    bool     arLfoRpt = false;     // false=KYBD GATE, true=LFO REPEAT
    bool     autoRepeat = false;   // false=KYBD REPEAT, true=AUTO REPEAT
    uint16_t arA = 4, arR = 130;
    uint16_t a = 4, d = 240, r = 150;
    uint8_t  s = 25;
};

// --- Sequential Circuits Pro-One (CEM3340 + CEM3320 + Matrice 2 bus DIRECT/WHEEL · défaut = Vince Bass) ---
struct ProOneParams {
    // Matrice de Modulation : 3 sources (Amount + DIRECT/WHEEL) -> 5 destinations (0=OFF, 1=DIR, 2=WH)
    uint8_t  mFilAmt = 0;   bool mFilWh = false;
    uint8_t  mOscBAmt = 0;  bool mOscBWh = false;
    uint8_t  mLfoAmt = 18;  bool mLfoWh = true;
    uint8_t  dAFreq = 2;    // 0=OFF, 1=DIR, 2=WH
    uint8_t  dAPw   = 0;
    uint8_t  dBFreq = 0;
    uint8_t  dBPw   = 0;
    uint8_t  dFilt  = 0;

    // Oscillator A (CEM3340 : Saw + Pulse cumulables, Sync <- Osc B)
    int16_t  aFreq = 0;     // -1200..+1200 ct
    uint8_t  aOct  = 0;     // 0=16'(-1), 1=8'(0), 2=4'(+1), 3=2'(+2)
    bool     aSaw  = true;
    bool     aPulse = true;
    uint8_t  aPw   = 25;    // 0..100 (50% -> 6% duty)
    bool     sync  = false; // Hard Sync : Osc A verrouillé sur Osc B

    // Oscillator B (CEM3340 : Saw + Tri + Pulse cumulables, Lo Freq, Kybd)
    int16_t  bFreq = 8;     // -1200..+1200 ct
    uint8_t  bOct  = 0;     // 0..3
    bool     bSaw  = true;
    bool     bTri  = false;
    bool     bPulse = false;
    uint8_t  bPw   = 0;
    bool     bLoFreq = false;
    bool     bKybd   = true;

    // LFO / Clock (formes d'onde cumulables)
    float    lfoRate = 5.2f;
    bool     lfoSaw = false;
    bool     lfoTri = true;
    bool     lfoSqr = false;

    // Mixer
    uint8_t  mixA = 90;
    uint8_t  mixB = 80;
    uint8_t  mixNoise = 0;

    // Glide & Mode
    uint16_t glide = 18;    // ms
    bool     autoGlide = true;
    bool     retrig = false;
    bool     repeat = false;
    bool     drone  = false;

    // Filter CEM3320 24 dB/oct + ADSR dédié
    float    cut = 460.0f;  // 30..15000 Hz
    uint8_t  res = 36;      // 0..100
    uint8_t  envAmt = 74;   // 0..100
    uint8_t  kybd = 65;     // 0..100
    uint16_t fA = 4, fD = 220, fR = 140;
    uint8_t  fS = 18;

    // Amplifier ADSR + Master
    uint16_t aA = 4, aD = 260, aR = 120;
    uint8_t  aS = 65;
    uint8_t  vol = 88;      // 0..100
    int8_t   tune = 0;      // -100..+100 ct
};

// --- TB-303 Acid Bass Line ---
struct TbStep {
    uint8_t note;   // 0=Rest, 1=C .. 13=C2
    int8_t  oct;    // -1, 0, +1
    uint8_t acc;    // 0 ou 1
    uint8_t slide;  // 0 ou 1
};

struct TbParams {
    bool    play = false;
    bool    square = false;       // false=SAW, true=SQR
    int8_t  tune = 0;             // -12 .. +12 st
    float   cutoff = 520.0f;      // Hz
    uint8_t reso = 76;            // 0..96
    uint8_t envMod = 78;          // 0..100
    uint16_t decay = 240;         // ms
    uint8_t accent = 75;          // 0..100
    bool    transposeOn = false;
    int8_t  transposeSt = 0;
    TbStep  steps[16] = {
        {1,0,1,0},{1,0,0,0},{1,1,0,1},{1,0,0,0},
        {4,0,0,0},{1,0,0,1},{8,0,1,0},{6,0,0,0},
        {1,0,1,0},{1,-1,0,0},{1,0,0,1},{4,0,0,0},
        {6,0,1,0},{4,0,0,1},{1,0,0,0},{11,-1,0,0}
    };
};

// --- TR-808 / TR-909 Rhythm Composer (11 instruments × 16 pas + 5 switchs alt Conga/Claves/Maracas) ---
enum TrInstrument : uint8_t {
    TR_BD = 0, TR_SD = 1, TR_LT = 2, TR_MT = 3, TR_HT = 4,
    TR_RS = 5, TR_CP = 6, TR_CB = 7, TR_CY = 8, TR_OH = 9, TR_CH = 10,
    TR_NUM_TRACKS = 11
};

struct TrTrack {
    uint8_t level;
    uint8_t tone;
    uint8_t decay;
    uint8_t pat[16]; // 0=OFF, 1=ON, 2=ACCENT
    bool    alt = false; // Voix haute 808 : LC, MC, HC, Claves, Maracas
    uint8_t extra = 55;  // 4e potard TR-909 : BD Attack, SD Tone
};

struct TrParams {
    bool    play = false;
    bool    is909 = false;        // false=TR-808, true=TR-909
    uint8_t shuffle = 0;          // 0..60
    uint8_t accent = 65;          // 0..100
    TrTrack tracks[TR_NUM_TRACKS] = {
        {90,50,55, {2,0,0,0, 0,0,1,0, 2,0,0,0, 0,0,0,0}, false, 60}, // BD (extra=Attack 909)
        {85,55,45, {0,0,0,0, 2,0,0,0, 0,0,0,0, 2,0,0,0}, false, 55}, // SD (extra=Tone 909)
        {75,35,45, {0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,1}, false, 50}, // LT / Low Conga
        {75,55,42, {0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,1,0}, false, 50}, // MT / Mid Conga
        {75,75,38, {0,0,0,0, 0,0,0,0, 0,0,0,0, 0,1,0,0}, false, 50}, // HT / Hi Conga
        {72,55,30, {0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0}, false, 50}, // RS / Claves
        {80,60,40, {0,0,0,0, 1,0,0,0, 0,0,0,0, 2,0,0,0}, false, 50}, // CP / Maracas
        {70,55,35, {0,0,1,0, 0,0,0,0, 0,0,1,0, 0,1,0,0}, false, 50}, // CB
        {65,60,65, {1,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0}, false, 50}, // CY / Crash
        {65,65,55, {0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,1,0}, false, 50}, // OH
        {75,70,25, {2,0,1,0, 2,0,1,0, 2,0,1,0, 2,0,0,1}, false, 50}  // CH
    };
};

// --- Arpégiateur Universel ---
struct ArpModParams {
    bool    on = false;
    bool    hold = false;
    uint8_t chord = 3;   // 0=oct,1=pow,2=maj,3=min,4=maj7,5=min7,6=dom7,7=sus2,8=sus4,9=min9,10=dim7,11=phryg
    uint8_t inv = 0;     // 0..3
    uint8_t octs = 2;    // 1..3
    uint8_t dir = 0;     // 0=up, 1=down, 2=updn_ex, 3=updn_in, 4=rand
    uint8_t div = 3;     // 0=1/4, 1=1/8, 2=1/8T, 3=1/16, 4=1/32
    uint8_t gate = 65;   // 20..100 (100 = Legato)
};

// --- Mixer Centralisé + Master FX + Compresseur + Sidechain Kick ---
struct MixerChannel {
    uint8_t vol = 80;
    bool    mute = false;
    bool    drive = false;
    bool    reverb = false;
};

struct MixerParams {
    MixerChannel synth = {80, false, false, true};
    MixerChannel tb    = {75, false, true,  false};
    MixerChannel tr    = {85, false, false, false};

    DriveMode driveMode = DRIVE_DISTO;
    uint8_t   drive = 55;
    uint8_t   reverb = 35;
    uint8_t   master = 85;

    // Master Bus Compressor
    bool    compOn = true;
    float   compThresh = -14.0f;  // dB (-36..0)
    float   compRatio = 2.5f;     // 1..20
    float   compAtkMs = 25.0f;    // ms (1..80)
    float   compRelMs = 160.0f;   // ms (40..500)
    float   compMakeupDb = 2.0f;  // dB (0..12)

    // Sidechain Kick (Pump)
    uint8_t scDepth = 0;          // 0..100
    float   scRelMs = 160.0f;     // ms (60..450)
    bool    scSynth = true;
    bool    scTb = true;
};

// --- État complet du Studio ---
struct StudioParams {
    SynthEngine engine = ENGINE_STYLO;
    int8_t      octave = 0;        // -2..+2
    uint8_t     styloWave = 0;     // 0=Saw, 1=Square, 2=Triangle
    uint8_t     styloVibrato = 25; // 0..100
    float       bpm = 120.0f;      // 60..180

    // Contrôleurs physiques matériels (GPIO1 Mod Wheel / GPIO2 Pitch Bend)
    float       modWheel = 0.0f;   // 0.0 .. 1.0
    float       pitchBend = 0.0f;  // -1.0 .. +1.0 (±2 demi-tons)

    MoogParams    moog;
    JunoParams    juno;
    OdysseyParams odyssey;
    ProOneParams  proone;
    TbParams      tb;
    TrParams      tr;
    ArpModParams  arpMod;
    MixerParams   mixer;
};
