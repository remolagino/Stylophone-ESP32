#pragma GCC optimize("O3")
#include "audio_engine.h"
#include "dsp_blocks.h"
#include "pinout.h"

#include <Arduino.h>
#include <driver/i2s_std.h>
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

    inline void updateCR(const StudioParams& p, float atkCR, float decCR, float relCR) {
        if (!isActive()) { curAmp = 0.0f; return; }
        float e = env.stepCR(atkCR, decCR, 1.0f, relCR);
        curAmp = e * 0.28f;
        freq += (targetFreq - freq) * 0.08f;
        lfoPhase += 6.2f * INV_CR;
        if (lfoPhase >= 1.0f) lfoPhase -= 1.0f;
        float vibAmt = clampf((p.styloVibrato * 0.01f) + p.modWheel * 0.7f, 0.0f, 1.2f);
        float bendMult = fastPow2(p.pitchBend * (2.0f / 12.0f));
        osc.setFreq(freq * bendMult * (1.0f + fastSin01(lfoPhase) * vibAmt * 0.024f));
        curWave = (p.styloWave == 1) ? WAVE_SQUARE : ((p.styloWave == 2) ? WAVE_TRIANGLE : WAVE_SAW);
    }

    inline float stepAudio() {
        if (curAmp <= 0.0001f) return 0.0f;
        float lp, bp, hp;
        tone.processFast(osc.renderFast(curWave), lp, bp, hp);
        return (lp * 0.85f + bp * 0.25f) * curAmp;
    }
} s_stylo;

// --- Synthé 2 : Minimoog / Behringer Model D (Control Rate 5.5 kHz + Audio Rate 44.1 kHz) ---
struct MoogBlockCoefs {
    float vAtk, vDec, vRel, fAtk, fDec, fRel;
    float glideCoefCR;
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
        c.o1Mult = fastPow2(static_cast<float>(m.o1Range));
        c.o2Mult = fastPow2(static_cast<float>(m.o2Range) + m.o2Detune * (1.0f / 1200.0f));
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
    }

    // Appelé 1× tous les 8 échantillons (5.5 kHz) : calcule fréquences + filtre Ladder !
    inline void updateCR(const StudioParams& p, const MoogBlockCoefs& c) {
        if (!isActive()) { curVca = 0.0f; return; }
        const MoogParams& m = p.moog;
        float vEnv = vcaEnv.stepCR(c.vAtk, c.vDec, m.sustain * 0.01f, c.vRel);
        float fEnv = filtEnv.stepCR(c.fAtk, c.fDec, m.fSustain * 0.01f, c.fRel);
        curVca = vEnv * 0.29f;
        if (curVca <= 0.0001f) return;

        baseHz += (targetHz - baseHz) * c.glideCoefCR;

        // Avance LFO de 8 échantillons (= 1 tick CR)
        lfo.phase += clampf(m.lfoRate * INV_CR, 0.0f, 0.45f);
        if (lfo.phase >= 1.0f) lfo.phase -= 1.0f;
        float lfoSig = m.lfoSquare ? ((lfo.phase < 0.5f) ? 1.0f : -1.0f)
                                   : ((lfo.phase < 0.5f) ? (4.0f * lfo.phase - 1.0f) : (3.0f - 4.0f * lfo.phase));
        float srcB = m.modSrcNoise ? noiseModLp.lpCoef(m.noisePink ? s_noise.pink() : s_noise.white(), C_NS_MOD * 6.0f) : lfoSig;

        // Source A : OSC 3 (vraie forme d'onde sélectionnée sur OSC 3 !) ou Filter EG
        float bendMult = fastPow2(p.pitchBend * (2.0f / 12.0f));
        if (m.o3Range == -5) {
            osc3.setFreq(c.o3Mult); // Mode LO : vrai LFO 0.2..40 Hz indépendant de la note
        } else {
            float o3Ref = m.o3KbCtrl ? (baseHz * bendMult) : 220.0f;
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
        float pitchMult = ((m.oscMod && c.modAmt > 0.001f) ? fastPow2(modBus * c.modAmt * 0.10f) : 1.0f) * bendMult;

        if (m.o1On) osc1.setFreq(baseHz * c.o1Mult * pitchMult);
        if (m.o2On) osc2.setFreq(baseHz * c.o2Mult * pitchMult);

        float tracked = (c.kt > 0.01f)
            ? clampf(m.cutoff * fastPow2(c.kt * fastLog2(baseHz * (1.0f / 220.0f))), 45.0f, 14000.0f)
            : m.cutoff;
        float octs = (m.contour * 0.01f) * 3.6f * fEnv;
        float cutHz = minf(maxf(tracked, 8500.0f), tracked * fastPow2(octs));
        if (m.filterMod && c.modAmt > 0.001f) cutHz *= fastPow2(modBus * c.modAmt * 1.5f);

        ladder.setCoefs(cutHz, m.reso * 0.01f);
    }

    // Boucle chaude audio (44.1 kHz) : 100% pure FPU mul/add, zéro fastInv/fastPow2 !
    inline float stepAudio(const MoogParams& m, const MoogBlockCoefs& c) {
        if (curVca <= 0.0001f) return 0.0f;
        float sum = 0.0f;
        if (c.g1 > 0.0f) sum += osc1.renderFast(m.o1Wave) * c.g1;
        if (c.g2 > 0.0f) sum += osc2.renderFast(m.o2Wave) * c.g2;
        if (c.g3 > 0.0f) sum += osc3.renderFast(m.o3Wave) * c.g3;
        else if (!m.modSrcFeg) osc3.advance(); // Garde la phase OSC 3 vivante pour le Mod Bus !
        if (c.gN > 0.0f) sum += (m.noisePink ? s_noise.pink() : s_noise.white()) * c.gN;

        if (c.fbAmt > 0.001f) sum += fbDelayBuf[fbIdx] * c.fbAmt;
        float pre = (fastTanh(sum * c.preG + c.bias) - c.dc) * c.trim;
        float filt = ladder.processModeFast(pre, m.filterHp);
        if (c.fbAmt > 0.001f) {
            fbDelayBuf[fbIdx] = fastTanh(fbLp.lpCoef(fbHp.hpCoef(filt, C_FB_HP), C_FB_LP));
            if (++fbIdx >= 96) fbIdx = 0;
        }
        float warm = filt * 0.72f + warmLp.lpCoef(filt, C_WARM_LP) * 0.28f;
        return warm * curVca;
    }
} s_moog;

// --- Synthé 3 : Roland Juno-6 / 106 (3 voix + Unisson + PWM + Stereo BBD Chorus) ---
struct JunoBlockCoefs {
    float atkCR, decCR, relCR, portaCR, lfoDelayCR;
    float rngMult, norm, pwmDepth, gSub, gNoise;
};

struct JunoVoice {
    PolyBlepOsc saw[3], pwmOsc, subOsc;
    LadderFilter ladder;
    SvfFilter    hpf;
    AdsrEnv      env;
    float gateRamp = 0.0f, lfoPhase = 0.0f, lfoDelayRamp = 0.0f;
    float freq = 220.0f, targetFreq = 220.0f;
    float curVca = 0.0f, curDuty = 0.5f;
    uint8_t lastHpfMode = 255;
    int8_t keyIdx = -1;
    uint32_t age = 0;
    bool gate = false;

    void trigger(int8_t k, float hz, float startHz, bool legato, uint32_t nowAge) {
        keyIdx = k; targetFreq = hz; age = nowAge;
        if (!legato || !gate) {
            freq = (startHz > 10.0f) ? startHz : hz;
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
        gateRamp += (targetGate - gateRamp) * (gate ? 0.065f : 0.015f);
        float vcaVal = j.vcaGate ? gateRamp : e;
        curVca = vcaVal * polyScale;
        if (curVca <= 0.0001f && e <= 0.0001f) return;

        if (lastHpfMode != j.hpf) {
            lastHpfMode = j.hpf;
            if (j.hpf == 0)      hpf.setCoefs(115.0f, 0.80f);
            else if (j.hpf == 2) hpf.setCoefs(240.0f, 0.72f);
            else if (j.hpf == 3) hpf.setCoefs(700.0f, 0.72f);
        }

        freq += (targetFreq - freq) * c.portaCR;
        if (j.lfoDelay <= 10) lfoDelayRamp = 1.0f;
        else if (lfoDelayRamp < 1.0f) lfoDelayRamp = minf(1.0f, lfoDelayRamp + c.lfoDelayCR);
        float lfoVal = globalLfoSin * lfoDelayRamp;

        float bendDcoMult = (p.pitchBend != 0.0f && j.bendDco > 0)
            ? fastPow2(p.pitchBend * static_cast<float>(j.bendDco) * 0.08333333f) : 1.0f;
        float dcoHz = freq * c.rngMult * bendDcoMult;
        float vibAmt = clampf((j.lfoDepth * 0.01f) + p.modWheel * (j.modDco * 0.016f), 0.0f, 2.0f);
        float f = (vibAmt > 0.001f) ? (dcoHz * fastPow2(lfoVal * vibAmt * 0.0375f)) : dcoHz;

        if (j.saw) {
            if (j.keyMode == JUNO_UNISON) {
                saw[0].setFreq(f * 0.9931f);
                saw[1].setFreq(f);
                saw[2].setFreq(f * 1.0069f);
            } else {
                saw[1].setFreq(f);
            }
        }
        if (j.sqr) {
            pwmOsc.setFreq(f);
            if (j.pwmMode == PWM_MAN)      curDuty = 0.50f - c.pwmDepth * 0.45f;
            else if (j.pwmMode == PWM_ENV) curDuty = 0.50f - c.pwmDepth * 0.45f * e;
            else                           curDuty = clampf(0.50f - c.pwmDepth * 0.44f * lfoVal, 0.05f, 0.95f);
        }
        if (j.sub > 0) subOsc.setFreq(f * 0.5f);

        float baseCut = (j.kybd > 0)
            ? clampf(j.cutoff * fastPow2((j.kybd * 0.01f) * fastLog2(freq * (1.0f / 220.0f))), 45.0f, 14000.0f)
            : j.cutoff;
        float envSpan = (j.envPol > 0) ? ((j.envMod * 0.01f) * 6200.0f) : -((j.envMod * 0.01f) * baseCut * 0.85f);
        float cutHz = clampf(baseCut + envSpan * e, 45.0f, 15000.0f);
        if (p.pitchBend != 0.0f && j.bendVcf > 0) {
            cutHz = clampf(cutHz * fastPow2(p.pitchBend * (j.bendVcf * 0.025f)), 45.0f, 15000.0f);
        }
        float vcfLfoTot = minf(1.2f, (j.vcfLfo * 0.01f) + p.modWheel * (j.modVcf * 0.01f));
        if (vcfLfoTot > 0.001f) cutHz = clampf(cutHz * fastPow2(lfoVal * vcfLfoTot * 1.4f), 45.0f, 15000.0f);

        ladder.setCoefs(cutHz, j.reso * 0.01f);
    }

    inline float stepAudio(const JunoParams& j, const JunoBlockCoefs& c) {
        if (curVca <= 0.0001f) return 0.0f;
        float sum = 0.0f;
        if (j.saw) {
            if (j.keyMode == JUNO_UNISON) {
                sum += (saw[0].renderSawFast() + saw[1].renderSawFast() + saw[2].renderSawFast()) * (0.40f * c.norm);
            } else {
                sum += saw[1].renderSawFast() * c.norm;
            }
        }
        if (j.sqr)        sum += pwmOsc.renderPulseFast(curDuty) * (0.95f * c.norm);
        if (c.gSub > 0.f) sum += subOsc.renderPulseFast(0.50f) * c.gSub;
        if (c.gNoise > 0) sum += s_noise.white() * c.gNoise;

        if (j.hpf != 1) {
            float lp, bp, hp;
            hpf.processFast(sum, lp, bp, hp);
            sum = (j.hpf == 0) ? (sum + lp * 0.85f) : hp;
        }
        return ladder.processLPFast(sum) * curVca;
    }
};

struct JunoBank {
    static constexpr int MAX_VOICES = 3;
    JunoVoice voices[MAX_VOICES];
    float lastHz = 0.0f;
    float globalLfoPhase = 0.0f;
    uint32_t clockTick = 0;
    int activeCount = 0;

    void noteOn(uint8_t keyIdx, float hz, const JunoParams& j) {
        ++clockTick;
        if (j.keyMode == JUNO_UNISON) {
            bool leg = voices[0].gate;
            voices[0].trigger(keyIdx, hz, (j.porta > 4 && lastHz > 0) ? lastHz : hz, leg, clockTick);
            voices[1].release(); voices[2].release();
            lastHz = hz; return;
        }
        int slot = -1;
        for (int i = 0; i < MAX_VOICES; ++i)
            if (voices[i].keyIdx == static_cast<int8_t>(keyIdx) && voices[i].isActive()) { slot = i; break; }
        if (slot < 0)
            for (int i = 0; i < MAX_VOICES; ++i) if (!voices[i].isActive()) { slot = i; break; }
        if (slot < 0) {
            uint32_t oldest = 0xFFFFFFFFu;
            for (int i = 0; i < MAX_VOICES; ++i)
                if (voices[i].age < oldest) { oldest = voices[i].age; slot = i; }
        }
        float startHz = (j.porta > 4 && lastHz > 0) ? lastHz : hz;
        voices[slot].trigger(keyIdx, hz, startHz, false, clockTick);
        lastHz = hz;
    }
    void noteOff(uint8_t keyIdx) {
        for (int i = 0; i < MAX_VOICES; ++i)
            if (voices[i].keyIdx == static_cast<int8_t>(keyIdx)) voices[i].release();
    }
    void allOff() { for (int i = 0; i < MAX_VOICES; ++i) voices[i].release(); }
    inline bool isAnyActive() const {
        return voices[0].isActive() || voices[1].isActive() || voices[2].isActive();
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
        c.gSub       = (j.sub > 0) ? (j.sub * 0.0082f * c.norm) : 0.0f;
        c.gNoise     = (j.noise > 0) ? (j.noise * 0.0055f * c.norm) : 0.0f;
    }

    inline void updateCR(const StudioParams& p, const JunoBlockCoefs& c) {
        globalLfoPhase += clampf(p.juno.lfoRate * INV_CR, 0.0f, 0.45f);
        if (globalLfoPhase >= 1.0f) globalLfoPhase -= 1.0f;
        float gLfoSin = fastSin01(globalLfoPhase);
        activeCount = 0;
        for (int i = 0; i < MAX_VOICES; ++i) if (voices[i].isActive()) ++activeCount;
        if (activeCount == 0) return;
        float scale = (activeCount > 1) ? 0.22f : 0.30f;
        for (int i = 0; i < MAX_VOICES; ++i)
            if (voices[i].isActive()) voices[i].updateCR(p, c, scale, gLfoSin);
        s_junoChorus.updateCR(p.juno.chorus);
    }

    inline void stepAudio(const JunoParams& j, const JunoBlockCoefs& c, float& outL, float& outR) {
        if (activeCount == 0) { outL = outR = 0.0f; return; }
        float mono = 0.0f;
        for (int i = 0; i < MAX_VOICES; ++i)
            if (voices[i].isActive()) mono += voices[i].stepAudio(j, c);
        s_junoChorus.processFast(mono, j.chorus, outL, outR);
    }
} s_juno;

// --- Synthé 4 : ARP Odyssey Rev 3 / Behringer (Miroir 1:1 complet à 44.1 kHz, zéro libm/__divsf3) ---
static constexpr float ARP_LFO_DIV_MULTS[9] = {
    0.25f, 0.5f, 0.75f, 1.0f, 1.5f, 2.0f, 3.0f, 4.0f, 8.0f
};

struct ArpBlockCoefs {
    float aAtk, aDec, aRel, arAtk, arRel, portaCR, lagCR;
    float v1Mult, v1LfHz, v2Mult, g1, g2, gAux;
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
        float lfoSin = fastSin01(lfo.phase);
        float lfoSqr = (lfo.phase < 0.5f) ? 1.0f : -1.0f;

        // LFO REPEAT / AUTO REPEAT sur ADSR et AR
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
        curVca = minf(0.45f, vcaEnv + vcaInit);
        if (curVca <= 0.0001f) return;

        baseHzLo += (targetHzLo - baseHzLo) * c.portaCR;
        baseHzHi += (targetHzHi - baseHzHi) * c.portaCR;

        // Sample & Hold + Lag Slew Limiter
        if (!a.shTrigKybd && lfoRise) shHeld = sampleShMixNow(a, c.sh1Amt, c.sh2Amt);
        shLag += (shHeld - shLag) * c.lagCR;

        // PPC Pitch Bend & Mod Wheel (vibrato sinus)
        float ppcBend = fastPow2(p.pitchBend * (2.0f / 12.0f));
        float ppcVib  = (p.modWheel > 0.01f) ? (lfoSin * p.modWheel * (0.45f / 12.0f)) : 0.0f;

        // VCO-1 (AUDIO KYBD ON / LF KYBD OFF + 2×FM + PWM continu)
        float v1Base = a.v1Kybd ? (baseHzLo * c.v1Mult * ppcBend) : c.v1LfHz;
        float v1FmOct = ppcVib;
        if (a.v1Fm1 > 0) v1FmOct += (a.v1Fm1Sqr ? lfoSqr : lfoSin) * (a.v1Fm1 * (1.2f / 1200.0f));
        if (a.v1Fm2 > 0) v1FmOct += (a.v1Fm2Adsr ? (eAdsr * (12.0f / 1200.0f)) : (shLag * (7.5f / 1200.0f))) * a.v1Fm2;
        float v1Hz = v1Base * ((v1FmOct != 0.0f) ? fastPow2(v1FmOct) : 1.0f);
        vco1.setFreq(v1Hz);

        // VCO-2 (Duophonie + 2×FM + Hard Sync Sweep + PWM continu)
        float v2Base = (a.duo ? baseHzHi : baseHzLo) * c.v2Mult * ppcBend;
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

    inline float stepAudio(const OdysseyParams& a, const ArpBlockCoefs& c) {
        if (curVca <= 0.0001f) return 0.0f;

        // Cross-FM audio-rate vers VCO-2 depuis le S/H MIXER (2 multiplications !)
        float savedDt2 = vco2.dt;
        if (c.v2CrossFm > 0.0f) {
            float shMix = sampleShMixNow(a, c.sh1Amt, c.sh2Amt);
            vco2.dt = clampf(savedDt2 * (1.0f + shMix * c.v2CrossFm), 1e-5f, 0.45f);
        }

        bool wrap1 = (vco1.phase + vco1.dt) >= 1.0f;
        float s1 = (a.v1Wav == WAVE_SAW) ? vco1.renderSawFast() : vco1.renderPulseFast(curDuty1);
        if (a.sync && wrap1) vco2.phase = 0.0f;
        float s2 = (a.v2Wav == WAVE_SAW) ? vco2.renderSawFast() : vco2.renderPulseFast(curDuty2);
        vco2.dt = savedDt2;

        float aux = 0.0f;
        if (c.gAux > 0.0f) {
            if (a.auxRing) {
                float sq1 = (vco1.phase < 0.5f) ? 1.0f : -1.0f;
                float sq2 = (vco2.phase < 0.5f) ? 1.0f : -1.0f;
                aux = sq1 * sq2;
            } else {
                aux = a.noisePink ? s_noise.pink() : s_noise.white();
            }
        }
        float mix = s1 * c.g1 + s2 * c.g2 + aux * c.gAux;
        float filt = 0.0f;
        if (a.vcfRev == 1) {
            float lp, bp, hp;
            vcf12.processFast(mix, lp, bp, hp);
            filt = lp;
        } else {
            filt = vcf24.processLPFast((a.vcfRev == 2) ? fastTanh(mix * 1.35f) : mix);
        }
        if (a.hpf > 24.0f) {
            float lp, bp, hp;
            hpf.processFast(filt, lp, bp, hp);
            filt = hp;
        }
        float out = filt * curVca;
        if (a.drive) out = fastTanh(out * 2.0f) * 0.80f;
        return out;
    }
} s_odyssey;

// --- Synthé 5 : Sequential Circuits Pro-One (CEM3340 + CEM3320 + Matrice 2 bus DIRECT/WHEEL, zéro libm/__divsf3) ---
struct ProOneBlockCoefs {
    float fAtk, fDec, fRel, aAtk, aDec, aRel;
    float glideCR, lfoDtCR;
    float aMult, bMult, bLfHz, tuneMult;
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
        c.tuneMult = fastPow2(static_cast<float>(po.tune) * (1.0f / 1200.0f));
        c.aMult    = fastPow2(octA + static_cast<float>(po.aFreq) * (1.0f / 1200.0f));
        c.bMult    = fastPow2(octB + static_cast<float>(po.bFreq) * (1.0f / 1200.0f));
        c.bLfHz    = clampf(2.5f * fastPow2((static_cast<float>(po.bOct) - 1.0f) + static_cast<float>(po.bFreq) * (1.0f / 600.0f)), 0.15f, 32.0f);

        float sum = (po.mixA + po.mixB + po.mixNoise) * 0.01f;
        float norm = 0.68f * fastInv(maxf(0.85f, fastSqrt(sum)));
        c.gA = po.mixA * 0.01f * norm;
        c.gB = po.mixB * 0.01f * norm;
        c.gN = po.mixNoise * 0.01f * norm * 0.55f;
        c.volGain = (po.vol * 0.01f) * 0.36f;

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

        float lfoSig = 0.0f;
        int lfoCnt = 0;
        if (po.lfoSaw) { lfoSig += (2.0f * lfo.phase - 1.0f); ++lfoCnt; }
        if (po.lfoTri) { float t = (lfo.phase < 0.5f) ? (4.0f * lfo.phase - 1.0f) : (3.0f - 4.0f * lfo.phase); lfoSig += t; ++lfoCnt; }
        if (po.lfoSqr) { lfoSig += (lfo.phase < 0.5f ? 1.0f : -1.0f); ++lfoCnt; }
        if (lfoCnt > 1) lfoSig *= fastInv(static_cast<float>(lfoCnt));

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

        float bend = fastPow2(p.pitchBend * (2.0f / 12.0f)) * c.tuneMult;
        float aMod = destVal(po.dAFreq);
        float bMod = destVal(po.dBFreq);
        float aOctMod = aMod * (po.sync ? 2.5f : 1.0f);
        float aHz = baseHz * c.aMult * bend * ((aOctMod != 0.0f) ? fastPow2(aOctMod) : 1.0f);
        float bHz = (po.bLoFreq ? c.bLfHz : ((po.bKybd ? baseHz : 220.0f) * c.bMult * bend))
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

    inline float stepAudio(const ProOneParams& po, const ProOneBlockCoefs& c) {
        if (curVca <= 0.0001f) return 0.0f;

        // Osc B maître pour Hard Sync (Pro-One synchronise Osc A sur Osc B !)
        bool wrapB = (oscB.phase + oscB.dt) >= 1.0f;
        float sB = 0.0f;
        int cntB = 0;
        if (po.bSaw)   { sB += oscB.renderSawFast(); ++cntB; }
        else           { oscB.phase += oscB.dt; if (oscB.phase >= 1.0f) oscB.phase -= 1.0f; }
        float phB = oscB.phase;
        if (po.bTri)   { sB += (phB < 0.5f) ? (4.0f * phB - 1.0f) : (3.0f - 4.0f * phB); ++cntB; }
        if (po.bPulse) { sB += (phB < curDutyB) ? 1.0f : -1.0f; ++cntB; }
        if (cntB > 1) sB *= (cntB == 2) ? 0.65f : 0.48f;

        // Poly-Mod audio-rate : Osc B -> Osc A Freq
        float savedDtA = oscA.dt;
        if (aModOscB != 0.0f) {
            oscA.dt = clampf(savedDtA * (1.0f + sB * aModOscB), 1e-5f, 0.45f);
        }
        if (po.sync && wrapB) oscA.phase = 0.0f;

        float sA = 0.0f;
        int cntA = 0;
        if (po.aSaw)   { sA += oscA.renderSawFast(); ++cntA; }
        else           { oscA.phase += oscA.dt; if (oscA.phase >= 1.0f) oscA.phase -= 1.0f; }
        if (po.aPulse) { sA += (oscA.phase < curDutyA) ? 1.0f : -1.0f; ++cntA; }
        if (cntA > 1) sA *= 0.65f;
        oscA.dt = savedDtA;

        float nSig = (c.gN > 0.0f) ? s_noise.white() : 0.0f;
        float mix = sA * c.gA + sB * c.gB + nSig * c.gN;
        if (filtModOscB != 0.0f) mix += sB * filtModOscB * 0.25f;
        // Caractère chaud & punchy CEM3320
        float filt = vcf.processLPFast(fastTanh(mix * 1.25f));
        return filt * curVca;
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
            vcaEnv += (amp - vcaEnv) * 0.09f;
        } else {
            vcaEnv *= 0.990f;
            if (vcaEnv < 0.0004f) { vcaEnv = 0.0f; return; }
        }
        if (sliding) freq += (targetFreq - freq) * 0.009f; // Vrai slide 303 (~60 ms)
        else freq = targetFreq;
        osc.setFreq(freq);

        filtEnv *= (accentBoost > 0.01f) ? fCoefAccCR : fCoefNormCR;
        float cutHz = clampf(tb.cutoff + (tb.envMod * 0.01f) * (4200.0f + accentBoost * 4600.0f) * filtEnv, 70.0f, 14500.0f);
        float reso01 = clampf((tb.reso * 0.01f) * (0.92f + accentBoost * 0.08f), 0.0f, 0.96f);
        ladder.setCoefs(cutHz, reso01);
    }

    inline float stepAudio(const TbParams& tb) {
        if (vcaEnv <= 0.0f) return 0.0f;
        float raw = tb.square ? osc.renderPulseFast(0.42f) : osc.renderSawFast();
        return ladder.processLPFast(raw) * vcaEnv;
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
    float   amp = 0.0f, decay = 0.5f;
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
        active = true; is909 = model909; alt = tr.alt;
        type = static_cast<uint8_t>(inst);
        float tone = tr.tone * 0.01f;
        decay = tr.decay * 0.01f;
        phase1 = phase2 = phase3 = 0.0f;
        sampAge = 0;
        env = 1.0f; pitchEnv = 1.0f;
        filt.reset();

        float dur = 0.15f;
        switch (inst) {
            case TR_BD:
                dur = is909 ? (0.18f + decay * 0.34f) : (0.18f + decay * 0.68f);
                fStart = is909 ? (230.0f + tone * 130.0f) : (122.0f + tone * 55.0f);
                fEnd   = is909 ? (54.0f + tone * 20.0f)   : (42.0f + tone * 18.0f);
                pitchCoef = decayCoefMsSR(is909 ? 52.0f : 85.0f, 4.0f);
                if (is909) filt.setCoefs(2400.0f, 1.5f);
                break;
            case TR_SD:
                dur = 0.10f + decay * 0.22f;
                dt1 = ((is909 ? 215.0f : 172.0f) + (tone - 0.5f) * 70.0f) * INV_SR;
                dt2 = ((is909 ? 323.0f : 345.0f) + (tone - 0.5f) * 110.0f) * INV_SR;
                pitchCoef = decayCoefMsSR(42.0f, 1.0f);
                filt.setCoefs(is909 ? 1900.0f : 1450.0f, 0.9f);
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
    }

    inline float stepAudio() {
        if (!active) return 0.0f;
        if (--sampLeft <= 0 || env < 0.0005f) { active = false; return 0.0f; }
        float curEnv = env;       env *= envCoef;
        float curPitch = pitchEnv; pitchEnv *= pitchCoef;
        ++sampAge;

        float out = 0.0f;
        if (type == TR_BD) {
            float f = fEnd + (fStart - fEnd) * curPitch;
            phase1 += f * INV_SR; if (phase1 >= 1.0f) phase1 -= 1.0f;
            out = fastSin01(phase1) * curEnv * 0.95f;
            if (is909 && sampAge < 794) { // 18 ms @ 44.1 kHz
                float lp, bp, hp;
                filt.processFast(s_noise.white(), lp, bp, hp);
                out += bp * curPitch * 0.45f;
            }
        } else if (type == TR_SD) {
            phase1 += dt1; if (phase1 >= 1.0f) phase1 -= 1.0f;
            float body = fastSin01(phase1) * 0.60f;
            if (!is909) {
                phase2 += dt2; if (phase2 >= 1.0f) phase2 -= 1.0f;
                body += fastSin01(phase2) * 0.34f;
            }
            float lp, bp, hp;
            filt.processFast(s_noise.white(), lp, bp, hp);
            out = body * curPitch + hp * curEnv * (0.35f + decay * 0.60f);
        } else if (type == TR_LT || type == TR_MT || type == TR_HT) {
            float f = alt ? (fStart * (0.86f + 0.34f * curPitch)) : (fStart * (0.65f + 0.65f * curPitch));
            phase1 += f * INV_SR; if (phase1 >= 1.0f) phase1 -= 1.0f;
            out = fastSin01(phase1) * curEnv * (alt ? 0.85f : 0.78f);
        } else if (type == TR_RS) {
            phase1 += dt1; if (phase1 >= 1.0f) phase1 -= 1.0f;
            if (alt) {
                // Claves 808
                out = fastSin01(phase1) * curEnv * 0.92f;
            } else {
                // Rim Shot calibré RS.WAV : 474 Hz dominant + 1723 Hz (-6 dB) -> saturation douce
                phase2 += dt2; if (phase2 >= 1.0f) phase2 -= 1.0f;
                float raw = fastTanh((fastSin01(phase1) + fastSin01(phase2) * 0.50f) * 1.6f);
                float lp, bp, hp;
                filt.processFast(raw, lp, bp, hp);
                out = lp * curEnv * 1.35f;
            }
        } else if (type == TR_CP) {
            float lp, bp, hp;
            filt.processFast(s_noise.white(), lp, bp, hp);
            if (alt) {
                // Maracas 808 : petite rampe d'attaque 6 ms (260 samples) puis décroissance nette, gain compensé pour HPF 7.8 kHz
                float atk = (sampAge < 260) ? (sampAge * (1.0f / 260.0f)) : 1.0f;
                out = hp * curEnv * atk * 1.95f;
            } else {
                float burst = (sampAge < 1400) ? (((sampAge & 511) < 180) ? 1.0f : 0.25f) : curEnv;
                out = bp * burst * 1.65f;
            }
        } else if (type == TR_CB) {
            phase1 += dt1; if (phase1 >= 1.0f) phase1 -= 1.0f;
            phase2 += dt2; if (phase2 >= 1.0f) phase2 -= 1.0f;
            if (is909) {
                // Ride 909 métallique
                phase3 += dt3; if (phase3 >= 1.0f) phase3 -= 1.0f;
                float metal = ((phase1 < 0.5f) ? 0.33f : -0.33f)
                            + ((phase2 < 0.5f) ? 0.33f : -0.33f)
                            + ((phase3 < 0.5f) ? 0.33f : -0.33f);
                float lp, bp, hp;
                filt.processFast(metal * 0.60f + s_noise.white() * 0.40f, lp, bp, hp);
                out = (hp * 0.70f + bp * 0.45f) * curEnv * 0.92f;
            } else {
                float sq = ((phase1 < 0.5f) ? 0.5f : -0.5f) + ((phase2 < 0.5f) ? 0.5f : -0.5f);
                float lp, bp, hp;
                filt.processFast(sq, lp, bp, hp);
                out = bp * curEnv * 0.85f;
            }
        } else {
            phase1 += dt1; if (phase1 >= 1.0f) phase1 -= 1.0f;
            phase2 += dt2; if (phase2 >= 1.0f) phase2 -= 1.0f;
            phase3 += dt3; if (phase3 >= 1.0f) phase3 -= 1.0f;
            float metal = ((phase1 < 0.5f) ? 0.33f : -0.33f)
                        + ((phase2 < 0.5f) ? 0.33f : -0.33f)
                        + ((phase3 < 0.5f) ? 0.33f : -0.33f);
            float lp, bp, hp;
            filt.processFast(metal * 0.55f + s_noise.white() * 0.45f, lp, bp, hp);
            out = hp * curEnv * ((type == TR_CY) ? 0.72f : 0.92f);
        }
        return out * amp;
    }
};
static DrumVoice s_drums[TR_NUM_TRACKS];

// --- État Clavier & Arpégiateur Universel ---
static uint32_t s_heldMask = 0;
static int8_t   s_lastKey  = 3;
static bool     s_arpActive = false;
static uint8_t  s_arpRoot = 3, s_arpPos = 0, s_arpSubCounter = 0;
static int      s_arpGateSamples = 0, s_stepSampleCounter = 0;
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

static void fireArpStep(const StudioParams& p, int gateSamples) {
    if (!p.arpMod.on || !s_arpActive) return;
    int8_t seq[48];
    int len = buildArpSequence(p.arpMod, seq, 48);
    int8_t off = 0;
    if (p.arpMod.dir == 4) {
        s_rngState ^= s_rngState << 13; s_rngState ^= s_rngState >> 17; s_rngState ^= s_rngState << 5;
        off = seq[s_rngState % static_cast<uint32_t>(len)];
    } else {
        off = seq[s_arpPos % len];
        s_arpPos = static_cast<uint8_t>((s_arpPos + 1) % len);
    }
    bool isLegato = (p.arpMod.gate >= 100);
    if (!isLegato) releaseActiveSynthAll(p);
    triggerActiveSynthNote(static_cast<int>(s_arpRoot) + off, isLegato, p);
    s_arpGateSamples = isLegato ? -1 : gateSamples;
}

static void taskEntry(void* arg) {
    static_cast<AudioEngine*>(arg)->audioTaskLoop();
    vTaskDelete(nullptr);
}

} // namespace

bool AudioEngine::begin() {
    if (running_) return true;

    C_DC_22    = onePoleCoef(22.0f);
    C_FB_HP    = onePoleCoef(35.0f);
    C_NS_MOD   = onePoleCoef(140.0f);
    C_FB_LP    = onePoleCoef(1400.0f);
    C_WARM_LP  = onePoleCoef(2800.0f);
    C_CAB_FUZZ = onePoleCoef(3400.0f);
    C_CAB_NORM = onePoleCoef(5200.0f);
    s_stylo.init();

    // Tampons réverbe 44.1 kHz (~61 KB) en RAM interne rapide (0 latence cache QSPI !)
    float* revL = static_cast<float*>(malloc(sizeof(float) * StereoReverb::LEN_L));
    float* revR = static_cast<float*>(malloc(sizeof(float) * StereoReverb::LEN_R));
    if (revL && revR) s_reverb.init(revL, revR);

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

    i2sReady_ = (err == ESP_OK);
    if (!i2sReady_) {
        Serial.printf("[AUDIO] Erreur init I2S (%d) — moteur désactivé.\n", static_cast<int>(err));
        return false;
    }

    running_ = true;
    BaseType_t ok = xTaskCreatePinnedToCore(taskEntry, "stylo_dsp", 8192, this, 2, &s_audioTask, 1);
    if (ok != pdPASS) {
        running_ = false;
        Serial.println("[AUDIO] Échec création tâche DSP Core 1.");
        return false;
    }

    Serial.printf("[AUDIO] Moteur C++ 44.1 kHz stéréo (Control-Rate 5.5 kHz) prêt sur Core 1 (BCK=%d, LRCK=%d, DOUT=%d, bloc=%d ~5.8 ms)\n",
                  PIN_I2S_BCK, PIN_I2S_LRCK, PIN_I2S_DOUT, BLOCK_FRAMES);
    return true;
}

void AudioEngine::stop() {
    running_ = false;
    if (s_txChan) {
        i2s_channel_disable(s_txChan);
        i2s_del_channel(s_txChan);
        s_txChan = nullptr;
    }
    i2sReady_ = false;
}

void AudioEngine::noteOn(uint8_t keyIdx) {
    if (keyIdx > 19) return;
    taskENTER_CRITICAL(&s_mux);
    bool wasHeld = (s_heldMask != 0);
    s_heldMask |= (1u << keyIdx);
    s_lastKey = static_cast<int8_t>(keyIdx);

    if (params.tb.transposeOn) {
        params.tb.transposeSt = static_cast<int8_t>(static_cast<int>(keyIdx) - 3);
    }
    if (params.arpMod.on) {
        s_arpRoot = keyIdx;
        if (!s_arpActive) { s_arpActive = true; s_arpPos = 0; s_stepSampleCounter = 0; }
    } else {
        triggerActiveSynthNote(keyIdx, wasHeld, params);
    }
    taskEXIT_CRITICAL(&s_mux);
}

void AudioEngine::noteOff(uint8_t keyIdx) {
    if (keyIdx > 19) return;
    taskENTER_CRITICAL(&s_mux);
    s_heldMask &= ~(1u << keyIdx);

    if (params.arpMod.on) {
        if (s_heldMask == 0 && !params.arpMod.hold) {
            s_arpActive = false; s_arpGateSamples = 0;
            releaseActiveSynthAll(params);
        }
    } else if (params.engine == ENGINE_JUNO && params.juno.keyMode != JUNO_UNISON) {
        s_juno.noteOff(keyIdx);
    } else {
        if (s_heldMask != 0) {
            int fallback = 0;
            for (int i = 19; i >= 0; --i) if (s_heldMask & (1u << i)) { fallback = i; break; }
            triggerActiveSynthNote(fallback, true, params);
        } else {
            releaseActiveSynthAll(params);
        }
    }
    taskEXIT_CRITICAL(&s_mux);
}

void AudioEngine::allNotesOff() {
    taskENTER_CRITICAL(&s_mux);
    s_heldMask = 0; s_arpActive = false; s_arpGateSamples = 0;
    releaseActiveSynthAll(params);
    s_tb.silence();
    taskEXIT_CRITICAL(&s_mux);
}

void AudioEngine::setTrPlay(bool play) {
    taskENTER_CRITICAL(&s_mux);
    params.tr.play = play;
    if (play && !params.tb.play) { s_seqStep = 0; s_stepSampleCounter = 0; }
    taskEXIT_CRITICAL(&s_mux);
}

void AudioEngine::setTbPlay(bool play) {
    taskENTER_CRITICAL(&s_mux);
    params.tb.play = play;
    if (!play) s_tb.silence();
    else if (!params.tr.play) { s_seqStep = 0; s_stepSampleCounter = 0; }
    taskEXIT_CRITICAL(&s_mux);
}

void AudioEngine::triggerDrum(TrInstrument inst, bool accent) {
    if (inst >= TR_NUM_TRACKS) return;
    taskENTER_CRITICAL(&s_mux);
    if (inst == TR_CH) s_drums[TR_OH].choke();
    s_drums[inst].trig(inst, params.tr.tracks[inst], params.tr.is909, params.tr.accent, accent);
    if (inst == TR_BD && params.mixer.scDepth > 0) {
        if (params.mixer.scSynth) s_scSynth.trigger();
        if (params.mixer.scTb)    s_scTb.trigger();
    }
    taskEXIT_CRITICAL(&s_mux);
}

__attribute__((noinline))
void AudioEngine::renderBlock(int16_t* outInterleaved, int numFrames) {
    StudioParams p;
    taskENTER_CRITICAL(&s_mux);
    p = params;
    taskEXIT_CRITICAL(&s_mux);

    const bool clockActive = (p.tr.play || p.tb.play || (p.arpMod.on && s_arpActive));

    // Chemin ultra-rapide au repos complet : ~1 % CPU quand aucun instrument ni queue FX ne joue !
    if (!clockActive) {
        bool anyDrum = false;
        for (int ti = 0; ti < TR_NUM_TRACKS; ++ti) if (s_drums[ti].active) { anyDrum = true; break; }
        bool anySynth = (p.engine == ENGINE_STYLO   && s_stylo.isActive()) ||
                        (p.engine == ENGINE_MOOG    && s_moog.isActive()) ||
                        (p.engine == ENGINE_JUNO    && s_juno.isAnyActive()) ||
                        (p.engine == ENGINE_ODYSSEY && s_odyssey.isActive(p.odyssey)) ||
                        (p.engine == ENGINE_PROONE  && s_proone.isActive(p.proone));
        if (!anyDrum && !anySynth && !s_tb.isActive() && s_reverb.isIdle() && absf(s_driveCab.z) < 1e-5f) {
            memset(outInterleaved, 0, sizeof(int16_t) * numFrames * 2);
            compGrDb_ = 0.0f;
            return;
        }
    }

    s_comp.prepareBlock(p.mixer);
    const float scRelCR     = decayCoefMsCR(p.mixer.scRelMs, 3.2f);
    const float tbFNormCR   = decayCoefMsCR(static_cast<float>(p.tb.decay), 3.6f);
    const float tbFAccCR    = decayCoefMsCR(static_cast<float>(p.tb.decay) * 0.65f, 3.6f);
    const float styloAtkCR  = fastInv(4.0f * (0.001f * CTRL_RATE));
    const float styloDecCR  = decayCoefMsCR(30.0f, 3.5f);
    const float styloRelCR  = decayCoefMsCR(18.0f, 4.5f);

    MoogBlockCoefs   moogC;
    JunoBlockCoefs   junoC;
    ArpBlockCoefs    arpC;
    ProOneBlockCoefs proC;
    if (p.engine == ENGINE_MOOG)         s_moog.prepareBlock(p, moogC);
    else if (p.engine == ENGINE_JUNO)    s_juno.prepareBlock(p, junoC);
    else if (p.engine == ENGINE_ODYSSEY) s_odyssey.prepareBlock(p, arpC);
    else if (p.engine == ENGINE_PROONE)  s_proone.prepareBlock(p, proC);

    const float stepSecBase = 15.0f * fastInv(clampf(p.bpm, 60.0f, 180.0f));
    const int   baseStepSamples = static_cast<int>(stepSecBase * SAMPLE_RATE);

    const float gSynth  = p.mixer.synth.mute ? 0.0f : audioCurve(p.mixer.synth.vol);
    const float gTb     = p.mixer.tb.mute    ? 0.0f : audioCurve(p.mixer.tb.vol);
    const float gTr     = p.mixer.tr.mute    ? 0.0f : audioCurve(p.mixer.tr.vol);
    const float gRev    = audioCurve(p.mixer.reverb) * 0.65f;
    const float gMaster = audioCurve(p.mixer.master);
    const bool  drvOn   = (p.mixer.driveMode != DRIVE_OFF && p.mixer.drive > 1);
    const float cCab    = (p.mixer.driveMode == DRIVE_FUZZ) ? C_CAB_FUZZ : C_CAB_NORM;

    // Découpe en sous-blocs de CTRL_DIV = 8 échantillons (Control Rate 5.5 kHz + Audio Rate 44.1 kHz)
    for (int base = 0; base < numFrames; base += CTRL_DIV) {
        const int subN = (base + CTRL_DIV <= numFrames) ? CTRL_DIV : (numFrames - base);

        // 1. Horloge Master (résolution 8 échantillons = 0.18 ms -> imperceptible et ultra-léger !)
        if (clockActive) {
            s_stepSampleCounter -= subN;
            if (s_stepSampleCounter <= 0) {
                uint8_t stp = s_seqStep;
                currentStep_ = stp;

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
                    if (p.arpMod.div == 3 || p.arpMod.div == 4) { hit = true; }
                    else if (p.arpMod.div == 1) { hit = ((stp & 1) == 0); divSamples = baseStepSamples * 2; }
                    else if (p.arpMod.div == 0) { hit = ((stp & 3) == 0); divSamples = baseStepSamples * 4; }
                    else if (p.arpMod.div == 2) { hit = ((stp % 3) == 0); divSamples = (baseStepSamples * 4) / 3; }
                    if (hit) {
                        fireArpStep(p, (divSamples * p.arpMod.gate) / 100);
                        s_arpSubCounter = (p.arpMod.div == 4) ? 1 : 0;
                    }
                }
                s_seqStep = static_cast<uint8_t>((stp + 1) & 15);
            } else if (s_arpSubCounter == 1 && p.arpMod.on && s_arpActive && s_stepSampleCounter <= (baseStepSamples >> 1)) {
                s_arpSubCounter = 0;
                fireArpStep(p, ((baseStepSamples >> 1) * p.arpMod.gate) / 100);
            }
        }
        if (s_arpGateSamples > 0) {
            s_arpGateSamples -= subN;
            if (s_arpGateSamples <= 0) {
                s_arpGateSamples = 0;
                if (p.arpMod.on) releaseActiveSynthAll(p);
            }
        }

        // 2. Mise à jour Control Rate (5.5 kHz) : enveloppes, LFOs, fréquences, filtres, sidechain !
        switch (p.engine) {
            case ENGINE_STYLO:   s_stylo.updateCR(p, styloAtkCR, styloDecCR, styloRelCR); break;
            case ENGINE_MOOG:    s_moog.updateCR(p, moogC); break;
            case ENGINE_JUNO:    s_juno.updateCR(p, junoC); break;
            case ENGINE_ODYSSEY: s_odyssey.updateCR(p, arpC); break;
            case ENGINE_PROONE:  s_proone.updateCR(p, proC); break;
        }
        s_tb.updateCR(p.tb, tbFNormCR, tbFAccCR);
        s_scSynth.updateCR(p.mixer.scSynth ? p.mixer.scDepth : 0, scRelCR);
        s_scTb.updateCR(p.mixer.scTb ? p.mixer.scDepth : 0, scRelCR);

        const float gSynEff = gSynth * s_scSynth.curGain;
        const float gTbEff  = gTb * s_scTb.curGain;

        // 3. Boucle chaude Audio Rate (44.1 kHz, 8 échantillons ultra-rapides !)
        float subPeak = 0.0f;
        for (int j = 0; j < subN; ++j) {
            float synL = 0.0f, synR = 0.0f;
            switch (p.engine) {
                case ENGINE_STYLO:   synL = synR = s_stylo.stepAudio(); break;
                case ENGINE_MOOG:    synL = synR = s_moog.stepAudio(p.moog, moogC); break;
                case ENGINE_JUNO:    s_juno.stepAudio(p.juno, junoC, synL, synR); break;
                case ENGINE_ODYSSEY: synL = synR = s_odyssey.stepAudio(p.odyssey, arpC); break;
                case ENGINE_PROONE:  synL = synR = s_proone.stepAudio(p.proone, proC); break;
            }
            if (synL != 0.0f || synR != 0.0f) {
                synL = fastTanh(synL) * gSynEff;
                synR = fastTanh(synR) * gSynEff;
            }

            float tbSig = s_tb.stepAudio(p.tb) * gTbEff;

            float trSig = 0.0f;
            for (int ti = 0; ti < TR_NUM_TRACKS; ++ti) {
                if (s_drums[ti].active) trSig += s_drums[ti].stepAudio();
            }
            trSig *= gTr;

            float cleanL = 0.0f, cleanR = 0.0f;
            float drvIn  = 0.0f;
            float revL   = 0.0f, revR = 0.0f;

            if (drvOn && p.mixer.synth.drive) drvIn += (synL + synR) * 0.45f;
            else { cleanL += synL; cleanR += synR; }
            if (p.mixer.synth.reverb) { revL += synL * 0.85f; revR += synR * 0.85f; }

            if (drvOn && p.mixer.tb.drive) drvIn += tbSig * 0.85f;
            else { cleanL += tbSig; cleanR += tbSig; }
            if (p.mixer.tb.reverb) { revL += tbSig * 0.85f; revR += tbSig * 0.85f; }

            if (drvOn && p.mixer.tr.drive) drvIn += trSig * 0.85f;
            else { cleanL += trSig; cleanR += trSig; }
            if (p.mixer.tr.reverb) { revL += trSig * 0.85f; revR += trSig * 0.85f; }

            float drvOut = 0.0f;
            if (drvOn && (absf(drvIn) > 1e-6f || absf(s_driveCab.z) > 1e-6f)) {
                drvOut = s_driveCab.lpCoef(s_driveDc.hpCoef(processDriveSample(drvIn, p.mixer.driveMode, p.mixer.drive), C_DC_22), cCab);
            }

            float rOutL = 0.0f, rOutR = 0.0f;
            s_reverb.process(revL, revR, gRev, rOutL, rOutR);

            float mL = cleanL + drvOut + rOutL;
            float mR = cleanR + drvOut + rOutR;
            float pk = maxf(absf(mL), absf(mR));
            if (pk > subPeak) subPeak = pk;

            s_comp.applySample(mL, mR);
            mL = clampf(mL * gMaster, -1.0f, 1.0f);
            mR = clampf(mR * gMaster, -1.0f, 1.0f);

            const int idx = (base + j) * 2;
            outInterleaved[idx]     = static_cast<int16_t>(mL * 32760.0f);
            outInterleaved[idx + 1] = static_cast<int16_t>(mR * 32760.0f);
        }

        // Mise à jour enveloppe Compresseur Master au Control Rate (5.5 kHz)
        s_comp.updateCR(subPeak);
    }
    compGrDb_ = s_comp.lastGrDb;
}

void AudioEngine::audioTaskLoop() {
    int16_t pcm[BLOCK_FRAMES * 2];
    const float blockBudgetUs = (static_cast<float>(BLOCK_FRAMES) / SAMPLE_RATE) * 1e6f; // ~5805 µs

    while (running_) {
        int64_t t0 = esp_timer_get_time();
        renderBlock(pcm, BLOCK_FRAMES);
        int64_t dt = esp_timer_get_time() - t0;
        cpuLoadPct_ = cpuLoadPct_ * 0.90f + (static_cast<float>(dt) * (100.0f / blockBudgetUs)) * 0.10f;

        size_t written = 0;
        i2s_channel_write(s_txChan, pcm, sizeof(pcm), &written, pdMS_TO_TICKS(50));

        if (dt >= static_cast<int64_t>(blockBudgetUs * 0.85f)) {
            vTaskDelay(1);
        }
    }
}
