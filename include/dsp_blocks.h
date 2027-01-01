#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "synth_params.h"

// ============================================================================
// Blocs DSP temps réel haute performance pour ESP32-S3 (Xtensa LX7 FPU)
// - 44.1 kHz Stéréo (qualité CD, Nyquist 22.05 kHz, PCM5102A)
// - Séparation Audio Rate (44.1 kHz) / Control Rate (5.5 kHz, tous les 8 éch.)
// - Zéro allocation dynamique, zéro __divsf3 / expf / powf / sinf / tanf libm
// ============================================================================

namespace dsp {

static constexpr float SAMPLE_RATE = 44100.0f;
static constexpr float INV_SR      = 1.0f / SAMPLE_RATE;
static constexpr int   CTRL_DIV    = 16; // Control rate = 44100 / 16 = 2756.25 Hz (0.36 ms : 2× moins de CPU CR, 0 zipper !)
static constexpr float CTRL_RATE   = SAMPLE_RATE / static_cast<float>(CTRL_DIV);
static constexpr float INV_CR      = 1.0f / CTRL_RATE;
static constexpr float TWO_PI_F    = 6.28318530718f;
static constexpr float PI_F        = 3.14159265359f;

inline float minf(float a, float b) { return (a < b) ? a : b; }
inline float maxf(float a, float b) { return (a > b) ? a : b; }
inline float absf(float x)          { return (x < 0.0f) ? -x : x; }
inline float clampf(float x, float lo, float hi) {
    return (x < lo) ? lo : ((x > hi) ? hi : x);
}

inline int fastFloorInt(float x) {
    int i = static_cast<int>(x);
    return (x < static_cast<float>(i)) ? (i - 1) : i;
}

// Inverse rapide 1/x pour x > 0 (1 itération Newton, précision ~0.1%, idéal pour PolyBLEP audio-rate FM)
inline float fastInvApprox(float x) {
    uint32_t bits;
    memcpy(&bits, &x, sizeof(float));
    bits = 0x7EF311C2u - bits;
    float y;
    memcpy(&y, &bits, sizeof(float));
    return y * (2.0f - x * y);
}

// Inverse rapide 1/x pour x > 0 (~8 cycles FPU, précision float complète, zéro __divsf3)
inline float fastInv(float x) {
    uint32_t bits;
    memcpy(&bits, &x, sizeof(float));
    bits = 0x7EF311C2u - bits;
    float y;
    memcpy(&y, &bits, sizeof(float));
    y = y * (2.0f - x * y);
    y = y * (2.0f - x * y);
    return y;
}

// Soft-clipper cubique C1 sans division (~4 cycles FPU, pente 1.0 en 0, sature à ±1.0)
inline float fastTanh(float x) {
    if (x <= -1.5f) return -1.0f;
    if (x >=  1.5f) return  1.0f;
    float u = x * 0.66666667f;
    return u * (1.5f - 0.5f * u * u);
}

// Sine rapide sur phase déjà bornée dans [0, 1) (~6 cycles FPU, sans fastFloorInt)
inline float fastSin01Wrapped(float x) {
    float t = (x < 0.5f) ? (2.0f * x) : (2.0f * x - 2.0f);
    float y = 4.0f * t * (1.0f - absf(t));
    return y * (0.775f + 0.225f * absf(y));
}

// Sine rapide sur phase arbitraire (~8 cycles FPU, THD < -60 dB)
inline float fastSin01(float phase01) {
    return fastSin01Wrapped(phase01 - static_cast<float>(fastFloorInt(phase01)));
}

// 2^x rapide (~10 cycles FPU, précision < 0.5 cent)
inline float fastPow2(float x) {
    x = clampf(x, -20.0f, 20.0f);
    int xi = fastFloorInt(x);
    float xf = x - static_cast<float>(xi);
    float p = 1.0f + xf * (0.6931472f + xf * (0.2402265f + xf * 0.0666263f));
    int32_t expBits = (xi + 127) << 23;
    float pow2i;
    memcpy(&pow2i, &expBits, sizeof(float));
    return pow2i * p;
}

// log2(x) rapide pour x > 0 (~9 cycles FPU)
inline float fastLog2(float x) {
    if (x <= 1e-12f) return -40.0f;
    uint32_t bits;
    memcpy(&bits, &x, sizeof(float));
    int32_t e = static_cast<int32_t>((bits >> 23) & 0xFFu) - 127;
    uint32_t mbits = (bits & 0x007FFFFFu) | 0x3F800000u;
    float m;
    memcpy(&m, &mbits, sizeof(float));
    float d = m - 1.0f;
    return static_cast<float>(e) + d * (1.442695f + d * (-0.660233f + d * 0.217538f));
}

inline float fastExpNeg(float x) {
    if (x < -14.0f) return 0.0f;
    return fastPow2(x * 1.44269504f);
}

inline float fastTan(float x) {
    x = clampf(x, 0.001f, 1.15f);
    float x2 = x * x;
    return x * (1.0f + x2 * (0.3333333f + x2 * (0.1333333f + x2 * 0.0539683f)));
}

inline float fastSqrt(float x) {
    return (x <= 0.0f) ? 0.0f : sqrtf(x);
}

inline float flushDenorm(float x) {
    return (absf(x) < 1e-18f) ? 0.0f : x;
}

inline float dbToLinFast(float db)  { return fastPow2(db * 0.1660964047f); }
inline float linToDbFast(float lin) { return 6.020599913f * fastLog2(lin); }

inline float audioCurve(uint8_t pct) {
    float x = clampf(pct * 0.01f, 0.0f, 1.0f);
    return x * x * fastSqrt(x);
}

inline float onePoleCoef(float cutoffHz) {
    float x = TWO_PI_F * clampf(cutoffHz, 1.0f, 18000.0f) * INV_SR;
    return x * fastInv(1.0f + x);
}

// Coefficient de décroissance à cadence audio (SR) ou contrôle (CR)
inline float decayCoefMsSR(float timeMs, float tauMult = 3.5f) {
    float samp = clampf(timeMs, 1.0f, 6000.0f) * (0.001f * SAMPLE_RATE);
    return fastExpNeg(-tauMult * fastInv(samp));
}

inline float decayCoefMsCR(float timeMs, float tauMult = 3.5f) {
    float ticks = clampf(timeMs, 1.0f, 6000.0f) * (0.001f * CTRL_RATE);
    return fastExpNeg(-tauMult * fastInv(ticks));
}

inline float keyIdxToFreq(int idx, int octave, float bendSemis = 0.0f) {
    float semi = static_cast<float>(idx) + static_cast<float>(octave) * 12.0f + bendSemis;
    return 220.0f * fastPow2(semi * (1.0f / 12.0f));
}

inline float midiToFreq(float midi) {
    return 440.0f * fastPow2((midi - 69.0f) * (1.0f / 12.0f));
}

// --- Générateur de bruit rapide (White + Paul Kellet Pink) ---
struct NoiseGen {
    uint32_t state = 0x12345678u;
    float b0 = 0, b1 = 0, b2 = 0, b3 = 0, b4 = 0, b5 = 0, b6 = 0;

    inline float white() {
        uint32_t x = state;
        x ^= x << 13; x ^= x >> 17; x ^= x << 5;
        state = x;
        return static_cast<float>(static_cast<int32_t>(x)) * 4.65661287e-10f;
    }

    inline float pink() {
        float w = white();
        b0 = 0.99886f * b0 + w * 0.0555179f;
        b1 = 0.99332f * b1 + w * 0.0750759f;
        b2 = 0.96900f * b2 + w * 0.1538520f;
        b3 = 0.86650f * b3 + w * 0.3104856f;
        b4 = 0.55000f * b4 + w * 0.5329522f;
        b5 = -0.7616f * b5 - w * 0.0168980f;
        float out = (b0 + b1 + b2 + b3 + b4 + b5 + b6 + w * 0.5362f) * 0.12f;
        b6 = w * 0.115926f;
        return out;
    }
};

// --- Oscillateur PolyBLEP avec dt & invDt précalculés au control rate (zéro fastInv en boucle audio !) ---
struct PolyBlepOsc {
    float phase = 0.0f;
    float dt    = 0.005f;
    float invDt = 200.0f;

    inline void setFreq(float freqHz) {
        dt    = clampf(freqHz * INV_SR, 1e-5f, 0.45f);
        invDt = fastInv(dt);
    }

    static inline float polyBlepFast(float t, float d, float invD) {
        if (t < d) {
            float u = t * invD;
            return u + u - u * u - 1.0f;
        } else if (t > 1.0f - d) {
            float u = (t - 1.0f) * invD;
            return u * u + u + u + 1.0f;
        }
        return 0.0f;
    }

    inline bool advance() {
        phase += dt;
        if (phase >= 1.0f) { phase -= 1.0f; return true; }
        return false;
    }

    inline float renderSawFast() {
        float y = 2.0f * phase - 1.0f - polyBlepFast(phase, dt, invDt);
        advance();
        return y;
    }

    inline float renderPulseFast(float duty) {
        float y = (phase < duty) ? 1.0f : -1.0f;
        y += polyBlepFast(phase, dt, invDt);
        float p2 = phase - duty;
        if (p2 < 0.0f) p2 += 1.0f;
        y -= polyBlepFast(p2, dt, invDt);
        y -= (2.0f * duty - 1.0f);
        advance();
        return y;
    }

    inline float renderTriFast() {
        float y = (phase < 0.5f) ? (4.0f * phase - 1.0f) : (3.0f - 4.0f * phase);
        advance();
        return y * 1.15f;
    }

    inline float renderFast(OscWave w, float pwmDuty = 0.5f) {
        switch (w) {
            case WAVE_TRIANGLE:     return renderTriFast();
            case WAVE_SAW:          return renderSawFast();
            case WAVE_SQUARE:       return renderPulseFast(0.50f);
            case WAVE_PULSE_WIDE:   return renderPulseFast(0.30f);
            case WAVE_PULSE_NARROW: return renderPulseFast(0.12f);
            default:                return renderPulseFast(pwmDuty);
        }
    }
};

// --- Filtre Ladder 24 dB/oct (coefficients calculés au control rate -> ~12 cycles/sample !) ---
struct LadderFilter {
    float s[4] = {0, 0, 0, 0};
    float g = 0.1f, k = 0.0f;

    void reset() { s[0] = s[1] = s[2] = s[3] = 0.0f; }

    inline void setCoefs(float cutoffHz, float reso01) {
        float fc = clampf(cutoffHz, 35.0f, 15500.0f);
        float x  = TWO_PI_F * fc * INV_SR;
        g = clampf(x * fastInv(1.0f + x * 0.72f), 0.003f, 0.68f);
        // Compensation de la résonance critique Euler 4-pôles : stable jusqu'à 15.5 kHz sans exploser à reso=55%
        float kMax = clampf(3.75f - g * 3.05f, 1.25f, 3.75f);
        k = clampf(reso01, 0.0f, 0.96f) * kMax;
        for (int i = 0; i < 4; ++i) s[i] = flushDenorm(s[i]);
    }

    inline float processLPFast(float in) {
        float u = fastTanh(in - k * s[3]);
        s[0] += g * (u    - s[0]);
        s[1] += g * (s[0] - s[1]);
        s[2] += g * (s[1] - s[2]);
        s[3] += g * (s[2] - s[3]);
        return s[3];
    }

    inline float processModeFast(float in, bool isHp) {
        float lp = processLPFast(in);
        return isHp ? (in - lp) : lp;
    }
};

// --- Filtre SVF 12 dB/oct ZDF (coefficients précalculés -> ~10 cycles/sample !) ---
struct SvfFilter {
    float ic1eq = 0.0f, ic2eq = 0.0f;
    float g = 0.1f, k = 1.0f, a1 = 0.8f, a2 = 0.08f, a3 = 0.008f;

    void reset() { ic1eq = ic2eq = 0.0f; }

    inline void setCoefs(float cutoffHz, float q) {
        g  = fastTan(PI_F * clampf(cutoffHz, 25.0f, 16000.0f) * INV_SR);
        k  = fastInv(clampf(q, 0.5f, 14.0f));
        a1 = fastInv(1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
        ic1eq = flushDenorm(ic1eq);
        ic2eq = flushDenorm(ic2eq);
    }

    inline void processFast(float in, float& lp, float& bp, float& hp) {
        float v3 = in - ic2eq;
        float v1 = a1 * ic1eq + a2 * v3;
        float v2 = ic2eq + a2 * ic1eq + a3 * v3;
        ic1eq = 2.0f * v1 - ic1eq;
        ic2eq = 2.0f * v2 - ic2eq;
        lp = v2;
        bp = v1;
        hp = in - k * v1 - v2;
    }
};

// --- Filtre 1-pôle sans expf ni division ---
struct OnePole {
    float z = 0.0f;
    inline float lpCoef(float in, float a) { z += a * (in - z); return z; }
    inline float hpCoef(float in, float a) { return in - lpCoef(in, a); }
    void reset() { z = 0.0f; }
};

// --- Enveloppe ADSR cadencée au control rate (5.5 kHz) ---
struct AdsrEnv {
    enum Stage : uint8_t { IDLE = 0, ATTACK, DECAY, SUSTAIN, RELEASE };
    Stage stage = IDLE;
    float value = 0.0f;

    void gateOn(bool retrigger = true) {
        if (retrigger || stage == IDLE || stage == RELEASE) stage = ATTACK;
    }
    void gateOff() { if (stage != IDLE) stage = RELEASE; }
    void reset() { stage = IDLE; value = 0.0f; }

    inline float stepCR(float atkIncCR, float decCoefCR, float sus01, float relCoefCR) {
        switch (stage) {
            case IDLE:
                value = 0.0f;
                break;
            case ATTACK:
                value += atkIncCR;
                if (value >= 1.0f) { value = 1.0f; stage = DECAY; }
                break;
            case DECAY:
                value = sus01 + (value - sus01) * decCoefCR;
                if (absf(value - sus01) < 0.0015f) { value = sus01; stage = SUSTAIN; }
                break;
            case SUSTAIN:
                value += (sus01 - value) * 0.03f;
                break;
            case RELEASE:
                value *= relCoefCR;
                if (value < 0.0004f) { value = 0.0f; stage = IDLE; }
                break;
        }
        return value;
    }
};

// --- Saturation 70s précalculée 1× par bloc (Crunch / Disto / Fuzz, 100% centrée à 0, iso-volume) ---
struct DriveBlockCoefs {
    DriveMode mode = DRIVE_OFF;
    float k = 1.0f, kPlus1 = 2.0f, bias = 0.0f, dc = 0.0f, outGain = 1.0f;
    bool active = false;

    void prepare(DriveMode m, uint8_t amountPct) {
        mode = m;
        active = (m != DRIVE_OFF && amountPct > 1);
        if (!active) { outGain = 1.0f; return; }
        float amt = clampf(amountPct * 0.01f, 0.0f, 1.0f);
        if (m == DRIVE_CRUNCH) {
            k       = 1.0f + amt * 7.0f;
            bias    = 0.12f * amt;
            dc      = fastTanh(bias);
            outGain = 0.36f * (1.0f - 0.18f * amt);
        } else if (m == DRIVE_DISTO) {
            k       = 4.0f + amt * 22.0f;
            kPlus1  = 1.0f + k;
            outGain = 0.28f * (0.95f - 0.20f * amt);
        } else {
            k       = 9.0f + amt * 50.0f;
            outGain = 0.24f * (0.92f - 0.18f * amt);
        }
    }
};

inline float processDriveFast(float x, const DriveBlockCoefs& c) {
    if (!c.active) return x;
    if (c.mode == DRIVE_CRUNCH) {
        return (fastTanh(x * c.k + c.bias) - c.dc) * c.outGain;
    } else if (c.mode == DRIVE_DISTO) {
        return (c.kPlus1 * x) * fastInv(1.0f + c.k * absf(x)) * c.outGain;
    } else {
        float y = fastTanh(x * c.k);
        float ay = absf(y);
        float sh = sqrtf(ay) * (0.58f + 0.42f * ay);
        return ((y >= 0.0f) ? sh : (-sh * 0.92f)) * c.outGain;
    }
}

// --- Chorus BBD Stéréo Juno-106 @ 44.1 kHz (1024 floats = 4 KB RAM interne, indexation entière précalculée au CR) ---
struct StereoBbdChorus {
    static constexpr int BUF_LEN = 1024;
    static constexpr int MASK    = BUF_LEN - 1;
    float buf[BUF_LEN] = {};
    int   wr = 0;
    int   drainSamples = 0;
    float lfoPhase = 0.0f;
    int   dLi = 160, dRi = 160;
    float fracL = 0.0f, fracR = 0.0f, wet = 0.48f;

    void clear() { memset(buf, 0, sizeof(buf)); drainSamples = 0; }

    // Mise à jour LFO + indices entiers au control rate (2.75 kHz -> 5× plus rapide en boucle audio !)
    inline void updateCR(uint8_t mode) {
        if (mode == 0) return;
        const float rate  = (mode == 1) ? 0.51f : ((mode == 2) ? 0.86f : 1.15f);
        const float base  = (mode == 1) ? 3.6f  : ((mode == 2) ? 3.8f  : 4.1f);
        const float depth = (mode == 1) ? 1.5f  : ((mode == 2) ? 1.6f  : 2.1f);
        wet = (mode == 3) ? 0.58f : 0.48f;
        lfoPhase += rate * INV_CR;
        if (lfoPhase >= 1.0f) lfoPhase -= 1.0f;
        float tri = (lfoPhase < 0.5f) ? (4.0f * lfoPhase - 1.0f) : (3.0f - 4.0f * lfoPhase);
        float dL = (base + tri * depth) * (0.001f * SAMPLE_RATE);
        float dR = (base - tri * depth) * (0.001f * SAMPLE_RATE);
        dLi   = static_cast<int>(dL);
        fracL = dL - static_cast<float>(dLi);
        dRi   = static_cast<int>(dR);
        fracR = dR - static_cast<float>(dRi);
    }

    inline void processFast(float in, uint8_t mode, float& outL, float& outR) {
        int w = wr;
        buf[w] = in;
        if (mode == 0) {
            wr = (w + 1) & MASK;
            outL = outR = in;
            return;
        }
        int i0L = (w - dLi) & MASK;
        int i1L = (i0L - 1) & MASK;
        float vL = buf[i0L] + (buf[i1L] - buf[i0L]) * fracL;
        int i0R = (w - dRi) & MASK;
        int i1R = (i0R - 1) & MASK;
        float vR = buf[i0R] + (buf[i1R] - buf[i0R]) * fracR;
        outL = in * 0.78f + vL * wet;
        outR = in * 0.78f + vR * wet;
        wr = (w + 1) & MASK;
    }
};

// --- Réverbe / Écho Stéréo 70s @ 44.1 kHz en RAM interne (~61 KB, 0 CPU au repos !) ---
struct StereoReverb {
    static constexpr int LEN_L = 7057; // ~160 ms @ 44.1 kHz
    static constexpr int LEN_R = 8317; // ~188 ms @ 44.1 kHz
    float* bufL = nullptr;
    float* bufR = nullptr;
    int idxL = 0, idxR = 0;
    int tailSamples = 0;
    OnePole dcL, dcR, dampL, dampR;
    float cDc = 0.00426f, cDampL = 0.396f, cDampR = 0.374f;

    void init(float* memL, float* memR) {
        bufL = memL; bufR = memR;
        memset(bufL, 0, sizeof(float) * LEN_L);
        memset(bufR, 0, sizeof(float) * LEN_R);
        idxL = idxR = tailSamples = 0;
        dcL.reset(); dcR.reset(); dampL.reset(); dampR.reset();
        cDc    = onePoleCoef(30.0f);
        cDampL = onePoleCoef(4600.0f);
        cDampR = onePoleCoef(4200.0f);
    }

    inline bool isIdle() const { return tailSamples <= 0; }

    inline void process(float inL, float inR, float wetGain, float& outL, float& outR) {
        if (!bufL || !bufR) { outL = outR = 0.0f; return; }
        if (wetGain <= 0.001f) {
            if (tailSamples > 0) {
                memset(bufL, 0, sizeof(float) * LEN_L);
                memset(bufR, 0, sizeof(float) * LEN_R);
                dcL.reset(); dcR.reset(); dampL.reset(); dampR.reset();
                tailSamples = 0;
            }
            outL = outR = 0.0f;
            return;
        }
        if (absf(inL) > 1e-5f || absf(inR) > 1e-5f) {
            tailSamples = LEN_R * 10;
        } else if (tailSamples <= 0) {
            outL = outR = 0.0f;
            return;
        } else {
            --tailSamples;
        }
        float rL = bufL[idxL];
        float rR = bufR[idxR];
        float fL = dampL.lpCoef(dcL.hpCoef(fastTanh(inL + rR * 0.42f), cDc), cDampL);
        float fR = dampR.lpCoef(dcR.hpCoef(fastTanh(inR + rL * 0.42f), cDc), cDampR);
        bufL[idxL] = fL;
        bufR[idxR] = fR;
        if (++idxL >= LEN_L) idxL = 0;
        if (++idxR >= LEN_R) idxR = 0;
        outL = rL * wetGain;
        outR = rR * wetGain;
    }
};

// --- Master Bus Compressor stéréo (calcul de gain au control rate 5.5 kHz -> 8× plus rapide !) ---
struct BusCompressor {
    float envDb = -90.0f;
    float lastGrDb = 0.0f;
    float curGain = 1.0f;
    float atkCoefCR = 0.99f, relCoefCR = 0.998f;
    float slope = 0.6f, thresh = -14.0f, makeupDb = 2.0f, makeupLin = 1.258f;
    bool  enabled = true;

    void prepareBlock(const MixerParams& mx) {
        enabled = mx.compOn;
        if (!enabled) { envDb = -90.0f; lastGrDb = 0.0f; curGain = 1.0f; return; }
        atkCoefCR = decayCoefMsCR(mx.compAtkMs, 1.0f);
        relCoefCR = decayCoefMsCR(mx.compRelMs, 1.0f);
        thresh    = mx.compThresh;
        slope     = 1.0f - fastInv(clampf(mx.compRatio, 1.0f, 20.0f));
        makeupDb  = clampf(mx.compMakeupDb, 0.0f, 12.0f);
        makeupLin = dbToLinFast(makeupDb);
    }

    // Appelé 1× tous les 8 échantillons avec le pic du sous-bloc !
    inline void updateCR(float subPeak) {
        if (!enabled) { curGain = 1.0f; lastGrDb = 0.0f; return; }
        if (subPeak < 1e-5f && envDb < -85.0f) {
            lastGrDb = 0.0f;
            curGain = makeupLin;
            return;
        }
        float inDb = (subPeak > 1e-5f) ? linToDbFast(subPeak) : -96.0f;
        float c = (inDb > envDb) ? atkCoefCR : relCoefCR;
        envDb = inDb + (envDb - inDb) * c;

        float over = envDb - thresh;
        if (over > 0.0f) {
            float grDb = over * slope;
            lastGrDb = grDb;
            curGain = dbToLinFast(-grDb + makeupDb);
        } else {
            lastGrDb = 0.0f;
            curGain = makeupLin;
        }
    }

    inline void applySample(float& l, float& r) const {
        l = fastTanh(l * curGain);
        r = fastTanh(r * curGain);
    }
};

} // namespace dsp
