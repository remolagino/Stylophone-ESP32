#pragma GCC optimize("O2")
#include "audio_engine.h"
#include "dsp_blocks.h"
#include "pinout.h"

#include <Arduino.h>
#include <driver/i2s_std.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <string.h>

using namespace dsp;

AudioEngine audioEngine;

namespace {

// 256 frames @ 44.1 kHz = 5.80 ms par bloc (~172 blocs/s), sous-blocs Control Rate de 8 frames (5.5 kHz)
static constexpr int BLOCK_FRAMES = 256;
static i2s_chan_handle_t s_txChan = nullptr;
static TaskHandle_t      s_audioTask = nullptr;
static portMUX_TYPE      s_mux = portMUX_INITIALIZER_UNLOCKED;

static NoiseGen        s_noise;
static StereoBbdChorus s_junoChorus;
static StereoReverb    s_reverb;
static BusCompressor   s_comp;
static OnePole         s_driveDc;
static OnePole         s_driveCab;

static float C_DC_22    = 0.0031f;
static float C_FB_HP    = 0.0050f;
static float C_NS_MOD   = 0.0195f;
static float C_FB_LP    = 0.1660f;
static float C_WARM_LP  = 0.2850f;
static float C_CAB_FUZZ = 0.3260f;
static float C_CAB_NORM = 0.4250f;
static float C_STYLO_ATK = 0.045f;
static float C_STYLO_DEC = 0.979f;
static float C_STYLO_REL = 0.955f;

// Copie partagée des paramètres validés par Core 0 (commitParams) -> lus par Core 1 (renderBlock)
static StudioParams s_sharedParams;

// File d'événements SPSC lock-free (Core 0 produit, Core 1 consomme exclusivement -> 0 data race DSP !)
enum AudioEvType : uint8_t {
    EV_NOTE_ON = 1,
    EV_NOTE_OFF,
    EV_RELEASE_ALL,
    EV_SYNTH_ALL_OFF,
    EV_ALL_NOTES_OFF,
    EV_SET_ARP_HOLD,
    EV_SET_TR_PLAY,
    EV_SET_TB_PLAY,
    EV_TRIG_DRUM
};
struct AudioEvent {
    AudioEvType type;
    uint8_t     a;
    uint8_t     b;
};
static constexpr uint32_t EV_QUEUE_SIZE = 64;
static constexpr uint32_t EV_QUEUE_MASK = EV_QUEUE_SIZE - 1;
static AudioEvent            s_evQueue[EV_QUEUE_SIZE];
static std::atomic<uint32_t> s_evWr{0};
static std::atomic<uint32_t> s_evRd{0};

static inline void pushAudioEvent(AudioEvType type, uint8_t a = 0, uint8_t b = 0) {
    uint32_t wr = s_evWr.load(std::memory_order_relaxed);
    uint32_t rd = s_evRd.load(std::memory_order_acquire);
    if ((wr - rd) >= EV_QUEUE_SIZE) return;
    s_evQueue[wr & EV_QUEUE_MASK] = { type, a, b };
    s_evWr.store(wr + 1, std::memory_order_release);
}

// --- Sidechain Kick Ducker (control rate 5.5 kHz) ---
struct SidechainDucker {
    float env = 0.0f;
    float curGain = 1.0f;
    void trigger() { env = 1.0f; }
    inline void updateCR(uint8_t depthPct, float relCoefCR) {
        if (depthPct == 0 || env <= 0.0005f) { env = 0.0f; curGain = 1.0f; return; }
        env *= relCoefCR;
        curGain = clampf(1.0f - env * (depthPct * 0.0092f), 0.05f, 1.0f);
    }
};
static SidechainDucker s_scSynth, s_scTb;

// --- Synthé 1 : Stylophone Classique ---
struct StyloState {
    PolyBlepOsc osc;
    float lfoPhase = 0.0f;
    float freq = 220.0f, targetFreq = 220.0f;
    float curAmp = 0.0f;
    OscWave curWave = WAVE_SAW;
    AdsrEnv env;
    SvfFilter tone;
    bool gate = false;

    void init() { tone.setCoefs(2800.0f, 0.95f); }
    void noteOn(float hz, bool legato) {
        targetFreq = hz;
        if (!legato || !gate) { freq = hz; env.gateOn(true); }
        gate = true;
    }
    void noteOff() { gate = false; env.gateOff(); }
    inline bool isActive() const { return env.stage != AdsrEnv::IDLE; }

    inline void updateCR(const StudioParams& p, float bendMult) {
        if (!isActive()) { curAmp = 0.0f; return; }
        float e = env.stepCR(C_STYLO_ATK, C_STYLO_DEC, 1.0f, C_STYLO_REL);
        curAmp = e * 0.28f;
        freq += (targetFreq - freq) * 0.15f;
        lfoPhase += 6.2f * INV_CR;
        if (lfoPhase >= 1.0f) lfoPhase -= 1.0f;
        float vibAmt = clampf((p.styloVibrato * 0.01f) + p.modWheel * 0.7f, 0.0f, 1.2f);
        osc.setFreq(freq * bendMult * (1.0f + fastSin01Wrapped(lfoPhase) * vibAmt * 0.024f));
        curWave = (p.styloWave == 1) ? WAVE_SQUARE : ((p.styloWave == 2) ? WAVE_TRIANGLE : WAVE_SAW);
    }

    IRAM_ATTR __attribute__((noinline))
    void renderSubBlock(float* outL, float* outR, int n, float gain) {
        if (curAmp <= 0.0001f) {
            for (int j = 0; j < n; ++j) { outL[j] = 0.0f; outR[j] = 0.0f; }
            return;
        }
        const float amp = curAmp;
        const OscWave w = curWave;
        for (int j = 0; j < n; ++j) {
            float lp, bp, hp;
            tone.processFast(osc.renderFast(w), lp, bp, hp);
            float v = fastTanh((lp * 0.85f + bp * 0.25f) * amp * 1.65f) * gain;
            outL[j] = outR[j] = v;
        }
    }
} s_stylo;

// --- Synthé 2 : Minimoog / Behringer Model D (Control Rate 5.5 kHz + Audio Rate 44.1 kHz) ---
struct MoogBlockCoefs {
    float vAtk, vDec, vRel, fAtk, fDec, fRel;
    float glideCoefCR, bendMult;
    float o1Mult, o2Mult, o3Mult;
    float mixNorm, fbAmt, preG, bias, dc, trim;
    float kt, modAmt, mixB;
    float g1, g2, g3, gN;
};

struct MoogState {
    PolyBlepOsc osc1, osc2, osc3, lfo;
    LadderFilter ladder;
    AdsrEnv vcaEnv, filtEnv;
    OnePole fbHp, fbLp, warmLp, noiseModLp;
    float fbDelayBuf[96] = {}; // ~2.1 ms @ 44.1 kHz
    int   fbIdx = 0;
    bool  fbDirty = false;
    float baseHz = 220.0f, targetHz = 220.0f;
    float curVca = 0.0f;
    bool  gate = false;

    void noteOn(float hz, bool legato) {
        targetHz = hz;
        if (!legato || !gate) {
            if (!gate) baseHz = hz;
            vcaEnv.gateOn(true); filtEnv.gateOn(true);
        }
        gate = true;
    }
    void noteOff() { gate = false; vcaEnv.gateOff(); filtEnv.gateOff(); }
    inline bool isActive() const { return vcaEnv.stage != AdsrEnv::IDLE; }

    void prepareBlock(const StudioParams& p, MoogBlockCoefs& c) {
        const MoogParams& m = p.moog;
        c.vAtk = fastInv(clampf(m.attack, 1.5f, 4000.0f) * (0.001f * CTRL_RATE));
        c.vDec = decayCoefMsCR(m.decay, 3.5f);
        c.vRel = decayCoefMsCR(m.lDecayOn ? static_cast<float>(m.decay) : 22.0f, 4.5f);
        c.fAtk = fastInv(clampf(m.fAttack, 1.5f, 4000.0f) * (0.001f * CTRL_RATE));
        c.fDec = decayCoefMsCR(m.fDecay, 3.5f);
        c.fRel = decayCoefMsCR(m.fDecayOn ? static_cast<float>(m.fDecay) : 25.0f, 4.5f);
        c.glideCoefCR = (m.glide <= 2) ? 1.0f : (1.0f - decayCoefMsCR(m.glide, 3.0f));
        c.bendMult = fastPow2(p.pitchBend * (2.0f / 12.0f));
        c.o1Mult = (m.o1Range == -5) ? 3.0f : fastPow2(static_cast<float>(m.o1Range));
        c.o2Mult = (m.o2Range == -5)
            ? clampf(3.0f * fastPow2(m.o2Detune * (3.5f / 1200.0f)), 0.2f, 40.0f)
            : fastPow2(static_cast<float>(m.o2Range) + m.o2Detune * (1.0f / 1200.0f));
        c.o3Mult = (m.o3Range == -5)
            ? clampf(3.0f * fastPow2(m.o3Detune * (3.5f / 1200.0f)), 0.2f, 40.0f)
            : fastPow2(static_cast<float>(m.o3Range) + m.o3Detune * (1.0f / 1200.0f));

        float activeSum = (m.o1On ? m.o1Vol * 0.01f : 0.0f) +
                          (m.o2On ? m.o2Vol * 0.01f : 0.0f) +
                          (m.o3On ? m.o3Vol * 0.01f : 0.0f) +
                          (m.noiseOn ? m.noiseVol * 0.006f : 0.0f);
        c.mixNorm = 0.62f * fastInv(maxf(0.8f, fastSqrt(activeSum)));
        c.g1 = m.o1On ? (m.o1Vol * 0.01f * c.mixNorm) : 0.0f;
        c.g2 = m.o2On ? (m.o2Vol * 0.01f * c.mixNorm) : 0.0f;
        c.g3 = m.o3On ? (m.o3Vol * 0.01f * c.mixNorm) : 0.0f;
        c.gN = m.noiseOn ? (m.noiseVol * 0.0055f * c.mixNorm) : 0.0f;

        float ovl01 = m.overload * 0.01f;
        float ovlEx = (ovl01 > 0.15f) ? ((ovl01 - 0.15f) * 1.1765f) : 0.0f;
        c.fbAmt = ovlEx * fastSqrt(ovlEx) * 0.52f * fastInv(1.0f + m.reso * 0.018f);
        c.preG  = 1.0f + ovl01 * fastSqrt(ovl01) * 2.0f;
        c.bias  = ovl01 * 0.22f;
        c.dc    = fastTanh(c.bias);
        c.trim  = 1.0f - ovl01 * 0.38f;
        c.kt    = (m.kbCtrl1 ? 0.333f : 0.0f) + (m.kbCtrl2 ? 0.667f : 0.0f);
        c.modAmt = clampf((m.lfoDepth * 0.01f) + p.modWheel * 0.65f, 0.0f, 1.3f);
        c.mixB  = m.modMix * 0.01f;
        if (c.fbAmt <= 0.001f && fbDirty) {
            memset(fbDelayBuf, 0, sizeof(fbDelayBuf));
            fbHp.reset(); fbLp.reset();
            fbDirty = false;
        }
    }

    // Appelé 1× tous les 8 échantillons (5.5 kHz) : calcule fréquences + filtre Ladder !
    inline void updateCR(const StudioParams& p, const MoogBlockCoefs& c) {
        if (!isActive()) { curVca = 0.0f; return; }
        const MoogParams& m = p.moog;
        float vEnv = vcaEnv.stepCR(c.vAtk, c.vDec, m.sustain * 0.01f, c.vRel);
        float fEnv = filtEnv.stepCR(c.fAtk, c.fDec, m.fSustain * 0.01f, c.fRel);
        curVca = vEnv * 0.58f;
        if (curVca <= 0.0001f) return;

        baseHz += (targetHz - baseHz) * c.glideCoefCR;

        // Avance LFO de 8 échantillons (= 1 tick CR)
        lfo.phase += clampf(m.lfoRate * INV_CR, 0.0f, 0.45f);
        if (lfo.phase >= 1.0f) lfo.phase -= 1.0f;
        float lfoSig = m.lfoSquare ? ((lfo.phase < 0.5f) ? 1.0f : -1.0f)
                                   : ((lfo.phase < 0.5f) ? (4.0f * lfo.phase - 1.0f) : (3.0f - 4.0f * lfo.phase));
        float srcB = m.modSrcNoise ? noiseModLp.lpCoef(m.noisePink ? s_noise.pink() : s_noise.white(), minf(0.92f, C_NS_MOD * 12.0f)) : lfoSig;

        // Source A : OSC 3 (vraie forme d'onde sélectionnée sur OSC 3 !) ou Filter EG
        if (m.o3Range == -5) {
            osc3.setFreq(c.o3Mult); // Mode LO : vrai LFO 0.2..40 Hz indépendant de la note
        } else {
            float o3Ref = m.o3KbCtrl ? (baseHz * c.bendMult) : 220.0f;
            osc3.setFreq(o3Ref * c.o3Mult);
        }
        float o3Sample = 0.0f;
        switch (m.o3Wave) {
            case WAVE_SAW:          o3Sample = 2.0f * osc3.phase - 1.0f; break;
            case WAVE_SQUARE:       o3Sample = (osc3.phase < 0.50f) ? 1.0f : -1.0f; break;
            case WAVE_PULSE_WIDE:   o3Sample = (osc3.phase < 0.30f) ? 1.0f : -1.0f; break;
            case WAVE_PULSE_NARROW: o3Sample = (osc3.phase < 0.12f) ? 1.0f : -1.0f; break;
            default:                o3Sample = (osc3.phase < 0.5f) ? (4.0f * osc3.phase - 1.0f) : (3.0f - 4.0f * osc3.phase); break;
        }
        float srcA = m.modSrcFeg ? fEnv : o3Sample;

        float modBus = srcA * (1.0f - c.mixB) + srcB * c.mixB;
        float pitchMult = ((m.oscMod && c.modAmt > 0.001f) ? fastPow2(modBus * c.modAmt * 0.10f) : 1.0f) * c.bendMult;

        if (m.o1On) osc1.setFreq((m.o1Range == -5) ? c.o1Mult : (baseHz * c.o1Mult * pitchMult));
        if (m.o2On) osc2.setFreq((m.o2Range == -5) ? c.o2Mult : (baseHz * c.o2Mult * pitchMult));

        float tracked = (c.kt > 0.01f)
            ? clampf(m.cutoff * fastPow2(c.kt * fastLog2(baseHz * (1.0f / 220.0f))), 45.0f, 14000.0f)
            : m.cutoff;
        float octs = (m.contour * 0.01f) * 3.6f * fEnv;
        float cutHz = minf(maxf(tracked, 8500.0f), tracked * fastPow2(octs));
        if (m.filterMod && c.modAmt > 0.001f) cutHz *= fastPow2(modBus * c.modAmt * 1.5f);

        ladder.setCoefs(cutHz, m.reso * 0.01f);
    }

    // Boucle chaude audio (44.1 kHz) en IRAM : 0 cache miss Flash, registres FPU locaux !
    IRAM_ATTR __attribute__((noinline))
    void renderSubBlock(const MoogParams& m, const MoogBlockCoefs& c, float* outL, float* outR, int n, float gain) {
        if (curVca <= 0.0001f) {
            for (int j = 0; j < n; ++j) { outL[j] = 0.0f; outR[j] = 0.0f; }
            return;
        }
        const float g1 = c.g1, g2 = c.g2, g3 = c.g3, gN = c.gN;
        const float fbAmt = c.fbAmt, preG = c.preG, bias = c.bias, dc = c.dc, trim = c.trim;
        const bool  useFb = (fbAmt > 0.001f);
        const bool  advO3 = (g3 <= 0.0f && !m.modSrcFeg);
        const bool  isHp  = m.filterHp;
        const bool  nPink = m.noisePink;
        const OscWave w1 = m.o1Wave, w2 = m.o2Wave, w3 = m.o3Wave;
        const float vcaScale = curVca * 1.65f;
        float s0 = ladder.s[0], s1 = ladder.s[1], s2 = ladder.s[2], s3 = ladder.s[3];
        const float lg = ladder.g, lk = ladder.k;
        float wZ = warmLp.z;
        int fIdx = fbIdx;

        for (int j = 0; j < n; ++j) {
            float sum = 0.0f;
            if (g1 > 0.0f) sum += osc1.renderFast(w1) * g1;
            if (g2 > 0.0f) sum += osc2.renderFast(w2) * g2;
            if (g3 > 0.0f) sum += osc3.renderFast(w3) * g3;
            else if (advO3) osc3.advance();
            if (gN > 0.0f) sum += (nPink ? s_noise.pink() : s_noise.white()) * gN;

            if (useFb) sum += fbDelayBuf[fIdx] * fbAmt;
            float pre = (fastTanh(sum * preG + bias) - dc) * trim;

            float u = fastTanh(pre - lk * s3);
            s0 += lg * (u  - s0);
            s1 += lg * (s0 - s1);
            s2 += lg * (s1 - s2);
            s3 += lg * (s2 - s3);
            float filt = isHp ? (pre - s3) : s3;

            if (useFb) {
                fbDelayBuf[fIdx] = fastTanh(fbLp.lpCoef(fbHp.hpCoef(filt, C_FB_HP), C_FB_LP));
                if (++fIdx >= 96) fIdx = 0;
            }
            wZ += C_WARM_LP * (filt - wZ);
            float warm = filt * 0.72f + wZ * 0.28f;
            float v = fastTanh(warm * vcaScale) * gain;
            outL[j] = outR[j] = v;
        }
        ladder.s[0] = s0; ladder.s[1] = s1; ladder.s[2] = s2; ladder.s[3] = s3;
        warmLp.z = wZ;
        if (useFb) { fbIdx = fIdx; fbDirty = true; }
    }
} s_moog;

// --- Synthé 3 : Roland Juno-6 / 106 (3 voix + Unisson + PWM + Stereo BBD Chorus) ---
struct JunoBlockCoefs {
    float atkCR, decCR, relCR, portaCR, lfoDelayCR;
    float rngMult, norm, pwmDepth, gSub, gNoise;
    float bendDcoMult, bendVcfMult;
};

struct JunoVoice {
    PolyBlepOsc saw[3], subOsc;
    LadderFilter ladder;
    AdsrEnv      env;
    float gateRamp = 0.0f, lfoDelayRamp = 0.0f;
    float freq = 220.0f, targetFreq = 220.0f;
    float curVca = 0.0f, curDuty = 0.5f;
    int8_t keyIdx = -1;
    uint32_t age = 0;
    bool gate = false;

    void trigger(int8_t k, float hz, float startHz, bool legato, uint32_t nowAge) {
        keyIdx = k; targetFreq = hz; age = nowAge;
        if (!legato || !gate) {
            freq = (startHz > 10.0f) ? startHz : hz;
            // retrigger=true relance ATTACK depuis la valeur courante (zéro clic ET pas de note étouffée !)
            env.gateOn(true); lfoDelayRamp = 0.0f;
        }
        gate = true;
    }
    void release() { gate = false; env.gateOff(); }
    inline bool isActive() const { return env.stage != AdsrEnv::IDLE || gateRamp > 0.001f; }

    inline void updateCR(const StudioParams& p, const JunoBlockCoefs& c, float polyScale, float globalLfoSin) {
        const JunoParams& j = p.juno;
        float e = env.stepCR(c.atkCR, c.decCR, j.s * 0.01f, c.relCR);
        float targetGate = gate ? 0.94f : 0.0f;
        gateRamp += (targetGate - gateRamp) * (gate ? 0.22f : 0.125f);
        if (!gate && gateRamp < 0.0005f) gateRamp = 0.0f;
        float vcaVal = j.vcaGate ? gateRamp : e;
        curVca = vcaVal * polyScale;
        if (curVca <= 0.0001f && e <= 0.0001f) return;

        freq += (targetFreq - freq) * c.portaCR;
        if (j.lfoDelay <= 10 || p.modWheel > 0.02f) lfoDelayRamp = minf(1.0f, lfoDelayRamp + ((j.lfoDelay <= 10) ? 1.0f : 0.02f));
        else if (lfoDelayRamp < 1.0f) lfoDelayRamp = minf(1.0f, lfoDelayRamp + c.lfoDelayCR);
        float lfoVal = globalLfoSin * lfoDelayRamp;

        float dcoHz = freq * c.rngMult * c.bendDcoMult;
        float vibAmt = clampf((j.lfoDepth * 0.01f) + p.modWheel * (j.modDco * 0.016f), 0.0f, 2.0f);
        float f = (vibAmt > 0.001f) ? (dcoHz * fastPow2(lfoVal * vibAmt * 0.0375f)) : dcoHz;

        // 1 seul DCO maître (saw[1]) partagé entre Saw, Pulse PWM et Sub (phase-coherent comme le vrai Juno-106 + 1 seul fastInv !)
        saw[1].setFreq(f);
        if (j.saw && j.keyMode == JUNO_UNISON) {
            saw[0].dt = saw[1].dt * 0.9931f; saw[0].invDt = saw[1].invDt * 1.00695f;
            saw[2].dt = saw[1].dt * 1.0069f; saw[2].invDt = saw[1].invDt * 0.99315f;
        }
        if (j.sqr) {
            if (j.pwmMode == PWM_MAN)      curDuty = 0.50f - c.pwmDepth * 0.45f;
            else if (j.pwmMode == PWM_ENV) curDuty = 0.50f - c.pwmDepth * 0.45f * e;
            else                           curDuty = clampf(0.50f - c.pwmDepth * 0.44f * lfoVal, 0.05f, 0.95f);
        }
        if (j.sub > 0) {
            subOsc.dt    = saw[1].dt * 0.5f;
            subOsc.invDt = saw[1].invDt * 2.0f;
        }

        float baseCut = (j.kybd > 0)
            ? clampf(j.cutoff * fastPow2((j.kybd * 0.01f) * fastLog2(freq * (1.0f / 220.0f))), 45.0f, 14000.0f)
            : j.cutoff;
        float envSpan = (j.envPol > 0) ? ((j.envMod * 0.01f) * 6200.0f) : -((j.envMod * 0.01f) * baseCut * 0.85f);
        float cutHz = clampf((baseCut + envSpan * e) * c.bendVcfMult, 45.0f, 15000.0f);
        float vcfLfoTot = minf(1.2f, (j.vcfLfo * 0.01f) + p.modWheel * (j.modVcf * 0.01f));
        if (vcfLfoTot > 0.001f) cutHz = clampf(cutHz * fastPow2(lfoVal * vcfLfoTot * 1.4f), 45.0f, 15000.0f);

        ladder.setCoefs(cutHz, j.reso * 0.01f);
    }

    inline float stepAudio(const JunoParams& j, const JunoBlockCoefs& c) {
        if (curVca <= 0.0001f) return 0.0f;
        float sum = 0.0f;
        // Phase unique partagée Saw + Pulse : 1 seul polyBlepFast(ph) au lieu de 2 !
        float ph = saw[1].phase;
        float dt = saw[1].dt;
        float invDt = saw[1].invDt;
        float blep0 = (j.saw || j.sqr) ? PolyBlepOsc::polyBlepFast(ph, dt, invDt) : 0.0f;
        if (j.saw) {
            float sMain = (2.0f * ph - 1.0f) - blep0;
            if (j.keyMode == JUNO_UNISON) {
                sum += (saw[0].renderSawFast() + sMain + saw[2].renderSawFast()) * (0.40f * c.norm);
            } else {
                sum += sMain * c.norm;
            }
        }
        if (j.sqr) {
            float p = (ph < curDuty) ? 1.0f : -1.0f;
            p += blep0;
            float p2 = ph - curDuty;
            if (p2 < 0.0f) p2 += 1.0f;
            p -= PolyBlepOsc::polyBlepFast(p2, dt, invDt);
            p -= (2.0f * curDuty - 1.0f);
            sum += p * (0.95f * c.norm);
        }
        saw[1].advance();
        if (c.gSub > 0.f) sum += subOsc.renderPulseFast(0.50f) * c.gSub;
        if (c.gNoise > 0) sum += s_noise.white() * c.gNoise;

        return ladder.processLPFast(sum) * curVca;
    }
};

struct JunoBank {
    static constexpr int MAX_VOICES = 3;
    JunoVoice voices[MAX_VOICES];
    SvfFilter globalHpf; // HPF global unique post-sommation (comme le vrai circuit Roland Juno-106 -> 3× moins de CPU !)
    uint8_t   lastHpfMode = 255;
    float lastHz = 0.0f;
    float globalLfoPhase = 0.0f;
    uint32_t clockTick = 0;
    int activeCount = 0;

    void noteOn(uint8_t keyIdx, float hz, const JunoParams& j) {
        ++clockTick;
        if (j.keyMode == JUNO_UNISON) {
            bool leg = voices[0].gate;
            voices[0].trigger(keyIdx, hz, (j.porta > 4 && lastHz > 0) ? lastHz : hz, leg, clockTick);
            for (int i = 1; i < MAX_VOICES; ++i) voices[i].release();
            lastHz = hz; return;
        }
        int slot = -1;
        // POLY 2 vole la même touche en release (portamento), POLY 1 préfère une voix libre (gardant les queues)
        if (j.keyMode == JUNO_POLY2) {
            for (int i = 0; i < MAX_VOICES; ++i)
                if (voices[i].keyIdx == static_cast<int8_t>(keyIdx) && voices[i].isActive()) { slot = i; break; }
        }
        if (slot < 0)
            for (int i = 0; i < MAX_VOICES; ++i) if (!voices[i].isActive()) { slot = i; break; }
        if (slot < 0) {
            // Priorité au vol d'une voix déjà relâchée (!gate), sinon la plus ancienne
            uint32_t oldestRel = 0xFFFFFFFFu, oldestAny = 0xFFFFFFFFu;
            int relSlot = -1, anySlot = 0;
            for (int i = 0; i < MAX_VOICES; ++i) {
                if (!voices[i].gate && voices[i].age < oldestRel) { oldestRel = voices[i].age; relSlot = i; }
                if (voices[i].age < oldestAny) { oldestAny = voices[i].age; anySlot = i; }
            }
            slot = (relSlot >= 0) ? relSlot : anySlot;
        }
        float startHz = (j.keyMode == JUNO_POLY2 && j.porta > 4 && lastHz > 0) ? lastHz : hz;
        voices[slot].trigger(keyIdx, hz, startHz, false, clockTick);
        lastHz = hz;
    }
    void noteOff(uint8_t keyIdx) {
        for (int i = 0; i < MAX_VOICES; ++i)
            if (voices[i].keyIdx == static_cast<int8_t>(keyIdx)) voices[i].release();
    }
    void allOff() { for (int i = 0; i < MAX_VOICES; ++i) voices[i].release(); }
    inline bool isAnyActive() const {
        for (int i = 0; i < MAX_VOICES; ++i) if (voices[i].isActive()) return true;
        return false;
    }

    void prepareBlock(const StudioParams& p, JunoBlockCoefs& c) {
        const JunoParams& j = p.juno;
        c.atkCR      = fastInv(clampf(j.a, 1.5f, 4000.0f) * (0.001f * CTRL_RATE));
        c.decCR      = decayCoefMsCR(j.d, 3.5f);
        c.relCR      = decayCoefMsCR(j.r, 4.5f);
        c.portaCR    = (j.porta <= 4) ? 1.0f : (1.0f - decayCoefMsCR(j.porta, 3.0f));
        c.lfoDelayCR = (j.lfoDelay <= 10) ? 1.0f : fastInv(j.lfoDelay * (0.001f * CTRL_RATE));
        c.rngMult    = fastPow2(static_cast<float>(j.range));
        float cnt    = (j.saw ? 1.0f : 0.0f) + (j.sqr ? 1.0f : 0.0f) + (j.sub > 0 ? 0.75f : 0.0f) + (j.noise > 0 ? 0.3f : 0.0f);
        c.norm       = 0.60f * fastInv(maxf(0.8f, fastSqrt(cnt)));
        c.pwmDepth   = clampf((j.pwm * 0.01f) + p.modWheel * (j.modPwm * 0.01f), 0.0f, 0.98f);
        c.gSub        = (j.sub > 0) ? (j.sub * 0.0082f * c.norm) : 0.0f;
        c.gNoise      = (j.noise > 0) ? (j.noise * 0.0055f * c.norm) : 0.0f;
        c.bendDcoMult = (p.pitchBend != 0.0f && j.bendDco > 0)
            ? fastPow2(p.pitchBend * static_cast<float>(j.bendDco) * 0.08333333f) : 1.0f;
        c.bendVcfMult = (p.pitchBend != 0.0f && j.bendVcf > 0)
            ? fastPow2(p.pitchBend * (j.bendVcf * 0.025f)) : 1.0f;
        if (lastHpfMode != j.hpf) {
            lastHpfMode = j.hpf;
            if (j.hpf == 0)      globalHpf.setCoefs(115.0f, 0.80f);
            else if (j.hpf == 2) globalHpf.setCoefs(240.0f, 0.72f);
            else if (j.hpf == 3) globalHpf.setCoefs(700.0f, 0.72f);
        }
    }

    inline void updateCR(const StudioParams& p, const JunoBlockCoefs& c) {
        globalLfoPhase += clampf(p.juno.lfoRate * INV_CR, 0.0f, 0.45f);
        if (globalLfoPhase >= 1.0f) globalLfoPhase -= 1.0f;
        float gLfoSin = fastSin01Wrapped(globalLfoPhase);
        activeCount = 0;
        for (int i = 0; i < MAX_VOICES; ++i) if (voices[i].isActive()) ++activeCount;
        if (activeCount == 0) {
            if (s_junoChorus.drainSamples > 0) s_junoChorus.updateCR(p.juno.chorus);
            return;
        }
        s_junoChorus.drainSamples = 320;
        // Gain par voix constant (aligné sur Stylo/Mini-D/Odyssey) : zéro saut de volume entre 1 et 3 voix !
        constexpr float scale = 0.44f;
        for (int i = 0; i < MAX_VOICES; ++i)
            if (voices[i].isActive()) voices[i].updateCR(p, c, scale, gLfoSin);
        s_junoChorus.updateCR(p.juno.chorus);
    }

    IRAM_ATTR __attribute__((noinline))
    void renderSubBlock(const JunoParams& j, const JunoBlockCoefs& c, float* outL, float* outR, int n, float gain) {
        if (activeCount == 0) {
            if (s_junoChorus.drainSamples > 0) {
                int dn = (s_junoChorus.drainSamples < n) ? s_junoChorus.drainSamples : n;
                s_junoChorus.drainSamples -= dn;
                for (int jIdx = 0; jIdx < dn; ++jIdx) {
                    float l, r;
                    s_junoChorus.processFast(0.0f, j.chorus, l, r);
                    outL[jIdx] = fastTanh(l * 1.65f) * gain;
                    outR[jIdx] = fastTanh(r * 1.65f) * gain;
                }
                for (int jIdx = dn; jIdx < n; ++jIdx) { outL[jIdx] = 0.0f; outR[jIdx] = 0.0f; }
            } else {
                for (int jIdx = 0; jIdx < n; ++jIdx) { outL[jIdx] = 0.0f; outR[jIdx] = 0.0f; }
            }
            return;
        }
        float monoBuf[CTRL_DIV];
        for (int jIdx = 0; jIdx < n; ++jIdx) monoBuf[jIdx] = 0.0f;

        // 1 boucle serrée par voix active : registres DCO + Ladder conservés sur les 16 échantillons !
        const bool doSaw = j.saw, doSqr = j.sqr, isUni = (j.keyMode == JUNO_UNISON);
        const float norm = c.norm, sqrG = 0.95f * norm, uniG = 0.40f * norm, gSub = c.gSub, gNoise = c.gNoise;
        for (int vi = 0; vi < MAX_VOICES; ++vi) {
            JunoVoice& v = voices[vi];
            if (!v.isActive() || v.curVca <= 0.0001f) continue;
            float ph = v.saw[1].phase;
            const float dt = v.saw[1].dt, invDt = v.saw[1].invDt, duty = v.curDuty, dcOff = 2.0f * duty - 1.0f;
            float s0 = v.ladder.s[0], s1 = v.ladder.s[1], s2 = v.ladder.s[2], s3 = v.ladder.s[3];
            const float lg = v.ladder.g, lk = v.ladder.k, vca = v.curVca;
            for (int jIdx = 0; jIdx < n; ++jIdx) {
                float sum = 0.0f;
                float blep0 = (doSaw || doSqr) ? PolyBlepOsc::polyBlepFast(ph, dt, invDt) : 0.0f;
                if (doSaw) {
                    float sMain = (2.0f * ph - 1.0f) - blep0;
                    sum += isUni ? ((v.saw[0].renderSawFast() + sMain + v.saw[2].renderSawFast()) * uniG) : (sMain * norm);
                }
                if (doSqr) {
                    float p = (ph < duty) ? 1.0f : -1.0f;
                    p += blep0;
                    float p2 = ph - duty; if (p2 < 0.0f) p2 += 1.0f;
                    p -= PolyBlepOsc::polyBlepFast(p2, dt, invDt);
                    sum += (p - dcOff) * sqrG;
                }
                ph += dt; if (ph >= 1.0f) ph -= 1.0f;
                if (gSub > 0.0f)   sum += v.subOsc.renderPulseFast(0.50f) * gSub;
                if (gNoise > 0.0f) sum += s_noise.white() * gNoise;

                float u = fastTanh(sum - lk * s3);
                s0 += lg * (u  - s0);
                s1 += lg * (s0 - s1);
                s2 += lg * (s1 - s2);
                s3 += lg * (s2 - s3);
                monoBuf[jIdx] += s3 * vca;
            }
            v.saw[1].phase = ph;
            v.ladder.s[0] = s0; v.ladder.s[1] = s1; v.ladder.s[2] = s2; v.ladder.s[3] = s3;
        }

        // HPF global unique + Stereo BBD Chorus en IRAM
        const uint8_t hpfM = j.hpf, chM = j.chorus;
        for (int jIdx = 0; jIdx < n; ++jIdx) {
            float m = monoBuf[jIdx];
            if (hpfM != 1) {
                float lp, bp, hp;
                globalHpf.processFast(m, lp, bp, hp);
                m = (hpfM == 0) ? (m + lp * 0.85f) : hp;
            }
            float l, r;
            s_junoChorus.processFast(m, chM, l, r);
            outL[jIdx] = fastTanh(l * 1.65f) * gain;
            outR[jIdx] = fastTanh(r * 1.65f) * gain;
        }
    }
} s_juno;

// --- Synthé 4 : ARP Odyssey Rev 3 / Behringer (Miroir 1:1 complet à 44.1 kHz, zéro libm/__divsf3) ---
static constexpr float ARP_LFO_DIV_MULTS[9] = {
    0.25f, 0.5f, 0.75f, 1.0f, 1.5f, 2.0f, 3.0f, 4.0f, 8.0f
};

struct ArpBlockCoefs {
    float aAtk, aDec, aRel, arAtk, arRel, portaCR, lagCR;
    float v1Mult, v1LfHz, v2Mult, ppcBend, g1, g2, gAux;
    float lfoDtCR, sh1Amt, sh2Amt, v2CrossFm;
};

struct OdysseyState {
    PolyBlepOsc vco1, vco2, lfo;
    LadderFilter vcf24;
    SvfFilter    vcf12, hpf;
    AdsrEnv      adsr, ar;
    float baseHzLo = 220.0f, targetHzLo = 220.0f;
    float baseHzHi = 220.0f, targetHzHi = 220.0f;
    float shHeld = 0.0f, shLag = 0.0f, prevLfoPhase = 0.0f;
    float curVca = 0.0f, curDuty1 = 0.5f, curDuty2 = 0.5f, lastHpfHz = -1.0f;
    bool  gate = false;

    inline float sampleShMixNow(const OdysseyParams& a, float sh1Amt, float sh2Amt) {
        float s1 = 0.0f;
        if (sh1Amt > 0.0f) {
            float w1 = a.sh1Sqr ? ((vco1.phase < 0.5f) ? 1.0f : -1.0f) : (vco1.phase * 2.0f - 1.0f);
            s1 = sh1Amt * w1;
        }
        float s2 = 0.0f;
        if (sh2Amt > 0.0f) {
            float w2 = a.sh2Vco2 ? ((vco2.phase < 0.5f) ? 1.0f : -1.0f) : (a.noisePink ? s_noise.pink() : s_noise.white());
            s2 = sh2Amt * w2;
        }
        return clampf(s1 + s2, -1.0f, 1.0f);
    }

    void noteOn(float loHz, float hiHz, bool legato, const OdysseyParams& a) {
        targetHzLo = loHz;
        targetHzHi = hiHz;
        if (!legato || !gate) {
            if (!gate) { baseHzLo = loHz; baseHzHi = hiHz; }
            if (a.lfoKeySync) { lfo.phase = 0.0f; prevLfoPhase = 0.0f; }
            adsr.gateOn(true);
            ar.gateOn(true);
        }
        if (a.shTrigKybd) shHeld = sampleShMixNow(a, a.sh1 * 0.01f, a.sh2 * 0.01f);
        gate = true;
    }

    void noteOff(const OdysseyParams& a) {
        gate = false;
        if (!(a.autoRepeat && a.adsrLfoRpt)) adsr.gateOff();
        if (!(a.autoRepeat && a.arLfoRpt))   ar.gateOff();
    }

    inline bool isActive(const OdysseyParams& a) const {
        return adsr.stage != AdsrEnv::IDLE || ar.stage != AdsrEnv::IDLE || a.vcaGain > 0 ||
               (a.autoRepeat && (a.adsrLfoRpt || a.arLfoRpt));
    }

    void prepareBlock(const StudioParams& p, ArpBlockCoefs& c) {
        const OdysseyParams& a = p.odyssey;
        c.aAtk  = fastInv(clampf(a.a, 1.5f, 4000.0f) * (0.001f * CTRL_RATE));
        c.aDec  = decayCoefMsCR(a.d, 3.5f);
        c.aRel  = decayCoefMsCR(a.r, 4.5f);
        c.arAtk = fastInv(clampf(a.arA, 1.5f, 3000.0f) * (0.001f * CTRL_RATE));
        c.arRel = decayCoefMsCR(a.arR, 4.5f);
        c.portaCR = (a.porta <= 2) ? 1.0f : (1.0f - decayCoefMsCR(a.porta, 3.0f));
        c.lagCR   = (a.lag <= 2)   ? 1.0f : (1.0f - decayCoefMsCR(a.lag, 3.0f));

        float st1 = static_cast<float>(a.v1Coarse) + static_cast<float>(a.v1Fine) * 0.01f;
        float st2 = static_cast<float>(a.v2Coarse) + static_cast<float>(a.v2Fine) * 0.01f;
        c.v1Mult = fastPow2(st1 * (1.0f / 12.0f));
        c.v1LfHz = clampf(2.0f * fastPow2(st1 * (1.0f / 7.5f)), 0.2f, 25.0f);
        c.v2Mult = fastPow2(st2 * (1.0f / 12.0f));
        c.ppcBend = (p.pitchBend != 0.0f) ? fastPow2(p.pitchBend * (2.0f / 12.0f)) : 1.0f;

        float effLfoHz = clampf(a.lfoRate, 0.2f, 20.0f);
        if (a.lfoTempoSync) {
            float norm = clampf((a.lfoRate - 0.2f) * (1.0f / 19.8f), 0.0f, 0.999f);
            int idx = static_cast<int>(clampf(norm * 9.0f, 0.0f, 8.0f));
            effLfoHz = clampf(p.bpm * (1.0f / 60.0f) * ARP_LFO_DIV_MULTS[idx], 0.2f, 25.0f);
        }
        c.lfoDtCR = clampf(effLfoHz * INV_CR, 0.0f, 0.45f);

        c.sh1Amt = a.sh1 * 0.01f;
        c.sh2Amt = a.sh2 * 0.01f;
        c.v2CrossFm = a.v2Fm1ShMix ? (a.v2Fm1 * 0.0085f) : 0.0f;

        float norm = 0.68f * fastInv(maxf(0.85f, fastSqrt((a.mV1 + a.mV2 + a.mAux) * 0.01f)));
        c.g1   = a.mV1 * 0.01f * norm;
        c.g2   = a.mV2 * 0.01f * norm;
        c.gAux = a.mAux * 0.01f * norm * (a.auxRing ? 0.85f : 0.55f);

        if (absf(lastHpfHz - a.hpf) > 1.0f) {
            lastHpfHz = a.hpf;
            if (a.hpf > 24.0f) hpf.setCoefs(a.hpf, 0.71f);
        }
    }

    inline void updateCR(const StudioParams& p, const ArpBlockCoefs& c) {
        const OdysseyParams& a = p.odyssey;
        if (!isActive(a)) { curVca = 0.0f; return; }

        // LFO Sinus + Carré + fronts pour S/H et LFO/Auto Repeat
        prevLfoPhase = lfo.phase;
        lfo.phase += c.lfoDtCR;
        bool lfoRise = false;
        if (lfo.phase >= 1.0f) { lfo.phase -= 1.0f; lfoRise = true; }
        bool lfoFall = (prevLfoPhase < 0.5f && lfo.phase >= 0.5f);
        float lfoSin = fastSin01Wrapped(lfo.phase);
        float lfoSqr = (lfo.phase < 0.5f) ? 1.0f : -1.0f;

        // LFO REPEAT / AUTO REPEAT sur ADSR et AR + coupure propre si autoRepeat repasse OFF sans touche tenue
        if (!gate && !a.autoRepeat) {
            if (!a.adsrLfoRpt && adsr.stage != AdsrEnv::IDLE && adsr.stage != AdsrEnv::RELEASE) adsr.gateOff();
            if (!a.arLfoRpt   && ar.stage   != AdsrEnv::IDLE && ar.stage   != AdsrEnv::RELEASE) ar.gateOff();
        }
        if (lfoRise && (gate || a.autoRepeat)) {
            if (a.adsrLfoRpt) adsr.gateOn(true);
            if (a.arLfoRpt)   ar.gateOn(true);
        }
        if (lfoFall) {
            if (a.adsrLfoRpt) adsr.gateOff();
            if (a.arLfoRpt)   ar.gateOff();
        }

        float eAdsr = adsr.stepCR(c.aAtk, c.aDec, a.s * 0.01f, c.aRel);
        float eAr   = ar.stepCR(c.arAtk, 0.999f, 1.0f, c.arRel);

        // VCA parallèle authentique : Enveloppe × VCA Level + VCA Initial Gain (Drone)
        float vcaEnv  = (a.vcaAr ? eAr : eAdsr) * (a.vcaLvl * 0.01f) * 0.36f;
        float vcaInit = (a.vcaGain * 0.01f) * 0.32f;
        curVca = minf(0.30f, (vcaEnv + vcaInit) * 0.68f);
        if (curVca <= 0.0001f) return;

        baseHzLo += (targetHzLo - baseHzLo) * c.portaCR;
        baseHzHi += (targetHzHi - baseHzHi) * c.portaCR;

        // Sample & Hold + Lag Slew Limiter
        if (!a.shTrigKybd && lfoRise) shHeld = sampleShMixNow(a, c.sh1Amt, c.sh2Amt);
        shLag += (shHeld - shLag) * c.lagCR;

        // PPC Pitch Bend (précalculé par bloc) & Mod Wheel (vibrato sinus)
        float ppcVib  = (p.modWheel > 0.01f) ? (lfoSin * p.modWheel * (0.45f / 12.0f)) : 0.0f;

        // VCO-1 (AUDIO KYBD ON / LF KYBD OFF + 2×FM + PWM continu)
        float v1Base = a.v1Kybd ? (baseHzLo * c.v1Mult * c.ppcBend) : c.v1LfHz;
        float v1FmOct = ppcVib;
        if (a.v1Fm1 > 0) v1FmOct += (a.v1Fm1Sqr ? lfoSqr : lfoSin) * (a.v1Fm1 * (1.2f / 1200.0f));
        if (a.v1Fm2 > 0) v1FmOct += (a.v1Fm2Adsr ? (eAdsr * (12.0f / 1200.0f)) : (shLag * (7.5f / 1200.0f))) * a.v1Fm2;
        float v1Hz = v1Base * ((v1FmOct != 0.0f) ? fastPow2(v1FmOct) : 1.0f);
        vco1.setFreq(v1Hz);

        // VCO-2 (Duophonie + 2×FM + Hard Sync Sweep + PWM continu)
        float v2Base = (a.duo ? baseHzHi : baseHzLo) * c.v2Mult * c.ppcBend;
        float v2FmOct = ppcVib;
        if (a.v2Fm1 > 0 && !a.v2Fm1ShMix) v2FmOct += lfoSin * (a.v2Fm1 * (1.2f / 1200.0f));
        if (a.v2Fm2 > 0) {
            float scale = a.v2Fm2Adsr ? (a.sync ? (24.0f / 1200.0f) : (12.0f / 1200.0f)) : (9.0f / 1200.0f);
            v2FmOct += (a.v2Fm2Adsr ? eAdsr : shLag) * (a.v2Fm2 * scale);
        }
        float v2Hz = v2Base * ((v2FmOct != 0.0f) ? fastPow2(v2FmOct) : 1.0f);
        if (a.sync && v2Hz < v1Hz) v2Hz = v1Hz;
        vco2.setFreq(v2Hz);

        // Pulse Width + PWM continu (50% .. 6%)
        float pw1Base = 0.50f - a.v1Pw * 0.0044f;
        float pw1Mod  = (a.v1Pwm > 0) ? ((a.v1PwmAdsr ? eAdsr : lfoSin) * (a.v1Pwm * 0.0042f)) : 0.0f;
        curDuty1 = clampf(pw1Base + pw1Mod, 0.05f, 0.95f);

        float pw2Base = 0.50f - a.v2Pw * 0.0044f;
        float pw2Mod  = (a.v2Pwm > 0) ? ((a.v2PwmAdsr ? eAdsr : lfoSin) * (a.v2Pwm * 0.0042f)) : 0.0f;
        curDuty2 = clampf(pw2Base + pw2Mod, 0.05f, 0.95f);

        // VCF Cutoff (KYBD CV ou S/H MIXER Filter FM + S/H-LFO Mod1 + ADSR-AR Mod2)
        float cut = a.cut;
        if (!a.vcfM0ShMix) {
            if (a.kybd > 0) cut = clampf(cut * fastPow2((a.kybd * 0.01f) * fastLog2(baseHzLo * (1.0f / 220.0f))), 16.0f, 16000.0f);
        } else if (a.kybd > 0) {
            float shMixCR = sampleShMixNow(a, c.sh1Amt, c.sh2Amt);
            cut = clampf(cut * fastPow2(shMixCR * (a.kybd * 0.018f)), 16.0f, 16000.0f);
        }
        cut += (a.vcfM2 * 0.01f) * (a.vcfM2Ar ? eAr : eAdsr) * 7200.0f;
        if (a.vcfM1 > 0) cut *= fastPow2(((a.vcfM1Src == 0) ? shLag : lfoSin) * (a.vcfM1 * 0.020f));
        cut = clampf(cut, 25.0f, 16000.0f);

        if (a.vcfRev == 1) vcf12.setCoefs(cut, 0.71f + (a.res * 0.01f) * 10.5f);
        else               vcf24.setCoefs(cut, a.res * 0.01f);
    }

    IRAM_ATTR __attribute__((noinline))
    void renderSubBlock(const OdysseyParams& a, const ArpBlockCoefs& c, float* outL, float* outR, int n, float gain) {
        if (curVca <= 0.0001f) {
            for (int j = 0; j < n; ++j) { outL[j] = 0.0f; outR[j] = 0.0f; }
            return;
        }
        const float savedDt2 = vco2.dt, savedInvDt2 = vco2.invDt;
        const bool  useFm = (c.v2CrossFm > 0.0f);
        const bool  useSync = a.sync, v1Saw = (a.v1Wav == WAVE_SAW), v2Saw = (a.v2Wav == WAVE_SAW);
        const bool  useAux = (c.gAux > 0.0f), auxRing = a.auxRing, nPink = a.noisePink;
        const bool  useHpf = (a.hpf > 24.0f), useDrv = a.drive;
        const uint8_t rev = a.vcfRev;
        const float d1 = curDuty1, d2 = curDuty2, g1 = c.g1, g2 = c.g2, gAux = c.gAux, vca = curVca;

        for (int j = 0; j < n; ++j) {
            if (useFm) {
                float shMix = sampleShMixNow(a, c.sh1Amt, c.sh2Amt);
                float fmMult = clampf(1.0f + shMix * c.v2CrossFm, 0.12f, 3.0f);
                float newDt2 = clampf(savedDt2 * fmMult, 1e-5f, 0.45f);
                vco2.dt    = newDt2;
                vco2.invDt = fastInvApprox(newDt2);
            }
            bool wrap1 = (vco1.phase + vco1.dt) >= 1.0f;
            float s1 = v1Saw ? vco1.renderSawFast() : vco1.renderPulseFast(d1);
            if (useSync && wrap1) vco2.phase = 0.0f;
            float s2 = v2Saw ? vco2.renderSawFast() : vco2.renderPulseFast(d2);

            float aux = 0.0f;
            if (useAux) {
                if (auxRing) {
                    aux = ((vco1.phase < 0.5f) ? 1.0f : -1.0f) * ((vco2.phase < 0.5f) ? 1.0f : -1.0f);
                } else {
                    aux = nPink ? s_noise.pink() : s_noise.white();
                }
            }
            float mix = s1 * g1 + s2 * g2 + aux * gAux;
            float filt;
            if (rev == 1) {
                float lp, bp, hp;
                vcf12.processFast(mix, lp, bp, hp);
                filt = lp;
            } else {
                filt = vcf24.processLPFast((rev == 2) ? fastTanh(mix * 1.35f) : mix);
            }
            if (useHpf) {
                float lp, bp, hp;
                hpf.processFast(filt, lp, bp, hp);
                filt = hp;
            }
            float out = filt * vca;
            if (useDrv) out = fastTanh(out * 1.75f) * 0.62f;
            float v = fastTanh(out * 1.65f) * gain;
            outL[j] = outR[j] = v;
        }
        vco2.dt    = savedDt2;
        vco2.invDt = savedInvDt2;
    }
} s_odyssey;

// --- Synthé 5 : Sequential Circuits Pro-One (CEM3340 + CEM3320 + Matrice 2 bus DIRECT/WHEEL, zéro libm/__divsf3) ---
struct ProOneBlockCoefs {
    float fAtk, fDec, fRel, aAtk, aDec, aRel;
    float glideCR, lfoDtCR;
    float aMult, bMult, bLfHz, bendTuneMult;
    float gA, gB, gN, volGain;
    float mFil, mOscB, mLfo;
};

struct ProOneState {
    PolyBlepOsc oscA, oscB, lfo;
    LadderFilter vcf;
    AdsrEnv fEnv, aEnv;
    float baseHz = 220.0f, targetHz = 220.0f;
    float curVca = 0.0f, curDutyA = 0.5f, curDutyB = 0.5f;
    float curDirBus = 0.0f, curWhBus = 0.0f;
    float aModOscB = 0.0f, filtModOscB = 0.0f;
    bool  gate = false, prevGate = false;

    void noteOn(float hz, bool legato, const ProOneParams& po) {
        bool wasGate = gate;
        targetHz = hz;
        bool doGlide = (po.glide > 2) && (!po.autoGlide || (legato && wasGate));
        if (!doGlide) baseHz = hz;
        if (!legato || !wasGate || po.retrig) {
            fEnv.gateOn(true);
            aEnv.gateOn(true);
        }
        gate = true;
        prevGate = true;
    }

    void noteOff(const ProOneParams& po) {
        gate = false;
        if (!po.drone && !po.repeat) {
            fEnv.gateOff();
            aEnv.gateOff();
        }
    }

    inline bool isActive(const ProOneParams& po) const {
        return aEnv.stage != AdsrEnv::IDLE || po.drone || po.repeat;
    }

    void prepareBlock(const StudioParams& p, ProOneBlockCoefs& c) {
        const ProOneParams& po = p.proone;
        c.fAtk = fastInv(clampf(po.fA, 1.5f, 3000.0f) * (0.001f * CTRL_RATE));
        c.fDec = decayCoefMsCR(po.fD, 3.5f);
        c.fRel = decayCoefMsCR(po.fR, 4.5f);
        c.aAtk = fastInv(clampf(po.aA, 1.5f, 3000.0f) * (0.001f * CTRL_RATE));
        c.aDec = decayCoefMsCR(po.aD, 3.5f);
        c.aRel = decayCoefMsCR(po.aR, 4.5f);
        c.glideCR = (po.glide <= 2) ? 1.0f : (1.0f - decayCoefMsCR(po.glide, 3.0f));
        c.lfoDtCR = clampf(clampf(po.lfoRate, 0.1f, 25.0f) * INV_CR, 0.0f, 0.45f);

        float octA = static_cast<float>(static_cast<int>(po.aOct) - 1);
        float octB = static_cast<float>(static_cast<int>(po.bOct) - 1);
        float tuneMult = fastPow2(static_cast<float>(po.tune) * (1.0f / 1200.0f));
        c.bendTuneMult = ((p.pitchBend != 0.0f) ? fastPow2(p.pitchBend * (2.0f / 12.0f)) : 1.0f) * tuneMult;
        c.aMult    = fastPow2(octA + static_cast<float>(po.aFreq) * (1.0f / 1200.0f));
        c.bMult    = fastPow2(octB + static_cast<float>(po.bFreq) * (1.0f / 1200.0f));
        c.bLfHz    = clampf(2.5f * fastPow2((static_cast<float>(po.bOct) - 1.0f) + static_cast<float>(po.bFreq) * (1.0f / 600.0f)), 0.15f, 32.0f);

        float sum = (po.mixA + po.mixB + po.mixNoise) * 0.01f;
        float norm = 0.68f * fastInv(maxf(0.85f, fastSqrt(sum)));
        c.gA = po.mixA * 0.01f * norm;
        c.gB = po.mixB * 0.01f * norm;
        c.gN = po.mixNoise * 0.01f * norm * 0.55f;
        c.volGain = (po.vol * 0.01f) * 0.48f;

        c.mFil  = po.mFilAmt  * 0.01f;
        c.mOscB = po.mOscBAmt * 0.01f;
        c.mLfo  = po.mLfoAmt  * 0.01f;
    }

    inline void updateCR(const StudioParams& p, const ProOneBlockCoefs& c) {
        const ProOneParams& po = p.proone;
        if (!isActive(po)) { curVca = 0.0f; return; }

        // LFO cumulable (Saw + Tri + Square) + Mode REPEAT (LFO retrig enveloppes)
        float prevLfo = lfo.phase;
        lfo.phase += c.lfoDtCR;
        bool lfoRise = false;
        if (lfo.phase >= 1.0f) { lfo.phase -= 1.0f; lfoRise = true; }
        bool lfoFall = (prevLfo < 0.5f && lfo.phase >= 0.5f);

        if (po.repeat && !po.drone) {
            if (lfoRise) { fEnv.gateOn(true); aEnv.gateOn(true); }
            if (lfoFall && !gate) { fEnv.gateOff(); aEnv.gateOff(); }
        }
        if (po.drone && aEnv.stage == AdsrEnv::IDLE) {
            fEnv.gateOn(false);
            aEnv.gateOn(false);
        }
        // Coupure propre si DRONE/REPEAT viennent d'être désactivés sans touche tenue
        if (!gate && !po.drone && !po.repeat && aEnv.stage != AdsrEnv::IDLE && aEnv.stage != AdsrEnv::RELEASE) {
            fEnv.gateOff();
            aEnv.gateOff();
        }

        float lfoSig = 0.0f;
        int lfoCnt = 0;
        if (po.lfoSaw) { lfoSig += (2.0f * lfo.phase - 1.0f); ++lfoCnt; }
        if (po.lfoTri) { float t = (lfo.phase < 0.5f) ? (4.0f * lfo.phase - 1.0f) : (3.0f - 4.0f * lfo.phase); lfoSig += t; ++lfoCnt; }
        if (po.lfoSqr) { lfoSig += (lfo.phase < 0.5f ? 1.0f : -1.0f); ++lfoCnt; }
        if (lfoCnt > 1) lfoSig *= (lfoCnt == 2) ? 0.5f : 0.33333334f;

        float eF = fEnv.stepCR(c.fAtk, c.fDec, po.fS * 0.01f, c.fRel);
        float eA = po.drone ? maxf(0.85f, aEnv.stepCR(c.aAtk, c.aDec, po.aS * 0.01f, c.aRel))
                            : aEnv.stepCR(c.aAtk, c.aDec, po.aS * 0.01f, c.aRel);
        curVca = eA * c.volGain;
        if (curVca <= 0.0001f) return;

        baseHz += (targetHz - baseHz) * c.glideCR;

        // Matrice de Modulation 2 bus (DIRECT + WHEEL * modWheel)
        float wh = clampf(p.modWheel, 0.0f, 1.0f);
        float dirBus = 0.0f, whBus = 0.0f;
        if (!po.mFilWh) dirBus += eF * c.mFil; else whBus += eF * c.mFil;
        if (!po.mLfoWh) dirBus += lfoSig * c.mLfo; else whBus += lfoSig * c.mLfo;
        // Contribution LF d'Osc B dans les bus (si Osc B est en audio-rate, Poly-Mod géré dans stepAudio !)
        float oscBScale = c.mOscB * (po.mOscBWh ? wh : 1.0f);
        if (po.bLoFreq) {
            float bLfSig = (oscB.phase < 0.5f) ? (4.0f * oscB.phase - 1.0f) : (3.0f - 4.0f * oscB.phase);
            if (!po.mOscBWh) dirBus += bLfSig * c.mOscB; else whBus += bLfSig * c.mOscB;
            aModOscB = 0.0f;
            filtModOscB = 0.0f;
        } else {
            bool destA = (po.dAFreq == (po.mOscBWh ? 2 : 1));
            bool destF = (po.dFilt  == (po.mOscBWh ? 2 : 1));
            aModOscB    = destA ? (oscBScale * 1.45f) : 0.0f;
            filtModOscB = destF ? (oscBScale * 0.45f) : 0.0f;
        }
        whBus *= wh;
        curDirBus = dirBus;
        curWhBus  = whBus;

        auto destVal = [&](uint8_t d) -> float {
            return (d == 1) ? dirBus : ((d == 2) ? whBus : 0.0f);
        };

        float bend = c.bendTuneMult;
        float aMod = destVal(po.dAFreq);
        float bMod = destVal(po.dBFreq);
        float aOctMod = aMod * (po.sync ? 2.5f : 1.0f);
        float aHz = baseHz * c.aMult * bend * ((aOctMod != 0.0f) ? fastPow2(aOctMod) : 1.0f);
        float bHz = (po.bLoFreq ? c.bLfHz : ((po.bKybd ? baseHz : 110.0f) * c.bMult * bend))
                  * ((bMod != 0.0f) ? fastPow2(bMod) : 1.0f);
        oscA.setFreq(aHz);
        oscB.setFreq(bHz);

        curDutyA = clampf(0.50f - po.aPw * 0.0044f + destVal(po.dAPw) * 0.42f, 0.05f, 0.95f);
        curDutyB = clampf(0.50f - po.bPw * 0.0044f + destVal(po.dBPw) * 0.42f, 0.05f, 0.95f);

        // Filtre CEM3320 24 dB/oct : Cutoff + Kybd + Filter ADSR + Matrice FILTER
        float cut = po.cut;
        if (po.kybd > 0) cut *= fastPow2((po.kybd * 0.01f) * fastLog2(baseHz * (1.0f / 220.0f)));
        cut += (po.envAmt * 0.01f) * eF * 9200.0f;
        float fMod = destVal(po.dFilt);
        if (fMod != 0.0f) cut *= fastPow2(fMod * 2.5f);
        cut = clampf(cut, 28.0f, 15500.0f);
        vcf.setCoefs(cut, po.res * 0.01f);
    }

    IRAM_ATTR __attribute__((noinline))
    void renderSubBlock(const ProOneParams& po, const ProOneBlockCoefs& c, float* outL, float* outR, int n, float gain) {
        if (curVca <= 0.0001f) {
            for (int j = 0; j < n; ++j) { outL[j] = 0.0f; outR[j] = 0.0f; }
            return;
        }
        const float savedDtA = oscA.dt, savedInvDtA = oscA.invDt;
        const float dtB = oscB.dt, invDtB = oscB.invDt;
        const float dA = curDutyA, dB = curDutyB;
        const float dcA = 2.0f * dA - 1.0f, dcB = 2.0f * dB - 1.0f;
        const float gA = c.gA, gB = c.gB, gN = c.gN;
        const float modA = aModOscB, modF = filtModOscB;
        const bool  bSaw = po.bSaw, bTri = po.bTri, bPls = po.bPulse;
        const bool  aSaw = po.aSaw, aPls = po.aPulse, doSync = po.sync;
        const int   cntB = (bSaw ? 1 : 0) + (bTri ? 1 : 0) + (bPls ? 1 : 0);
        const float normB = (cntB == 3) ? 0.48f : ((cntB == 2) ? 0.65f : 1.0f);
        const float normA = (aSaw && aPls) ? 0.65f : 1.0f;
        const float vcaScale = curVca * 1.65f;
        float phA = oscA.phase, phB = oscB.phase;
        float s0 = vcf.s[0], s1 = vcf.s[1], s2 = vcf.s[2], s3 = vcf.s[3];
        const float baseG = vcf.g, lk = vcf.k;

        for (int j = 0; j < n; ++j) {
            bool wrapB = (phB + dtB) >= 1.0f;
            float blepB = (bSaw || bPls) ? PolyBlepOsc::polyBlepFast(phB, dtB, invDtB) : 0.0f;
            float sB = 0.0f;
            if (bSaw) sB += (2.0f * phB - 1.0f) - blepB;
            if (bTri) sB += (phB < 0.5f) ? (4.0f * phB - 1.0f) : (3.0f - 4.0f * phB);
            if (bPls) {
                float p = (phB < dB) ? 1.0f : -1.0f;
                p += blepB;
                float t2 = phB - dB; if (t2 < 0.0f) t2 += 1.0f;
                p -= PolyBlepOsc::polyBlepFast(t2, dtB, invDtB);
                sB += p - dcB;
            }
            phB += dtB; if (phB >= 1.0f) phB -= 1.0f;
            sB *= normB;

            float dtA = savedDtA, invDtA = savedInvDtA;
            if (modA != 0.0f) {
                float fmMult = clampf(1.0f + sB * modA, 0.12f, 3.0f);
                dtA    = clampf(savedDtA * fmMult, 1e-5f, 0.45f);
                invDtA = fastInvApprox(dtA);
            }
            if (doSync && wrapB) phA = 0.0f;

            float blepA = (aSaw || aPls) ? PolyBlepOsc::polyBlepFast(phA, dtA, invDtA) : 0.0f;
            float sA = 0.0f;
            if (aSaw) sA += (2.0f * phA - 1.0f) - blepA;
            if (aPls) {
                float p = (phA < dA) ? 1.0f : -1.0f;
                p += blepA;
                float t2 = phA - dA; if (t2 < 0.0f) t2 += 1.0f;
                p -= PolyBlepOsc::polyBlepFast(t2, dtA, invDtA);
                sA += p - dcA;
            }
            phA += dtA; if (phA >= 1.0f) phA -= 1.0f;
            sA *= normA;

            float mix = sA * gA + sB * gB + ((gN > 0.0f) ? (s_noise.white() * gN) : 0.0f);
            float lg = (modF != 0.0f) ? clampf(baseG * (1.0f + sB * modF * 1.15f), 0.003f, 0.68f) : baseG;
            float u = fastTanh(fastTanh(mix * 1.25f) - lk * s3);
            s0 += lg * (u  - s0);
            s1 += lg * (s0 - s1);
            s2 += lg * (s1 - s2);
            s3 += lg * (s2 - s3);
            float v = fastTanh(s3 * vcaScale) * gain;
            outL[j] = outR[j] = v;
        }
        oscA.phase = phA; oscB.phase = phB;
        vcf.s[0] = s0; vcf.s[1] = s1; vcf.s[2] = s2; vcf.s[3] = s3;
    }
} s_proone;

// --- TB-303 Acid Bass Line (Control Rate 5.5 kHz + Audio Rate 44.1 kHz) ---
struct Tb303State {
    PolyBlepOsc osc;
    LadderFilter ladder;
    float freq = 65.41f, targetFreq = 65.41f;
    float vcaEnv = 0.0f, filtEnv = 0.0f, accentBoost = 0.0f, accCap = 0.0f;
    int   gateTicks = 0; // En ticks CR (1 tick = 8 éch.)
    bool  prevSlide = false, sliding = false;

    void silence() { gateTicks = 0; prevSlide = false; sliding = false; vcaEnv = 0.0f; accCap = 0.0f; }
    inline bool isActive() const { return vcaEnv > 0.0f || gateTicks > 0; }

    void triggerStep(const TbStep& st, int stepSamples, const TbParams& tb) {
        if (st.note == 0) { gateTicks = 0; prevSlide = false; sliding = false; accCap *= 0.45f; return; }
        int trOff = tb.transposeOn ? tb.transposeSt : 0;
        float midi = 36.0f + static_cast<float>(st.note - 1) + static_cast<float>(st.oct) * 12.0f
                   + static_cast<float>(tb.tune + trOff);
        float hz = midiToFreq(midi);
        targetFreq = hz;
        if (!prevSlide) { freq = hz; filtEnv = 1.0f; }
        sliding = prevSlide;
        accCap = st.acc ? minf(1.35f, accCap * 0.55f + 0.85f) : (accCap * 0.45f);
        accentBoost = st.acc ? ((tb.accent * 0.01f) * accCap) : 0.0f;
        int gateSamp = st.slide ? ((stepSamples * 115) >> 7) : ((stepSamples * 70) >> 7);
        gateTicks = max(1, gateSamp / CTRL_DIV);
        prevSlide = (st.slide != 0);
    }

    inline void updateCR(const TbParams& tb, float fCoefNormCR, float fCoefAccCR) {
        if (!isActive()) return;
        if (gateTicks > 0) {
            --gateTicks;
            float amp = minf(0.75f, 0.44f + accentBoost * 0.24f);
            vcaEnv += (amp - vcaEnv) * 0.17f;
        } else {
            vcaEnv *= 0.980f;
            if (vcaEnv < 0.0004f) { vcaEnv = 0.0f; return; }
        }
        if (sliding) freq += (targetFreq - freq) * 0.018f; // Vrai slide 303 (~60 ms)
        else freq = targetFreq;
        osc.setFreq(freq);

        filtEnv *= (accentBoost > 0.01f) ? fCoefAccCR : fCoefNormCR;
        if (filtEnv < 1e-5f) filtEnv = 0.0f;
        float cutHz = clampf(tb.cutoff + (tb.envMod * 0.01f) * (4200.0f + accentBoost * 4600.0f) * filtEnv, 70.0f, 14500.0f);
        float reso01 = clampf((tb.reso * 0.01f) * (0.92f + accentBoost * 0.08f), 0.0f, 0.96f);
        ladder.setCoefs(cutHz, reso01);
    }

    IRAM_ATTR __attribute__((noinline))
    void renderSubBlock(const TbParams& tb, float* out, int n, float gain) {
        if (vcaEnv <= 0.0f) {
            for (int j = 0; j < n; ++j) out[j] = 0.0f;
            return;
        }
        const bool isSq = tb.square;
        const float amp = vcaEnv * gain;
        float s0 = ladder.s[0], s1 = ladder.s[1], s2 = ladder.s[2], s3 = ladder.s[3];
        const float lg = ladder.g, lk = ladder.k;
        for (int j = 0; j < n; ++j) {
            float raw = isSq ? osc.renderPulseFast(0.42f) : osc.renderSawFast();
            float u = fastTanh(raw - lk * s3);
            s0 += lg * (u  - s0);
            s1 += lg * (s0 - s1);
            s2 += lg * (s1 - s2);
            s3 += lg * (s2 - s3);
            out[j] = s3 * amp;
        }
        ladder.s[0] = s0; ladder.s[1] = s1; ladder.s[2] = s2; ladder.s[3] = s3;
    }
} s_tb;

// --- TR-808 / TR-909 Rhythm Composer (Filtre SVF précalculé 1× dans trig() -> 10 cycles/sample !) ---
struct DrumVoice {
    bool    active = false, is909 = false, alt = false;
    uint8_t type = 0;
    int     sampLeft = 0, sampAge = 0;
    float   env = 0.0f, envCoef = 0.999f;
    float   pitchEnv = 0.0f, pitchCoef = 0.999f;
    float   fStart = 120.0f, fEnd = 45.0f;
    float   dtEnd = 0.001f, dtSpan = 0.002f;
    float   amp = 0.0f, decay = 0.5f, extra = 0.55f;
    float   phase1 = 0.0f, phase2 = 0.0f, phase3 = 0.0f;
    float   dt1 = 0.01f, dt2 = 0.01f, dt3 = 0.01f;
    SvfFilter filt;

    void choke() {
        if (!active) return;
        if (sampLeft > 260) sampLeft = 260;
        envCoef = 0.96f;
    }

    void trig(TrInstrument inst, const TrTrack& tr, bool model909, uint8_t accPct, bool isAcc) {
        float accMult = isAcc ? (1.0f + (accPct * 0.01f) * 0.72f) : 0.85f;
        amp = (tr.level * 0.01f) * 1.15f * accMult;
        if (amp <= 0.005f) return;
        active = true; is909 = model909; alt = (!model909) && tr.alt;
        type = static_cast<uint8_t>(inst);
        float tone = tr.tone * 0.01f;
        decay = tr.decay * 0.01f;
        extra = tr.extra * 0.01f;
        phase1 = phase2 = phase3 = 0.0f;
        sampAge = 0;
        env = 1.0f; pitchEnv = 1.0f;
        filt.reset();

        float dur = 0.15f;
        switch (inst) {
            case TR_BD:
                dur = is909 ? (0.14f + decay * 0.42f) : (0.18f + decay * 0.68f);
                fStart = is909 ? (200.0f + tone * 140.0f + extra * 110.0f) : (122.0f + tone * 55.0f);
                fEnd   = is909 ? (44.0f + tone * 32.0f)   : (42.0f + tone * 18.0f);
                pitchCoef = decayCoefMsSR(is909 ? 50.0f : 85.0f, 4.0f);
                if (is909) filt.setCoefs(1800.0f + extra * 1800.0f, 1.4f);
                break;
            case TR_SD:
                dur = is909 ? (0.08f + extra * 0.28f) : (0.10f + decay * 0.22f);
                dt1 = ((is909 ? 195.0f : 172.0f) + (tone - 0.5f) * 85.0f) * INV_SR;
                dt2 = ((is909 ? 323.0f : 345.0f) + (tone - 0.5f) * 125.0f) * INV_SR;
                pitchCoef = decayCoefMsSR(42.0f, 1.0f);
                filt.setCoefs(is909 ? (1200.0f + extra * 2200.0f) : 1450.0f, 0.9f);
                break;
            case TR_LT: case TR_MT: case TR_HT:
                if (alt) {
                    // Calibré FFT TR-808 Congas : LC 194 Hz, MC 258 Hz, HC 388 Hz
                    dur = ((inst == TR_LT) ? 0.16f : 0.10f) + decay * 0.18f;
                    fStart = ((inst == TR_LT) ? 194.0f : ((inst == TR_MT) ? 258.0f : 388.0f)) * (0.78f + tone * 0.44f);
                    pitchCoef = decayCoefMsSR(38.0f, 1.0f);
                } else {
                    // Calibré FFT : 808 Toms = 86 / 129 / 172 Hz | 909 Toms = 129 / 151 / 194 Hz
                    dur = ((inst == TR_LT) ? 0.18f : 0.11f) + decay * 0.24f;
                    float base = (inst == TR_LT) ? (is909 ? 129.0f : 86.0f)
                               : ((inst == TR_MT) ? (is909 ? 151.0f : 129.0f) : (is909 ? 194.0f : 172.0f));
                    fStart = base * (0.76f + tone * 0.48f);
                    pitchCoef = decayCoefMsSR(55.0f, 1.0f);
                }
                break;
            case TR_RS:
                if (alt && !is909) {
                    // Calibré FFT TR-808 Claves : 2412 Hz boisé sec
                    dur = 0.048f + decay * 0.036f;
                    dt1 = (2412.0f * (0.88f + tone * 0.24f)) * INV_SR;
                } else if (is909) {
                    // Calibré A/B TR-909 Rim Shot (RIM127.WAV) : 215 Hz + 452 Hz, T-20dB 29 ms
                    dur = 0.032f + decay * 0.020f;
                    dt1 = 215.0f * INV_SR;
                    dt2 = 452.0f * INV_SR;
                    filt.setCoefs(2400.0f, 0.8f);
                } else {
                    // Calibré exact sur RS.WAV : 474 Hz (0 dB) + 1723 Hz (-6 dB), decay 14..26 ms
                    dur = 0.014f + decay * 0.014f;
                    dt1 = (474.0f * (0.85f + tone * 0.30f)) * INV_SR;
                    dt2 = (1723.0f * (0.85f + tone * 0.30f)) * INV_SR;
                    filt.setCoefs(3200.0f, 0.8f);
                }
                break;
            case TR_CP:
                if (alt) {
                    // Calibré FFT TR-808 Maracas : Cent 11.3 kHz, T-20dB 29 ms
                    dur = 0.036f + decay * 0.042f;
                    filt.setCoefs(7800.0f + tone * 2400.0f, 1.3f);
                } else {
                    dur = (is909 ? 0.075f : 0.11f) + decay * 0.18f;
                    filt.setCoefs(is909 ? 1180.0f : 1280.0f, 1.7f);
                }
                break;
            case TR_CB:
                if (is909) {
                    // Calibré FFT TR-909 Ride : cloche métallique 5.1 kHz / 11.8 kHz, decay ~480 ms
                    dur = 0.42f + decay * 0.78f;
                    dt1 = (315.0f + tone * 70.0f) * INV_SR;
                    dt2 = (512.0f + tone * 110.0f) * INV_SR;
                    dt3 = (812.0f + tone * 140.0f) * INV_SR;
                    filt.setCoefs(5200.0f + tone * 1800.0f, 2.0f);
                } else {
                    // Calibré FFT TR-808 Cowbell : exactement 560 Hz + 818 Hz, T-20dB 79 ms
                    dur = 0.085f + decay * 0.28f;
                    dt1 = (560.0f * (0.88f + tone * 0.24f)) * INV_SR;
                    dt2 = (818.0f * (0.88f + tone * 0.24f)) * INV_SR;
                    filt.setCoefs(880.0f, 2.1f);
                }
                break;
            case TR_CY: case TR_OH: case TR_CH:
                dur = (inst == TR_CY) ? ((is909 ? 0.52f : 0.42f) + decay * 1.05f)
                    : ((inst == TR_OH) ? (0.16f + decay * 0.38f) : (0.045f + decay * 0.075f));
                dt1 = (315.0f + tone * 60.0f) * INV_SR;
                dt2 = (468.0f + tone * 90.0f) * INV_SR;
                dt3 = (742.0f + tone * 130.0f) * INV_SR;
                filt.setCoefs((inst == TR_CY) ? (4800.0f + tone * 1800.0f) : ((is909 ? 7400.0f : 6700.0f) + (tone - 0.5f) * 1800.0f), 1.6f);
                break;
            default: break;
        }
        sampLeft = static_cast<int>(dur * SAMPLE_RATE);
        envCoef  = decayCoefMsSR(dur * 1000.0f, 5.5f);
        if (inst == TR_BD) {
            dtEnd  = fEnd * INV_SR;
            dtSpan = (fStart - fEnd) * INV_SR;
        } else if (inst == TR_LT || inst == TR_MT || inst == TR_HT) {
            dtEnd  = fStart * (alt ? 0.86f : 0.65f) * INV_SR;
            dtSpan = fStart * (alt ? 0.34f : 0.65f) * INV_SR;
        }
    }

    // Rendu par sous-bloc de 16 éch. en IRAM : switch(type) HORS boucle -> zéro branchement par sample + 0 cache miss Flash !
    IRAM_ATTR __attribute__((noinline))
    void renderSubBlock(float* accum, int n) {
        if (!active) return;
        int count = (sampLeft < n) ? sampLeft : n;
        if (count <= 0 || env < 0.0005f) { active = false; return; }

        float e = env, pe = pitchEnv;
        const float ec = envCoef, pc = pitchCoef, g = amp;
        int age = sampAge;

        switch (type) {
            case TR_BD: {
                float p1 = phase1;
                const float dE = dtEnd, dS = dtSpan;
                const bool m909 = is909;
                const float ex = extra;
                const float satG = (ex > 0.30f) ? (1.0f + (ex - 0.30f) * 0.85f) : 1.0f;
                for (int j = 0; j < count; ++j) {
                    p1 += dE + dS * pe; if (p1 >= 1.0f) p1 -= 1.0f;
                    float out = fastSin01Wrapped(p1) * e * 0.95f;
                    if (m909) {
                        if (age < 794 && ex > 0.01f) {
                            float lp, bp, hp;
                            filt.processFast(s_noise.white(), lp, bp, hp);
                            out += bp * pe * (ex * 0.72f);
                        }
                        if (ex > 0.30f) out = fastTanh(out * satG);
                    }
                    accum[j] += out * g;
                    e *= ec; pe *= pc; ++age;
                }
                phase1 = p1;
                break;
            }
            case TR_SD: {
                float p1 = phase1, p2 = phase2;
                const float d1 = dt1, d2 = dt2;
                const float b2g = is909 ? 0.44f : 0.34f;
                const float snapG = is909 ? (decay * 1.15f) : (0.35f + decay * 0.60f);
                for (int j = 0; j < count; ++j) {
                    p1 += d1; if (p1 >= 1.0f) p1 -= 1.0f;
                    p2 += d2; if (p2 >= 1.0f) p2 -= 1.0f;
                    float body = fastSin01Wrapped(p1) * 0.60f + fastSin01Wrapped(p2) * b2g;
                    float lp, bp, hp;
                    filt.processFast(s_noise.white(), lp, bp, hp);
                    accum[j] += (body * pe + hp * e * snapG) * g;
                    e *= ec; pe *= pc; ++age;
                }
                phase1 = p1; phase2 = p2;
                break;
            }
            case TR_LT: case TR_MT: case TR_HT: {
                float p1 = phase1;
                const float dE = dtEnd, dS = dtSpan;
                const float tg = (alt ? 0.85f : 0.78f) * g;
                for (int j = 0; j < count; ++j) {
                    p1 += dE + dS * pe; if (p1 >= 1.0f) p1 -= 1.0f;
                    accum[j] += fastSin01Wrapped(p1) * e * tg;
                    e *= ec; pe *= pc; ++age;
                }
                phase1 = p1;
                break;
            }
            case TR_RS: {
                float p1 = phase1, p2 = phase2;
                const float d1 = dt1, d2 = dt2;
                if (alt) {
                    const float tg = 0.92f * g;
                    for (int j = 0; j < count; ++j) {
                        p1 += d1; if (p1 >= 1.0f) p1 -= 1.0f;
                        accum[j] += fastSin01Wrapped(p1) * e * tg;
                        e *= ec; ++age;
                    }
                } else {
                    const float tg = 1.35f * g;
                    for (int j = 0; j < count; ++j) {
                        p1 += d1; if (p1 >= 1.0f) p1 -= 1.0f;
                        p2 += d2; if (p2 >= 1.0f) p2 -= 1.0f;
                        float raw = fastTanh((fastSin01Wrapped(p1) + fastSin01Wrapped(p2) * 0.50f) * 1.6f);
                        float lp, bp, hp;
                        filt.processFast(raw, lp, bp, hp);
                        accum[j] += lp * e * tg;
                        e *= ec; ++age;
                    }
                }
                phase1 = p1; phase2 = p2;
                break;
            }
            case TR_CP: {
                if (alt) {
                    const float tg = 1.95f * g;
                    for (int j = 0; j < count; ++j) {
                        float lp, bp, hp;
                        filt.processFast(s_noise.white(), lp, bp, hp);
                        float atk = (age < 260) ? (age * (1.0f / 260.0f)) : 1.0f;
                        accum[j] += hp * e * atk * tg;
                        e *= ec; ++age;
                    }
                } else {
                    const float tg = 1.65f * g;
                    for (int j = 0; j < count; ++j) {
                        float lp, bp, hp;
                        filt.processFast(s_noise.white(), lp, bp, hp);
                        float burst = (age < 1400) ? (((age & 511) < 180) ? 1.0f : 0.25f) : e;
                        accum[j] += bp * burst * tg;
                        e *= ec; ++age;
                    }
                }
                break;
            }
            case TR_CB: {
                float p1 = phase1, p2 = phase2, p3 = phase3;
                const float d1 = dt1, d2 = dt2, d3 = dt3;
                if (is909) {
                    const float tg = 0.92f * g;
                    for (int j = 0; j < count; ++j) {
                        p1 += d1; if (p1 >= 1.0f) p1 -= 1.0f;
                        p2 += d2; if (p2 >= 1.0f) p2 -= 1.0f;
                        p3 += d3; if (p3 >= 1.0f) p3 -= 1.0f;
                        float metal = ((p1 < 0.5f) ? 0.33f : -0.33f) + ((p2 < 0.5f) ? 0.33f : -0.33f) + ((p3 < 0.5f) ? 0.33f : -0.33f);
                        float lp, bp, hp;
                        filt.processFast(metal * 0.60f + s_noise.white() * 0.40f, lp, bp, hp);
                        accum[j] += (hp * 0.70f + bp * 0.45f) * e * tg;
                        e *= ec; ++age;
                    }
                } else {
                    const float tg = 0.85f * g;
                    for (int j = 0; j < count; ++j) {
                        p1 += d1; if (p1 >= 1.0f) p1 -= 1.0f;
                        p2 += d2; if (p2 >= 1.0f) p2 -= 1.0f;
                        float sq = ((p1 < 0.5f) ? 0.5f : -0.5f) + ((p2 < 0.5f) ? 0.5f : -0.5f);
                        float lp, bp, hp;
                        filt.processFast(sq, lp, bp, hp);
                        accum[j] += bp * e * tg;
                        e *= ec; ++age;
                    }
                }
                phase1 = p1; phase2 = p2; phase3 = p3;
                break;
            }
            default: { // TR_CY, TR_OH, TR_CH
                float p1 = phase1, p2 = phase2, p3 = phase3;
                const float d1 = dt1, d2 = dt2, d3 = dt3;
                const float tg = ((type == TR_CY) ? 0.72f : 0.92f) * g;
                for (int j = 0; j < count; ++j) {
                    p1 += d1; if (p1 >= 1.0f) p1 -= 1.0f;
                    p2 += d2; if (p2 >= 1.0f) p2 -= 1.0f;
                    p3 += d3; if (p3 >= 1.0f) p3 -= 1.0f;
                    float metal = ((p1 < 0.5f) ? 0.33f : -0.33f) + ((p2 < 0.5f) ? 0.33f : -0.33f) + ((p3 < 0.5f) ? 0.33f : -0.33f);
                    float lp, bp, hp;
                    filt.processFast(metal * 0.55f + s_noise.white() * 0.45f, lp, bp, hp);
                    accum[j] += hp * e * tg;
                    e *= ec; ++age;
                }
                phase1 = p1; phase2 = p2; phase3 = p3;
                break;
            }
        }
        sampLeft -= count;
        sampAge   = age;
        env       = e;
        pitchEnv  = pe;
        if (sampLeft <= 0 || env < 0.0005f) active = false;
    }
};
static DrumVoice s_drums[TR_NUM_TRACKS];

// --- État Clavier & Arpégiateur Universel ---
static uint32_t s_heldMask = 0;
static int8_t   s_lastKey  = 3;
static bool     s_arpActive = false;
static uint8_t  s_arpRoot = 3, s_arpPos = 0, s_arpSubLeft = 0;
static int      s_arpGateSamples = 0, s_stepSampleCounter = 0;
static int      s_arpSubRemain = 0, s_arpSubInterval = 0;
static uint8_t  s_seqStep = 0;
static uint32_t s_rngState = 0xCAFEBABEu;

static const int8_t ARP_CHORD_NOTES[12][6] = {
    {0, 12, -1, -1, -1, -1}, {0, 7, 12, -1, -1, -1},  {0, 4, 7, -1, -1, -1},
    {0, 3, 7, -1, -1, -1},   {0, 4, 7, 11, -1, -1},   {0, 3, 7, 10, -1, -1},
    {0, 4, 7, 10, -1, -1},   {0, 2, 7, -1, -1, -1},   {0, 5, 7, -1, -1, -1},
    {0, 3, 7, 10, 14, -1},   {0, 3, 6, 9, -1, -1},    {0, 1, 7, 8, 12, -1}
};

static int buildArpSequence(const ArpModParams& a, int8_t* outSeq, int maxLen) {
    uint8_t cIdx = (a.chord < 12) ? a.chord : 3;
    int8_t base[6]; int bLen = 0;
    for (int i = 0; i < 6 && ARP_CHORD_NOTES[cIdx][i] >= 0; ++i) base[bLen++] = ARP_CHORD_NOTES[cIdx][i];
    if (bLen == 0) { outSeq[0] = 0; return 1; }

    int steps = a.inv % bLen;
    for (int r = 0; r < steps; ++r) {
        for (int i = 0; i < bLen - 1; ++i)
            for (int j = i + 1; j < bLen; ++j)
                if (base[j] < base[i]) { int8_t t = base[i]; base[i] = base[j]; base[j] = t; }
        base[0] += 12;
    }
    for (int i = 0; i < bLen - 1; ++i)
        for (int j = i + 1; j < bLen; ++j)
            if (base[j] < base[i]) { int8_t t = base[i]; base[i] = base[j]; base[j] = t; }

    bool has0 = false, has12 = false;
    for (int i = 0; i < bLen; ++i) { if (base[i] == 0) has0 = true; if (base[i] == 12) has12 = true; }
    if (!has0 && has12) for (int i = 0; i < bLen; ++i) base[i] -= 12;

    int8_t notes[24]; int nLen = 0;
    uint8_t octs = (a.octs >= 1 && a.octs <= 3) ? a.octs : 2;
    for (int o = 0; o < octs; ++o) {
        for (int i = 0; i < bLen; ++i) {
            int8_t v = static_cast<int8_t>(base[i] + o * 12);
            bool dup = false;
            for (int k = 0; k < nLen; ++k) if (notes[k] == v) { dup = true; break; }
            if (!dup && nLen < 24) notes[nLen++] = v;
        }
    }
    for (int i = 0; i < nLen - 1; ++i)
        for (int j = i + 1; j < nLen; ++j)
            if (notes[j] < notes[i]) { int8_t t = notes[i]; notes[i] = notes[j]; notes[j] = t; }

    int outLen = 0;
    if (a.dir == 1) {
        for (int i = nLen - 1; i >= 0 && outLen < maxLen; --i) outSeq[outLen++] = notes[i];
    } else if (a.dir == 2) {
        for (int i = 0; i < nLen && outLen < maxLen; ++i) outSeq[outLen++] = notes[i];
        for (int i = nLen - 2; i >= 1 && outLen < maxLen; --i) outSeq[outLen++] = notes[i];
    } else if (a.dir == 3) {
        for (int i = 0; i < nLen && outLen < maxLen; ++i) outSeq[outLen++] = notes[i];
        for (int i = nLen - 1; i >= 0 && outLen < maxLen; --i) outSeq[outLen++] = notes[i];
    } else {
        for (int i = 0; i < nLen && outLen < maxLen; ++i) outSeq[outLen++] = notes[i];
    }
    return (outLen > 0) ? outLen : 1;
}

static void triggerActiveSynthNote(int keyIdx, bool legato, const StudioParams& p) {
    float hz = keyIdxToFreq(keyIdx, p.octave, 0.0f);
    switch (p.engine) {
        case ENGINE_STYLO:   s_stylo.noteOn(hz, legato); break;
        case ENGINE_MOOG:    s_moog.noteOn(hz, legato); break;
        case ENGINE_JUNO:    s_juno.noteOn(static_cast<uint8_t>(keyIdx), hz, p.juno); break;
        case ENGINE_ODYSSEY: {
            float loHz = hz, hiHz = hz;
            if (p.odyssey.duo && s_heldMask != 0) {
                int lo = 19, hi = 0;
                for (int i = 0; i < 20; ++i) {
                    if (s_heldMask & (1u << i)) {
                        if (i < lo) lo = i;
                        if (i > hi) hi = i;
                    }
                }
                if (lo <= hi) {
                    loHz = keyIdxToFreq(lo, p.octave, 0.0f);
                    hiHz = keyIdxToFreq(hi, p.octave, 0.0f);
                }
            }
            s_odyssey.noteOn(loHz, hiHz, legato, p.odyssey);
            break;
        }
        case ENGINE_PROONE:
            s_proone.noteOn(hz, legato, p.proone);
            break;
    }
}

static void releaseActiveSynthAll(const StudioParams& p) {
    s_stylo.noteOff(); s_moog.noteOff(); s_juno.allOff(); s_odyssey.noteOff(p.odyssey); s_proone.noteOff(p.proone);
}

static int8_t   s_arpSeqCache[48];
static int      s_arpSeqLen = 1;
static uint32_t s_arpSeqKey = 0xFFFFFFFFu;
static int8_t   s_lastArpKey = -1;

static void fireArpStep(const StudioParams& p, int gateSamples) {
    if (!p.arpMod.on || !s_arpActive) return;
    uint32_t key = (static_cast<uint32_t>(p.arpMod.chord) << 24)
                 | (static_cast<uint32_t>(p.arpMod.inv) << 16)
                 | (static_cast<uint32_t>(p.arpMod.octs) << 8)
                 | static_cast<uint32_t>(p.arpMod.dir);
    if (key != s_arpSeqKey) {
        s_arpSeqKey = key;
        s_arpSeqLen = buildArpSequence(p.arpMod, s_arpSeqCache, 48);
    }
    int8_t off = 0;
    if (p.arpMod.dir == 4) {
        s_rngState ^= s_rngState << 13; s_rngState ^= s_rngState >> 17; s_rngState ^= s_rngState << 5;
        off = s_arpSeqCache[s_rngState % static_cast<uint32_t>(s_arpSeqLen)];
    } else {
        off = s_arpSeqCache[s_arpPos % s_arpSeqLen];
        s_arpPos = static_cast<uint8_t>((s_arpPos + 1) % s_arpSeqLen);
    }
    bool isLegato = (p.arpMod.gate >= 100);
    int nextKey = static_cast<int>(s_arpRoot) + off;
    if (!isLegato) {
        releaseActiveSynthAll(p);
    } else if (p.engine == ENGINE_JUNO && p.juno.keyMode != JUNO_UNISON && s_lastArpKey >= 0 && s_lastArpKey != nextKey) {
        s_juno.noteOff(static_cast<uint8_t>(s_lastArpKey));
    }
    triggerActiveSynthNote(nextKey, isLegato, p);
    s_lastArpKey = static_cast<int8_t>(nextKey);
    s_arpGateSamples = isLegato ? -1 : gateSamples;
}

static void processAudioEvents(const StudioParams& p) {
    uint32_t rd = s_evRd.load(std::memory_order_relaxed);
    uint32_t wr = s_evWr.load(std::memory_order_acquire);
    while (rd != wr) {
        AudioEvent ev = s_evQueue[rd & EV_QUEUE_MASK];
        ++rd;
        switch (ev.type) {
            case EV_NOTE_ON: {
                uint8_t keyIdx = ev.a;
                if (keyIdx > 19) break;
                bool wasHeld = (s_heldMask != 0);
                s_heldMask |= (1u << keyIdx);
                s_lastKey = static_cast<int8_t>(keyIdx);
                if (p.arpMod.on) {
                    s_arpRoot = keyIdx;
                    if (!s_arpActive) {
                        bool clockWasRunning = (p.tr.play || p.tb.play);
                        s_arpActive = true;
                        s_arpPos = 0;
                        if (!clockWasRunning) s_stepSampleCounter = 0;
                    }
                } else {
                    triggerActiveSynthNote(keyIdx, wasHeld, p);
                }
                break;
            }
            case EV_NOTE_OFF: {
                uint8_t keyIdx = ev.a;
                if (keyIdx > 19) break;
                s_heldMask &= ~(1u << keyIdx);
                if (p.arpMod.on) {
                    if (s_heldMask == 0 && !p.arpMod.hold) {
                        s_arpActive = false; s_arpGateSamples = 0; s_arpSubLeft = 0; s_lastArpKey = -1;
                        releaseActiveSynthAll(p);
                    }
                } else if (p.engine == ENGINE_JUNO && p.juno.keyMode != JUNO_UNISON) {
                    s_juno.noteOff(keyIdx);
                } else {
                    if (s_heldMask != 0) {
                        bool isOdyDuo = (p.engine == ENGINE_ODYSSEY && p.odyssey.duo);
                        if (keyIdx == static_cast<uint8_t>(s_lastKey) || isOdyDuo) {
                            int fallback = 0;
                            for (int i = 19; i >= 0; --i) if (s_heldMask & (1u << i)) { fallback = i; break; }
                            s_lastKey = static_cast<int8_t>(fallback);
                            triggerActiveSynthNote(fallback, true, p);
                        }
                    } else {
                        releaseActiveSynthAll(p);
                    }
                }
                break;
            }
            case EV_RELEASE_ALL:
                s_heldMask = 0;
                if (!(p.arpMod.on && p.arpMod.hold)) {
                    s_arpActive = false; s_arpGateSamples = 0; s_arpSubLeft = 0; s_lastArpKey = -1;
                    releaseActiveSynthAll(p);
                }
                break;
            case EV_SYNTH_ALL_OFF:
                s_heldMask = 0; s_arpActive = false; s_arpGateSamples = 0; s_arpSubLeft = 0; s_lastArpKey = -1;
                releaseActiveSynthAll(p);
                break;
            case EV_ALL_NOTES_OFF:
                s_heldMask = 0; s_arpActive = false; s_arpGateSamples = 0; s_arpSubLeft = 0; s_lastArpKey = -1;
                releaseActiveSynthAll(p);
                s_tb.silence();
                break;
            case EV_SET_ARP_HOLD: {
                bool hold = (ev.a != 0);
                if (hold && p.arpMod.on && !s_arpActive) {
                    bool clockWasRunning = (p.tr.play || p.tb.play);
                    s_arpActive = true; s_arpPos = 0; s_arpSubLeft = 0;
                    if (!clockWasRunning) s_stepSampleCounter = 0;
                } else if (!hold && s_heldMask == 0 && s_arpActive) {
                    s_arpActive = false; s_arpGateSamples = 0; s_arpSubLeft = 0; s_lastArpKey = -1;
                    releaseActiveSynthAll(p);
                }
                break;
            }
            case EV_SET_TR_PLAY: {
                bool play = (ev.a != 0);
                if (play && !p.tb.play && !(p.arpMod.on && s_arpActive)) {
                    s_seqStep = 0; s_stepSampleCounter = 0;
                }
                break;
            }
            case EV_SET_TB_PLAY: {
                bool play = (ev.a != 0);
                if (!play) s_tb.silence();
                else if (!p.tr.play && !(p.arpMod.on && s_arpActive)) {
                    s_seqStep = 0; s_stepSampleCounter = 0;
                }
                break;
            }
            case EV_TRIG_DRUM: {
                if (ev.a < TR_NUM_TRACKS) {
                    TrInstrument inst = static_cast<TrInstrument>(ev.a);
                    if (inst == TR_CH) s_drums[TR_OH].choke();
                    s_drums[inst].trig(inst, p.tr.tracks[inst], p.tr.is909, p.tr.accent, ev.b != 0);
                    if (inst == TR_BD && p.mixer.scDepth > 0) {
                        if (p.mixer.scSynth) s_scSynth.trigger();
                        if (p.mixer.scTb)    s_scTb.trigger();
                    }
                }
                break;
            }
        }
    }
    s_evRd.store(rd, std::memory_order_release);
}

static void taskEntry(void* arg) {
    static_cast<AudioEngine*>(arg)->audioTaskLoop();
    vTaskDelete(nullptr);
}

// Anneau lock-free SPSC aligné 8 octets (Core 1 produit les paquets STYA complets, Core 0 envoie direct sans memcpy)
constexpr int USB_RING_SLOTS  = 128; // ~740 ms de tampon en PSRAM
constexpr int USB_BLOCK_BYTES = BLOCK_FRAMES * 2 * sizeof(int16_t); // 1024 octets (~5.8 ms)
constexpr int USB_SLOT_BYTES  = 8 + USB_BLOCK_BYTES;                // 1032 octets (aligné 8 octets)
static uint8_t*              s_usbRing  = nullptr;
static std::atomic<uint32_t> s_usbWr{0};
static std::atomic<uint32_t> s_usbRd{0};
static int                   s_usbTxOff = 0;
static uint32_t              s_usbStallMs = 0;
static uint16_t              s_usbSeq   = 0;
static bool                  s_usbWasOn = false;
static bool                  s_clockWasActive = false;

// Mixage + Drive + Reverb + Master Bus Comp en IRAM (0 cache miss Flash dans la boucle 44.1 kHz !)
IRAM_ATTR __attribute__((noinline))
static float mixAndMasterSubBlock(
    const float* synLBuf, const float* synRBuf, const float* tbBuf, const float* trBuf,
    int subN, float gTr,
    float synToClean, float synToDrv, float synToRev,
    float tbToClean,  float tbToDrv,  float tbToRev,
    float trToClean,  float trToDrv,  float trToRev,
    const DriveBlockCoefs& drvC, float cCab, float gRev, float outScale,
    int16_t* outPtr)
{
    float subPeak = 0.0f;
    const bool drvOn = drvC.active;
    const bool revOn = (gRev > 0.001f && s_reverb.bufL && s_reverb.bufR);
    if (!revOn && gRev <= 0.001f && s_reverb.tailSamples > 0 && s_reverb.bufL && s_reverb.bufR) {
        float zL, zR;
        s_reverb.process(0.0f, 0.0f, 0.0f, zL, zR);
    }
    const float compG = s_comp.curGain;

    for (int j = 0; j < subN; ++j) {
        float synL  = synLBuf[j];
        float synR  = synRBuf[j];
        float tbSig = tbBuf[j];
        float trSig = trBuf[j] * gTr;

        float cleanL = synL * synToClean + tbSig * tbToClean + trSig * trToClean;
        float cleanR = synR * synToClean + tbSig * tbToClean + trSig * trToClean;
        float drvIn  = (synL + synR) * synToDrv + tbSig * tbToDrv + trSig * trToDrv;

        float drvOut = 0.0f;
        if (drvOn && (absf(drvIn) > 1e-6f || absf(s_driveCab.z) > 1e-6f)) {
            drvOut = s_driveCab.lpCoef(s_driveDc.hpCoef(processDriveFast(drvIn, drvC), C_DC_22), cCab);
        }

        float rOutL = 0.0f, rOutR = 0.0f;
        if (revOn) {
            float revL = synL * synToRev + tbSig * tbToRev + trSig * trToRev;
            float revR = synR * synToRev + tbSig * tbToRev + trSig * trToRev;
            s_reverb.process(revL, revR, gRev, rOutL, rOutR);
        }

        float mL = cleanL + drvOut + rOutL;
        float mR = cleanR + drvOut + rOutR;
        float pk = maxf(absf(mL), absf(mR));
        if (pk > subPeak) subPeak = pk;

        mL = fastTanh(mL * compG);
        mR = fastTanh(mR * compG);
        outPtr[j * 2]     = static_cast<int16_t>(mL * outScale);
        outPtr[j * 2 + 1] = static_cast<int16_t>(mR * outScale);
    }
    return subPeak;
}

} // namespace

bool AudioEngine::begin() {
    if (running_.load(std::memory_order_acquire)) return true;

    C_DC_22     = onePoleCoef(22.0f);
    C_FB_HP     = onePoleCoef(35.0f);
    C_NS_MOD    = onePoleCoef(140.0f);
    C_FB_LP     = onePoleCoef(1400.0f);
    C_WARM_LP   = onePoleCoef(2800.0f);
    C_CAB_FUZZ  = onePoleCoef(3400.0f);
    C_CAB_NORM  = onePoleCoef(5200.0f);
    C_STYLO_ATK = fastInv(4.0f * (0.001f * CTRL_RATE));
    C_STYLO_DEC = decayCoefMsCR(30.0f, 3.5f);
    C_STYLO_REL = decayCoefMsCR(18.0f, 4.5f);
    s_stylo.init();
    commitParams();

    // Tampons réverbe 44.1 kHz (~61 KB) en RAM interne rapide (MALLOC_CAP_INTERNAL, 0 cache miss QSPI !)
    if (!s_reverb.bufL) {
        float* revL = static_cast<float*>(heap_caps_malloc(sizeof(float) * StereoReverb::LEN_L, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
        float* revR = static_cast<float*>(heap_caps_malloc(sizeof(float) * StereoReverb::LEN_R, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
        if (!revL) revL = static_cast<float*>(malloc(sizeof(float) * StereoReverb::LEN_L));
        if (!revR) revR = static_cast<float*>(malloc(sizeof(float) * StereoReverb::LEN_R));
        if (revL && revR) {
            s_reverb.init(revL, revR);
        } else {
            if (revL) free(revL);
            if (revR) free(revR);
        }
    }

    // Anneau SPSC pour streaming audio I2S -> USB-CDC (128 blocs ≈ 740 ms, PSRAM si dispo)
    if (!s_usbRing) {
        s_usbRing = static_cast<uint8_t*>(ps_malloc(USB_RING_SLOTS * USB_SLOT_BYTES));
        if (!s_usbRing) s_usbRing = static_cast<uint8_t*>(malloc(USB_RING_SLOTS * USB_SLOT_BYTES));
    }

    i2s_chan_config_t chanCfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    chanCfg.dma_desc_num  = 4;
    chanCfg.dma_frame_num = BLOCK_FRAMES;
    chanCfg.auto_clear    = true;

    esp_err_t err = i2s_new_channel(&chanCfg, &s_txChan, nullptr);
    if (err == ESP_OK) {
        i2s_std_config_t stdCfg = {
            .clk_cfg  = I2S_STD_CLK_DEFAULT_CONFIG(static_cast<uint32_t>(SAMPLE_RATE)),
            .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
            .gpio_cfg = {
                .mclk = I2S_GPIO_UNUSED,
                .bclk = static_cast<gpio_num_t>(PIN_I2S_BCK),
                .ws   = static_cast<gpio_num_t>(PIN_I2S_LRCK),
                .dout = static_cast<gpio_num_t>(PIN_I2S_DOUT),
                .din  = I2S_GPIO_UNUSED,
                .invert_flags = { .mclk_inv = false, .bclk_inv = false, .ws_inv = false }
            }
        };
        err = i2s_channel_init_std_mode(s_txChan, &stdCfg);
        if (err == ESP_OK) err = i2s_channel_enable(s_txChan);
    }

    bool ready = (err == ESP_OK);
    i2sReady_.store(ready, std::memory_order_release);
    if (!ready) {
        Serial.printf("[AUDIO] Erreur init I2S (%d) — moteur désactivé.\n", static_cast<int>(err));
        return false;
    }

    taskExited_.store(false, std::memory_order_release);
    running_.store(true, std::memory_order_release);
    BaseType_t ok = xTaskCreatePinnedToCore(taskEntry, "stylo_dsp", 8192, this, 2, &s_audioTask, 1);
    if (ok != pdPASS) {
        running_.store(false, std::memory_order_release);
        taskExited_.store(true, std::memory_order_release);
        Serial.println("[AUDIO] Échec création tâche DSP Core 1.");
        return false;
    }

    Serial.printf("[AUDIO] Moteur C++ 44.1 kHz stéréo (Control-Rate 5.5 kHz) prêt sur Core 1 (BCK=%d, LRCK=%d, DOUT=%d, bloc=%d ~5.8 ms)\n",
                  PIN_I2S_BCK, PIN_I2S_LRCK, PIN_I2S_DOUT, BLOCK_FRAMES);
    return true;
}

void AudioEngine::stop() {
    running_.store(false, std::memory_order_release);
    for (int i = 0; i < 40 && !taskExited_.load(std::memory_order_acquire); ++i) {
        vTaskDelay(pdMS_TO_TICKS(5));
    }
    if (s_txChan) {
        i2s_channel_disable(s_txChan);
        i2s_del_channel(s_txChan);
        s_txChan = nullptr;
    }
    i2sReady_.store(false, std::memory_order_release);
}

void AudioEngine::commitParams() {
    taskENTER_CRITICAL(&s_mux);
    s_sharedParams = params;
    taskEXIT_CRITICAL(&s_mux);
}

void AudioEngine::noteOn(uint8_t keyIdx) {
    if (keyIdx > 19) return;
    if (params.tb.transposeOn) {
        params.tb.transposeSt = static_cast<int8_t>(static_cast<int>(keyIdx) - 3);
        commitParams();
    }
    pushAudioEvent(EV_NOTE_ON, keyIdx);
}

void AudioEngine::noteOff(uint8_t keyIdx) {
    if (keyIdx > 19) return;
    pushAudioEvent(EV_NOTE_OFF, keyIdx);
}

void AudioEngine::releaseAllKeys() {
    pushAudioEvent(EV_RELEASE_ALL);
}

void AudioEngine::synthAllNotesOff() {
    pushAudioEvent(EV_SYNTH_ALL_OFF);
}

void AudioEngine::allNotesOff() {
    pushAudioEvent(EV_ALL_NOTES_OFF);
}

void AudioEngine::setArpHold(bool hold) {
    params.arpMod.hold = hold;
    commitParams();
    pushAudioEvent(EV_SET_ARP_HOLD, hold ? 1 : 0);
}

void AudioEngine::setTrPlay(bool play) {
    params.tr.play = play;
    commitParams();
    pushAudioEvent(EV_SET_TR_PLAY, play ? 1 : 0);
}

void AudioEngine::setTbPlay(bool play) {
    params.tb.play = play;
    commitParams();
    pushAudioEvent(EV_SET_TB_PLAY, play ? 1 : 0);
}

void AudioEngine::triggerDrum(TrInstrument inst, bool accent) {
    if (inst >= TR_NUM_TRACKS) return;
    pushAudioEvent(EV_TRIG_DRUM, static_cast<uint8_t>(inst), accent ? 1 : 0);
}

__attribute__((noinline))
void AudioEngine::renderBlock(int16_t* outInterleaved, int numFrames) {
    StudioParams p;
    taskENTER_CRITICAL(&s_mux);
    p = s_sharedParams;
    taskEXIT_CRITICAL(&s_mux);

    // Core 1 est le seul à muter les états DSP (0 data race avec Core 0 !)
    processAudioEvents(p);

    const bool clockActive = (p.tr.play || p.tb.play || (p.arpMod.on && s_arpActive));
    if (clockActive && !s_clockWasActive) {
        s_seqStep = 0;
        s_stepSampleCounter = 0;
    }
    s_clockWasActive = clockActive;

    // Chemin ultra-rapide au repos complet : ~1 % CPU quand aucun instrument ni queue FX ne joue !
    if (!clockActive) {
        bool anyDrum = false;
        for (int ti = 0; ti < TR_NUM_TRACKS; ++ti) if (s_drums[ti].active) { anyDrum = true; break; }
        bool anySynth = (p.engine == ENGINE_STYLO   && s_stylo.isActive()) ||
                        (p.engine == ENGINE_MOOG    && s_moog.isActive()) ||
                        (p.engine == ENGINE_JUNO    && (s_juno.isAnyActive() || s_junoChorus.drainSamples > 0)) ||
                        (p.engine == ENGINE_ODYSSEY && s_odyssey.isActive(p.odyssey)) ||
                        (p.engine == ENGINE_PROONE  && s_proone.isActive(p.proone));
        if (!anyDrum && !anySynth && !s_tb.isActive() && s_reverb.isIdle() && absf(s_driveCab.z) < 1e-5f) {
            memset(outInterleaved, 0, sizeof(int16_t) * numFrames * 2);
            compGrDb_.store(0.0f, std::memory_order_relaxed);
            return;
        }
    }

    s_comp.prepareBlock(p.mixer);
    const float scRelCR   = (p.mixer.scDepth > 0) ? decayCoefMsCR(p.mixer.scRelMs, 3.2f) : 0.99f;
    const bool  tbNeed    = (s_tb.isActive() || p.tb.play);
    const float tbFNormCR = tbNeed ? decayCoefMsCR(static_cast<float>(p.tb.decay), 3.6f) : 0.99f;
    const float tbFAccCR  = tbNeed ? decayCoefMsCR(static_cast<float>(p.tb.decay) * 0.65f, 3.6f) : 0.99f;

    union {
        MoogBlockCoefs   moogC;
        JunoBlockCoefs   junoC;
        ArpBlockCoefs    arpC;
        ProOneBlockCoefs proC;
    } u;
    float styloBendMult = 1.0f;
    if (p.engine == ENGINE_STYLO)        styloBendMult = fastPow2(p.pitchBend * (2.0f / 12.0f));
    else if (p.engine == ENGINE_MOOG)    s_moog.prepareBlock(p, u.moogC);
    else if (p.engine == ENGINE_JUNO)    s_juno.prepareBlock(p, u.junoC);
    else if (p.engine == ENGINE_ODYSSEY) s_odyssey.prepareBlock(p, u.arpC);
    else if (p.engine == ENGINE_PROONE)  s_proone.prepareBlock(p, u.proC);

    const float stepSecBase = 15.0f * fastInv(clampf(p.bpm, 60.0f, 180.0f));
    const int   baseStepSamples = static_cast<int>(stepSecBase * SAMPLE_RATE);

    const float gSynth  = p.mixer.synth.mute ? 0.0f : audioCurve(p.mixer.synth.vol);
    const float gTb     = p.mixer.tb.mute    ? 0.0f : audioCurve(p.mixer.tb.vol);
    const float gTr     = p.mixer.tr.mute    ? 0.0f : audioCurve(p.mixer.tr.vol);
    const float gRev    = audioCurve(p.mixer.reverb) * 0.65f;
    const float gMaster = audioCurve(p.mixer.master);
    DriveBlockCoefs drvC;
    drvC.prepare(p.mixer.driveMode, p.mixer.drive);
    const float cCab = (p.mixer.driveMode == DRIVE_FUZZ) ? C_CAB_FUZZ : C_CAB_NORM;

    // Scalaires de routage précalculés 1× par bloc (zéro branchement dans la boucle chaude 44.1 kHz !)
    const float synToDrv   = (drvC.active && p.mixer.synth.drive) ? 0.45f : 0.0f;
    const float synToClean = (drvC.active && p.mixer.synth.drive) ? 0.0f  : 1.0f;
    const float synToRev   = p.mixer.synth.reverb ? 0.85f : 0.0f;
    const float tbToDrv    = (drvC.active && p.mixer.tb.drive) ? 0.85f : 0.0f;
    const float tbToClean  = (drvC.active && p.mixer.tb.drive) ? 0.0f  : 1.0f;
    const float tbToRev    = p.mixer.tb.reverb ? 0.85f : 0.0f;
    const float trToDrv    = (drvC.active && p.mixer.tr.drive) ? 0.85f : 0.0f;
    const float trToClean  = (drvC.active && p.mixer.tr.drive) ? 0.0f  : 1.0f;
    const float trToRev    = p.mixer.tr.reverb ? 0.85f : 0.0f;

    // Découpe en sous-blocs de CTRL_DIV = 8 échantillons (Control Rate 5.5 kHz + Audio Rate 44.1 kHz)
    for (int base = 0; base < numFrames; base += CTRL_DIV) {
        const int subN = (base + CTRL_DIV <= numFrames) ? CTRL_DIV : (numFrames - base);

        // 1. Horloge Master (résolution 8 échantillons = 0.18 ms -> imperceptible et ultra-léger !)
        if (clockActive) {
            s_stepSampleCounter -= subN;
            if (s_stepSampleCounter <= 0) {
                uint8_t stp = s_seqStep;
                currentStep_.store(stp, std::memory_order_relaxed);

                float shuf = (p.tr.shuffle * 0.01f) * 0.34f;
                int thisStepSamples = static_cast<int>(baseStepSamples * ((stp & 1) ? (1.0f - shuf) : (1.0f + shuf)));
                if (thisStepSamples < 256) thisStepSamples = 256;
                s_stepSampleCounter += thisStepSamples;

                if (p.tr.play) {
                    for (int ti = 0; ti < TR_NUM_TRACKS; ++ti) {
                        uint8_t cell = p.tr.tracks[ti].pat[stp];
                        if (cell > 0) {
                            if (ti == TR_CH) s_drums[TR_OH].choke();
                            s_drums[ti].trig(static_cast<TrInstrument>(ti), p.tr.tracks[ti], p.tr.is909, p.tr.accent, cell == 2);
                            if (ti == TR_BD && p.mixer.scDepth > 0) {
                                if (p.mixer.scSynth) s_scSynth.trigger();
                                if (p.mixer.scTb)    s_scTb.trigger();
                            }
                        }
                    }
                }
                if (p.tb.play) s_tb.triggerStep(p.tb.steps[stp], thisStepSamples, p.tb);
                if (p.arpMod.on && s_arpActive) {
                    bool hit = false;
                    int divSamples = thisStepSamples;
                    if (p.arpMod.div == 3) {
                        hit = true;
                    } else if (p.arpMod.div == 4) {
                        hit = true;
                        divSamples = thisStepSamples >> 1;
                    } else if (p.arpMod.div == 1) {
                        hit = ((stp & 1) == 0);
                        divSamples = baseStepSamples * 2;
                    } else if (p.arpMod.div == 0) {
                        hit = ((stp & 3) == 0);
                        divSamples = baseStepSamples * 4;
                    } else if (p.arpMod.div == 2) {
                        // Vrais triolets 1/8T : 3 notes parfaitement régulières par temps (12 par mesure, 0 pause !)
                        hit = ((stp & 3) == 0);
                        divSamples = (baseStepSamples * 4) / 3;
                    } else if (p.arpMod.div == 5) {
                        // Croches pointées 3/16 calées sur la mesure (pas 0, 3, 6, 9, 12 -> groove syncopé !)
                        hit = ((stp % 3) == 0 && stp < 15);
                        divSamples = baseStepSamples * 3;
                    } else if (p.arpMod.div == 6) {
                        // Doubles-croches pointées 3/32 calées sur la mesure (tous les 1.5 pas : 0, 1.5, 3, 4.5, ..., 13.5)
                        hit = ((stp % 3) == 0 && stp < 15);
                        divSamples = (baseStepSamples * 3) >> 1;
                    }
                    if (hit) {
                        fireArpStep(p, (divSamples * p.arpMod.gate) / 100);
                        if (p.arpMod.div == 4 || p.arpMod.div == 6) {
                            s_arpSubLeft     = 1;
                            s_arpSubInterval = divSamples;
                            s_arpSubRemain   = divSamples;
                        } else if (p.arpMod.div == 2) {
                            s_arpSubLeft     = 2;
                            s_arpSubInterval = divSamples;
                            s_arpSubRemain   = divSamples;
                        } else {
                            s_arpSubLeft = 0;
                        }
                    }
                }
                s_seqStep = static_cast<uint8_t>((stp + 1) & 15);
            }
            // Sous-pas précis à l'échantillon pour 1/32 (2/pas) et vrais triolets 1/8T (3/temps)
            if (s_arpSubLeft > 0) {
                s_arpSubRemain -= subN;
                if (s_arpSubRemain <= 0) {
                    --s_arpSubLeft;
                    s_arpSubRemain += s_arpSubInterval;
                    if (p.arpMod.on && s_arpActive) {
                        fireArpStep(p, (s_arpSubInterval * p.arpMod.gate) / 100);
                    } else {
                        s_arpSubLeft = 0;
                    }
                }
            }
        }
        if (s_arpGateSamples > 0) {
            s_arpGateSamples -= subN;
            if (s_arpGateSamples <= 0) {
                s_arpGateSamples = 0;
                if (p.arpMod.on) { releaseActiveSynthAll(p); s_lastArpKey = -1; }
            }
        }

        // 2. Mise à jour Control Rate (5.5 kHz) : enveloppes, LFOs, fréquences, filtres, sidechain !
        switch (p.engine) {
            case ENGINE_STYLO:   s_stylo.updateCR(p, styloBendMult); break;
            case ENGINE_MOOG:    s_moog.updateCR(p, u.moogC); break;
            case ENGINE_JUNO:    s_juno.updateCR(p, u.junoC); break;
            case ENGINE_ODYSSEY: s_odyssey.updateCR(p, u.arpC); break;
            case ENGINE_PROONE:  s_proone.updateCR(p, u.proC); break;
        }
        if (tbNeed) s_tb.updateCR(p.tb, tbFNormCR, tbFAccCR);
        s_scSynth.updateCR(p.mixer.scSynth ? p.mixer.scDepth : 0, scRelCR);
        s_scTb.updateCR(p.mixer.scTb ? p.mixer.scDepth : 0, scRelCR);

        // Liste compacte des pistes de batterie actives sur ce sous-bloc (évite de scanner 11 pistes à 44.1 kHz)
        uint8_t actDrums[TR_NUM_TRACKS];
        int nActDrums = 0;
        for (int ti = 0; ti < TR_NUM_TRACKS; ++ti) {
            if (s_drums[ti].active) actDrums[nActDrums++] = static_cast<uint8_t>(ti);
        }

        const float gSynEff = gSynth * s_scSynth.curGain;
        const float gTbEff  = gTb * s_scTb.curGain;
        const float outScale = gMaster * 32760.0f;

        // 3. Rendu Audio Rate par sous-blocs de 16 éch. en IRAM (0 cache miss Flash, 0 call8/sample, 0 spill FPU !)
        float synLBuf[CTRL_DIV], synRBuf[CTRL_DIV];
        float tbBuf[CTRL_DIV], trBuf[CTRL_DIV];

        // 3a. Synthé actif uniquement
        switch (p.engine) {
            case ENGINE_STYLO:   s_stylo.renderSubBlock(synLBuf, synRBuf, subN, gSynEff); break;
            case ENGINE_MOOG:    s_moog.renderSubBlock(p.moog, u.moogC, synLBuf, synRBuf, subN, gSynEff); break;
            case ENGINE_JUNO:    s_juno.renderSubBlock(p.juno, u.junoC, synLBuf, synRBuf, subN, gSynEff); break;
            case ENGINE_ODYSSEY: s_odyssey.renderSubBlock(p.odyssey, u.arpC, synLBuf, synRBuf, subN, gSynEff); break;
            case ENGINE_PROONE:  s_proone.renderSubBlock(p.proone, u.proC, synLBuf, synRBuf, subN, gSynEff); break;
        }

        // 3b. TB-303 Acid Bass Line
        if (tbNeed) s_tb.renderSubBlock(p.tb, tbBuf, subN, gTbEff);
        else        for (int j = 0; j < subN; ++j) tbBuf[j] = 0.0f;

        // 3c. TR-808 / TR-909
        for (int j = 0; j < subN; ++j) trBuf[j] = 0.0f;
        for (int d = 0; d < nActDrums; ++d) {
            s_drums[actDrums[d]].renderSubBlock(trBuf, subN);
        }

        // 3d. Mixage + Drive + Reverb + Master Bus Compressor + sortie I2S int16
        float subPeak = mixAndMasterSubBlock(
            synLBuf, synRBuf, tbBuf, trBuf, subN, gTr,
            synToClean, synToDrv, synToRev,
            tbToClean,  tbToDrv,  tbToRev,
            trToClean,  trToDrv,  trToRev,
            drvC, cCab, gRev, outScale,
            outInterleaved + base * 2);

        // Mise à jour enveloppe Compresseur Master au Control Rate (2.75 kHz)
        s_comp.updateCR(subPeak);
    }
    compGrDb_.store(s_comp.lastGrDb, std::memory_order_relaxed);
}

void AudioEngine::setUsbStream(bool enable) {
    if (enable) {
        if (usbStream_.load(std::memory_order_acquire)) return; // No-op si déjà actif (évite reset sur retry 'c')
        if (!s_usbRing) {
            s_usbRing = static_cast<uint8_t*>(ps_malloc(USB_RING_SLOTS * USB_SLOT_BYTES));
            if (!s_usbRing) s_usbRing = static_cast<uint8_t*>(malloc(USB_RING_SLOTS * USB_SLOT_BYTES));
        }
        if (s_usbRing) {
            s_usbTxOff = 0;
            s_usbStallMs = 0;
            Serial.setTxTimeoutMs(2);
            s_usbRd.store(s_usbWr.load(std::memory_order_acquire), std::memory_order_release);
            usbStream_.store(true, std::memory_order_release);
        }
    } else {
        usbStream_.store(false, std::memory_order_release);
        s_usbTxOff = 0;
        s_usbStallMs = 0;
        Serial.setTxTimeoutMs(100);
    }
}

int AudioEngine::pumpUsbStream() {
    if (!usbStream_.load(std::memory_order_acquire) || !s_usbRing) return 0;
    int totalBytes = 0;
    int emptyWaits = 0;
    const int64_t tStart = esp_timer_get_time();
    uint32_t rd = s_usbRd.load(std::memory_order_relaxed);
    uint32_t wr = s_usbWr.load(std::memory_order_acquire);

    // Sur ESP32-S3 HWCDC, le buffer TX par défaut vaut 256 octets (< 1032 octets par paquet STYA) :
    // on émet donc par tranches non bloquantes de availableForWrite() avec suivi d'offset s_usbTxOff.
    // Si le FIFO TX HWCDC se fige (erratum IN_EMPTY ESP32-S3), un nudge Serial.write(..., 1)
    // déclenche hw_cdc_prime_tx() (borné à 2 ms via setTxTimeoutMs(2)) et débloque le flux sans coupure !
    while (totalBytes < (USB_SLOT_BYTES * 4) && rd != wr) {
        int avail = Serial.availableForWrite();
        if (avail <= 0) {
            if (++emptyWaits > 6 || (esp_timer_get_time() - tStart) >= 2000) {
                uint32_t nowMs = millis();
                if (s_usbStallMs == 0) {
                    s_usbStallMs = nowMs;
                } else if ((nowMs - s_usbStallMs) >= 15UL) {
                    s_usbStallMs = nowMs;
                    const uint8_t* pkt = s_usbRing + (rd % USB_RING_SLOTS) * USB_SLOT_BYTES;
                    size_t n = Serial.write(pkt + s_usbTxOff, 1);
                    if (n > 0) {
                        s_usbTxOff += static_cast<int>(n);
                        totalBytes += static_cast<int>(n);
                        if (s_usbTxOff >= USB_SLOT_BYTES) {
                            s_usbTxOff = 0;
                            ++rd;
                            s_usbRd.store(rd, std::memory_order_release);
                        }
                    }
                }
                break;
            }
            delayMicroseconds(100);
            continue;
        }
        emptyWaits = 0;
        s_usbStallMs = 0;
        const uint8_t* pkt = s_usbRing + (rd % USB_RING_SLOTS) * USB_SLOT_BYTES;
        int rem = USB_SLOT_BYTES - s_usbTxOff;
        int chunk = (avail < rem) ? avail : rem;
        size_t n = Serial.write(pkt + s_usbTxOff, static_cast<size_t>(chunk));
        if (n == 0) break;
        s_usbTxOff += static_cast<int>(n);
        totalBytes += static_cast<int>(n);
        if (s_usbTxOff >= USB_SLOT_BYTES) {
            s_usbTxOff = 0;
            ++rd;
            s_usbRd.store(rd, std::memory_order_release);
            wr = s_usbWr.load(std::memory_order_acquire);
        }
        if ((esp_timer_get_time() - tStart) >= 2000) break;
    }
    return totalBytes;
}

void AudioEngine::audioTaskLoop() {
    int16_t pcm[BLOCK_FRAMES * 2];
    const float blockBudgetUs = (static_cast<float>(BLOCK_FRAMES) / SAMPLE_RATE) * 1e6f; // ~5805 µs
    float smoothCpu = 0.0f;

    while (running_.load(std::memory_order_acquire)) {
        int64_t t0 = esp_timer_get_time();
        renderBlock(pcm, BLOCK_FRAMES);
        int64_t dt = esp_timer_get_time() - t0;
        smoothCpu = smoothCpu * 0.90f + (static_cast<float>(dt) * (100.0f / blockBudgetUs)) * 0.10f;
        cpuLoadPct_.store(smoothCpu, std::memory_order_relaxed);

        // Copie non bloquante vers l'anneau USB-CDC (paquet STYA 1032 o complet, aligné 8 o, barrières atomiques)
        bool usbOn = usbStream_.load(std::memory_order_acquire);
        if (usbOn && s_usbRing) {
            if (!s_usbWasOn) { s_usbSeq = 0; s_usbWasOn = true; }
            uint16_t seq = s_usbSeq++;
            uint32_t wr = s_usbWr.load(std::memory_order_relaxed);
            uint32_t rd = s_usbRd.load(std::memory_order_acquire);
            if ((wr - rd) < static_cast<uint32_t>(USB_RING_SLOTS - 1)) {
                uint8_t* dst = s_usbRing + (wr % USB_RING_SLOTS) * USB_SLOT_BYTES;
                dst[0] = 'S'; dst[1] = 'T'; dst[2] = 'Y'; dst[3] = 'A';
                dst[4] = static_cast<uint8_t>(seq & 0xFF);
                dst[5] = static_cast<uint8_t>((seq >> 8) & 0xFF);
                dst[6] = static_cast<uint8_t>(USB_BLOCK_BYTES & 0xFF);
                dst[7] = static_cast<uint8_t>((USB_BLOCK_BYTES >> 8) & 0xFF);
                memcpy(dst + 8, pcm, USB_BLOCK_BYTES);
                s_usbWr.store(wr + 1, std::memory_order_release);
            }
        } else {
            s_usbWasOn = false;
        }

        size_t written = 0;
        i2s_channel_write(s_txChan, pcm, sizeof(pcm), &written, pdMS_TO_TICKS(50));

        if (dt >= static_cast<int64_t>(blockBudgetUs * 0.85f)) {
            vTaskDelay(1);
        }
    }
    taskExited_.store(true, std::memory_order_release);
}
