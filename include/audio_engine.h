#pragma once
#include <stdint.h>
#include "synth_params.h"

// ============================================================================
// Moteur Audio Temps Réel ESP32-S3 (Core 1 · I2S 44.1 kHz Stéréo 16 bits)
// Pilote le DAC PCM5102A (GPIO7 BCK, GPIO8 LRCK, GPIO9 DOUT)
// Synthés : Stylophone, Minimoog Model D, Juno-106, ARP Odyssey + TB-303 + TR-808/909
// ============================================================================

class AudioEngine {
public:
    StudioParams params;

    bool begin();
    void stop();

    // Jeu temps réel (appelable depuis Web API ou futur scanner clavier 74HC165)
    void noteOn(uint8_t keyIdx);
    void noteOff(uint8_t keyIdx);
    void allNotesOff();

    // Transport & séquençage
    void setTrPlay(bool play);
    void setTbPlay(bool play);
    void triggerDrum(TrInstrument inst, bool accent = false);

    // Télémétrie temps réel (pour /api/state et Moniteur Série)
    float   getCpuLoadPct() const { return cpuLoadPct_; }
    float   getCompGrDb()   const { return compGrDb_; }
    uint8_t getCurrentStep() const { return currentStep_; }
    bool    isI2sRunning()  const { return i2sReady_; }

    // Interne : boucle de rendu appelée par la tâche FreeRTOS Core 1
    void audioTaskLoop();

private:
    volatile bool    running_     = false;
    volatile bool    i2sReady_    = false;
    volatile float   cpuLoadPct_  = 0.0f;
    volatile float   compGrDb_    = 0.0f;
    volatile uint8_t currentStep_ = 0;

    void renderBlock(int16_t* outInterleaved, int numFrames);
};

extern AudioEngine audioEngine;
