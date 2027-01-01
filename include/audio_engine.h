#pragma once
#include <atomic>
#include <stdint.h>
#include "synth_params.h"

// ============================================================================
// Moteur Audio Temps Réel ESP32-S3 (Core 1 · I2S 44.1 kHz Stéréo 16 bits)
// Pilote le DAC PCM5102A (GPIO7 BCK, GPIO8 LRCK, GPIO9 DOUT)
// Synthés : Stylophone, Minimoog Model D, Juno-106, ARP Odyssey, Pro-One + TB-303 + TR-808/909
// ============================================================================

class AudioEngine {
public:
    // Copie shadow Core 0 (mutée uniquement par main.cpp puis validée via commitParams())
    StudioParams params;

    bool begin();
    void stop();

    // Commit atomique des paramètres Core 0 -> Core 1 (appelé en fin de handler HTTP)
    void commitParams();

    // Jeu temps réel (thread-safe : file SPSC lock-free vers Core 1)
    void noteOn(uint8_t keyIdx);
    void noteOff(uint8_t keyIdx);
    void releaseAllKeys();
    void synthAllNotesOff();
    void allNotesOff();
    void setArpHold(bool hold);

    // Transport & séquençage (thread-safe : file SPSC lock-free vers Core 1)
    void setTrPlay(bool play);
    void setTbPlay(bool play);
    void triggerDrum(TrInstrument inst, bool accent = false);

    // Télémétrie temps réel (atomique, pour /api/state et Moniteur Série)
    float   getCpuLoadPct()  const { return cpuLoadPct_.load(std::memory_order_relaxed); }
    float   getCompGrDb()    const { return compGrDb_.load(std::memory_order_relaxed); }
    uint8_t getCurrentStep() const { return currentStep_.load(std::memory_order_relaxed); }
    bool    isI2sRunning()   const { return i2sReady_.load(std::memory_order_relaxed); }

    // Capture / streaming audio I2S bit-exact vers USB-CDC (pour esp_capture_wav.py)
    void setUsbStream(bool enable);
    bool isUsbStreamEnabled() const { return usbStream_.load(std::memory_order_acquire); }
    int  pumpUsbStream(); // Appeler depuis loop() Core 0 : retourne le nombre de blocs envoyés

    // Interne : boucle de rendu appelée par la tâche FreeRTOS Core 1
    void audioTaskLoop();

private:
    std::atomic<bool>    running_{false};
    std::atomic<bool>    taskExited_{true};
    std::atomic<bool>    i2sReady_{false};
    std::atomic<bool>    usbStream_{false};
    std::atomic<float>   cpuLoadPct_{0.0f};
    std::atomic<float>   compGrDb_{0.0f};
    std::atomic<uint8_t> currentStep_{0};

    void renderBlock(int16_t* outInterleaved, int numFrames);
};

extern AudioEngine audioEngine;
