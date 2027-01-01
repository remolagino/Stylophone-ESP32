#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <esp_random.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "pinout.h"
#include "web_ui.h"
#include "audio_engine.h"

// Coupe automatiquement les logs texte pendant la capture binaire USB-CDC (STYA)
#define LOG_PRINTF(...)  do { if (!audioEngine.isUsbStreamEnabled()) Serial.printf(__VA_ARGS__); } while (0)
#define LOG_PRINTLN(msg) do { if (!audioEngine.isUsbStreamEnabled()) Serial.println(msg); } while (0)

enum LedMode : uint8_t { LED_BLINK = 0, LED_OCTAVE = 1, LED_RAINBOW = 2, LED_OFF = 3 };

static const char* ledModeToStr(LedMode m) {
    switch (m) {
        case LED_OFF:     return "off";
        case LED_OCTAVE:  return "octave";
        case LED_RAINBOW: return "rainbow";
        default:          return "blink";
    }
}

static LedMode parseLedMode(const char* s) {
    if (strcmp(s, "off") == 0)     return LED_OFF;
    if (strcmp(s, "octave") == 0)  return LED_OCTAVE;
    if (strcmp(s, "rainbow") == 0) return LED_RAINBOW;
    return LED_BLINK;
}

static inline int parseIntClamped(const char* s, int lo, int hi, int def) {
    if (!s || !*s) return def;
    char* end = nullptr;
    long v = strtol(s, &end, 10);
    if (end == s) return def;
    if (v < lo) return lo;
    if (v > hi) return hi;
    return static_cast<int>(v);
}

static inline float parseFloatClamped(const char* s, float lo, float hi, float def) {
    if (!s || !*s) return def;
    char* end = nullptr;
    float v = strtof(s, &end);
    if (end == s || !isfinite(v)) return def;
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static inline int8_t parseMoogRange(const char* s) {
    int v = parseIntClamped(s, -5, 2, 0);
    if (v == -5) return -5;
    if (v < -2) return -2;
    return static_cast<int8_t>(v);
}

// --- Configuration Réseau & Contrôle Exclusif : AP + STA + mDNS (stylophone.local) ---
static const char* AP_SSID          = "Stylophone-S3";
static const char* MDNS_HOST        = "stylophone";
static const char* DEFAULT_PIN      = "1972";
static const byte  DNS_PORT         = 53;
static const IPAddress AP_IP(192, 168, 4, 1);
static constexpr uint32_t PAIRING_WINDOW_MS = 25000UL;
static constexpr uint32_t AUX_LONG_PRESS_MS = 1800UL;
static constexpr uint32_t PIN_LOCKOUT_MS    = 15000UL;
static constexpr uint8_t  PIN_MAX_FAILS     = 5;

DNSServer dnsServer;
WebServer server(80);
Preferences prefs;

// --- État UI / LED / Réseau / Verrou de contrôle (l'état audio vit dans audioEngine.params) ---
struct AppState {
    LedMode  ledMode = LED_BLINK;
    uint32_t noteFlashUntil = 0;
    uint8_t  lastNote = 0;
    String   staSsid = "";
    bool     mdnsStarted = false;
    // Contrôle exclusif ESP32 (un seul appareil pilote le matériel ; les autres jouent en WebAudio local)
    String   ownerToken = "";
    String   masterPin  = DEFAULT_PIN;
    uint32_t pairingUntil = 0;
    uint32_t pairOkFlashUntil = 0;
    uint8_t  pinFailCount = 0;
    uint32_t pinLockUntil = 0;
} appState;

// --- Helpers de parsing zéro-allocation pour les paramètres envoyés par web/index.html ---
static OscWave parseWave(const char* s) {
    if (strcmp(s, "triangle") == 0) return WAVE_TRIANGLE;
    if (strcmp(s, "square") == 0)   return WAVE_SQUARE;
    if (strcmp(s, "pulse") == 0)    return WAVE_PULSE_WIDE;
    if (strcmp(s, "pulse_n") == 0)  return WAVE_PULSE_NARROW;
    return WAVE_SAW;
}

static DriveMode parseDriveMode(const char* s) {
    if (strcmp(s, "crunch") == 0) return DRIVE_CRUNCH;
    if (strcmp(s, "disto") == 0)  return DRIVE_DISTO;
    if (strcmp(s, "fuzz") == 0)   return DRIVE_FUZZ;
    return DRIVE_OFF;
}

static uint8_t parseArpChord(const char* s) {
    static const char* NAMES[12] = {
        "oct","pow","maj","min","maj7","min7","dom7","sus2","sus4","min9","dim7","phryg"
    };
    for (uint8_t i = 0; i < 12; ++i) if (strcmp(s, NAMES[i]) == 0) return i;
    return 3;
}

static uint8_t parseArpDir(const char* s) {
    if (strcmp(s, "down") == 0)    return 1;
    if (strcmp(s, "updn_ex") == 0) return 2;
    if (strcmp(s, "updn_in") == 0) return 3;
    if (strcmp(s, "rand") == 0)    return 4;
    return 0;
}

static uint8_t parseArpDiv(const char* s) {
    if (strcmp(s, "4") == 0)   return 0;
    if (strcmp(s, "8") == 0)   return 1;
    if (strcmp(s, "8t") == 0)  return 2;
    if (strcmp(s, "32") == 0)  return 4;
    if (strcmp(s, "316") == 0) return 5;
    if (strcmp(s, "332") == 0) return 6;
    return 3; // 16
}

static const char* engineToStr(SynthEngine e) {
    switch (e) {
        case ENGINE_STYLO:   return "stylo";
        case ENGINE_JUNO:    return "juno";
        case ENGINE_ODYSSEY: return "odyssey";
        case ENGINE_PROONE:  return "proone";
        default:             return "moog";
    }
}

// --- Pilotage LED RGB WS2812 intégrée sur Waveshare ESP32-S3-Zero (GPIO21) ---
// Cache la dernière couleur pour ne piloter le RMT que lors d'un vrai changement (économie Core 1 !)
void setLedRGB(uint8_t r, uint8_t g, uint8_t b) {
    static int16_t lastR = -1, lastG = -1, lastB = -1;
    if (r == lastR && g == lastG && b == lastB) return;
    lastR = r; lastG = g; lastB = b;
    rgbLedWrite(PIN_ONBOARD_LED, r, g, b);
}

void hsvToRgb(uint8_t h, uint8_t& r, uint8_t& g, uint8_t& b) {
    uint8_t region = h / 43;
    uint8_t rem = (h - (region * 43)) * 6;
    uint8_t val = 45;
    uint8_t q = (val * (255 - rem)) >> 8;
    uint8_t t = (val * rem) >> 8;
    switch (region) {
        case 0: r = val; g = t;   b = 0;   break;
        case 1: r = q;   g = val; b = 0;   break;
        case 2: r = 0;   g = val; b = t;   break;
        case 3: r = 0;   g = q;   b = val; break;
        case 4: r = t;   g = 0;   b = val; break;
        default: r = val; g = 0;  b = q;   break;
    }
}

// --- Contrôle exclusif (Appairage physique bouton AUX + Code PIN maître NVS) ---
static bool isPairingActive() {
    return appState.pairingUntil != 0 && static_cast<int32_t>(appState.pairingUntil - millis()) > 0;
}

static uint32_t pairingRemainingSec() {
    if (!isPairingActive()) return 0;
    return (appState.pairingUntil - millis() + 999UL) / 1000UL;
}

static bool secureEquals(const String& a, const String& b) {
    if (a.length() == 0 || a.length() != b.length()) return false;
    uint8_t diff = 0;
    for (size_t i = 0; i < a.length(); ++i) {
        diff |= static_cast<uint8_t>(a[i] ^ b[i]);
    }
    return diff == 0;
}

static String generateRandomToken() {
    char buf[33];
    snprintf(buf, sizeof(buf), "%08lx%08lx%08lx%08lx",
             static_cast<unsigned long>(esp_random()),
             static_cast<unsigned long>(esp_random()),
             static_cast<unsigned long>(esp_random()),
             static_cast<unsigned long>(esp_random()));
    return String(buf);
}

static void loadAuthFromNvs() {
    prefs.begin("auth", true);
    appState.ownerToken = prefs.getString("token", "");
    appState.masterPin  = prefs.getString("pin", DEFAULT_PIN);
    prefs.end();
    if (appState.masterPin.length() < 4) appState.masterPin = DEFAULT_PIN;
}

static void saveOwnerTokenToNvs(const String& tok) {
    appState.ownerToken = tok;
    prefs.begin("auth", false);
    prefs.putString("token", tok);
    prefs.end();
}

static void saveMasterPinToNvs(const String& pin) {
    appState.masterPin = pin;
    prefs.begin("auth", false);
    prefs.putString("pin", pin);
    prefs.end();
}

static void startPairingWindow(const char* src) {
    appState.pairingUntil = millis() + PAIRING_WINDOW_MS;
    LOG_PRINTF("[Auth] Fenêtre d'appairage ouverte (%lus, source: %s) — LED bleue clignotante.\n",
               static_cast<unsigned long>(PAIRING_WINDOW_MS / 1000UL), src);
}

static String getRequestToken() {
    String tok = server.header("X-Stylo-Token");
    if (tok.isEmpty() && server.hasArg("token")) tok = server.arg("token");
    tok.trim();
    return tok;
}

static bool isRequestOwner() {
    if (appState.ownerToken.length() < 16) return false;
    return secureEquals(getRequestToken(), appState.ownerToken);
}

static bool requireOwner() {
    if (isRequestOwner()) return true;
    server.send(403, "application/json", "{\"ok\":false,\"error\":\"guest_mode\"}");
    return false;
}

// Bouton physique AUX (GPIO11, actif bas) : appui court = Play/Stop TR, appui long 1.8 s = Appairage Contrôle 25 s
static void pollAuxButton() {
    static bool     lastRaw = true;
    static bool     pressed = false;
    static bool     longFired = false;
    static uint32_t lastEdgeMs = 0;
    static uint32_t pressStartMs = 0;

    bool raw = (digitalRead(PIN_BTN_AUX) == HIGH);
    uint32_t now = millis();
    if (raw != lastRaw) {
        lastRaw = raw;
        lastEdgeMs = now;
    }
    if ((now - lastEdgeMs) < 35UL) return;

    bool isDown = !raw;
    if (isDown && !pressed) {
        pressed = true;
        longFired = false;
        pressStartMs = now;
    } else if (isDown && pressed && !longFired && (now - pressStartMs) >= AUX_LONG_PRESS_MS) {
        longFired = true;
        startPairingWindow("bouton AUX");
    } else if (!isDown && pressed) {
        uint32_t held = now - pressStartMs;
        pressed = false;
        if (!longFired && held >= 40UL && held < 800UL) {
            bool nextPlay = !audioEngine.params.tr.play;
            audioEngine.setTrPlay(nextPlay);
            LOG_PRINTF("[AUX] TR-808/909 -> %s\n", nextPlay ? "PLAY" : "STOP");
        }
    }
}

void updateLed() {
    uint32_t now = millis();

    // Retour visuel prioritaire : confirmation appairage (vert) & fenêtre d'appairage ouverte (bleu/cyan)
    if (appState.pairOkFlashUntil != 0 && static_cast<int32_t>(appState.pairOkFlashUntil - now) > 0) {
        setLedRGB(0, 85, 22);
        return;
    }
    if (isPairingActive()) {
        bool on = ((now / 120UL) % 2UL) == 0;
        setLedRGB(0, on ? 38 : 3, on ? 85 : 14);
        return;
    }

    if (appState.noteFlashUntil != 0 && static_cast<int32_t>(appState.noteFlashUntil - now) > 0) {
        uint8_t r, g, b;
        hsvToRgb(static_cast<uint8_t>(appState.lastNote * 12), r, g, b);
        setLedRGB(r * 2, g * 2, b * 2);
        return;
    }

    if (audioEngine.params.tr.play || audioEngine.params.tb.play) {
        int bpmInt = static_cast<int>(audioEngine.params.bpm);
        if (bpmInt < 60) bpmInt = 60; else if (bpmInt > 180) bpmInt = 180;
        uint32_t beatMs = 60000UL / static_cast<uint32_t>(bpmInt);
        bool pulse = (now % beatMs) < 80;
        setLedRGB(pulse ? 55 : 4, pulse ? 18 : 2, 0);
        return;
    }

    if (appState.ledMode == LED_OFF) {
        setLedRGB(0, 0, 0);
    } else if (appState.ledMode == LED_BLINK) {
        bool on = ((now / 500) % 2) == 0;
        setLedRGB(on ? 40 : 0, on ? 30 : 0, on ? 5 : 0);
    } else if (appState.ledMode == LED_RAINBOW) {
        uint8_t r, g, b;
        hsvToRgb(static_cast<uint8_t>((now / 15) & 0xFF), r, g, b);
        setLedRGB(r, g, b);
    } else {
        switch (audioEngine.params.octave) {
            case -2: setLedRGB(0,  10, 45); break;
            case -1: setLedRGB(0,  35, 35); break;
            case  0: setLedRGB(40, 30,  5); break;
            case  1: setLedRGB(45, 18,  0); break;
            default: setLedRGB(50,  5,  5); break;
        }
    }
}

// --- Gestion Wi-Fi STA & mDNS ---
String jsonEscape(const String& s) {
    String out;
    out.reserve(s.length() + 4);
    for (size_t i = 0; i < s.length(); ++i) {
        unsigned char uc = static_cast<unsigned char>(s[i]);
        if (uc < 0x20u) { out += ' '; continue; }
        if (uc == '"' || uc == '\\') out += '\\';
        out += static_cast<char>(uc);
    }
    return out;
}

void startMdnsIfReady() {
    if (!appState.mdnsStarted && WiFi.status() == WL_CONNECTED) {
        if (MDNS.begin(MDNS_HOST)) {
            MDNS.addService("http", "tcp", 80);
            appState.mdnsStarted = true;
            LOG_PRINTF("[mDNS] Actif -> http://%s.local/ (IP: %s)\n",
                       MDNS_HOST, WiFi.localIP().toString().c_str());
        } else {
            LOG_PRINTLN("[mDNS] Échec démarrage mDNS");
        }
    }
}

void connectSavedWifi() {
    prefs.begin("wifi", true);
    String ssid = prefs.getString("ssid", "");
    String pass = prefs.getString("pass", "");
    prefs.end();

    appState.staSsid = ssid;
    if (ssid.isEmpty()) {
        Serial.println("[WiFi] Aucun réseau enregistré (mode AP seul).");
        return;
    }

    Serial.printf("[WiFi] Connexion à '%s'...\n", ssid.c_str());
    WiFi.setHostname(MDNS_HOST);
    WiFi.begin(ssid.c_str(), pass.c_str());

    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && (millis() - t0) < 8000) {
        delay(200);
        Serial.print(".");
    }
    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
        Serial.printf("[WiFi] Connecté ! IP = %s\n", WiFi.localIP().toString().c_str());
        startMdnsIfReady();
    } else {
        Serial.println("[WiFi] Impossible de joindre le réseau (AP Stylophone-S3 reste actif).");
    }
}

// --- Handlers HTTP & Portail Captif ---
void handleRoot() {
    server.sendHeader("Content-Encoding", "gzip");
    server.sendHeader("Cache-Control", "no-cache");
    server.sendHeader("Vary", "Accept-Encoding");
    server.send_P(200, "text/html; charset=utf-8",
                  reinterpret_cast<const char*>(WEB_UI_HTML_GZ),
                  WEB_UI_HTML_GZ_LEN);
}

void handleState() {
    bool connected = (WiFi.status() == WL_CONNECTED);
    bool owner     = isRequestOwner();
    bool hasOwner  = (appState.ownerToken.length() >= 16);
    bool pairing   = isPairingActive();
    const StudioParams& p = audioEngine.params;
    String ssidEsc = owner ? jsonEscape(connected ? WiFi.SSID() : appState.staSsid) : String("");
    String ipStr   = connected ? WiFi.localIP().toString() : String("");
    char buf[540];
    snprintf(buf, sizeof(buf),
             "{\"isOwner\":%s,\"hasOwner\":%s,\"pairing\":%s,\"pairingLeft\":%lu,"
             "\"octave\":%d,\"wave\":%u,\"vibrato\":%u,\"reverb\":%u,\"bpm\":%d,"
             "\"trPlay\":%d,\"ledMode\":\"%s\",\"engine\":\"%s\","
             "\"audioReady\":%s,\"audioCpu\":%.1f,\"compGr\":%.1f,"
             "\"wifiConnected\":%s,\"wifiSsid\":\"%s\",\"wifiIp\":\"%s\",\"mdns\":\"http://%s.local\"}",
             owner ? "true" : "false",
             hasOwner ? "true" : "false",
             pairing ? "true" : "false",
             static_cast<unsigned long>(pairingRemainingSec()),
             static_cast<int>(p.octave),
             static_cast<unsigned>(p.styloWave),
             static_cast<unsigned>(p.styloVibrato),
             static_cast<unsigned>(p.mixer.reverb),
             static_cast<int>(p.bpm),
             (p.tr.play || p.tb.play) ? 1 : 0,
             ledModeToStr(appState.ledMode),
             engineToStr(p.engine),
             audioEngine.isI2sRunning() ? "true" : "false",
             audioEngine.getCpuLoadPct(),
             audioEngine.getCompGrDb(),
             connected ? "true" : "false",
             ssidEsc.c_str(),
             ipStr.c_str(),
             MDNS_HOST);
    server.send(200, "application/json", buf);
}

void handleAuthClaim() {
    String mode = server.arg("mode");
    String pin  = server.arg("pin");
    pin.trim();

    bool authorized = false;
    const char* method = "";
    if (mode == "pair") {
        if (isPairingActive()) {
            authorized = true;
            method = "bouton AUX";
        } else {
            server.send(403, "application/json", "{\"ok\":false,\"error\":\"pairing_closed\"}");
            return;
        }
    } else if (pin.length() > 0) {
        uint32_t now = millis();
        if (appState.pinLockUntil != 0 && static_cast<int32_t>(appState.pinLockUntil - now) > 0) {
            uint32_t waitSec = (appState.pinLockUntil - now + 999UL) / 1000UL;
            server.send(429, "application/json",
                        "{\"ok\":false,\"error\":\"locked\",\"retryAfter\":" + String(waitSec) + "}");
            return;
        }
        if (secureEquals(pin, appState.masterPin)) {
            authorized = true;
            method = "PIN maître";
            appState.pinFailCount = 0;
            appState.pinLockUntil = 0;
        } else {
            appState.pinFailCount++;
            if (appState.pinFailCount >= PIN_MAX_FAILS) {
                appState.pinLockUntil = now + PIN_LOCKOUT_MS;
                appState.pinFailCount = 0;
                LOG_PRINTLN("[Auth] Trop de tentatives PIN erronées -> verrouillage 15s.");
                server.send(429, "application/json", "{\"ok\":false,\"error\":\"locked\",\"retryAfter\":15}");
            } else {
                LOG_PRINTF("[Auth] Code PIN refusé (%u/%u).\n",
                           static_cast<unsigned>(appState.pinFailCount),
                           static_cast<unsigned>(PIN_MAX_FAILS));
                server.send(403, "application/json", "{\"ok\":false,\"error\":\"bad_pin\"}");
            }
            return;
        }
    } else {
        server.send(400, "application/json", "{\"ok\":false,\"error\":\"missing_auth\"}");
        return;
    }

    if (authorized) {
        String tok = generateRandomToken();
        saveOwnerTokenToNvs(tok);
        appState.pairingUntil = 0;
        appState.pairOkFlashUntil = millis() + 700UL;
        audioEngine.allNotesOff();
        LOG_PRINTF("[Auth] Nouveau contrôleur ESP32 autorisé (%s). Anciens appareils passés en Invité.\n", method);
        server.send(200, "application/json", "{\"ok\":true,\"token\":\"" + tok + "\"}");
    }
}

void handleAuthRelease() {
    if (!requireOwner()) return;
    saveOwnerTokenToNvs("");
    audioEngine.allNotesOff();
    LOG_PRINTLN("[Auth] Contrôle libéré par le propriétaire -> mode Invité pour tous.");
    server.send(200, "application/json", "{\"ok\":true}");
}

void handleAuthPin() {
    if (!requireOwner()) return;
    String newPin = server.arg("pin");
    newPin.trim();
    if (newPin.length() < 4 || newPin.length() > 8) {
        server.send(400, "application/json", "{\"ok\":false,\"error\":\"pin_length\"}");
        return;
    }
    for (size_t i = 0; i < newPin.length(); ++i) {
        if (newPin[i] < '0' || newPin[i] > '9') {
            server.send(400, "application/json", "{\"ok\":false,\"error\":\"pin_digits\"}");
            return;
        }
    }
    saveMasterPinToNvs(newPin);
    LOG_PRINTLN("[Auth] Code PIN maître mis à jour en NVS.");
    server.send(200, "application/json", "{\"ok\":true}");
}

void handleSet() {
    if (!requireOwner()) return;
    StudioParams& p = audioEngine.params;
    MoogParams&    m  = p.moog;
    JunoParams&    j  = p.juno;
    OdysseyParams& o  = p.odyssey;
    ProOneParams&  po = p.proone;
    MixerParams&   mx = p.mixer;

    int  pendNote = -1, pendRel = -1, pendNoteOff = -2;
    int  pendTrPlay = -1, pendTbPlay = -1, pendArpHold = -1;
    bool needSynthOff = false;
    bool paramsDirty  = false;

    const int argc = server.args();
    for (int i = 0; i < argc; ++i) {
        const String& kStr = server.argName(i);
        const String& vStr = server.arg(i);
        const char* k = kStr.c_str();
        const char* v = vStr.c_str();
        if (!k || !*k) continue;

        const char c0 = k[0];
        if (c0 == 'j' && k[1] == '_') {
            // --- Roland Juno-6/106 ---
            const char* sub = k + 2;
            paramsDirty = true;
            if      (strcmp(sub, "range") == 0)    j.range    = static_cast<int8_t>(parseIntClamped(v, -1, 1, 0));
            else if (strcmp(sub, "sqr") == 0)      j.sqr      = (atoi(v) != 0);
            else if (strcmp(sub, "saw") == 0)      j.saw      = (atoi(v) != 0);
            else if (strcmp(sub, "pwmm") == 0)     j.pwmMode  = (strcmp(v, "man") == 0) ? PWM_MAN : ((strcmp(v, "env") == 0) ? PWM_ENV : PWM_LFO);
            else if (strcmp(sub, "pwm") == 0)      j.pwm      = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 0));
            else if (strcmp(sub, "sub") == 0)      j.sub      = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 0));
            else if (strcmp(sub, "noise") == 0)    j.noise    = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 0));
            else if (strcmp(sub, "lfoRate") == 0)  j.lfoRate  = parseFloatClamped(v, 0.1f, 30.0f, 3.0f);
            else if (strcmp(sub, "lfoDelay") == 0) j.lfoDelay = static_cast<uint16_t>(parseIntClamped(v, 0, 2000, 0));
            else if (strcmp(sub, "lfoDepth") == 0) j.lfoDepth = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 0));
            else if (strcmp(sub, "hpf") == 0)      j.hpf      = static_cast<uint8_t>(parseIntClamped(v, 0, 3, 1));
            else if (strcmp(sub, "cutoff") == 0)   j.cutoff   = parseFloatClamped(v, 40.0f, 14000.0f, 2400.0f);
            else if (strcmp(sub, "reso") == 0)     j.reso     = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 0));
            else if (strcmp(sub, "pol") == 0)      j.envPol   = (atoi(v) < 0) ? -1 : 1;
            else if (strcmp(sub, "envMod") == 0)   j.envMod   = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 0));
            else if (strcmp(sub, "vcfLfo") == 0)   j.vcfLfo   = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 0));
            else if (strcmp(sub, "kybd") == 0)     j.kybd     = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 0));
            else if (strcmp(sub, "vca") == 0)      j.vcaGate  = (strcmp(v, "gate") == 0);
            else if (strcmp(sub, "chorus") == 0)   j.chorus   = static_cast<uint8_t>(parseIntClamped(v, 0, 3, 0));
            else if (strcmp(sub, "a") == 0)        j.a        = static_cast<uint16_t>(parseIntClamped(v, 1, 3000, 10));
            else if (strcmp(sub, "d") == 0)        j.d        = static_cast<uint16_t>(parseIntClamped(v, 10, 4000, 300));
            else if (strcmp(sub, "s") == 0)        j.s        = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 70));
            else if (strcmp(sub, "r") == 0)        j.r        = static_cast<uint16_t>(parseIntClamped(v, 10, 4000, 400));
            else if (strcmp(sub, "km") == 0)       j.keyMode  = (strcmp(v, "unison") == 0) ? JUNO_UNISON : ((strcmp(v, "poly2") == 0) ? JUNO_POLY2 : JUNO_POLY1);
            else if (strcmp(sub, "porta") == 0)    j.porta    = static_cast<uint16_t>(parseIntClamped(v, 0, 600, 0));
            else if (strcmp(sub, "bendDco") == 0)  j.bendDco  = static_cast<uint8_t>(parseIntClamped(v, 0, 12, 2));
            else if (strcmp(sub, "bendVcf") == 0)  j.bendVcf  = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 0));
            else if (strcmp(sub, "modDco") == 0)   j.modDco   = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 0));
            else if (strcmp(sub, "modVcf") == 0)   j.modVcf   = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 0));
            else if (strcmp(sub, "modPwm") == 0)   j.modPwm   = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 0));
        } else if (c0 == 'a' && k[1] == '_') {
            // --- ARP Odyssey Rev 3 ---
            const char* sub = k + 2;
            paramsDirty = true;
            if      (strcmp(sub, "lfoRate") == 0)      o.lfoRate      = parseFloatClamped(v, 0.2f, 20.0f, 5.0f);
            else if (strcmp(sub, "lfoKeySync") == 0)   o.lfoKeySync   = (atoi(v) != 0);
            else if (strcmp(sub, "lfoTempoSync") == 0) o.lfoTempoSync = (atoi(v) != 0);
            else if (strcmp(sub, "sh1") == 0)          o.sh1          = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 0));
            else if (strcmp(sub, "sh1Src") == 0)       o.sh1Sqr       = (strcmp(v, "vco1_sqr") == 0);
            else if (strcmp(sub, "sh2") == 0)          o.sh2          = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 0));
            else if (strcmp(sub, "sh2Src") == 0)       o.sh2Vco2      = (strcmp(v, "vco2_sqr") == 0);
            else if (strcmp(sub, "shTrig") == 0)       o.shTrigKybd   = (strcmp(v, "kybd") == 0);
            else if (strcmp(sub, "lag") == 0)          o.lag          = static_cast<uint16_t>(parseIntClamped(v, 0, 500, 0));
            else if (strcmp(sub, "noiseType") == 0)    o.noisePink    = (strcmp(v, "pink") == 0);
            else if (strcmp(sub, "porta") == 0)        o.porta        = static_cast<uint16_t>(parseIntClamped(v, 0, 600, 0));
            else if (strcmp(sub, "duo") == 0)          o.duo          = (atoi(v) != 0);
            else if (strcmp(sub, "v1Coarse") == 0)     o.v1Coarse     = static_cast<int8_t>(parseIntClamped(v, -24, 24, 0));
            else if (strcmp(sub, "v1Fine") == 0)       o.v1Fine       = static_cast<int16_t>(parseIntClamped(v, -400, 400, 0));
            else if (strcmp(sub, "v1Kybd") == 0)       o.v1Kybd       = (atoi(v) != 0);
            else if (strcmp(sub, "v1Wav") == 0)        o.v1Wav        = (strcmp(v, "pulse") == 0) ? WAVE_PULSE_WIDE : WAVE_SAW;
            else if (strcmp(sub, "v1Fm1") == 0)        o.v1Fm1        = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 0));
            else if (strcmp(sub, "v1Fm1Src") == 0)     o.v1Fm1Sqr     = (strcmp(v, "lfo_sqr") == 0);
            else if (strcmp(sub, "v1Fm2") == 0)        o.v1Fm2        = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 0));
            else if (strcmp(sub, "v1Fm2Src") == 0)     o.v1Fm2Adsr    = (strcmp(v, "adsr") == 0);
            else if (strcmp(sub, "v1Pw") == 0)         o.v1Pw         = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 0));
            else if (strcmp(sub, "v1Pwm") == 0)        o.v1Pwm        = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 0));
            else if (strcmp(sub, "v1PwmSrc") == 0)     o.v1PwmAdsr    = (strcmp(v, "adsr") == 0);
            else if (strcmp(sub, "v2Coarse") == 0)     o.v2Coarse     = static_cast<int8_t>(parseIntClamped(v, -24, 24, 0));
            else if (strcmp(sub, "v2Fine") == 0)       o.v2Fine       = static_cast<int16_t>(parseIntClamped(v, -400, 400, 0));
            else if (strcmp(sub, "sync") == 0)         o.sync         = (atoi(v) != 0);
            else if (strcmp(sub, "v2Wav") == 0)        o.v2Wav        = (strcmp(v, "pulse") == 0) ? WAVE_PULSE_WIDE : WAVE_SAW;
            else if (strcmp(sub, "v2Fm1") == 0)        o.v2Fm1        = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 0));
            else if (strcmp(sub, "v2Fm1Src") == 0)     o.v2Fm1ShMix   = (strcmp(v, "sh_mix") == 0);
            else if (strcmp(sub, "v2Fm2") == 0)        o.v2Fm2        = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 0));
            else if (strcmp(sub, "v2Fm2Src") == 0)     o.v2Fm2Adsr    = (strcmp(v, "adsr") == 0);
            else if (strcmp(sub, "v2Pw") == 0)         o.v2Pw         = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 0));
            else if (strcmp(sub, "v2Pwm") == 0)        o.v2Pwm        = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 0));
            else if (strcmp(sub, "v2PwmSrc") == 0)     o.v2PwmAdsr    = (strcmp(v, "adsr") == 0);
            else if (strcmp(sub, "m1") == 0 || strcmp(sub, "mV1") == 0) o.mV1 = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 80));
            else if (strcmp(sub, "m2") == 0 || strcmp(sub, "mV2") == 0) o.mV2 = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 80));
            else if (strcmp(sub, "mAux") == 0)         o.mAux         = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 0));
            else if (strcmp(sub, "auxSrc") == 0) {
                if      (strcmp(v, "ring") == 0)  o.auxRing = true;
                else if (strcmp(v, "noise") == 0) o.auxRing = false;
                else if (strcmp(v, "pink") == 0)  { o.auxRing = false; o.noisePink = true; }
                else if (strcmp(v, "white") == 0) { o.auxRing = false; o.noisePink = false; }
            }
            else if (strcmp(sub, "rev") == 0 || strcmp(sub, "vcfRev") == 0) o.vcfRev = static_cast<uint8_t>(parseIntClamped(v, 1, 3, 3));
            else if (strcmp(sub, "cut") == 0)          o.cut          = parseFloatClamped(v, 16.0f, 16000.0f, 1800.0f);
            else if (strcmp(sub, "res") == 0)          o.res          = static_cast<uint8_t>(parseIntClamped(v, 0, 95, 20));
            else if (strcmp(sub, "vcfM0Src") == 0)     o.vcfM0ShMix   = (strcmp(v, "sh_mix") == 0);
            else if (strcmp(sub, "kybd") == 0)         o.kybd         = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 50));
            else if (strcmp(sub, "vcfM1Src") == 0)     o.vcfM1Src     = (strcmp(v, "lfo") == 0) ? 1 : 0;
            else if (strcmp(sub, "vcfM1") == 0)        o.vcfM1        = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 0));
            else if (strcmp(sub, "vcfM2Src") == 0)     o.vcfM2Ar      = (strcmp(v, "ar") == 0);
            else if (strcmp(sub, "vcfM2") == 0)        o.vcfM2        = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 0));
            else if (strcmp(sub, "hpf") == 0)          o.hpf          = parseFloatClamped(v, 16.0f, 16000.0f, 20.0f);
            else if (strcmp(sub, "drive") == 0)        o.drive        = (atoi(v) != 0 || strcmp(v, "true") == 0);
            else if (strcmp(sub, "vcaGain") == 0)      o.vcaGain      = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 0));
            else if (strcmp(sub, "vcaLvl") == 0)       o.vcaLvl       = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 100));
            else if (strcmp(sub, "vcaEnv") == 0)       o.vcaAr        = (strcmp(v, "ar") == 0);
            else if (strcmp(sub, "adsrTrig") == 0)     o.adsrLfoRpt   = (strcmp(v, "lfo") == 0);
            else if (strcmp(sub, "arTrig") == 0)       o.arLfoRpt     = (strcmp(v, "lfo") == 0);
            else if (strcmp(sub, "repeatMode") == 0)   o.autoRepeat   = (strcmp(v, "auto") == 0);
            else if (strcmp(sub, "a") == 0)            o.a            = static_cast<uint16_t>(parseIntClamped(v, 1, 3000, 10));
            else if (strcmp(sub, "d") == 0)            o.d            = static_cast<uint16_t>(parseIntClamped(v, 10, 4000, 300));
            else if (strcmp(sub, "s") == 0)            o.s            = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 70));
            else if (strcmp(sub, "r") == 0)            o.r            = static_cast<uint16_t>(parseIntClamped(v, 10, 4000, 300));
            else if (strcmp(sub, "arA") == 0)          o.arA          = static_cast<uint16_t>(parseIntClamped(v, 1, 2000, 10));
            else if (strcmp(sub, "arR") == 0)          o.arR          = static_cast<uint16_t>(parseIntClamped(v, 10, 3000, 300));
        } else if (c0 == 'p' && k[1] == '_') {
            // --- Sequential Circuits Pro-One ---
            const char* sub = k + 2;
            paramsDirty = true;
            if      (strcmp(sub, "mFilAmt") == 0)   po.mFilAmt   = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 0));
            else if (strcmp(sub, "mFilWh") == 0)    po.mFilWh    = (atoi(v) != 0);
            else if (strcmp(sub, "mOscBAmt") == 0)  po.mOscBAmt  = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 0));
            else if (strcmp(sub, "mOscBWh") == 0)   po.mOscBWh   = (atoi(v) != 0);
            else if (strcmp(sub, "mLfoAmt") == 0)   po.mLfoAmt   = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 0));
            else if (strcmp(sub, "mLfoWh") == 0)    po.mLfoWh    = (atoi(v) != 0);
            else if (strcmp(sub, "dAFreq") == 0)    po.dAFreq    = static_cast<uint8_t>(parseIntClamped(v, 0, 2, 0));
            else if (strcmp(sub, "dAPw") == 0)      po.dAPw      = static_cast<uint8_t>(parseIntClamped(v, 0, 2, 0));
            else if (strcmp(sub, "dBFreq") == 0)    po.dBFreq    = static_cast<uint8_t>(parseIntClamped(v, 0, 2, 0));
            else if (strcmp(sub, "dBPw") == 0)      po.dBPw      = static_cast<uint8_t>(parseIntClamped(v, 0, 2, 0));
            else if (strcmp(sub, "dFilt") == 0)     po.dFilt     = static_cast<uint8_t>(parseIntClamped(v, 0, 2, 0));
            else if (strcmp(sub, "aFreq") == 0)     po.aFreq     = static_cast<int16_t>(parseIntClamped(v, -1200, 1200, 0));
            else if (strcmp(sub, "aOct") == 0)      po.aOct      = static_cast<uint8_t>(parseIntClamped(v, 0, 3, 1));
            else if (strcmp(sub, "aSaw") == 0)      po.aSaw      = (atoi(v) != 0);
            else if (strcmp(sub, "aPulse") == 0)    po.aPulse    = (atoi(v) != 0);
            else if (strcmp(sub, "aPw") == 0)       po.aPw       = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 50));
            else if (strcmp(sub, "sync") == 0)      po.sync      = (atoi(v) != 0);
            else if (strcmp(sub, "bFreq") == 0)     po.bFreq     = static_cast<int16_t>(parseIntClamped(v, -1200, 1200, 0));
            else if (strcmp(sub, "bOct") == 0)      po.bOct      = static_cast<uint8_t>(parseIntClamped(v, 0, 3, 1));
            else if (strcmp(sub, "bSaw") == 0)      po.bSaw      = (atoi(v) != 0);
            else if (strcmp(sub, "bTri") == 0)      po.bTri      = (atoi(v) != 0);
            else if (strcmp(sub, "bPulse") == 0)    po.bPulse    = (atoi(v) != 0);
            else if (strcmp(sub, "bPw") == 0)       po.bPw       = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 50));
            else if (strcmp(sub, "bLoFreq") == 0)   po.bLoFreq   = (atoi(v) != 0);
            else if (strcmp(sub, "bKybd") == 0)     po.bKybd     = (atoi(v) != 0);
            else if (strcmp(sub, "lfoRate") == 0)   po.lfoRate   = parseFloatClamped(v, 0.1f, 25.0f, 4.0f);
            else if (strcmp(sub, "lfoSaw") == 0)    po.lfoSaw    = (atoi(v) != 0);
            else if (strcmp(sub, "lfoTri") == 0)    po.lfoTri    = (atoi(v) != 0);
            else if (strcmp(sub, "lfoSqr") == 0)    po.lfoSqr    = (atoi(v) != 0);
            else if (strcmp(sub, "mixA") == 0)      po.mixA      = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 80));
            else if (strcmp(sub, "mixB") == 0)      po.mixB      = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 80));
            else if (strcmp(sub, "mixNoise") == 0)  po.mixNoise  = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 0));
            else if (strcmp(sub, "glide") == 0)     po.glide     = static_cast<uint16_t>(parseIntClamped(v, 0, 600, 0));
            else if (strcmp(sub, "autoGlide") == 0) po.autoGlide = (atoi(v) != 0);
            else if (strcmp(sub, "retrig") == 0)    po.retrig    = (atoi(v) != 0);
            else if (strcmp(sub, "repeat") == 0)    po.repeat    = (atoi(v) != 0);
            else if (strcmp(sub, "drone") == 0)     po.drone     = (atoi(v) != 0);
            else if (strcmp(sub, "cut") == 0)       po.cut       = parseFloatClamped(v, 30.0f, 15000.0f, 1800.0f);
            else if (strcmp(sub, "res") == 0)       po.res       = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 20));
            else if (strcmp(sub, "envAmt") == 0)    po.envAmt    = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 50));
            else if (strcmp(sub, "kybd") == 0)      po.kybd      = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 50));
            else if (strcmp(sub, "fA") == 0)        po.fA        = static_cast<uint16_t>(parseIntClamped(v, 2, 2000, 5));
            else if (strcmp(sub, "fD") == 0)        po.fD        = static_cast<uint16_t>(parseIntClamped(v, 15, 3000, 250));
            else if (strcmp(sub, "fS") == 0)        po.fS        = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 30));
            else if (strcmp(sub, "fR") == 0)        po.fR        = static_cast<uint16_t>(parseIntClamped(v, 15, 3000, 250));
            else if (strcmp(sub, "aA") == 0)        po.aA        = static_cast<uint16_t>(parseIntClamped(v, 2, 2000, 5));
            else if (strcmp(sub, "aD") == 0)        po.aD        = static_cast<uint16_t>(parseIntClamped(v, 15, 3000, 250));
            else if (strcmp(sub, "aS") == 0)        po.aS        = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 75));
            else if (strcmp(sub, "aR") == 0)        po.aR        = static_cast<uint16_t>(parseIntClamped(v, 15, 3000, 200));
            else if (strcmp(sub, "vol") == 0)       po.vol       = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 80));
            else if (strcmp(sub, "tune") == 0)      po.tune      = static_cast<int8_t>(parseIntClamped(v, -100, 100, 0));
            else if (strcmp(sub, "pitchWh") == 0)   p.pitchBend  = parseFloatClamped(v, -100.0f, 100.0f, 0.0f) * 0.01f;
            else if (strcmp(sub, "modWh") == 0)     p.modWheel   = parseFloatClamped(v, 0.0f, 100.0f, 0.0f) * 0.01f;
        } else if (c0 == 'm' && k[1] == 'x' && k[2] == '_') {
            // --- Mixer + Drive + Reverb + Compresseur Master + Sidechain Kick ---
            const char* sub = k + 3;
            paramsDirty = true;
            if      (strcmp(sub, "synth_v") == 0)      mx.synth.vol    = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 80));
            else if (strcmp(sub, "synth_drive") == 0)  mx.synth.drive  = (atoi(v) != 0);
            else if (strcmp(sub, "synth_reverb") == 0) mx.synth.reverb = (atoi(v) != 0);
            else if (strcmp(sub, "synth_m") == 0)      mx.synth.mute   = (atoi(v) != 0);
            else if (strcmp(sub, "tb_v") == 0)         mx.tb.vol       = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 75));
            else if (strcmp(sub, "tb_drive") == 0)     mx.tb.drive     = (atoi(v) != 0);
            else if (strcmp(sub, "tb_reverb") == 0)    mx.tb.reverb    = (atoi(v) != 0);
            else if (strcmp(sub, "tb_m") == 0)         mx.tb.mute      = (atoi(v) != 0);
            else if (strcmp(sub, "tr_v") == 0)         mx.tr.vol       = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 85));
            else if (strcmp(sub, "tr_drive") == 0)     mx.tr.drive     = (atoi(v) != 0);
            else if (strcmp(sub, "tr_reverb") == 0)    mx.tr.reverb    = (atoi(v) != 0);
            else if (strcmp(sub, "tr_m") == 0)         mx.tr.mute      = (atoi(v) != 0);
            else if (strcmp(sub, "dm") == 0)           mx.driveMode    = parseDriveMode(v);
            else if (strcmp(sub, "drive") == 0)        mx.drive        = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 55));
            else if (strcmp(sub, "reverb") == 0)       mx.reverb       = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 35));
            else if (strcmp(sub, "master") == 0)       mx.master       = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 85));
            else if (strcmp(sub, "compOn") == 0)       mx.compOn       = (atoi(v) != 0);
            else if (strcmp(sub, "compThresh") == 0)   mx.compThresh   = parseFloatClamped(v, -36.0f, 0.0f, -14.0f);
            else if (strcmp(sub, "compRatio") == 0)    mx.compRatio    = parseFloatClamped(v, 1.0f, 20.0f, 2.5f);
            else if (strcmp(sub, "compAtk") == 0)      mx.compAtkMs    = parseFloatClamped(v, 1.0f, 80.0f, 25.0f);
            else if (strcmp(sub, "compRel") == 0)      mx.compRelMs    = parseFloatClamped(v, 40.0f, 500.0f, 160.0f);
            else if (strcmp(sub, "compMakeup") == 0)   mx.compMakeupDb = parseFloatClamped(v, 0.0f, 12.0f, 2.0f);
            else if (strcmp(sub, "scDepth") == 0)      mx.scDepth      = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 0));
            else if (strcmp(sub, "scRel") == 0)        mx.scRelMs      = parseFloatClamped(v, 60.0f, 450.0f, 160.0f);
            else if (strcmp(sub, "scSynth") == 0)      mx.scSynth      = (atoi(v) != 0);
            else if (strcmp(sub, "scTb") == 0)         mx.scTb         = (atoi(v) != 0);
        } else if (c0 == 't' && (k[1] == 'b' || k[1] == 'r')) {
            // --- TB-303 & TR-808/909 ---
            if      (strcmp(k, "tbPlay") == 0)    pendTbPlay = (atoi(v) != 0) ? 1 : 0;
            else if (strcmp(k, "trPlay") == 0)    pendTrPlay = (atoi(v) != 0) ? 1 : 0;
            else {
                paramsDirty = true;
                if      (strcmp(k, "tbWave") == 0)    p.tb.square  = (strcmp(v, "square") == 0);
                else if (strcmp(k, "tb_tune") == 0)   p.tb.tune    = static_cast<int8_t>(parseIntClamped(v, -12, 12, 0));
                else if (strcmp(k, "tb_cutoff") == 0) p.tb.cutoff  = parseFloatClamped(v, 80.0f, 6000.0f, 700.0f);
                else if (strcmp(k, "tb_reso") == 0)   p.tb.reso    = static_cast<uint8_t>(parseIntClamped(v, 0, 96, 65));
                else if (strcmp(k, "tb_envMod") == 0) p.tb.envMod  = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 75));
                else if (strcmp(k, "tb_decay") == 0)  p.tb.decay   = static_cast<uint16_t>(parseIntClamped(v, 50, 1200, 320));
                else if (strcmp(k, "tb_accent") == 0) p.tb.accent  = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 70));
                else if (strcmp(k, "tb_tr") == 0) {
                    if (strcmp(v, "off") == 0) { p.tb.transposeOn = false; p.tb.transposeSt = 0; }
                    else { p.tb.transposeOn = true; p.tb.transposeSt = static_cast<int8_t>(parseIntClamped(v, -12, 24, 0)); }
                }
                else if (strcmp(k, "trModel") == 0)   p.tr.is909   = (strcmp(v, "909") == 0);
                else if (strcmp(k, "trShuffle") == 0) p.tr.shuffle = static_cast<uint8_t>(parseIntClamped(v, 0, 60, 0));
                else if (strcmp(k, "trAccent") == 0)  p.tr.accent  = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 65));
            }
        } else if (c0 == 'a' && k[1] == 'r' && k[2] == 'p') {
            // --- Arpégiateur Universel ---
            if (strcmp(k, "arpHold") == 0) {
                pendArpHold = (atoi(v) != 0) ? 1 : 0;
            } else {
                paramsDirty = true;
                if (strcmp(k, "arpOn") == 0) {
                    bool on = (atoi(v) != 0);
                    p.arpMod.on = on;
                    if (!on) needSynthOff = true;
                }
                else if (strcmp(k, "arp_chord") == 0) p.arpMod.chord = parseArpChord(v);
                else if (strcmp(k, "arp_inv") == 0)   p.arpMod.inv   = static_cast<uint8_t>(parseIntClamped(v, 0, 3, 0));
                else if (strcmp(k, "arp_octs") == 0)  p.arpMod.octs  = static_cast<uint8_t>(parseIntClamped(v, 1, 3, 2));
                else if (strcmp(k, "arp_dir") == 0)   p.arpMod.dir   = parseArpDir(v);
                else if (strcmp(k, "arp_div") == 0)   p.arpMod.div   = parseArpDiv(v);
                else if (strcmp(k, "arp_gate") == 0)  p.arpMod.gate  = static_cast<uint8_t>(parseIntClamped(v, 20, 100, 65));
            }
        } else if (strcmp(k, "note") == 0) {
            pendNote = parseIntClamped(v, 0, 19, 0);
        } else if (strcmp(k, "rel") == 0) {
            pendRel = parseIntClamped(v, -1, 19, -1);
        } else if (strcmp(k, "noteOff") == 0) {
            pendNoteOff = parseIntClamped(v, -1, 19, -1);
        } else if (strcmp(k, "ledMode") == 0) {
            appState.ledMode = parseLedMode(v);
        } else if (strcmp(k, "engine") == 0) {
            SynthEngine next = ENGINE_MOOG;
            if      (strcmp(v, "stylo") == 0)   next = ENGINE_STYLO;
            else if (strcmp(v, "juno") == 0)    next = ENGINE_JUNO;
            else if (strcmp(v, "odyssey") == 0) next = ENGINE_ODYSSEY;
            else if (strcmp(v, "proone") == 0)  next = ENGINE_PROONE;
            if (p.engine != next) {
                needSynthOff = true;
                p.engine = next;
                paramsDirty = true;
            }
        } else {
            // --- Global, Stylophone & Minimoog / Model D ---
            paramsDirty = true;
            if      (strcmp(k, "octave") == 0)     p.octave        = static_cast<int8_t>(parseIntClamped(v, -2, 2, 0));
            else if (strcmp(k, "wave") == 0)       p.styloWave     = static_cast<uint8_t>(parseIntClamped(v, 0, 2, 0));
            else if (strcmp(k, "vibrato") == 0)    p.styloVibrato  = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 0));
            else if (strcmp(k, "bpm") == 0)        p.bpm           = static_cast<float>(parseIntClamped(v, 60, 180, 120));
            else if (strcmp(k, "pitchBend") == 0)  p.pitchBend     = parseFloatClamped(v, -100.0f, 100.0f, 0.0f) * 0.01f;
            else if (strcmp(k, "modWheel") == 0)   p.modWheel      = parseFloatClamped(v, 0.0f, 100.0f, 0.0f) * 0.01f;
            else if (strcmp(k, "o1Range") == 0)    m.o1Range       = parseMoogRange(v);
            else if (strcmp(k, "o2Range") == 0)    m.o2Range       = parseMoogRange(v);
            else if (strcmp(k, "o3Range") == 0)    m.o3Range       = parseMoogRange(v);
            else if (strcmp(k, "o1Wave") == 0)     m.o1Wave        = parseWave(v);
            else if (strcmp(k, "o2Wave") == 0)     m.o2Wave        = parseWave(v);
            else if (strcmp(k, "o3Wave") == 0)     m.o3Wave        = parseWave(v);
            else if (strcmp(k, "o1Vol") == 0)      m.o1Vol         = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 80));
            else if (strcmp(k, "o2Vol") == 0)      m.o2Vol         = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 80));
            else if (strcmp(k, "o3Vol") == 0)      m.o3Vol         = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 0));
            else if (strcmp(k, "o1On") == 0)       m.o1On          = (atoi(v) != 0);
            else if (strcmp(k, "o2On") == 0)       m.o2On          = (atoi(v) != 0);
            else if (strcmp(k, "o3On") == 0)       m.o3On          = (atoi(v) != 0);
            else if (strcmp(k, "o2Detune") == 0)   m.o2Detune      = static_cast<int16_t>(parseIntClamped(v, -1200, 1200, 0));
            else if (strcmp(k, "o3Detune") == 0)   m.o3Detune      = static_cast<int16_t>(parseIntClamped(v, -1200, 1200, 0));
            else if (strcmp(k, "o3KbCtrl") == 0)   m.o3KbCtrl      = (atoi(v) != 0);
            else if (strcmp(k, "noiseOn") == 0)    m.noiseOn       = (atoi(v) != 0);
            else if (strcmp(k, "noiseVol") == 0)   m.noiseVol      = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 0));
            else if (strcmp(k, "noiseType") == 0)  m.noisePink     = (strcmp(v, "pink") == 0);
            else if (strcmp(k, "overload") == 0)   m.overload      = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 0));
            else if (strcmp(k, "glide") == 0)      m.glide         = static_cast<uint16_t>(parseIntClamped(v, 0, 1000, 0));
            else if (strcmp(k, "lfoRate") == 0)    m.lfoRate       = parseFloatClamped(v, 0.1f, 200.0f, 5.0f);
            else if (strcmp(k, "lfoWave") == 0)    m.lfoSquare     = (strcmp(v, "square") == 0);
            else if (strcmp(k, "lfoDepth") == 0)   m.lfoDepth      = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 0));
            else if (strcmp(k, "oscMod") == 0)     m.oscMod        = (atoi(v) != 0);
            else if (strcmp(k, "modSrcA") == 0)    m.modSrcFeg     = (strcmp(v, "feg") == 0);
            else if (strcmp(k, "modSrcB") == 0)    m.modSrcNoise   = (strcmp(v, "noise") == 0);
            else if (strcmp(k, "modMix") == 0)     m.modMix        = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 50));
            else if (strcmp(k, "filterMode") == 0) m.filterHp      = (strcmp(v, "highpass") == 0);
            else if (strcmp(k, "filterMod") == 0)  m.filterMod     = (atoi(v) != 0);
            else if (strcmp(k, "kbCtrl1") == 0)    m.kbCtrl1       = (atoi(v) != 0);
            else if (strcmp(k, "kbCtrl2") == 0)    m.kbCtrl2       = (atoi(v) != 0);
            else if (strcmp(k, "fDecayOn") == 0)   m.fDecayOn      = (atoi(v) != 0);
            else if (strcmp(k, "lDecayOn") == 0)   m.lDecayOn      = (atoi(v) != 0);
            else if (strcmp(k, "cutoff") == 0)     m.cutoff        = parseFloatClamped(v, 40.0f, 14000.0f, 1200.0f);
            else if (strcmp(k, "reso") == 0)       m.reso          = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 30));
            else if (strcmp(k, "contour") == 0)    m.contour       = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 50));
            else if (strcmp(k, "fAttack") == 0)    m.fAttack       = static_cast<uint16_t>(parseIntClamped(v, 1, 3000, 5));
            else if (strcmp(k, "fDecay") == 0)     m.fDecay        = static_cast<uint16_t>(parseIntClamped(v, 10, 4000, 300));
            else if (strcmp(k, "fSustain") == 0)   m.fSustain      = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 30));
            else if (strcmp(k, "attack") == 0)     m.attack        = static_cast<uint16_t>(parseIntClamped(v, 1, 3000, 5));
            else if (strcmp(k, "decay") == 0)      m.decay         = static_cast<uint16_t>(parseIntClamped(v, 10, 4000, 300));
            else if (strcmp(k, "sustain") == 0)    m.sustain       = static_cast<uint8_t>(parseIntClamped(v, 0, 100, 70));
        }
    }

    // Commit atomique des paramètres vers Core 1 avant d'émettre les événements temps réel
    if (paramsDirty) audioEngine.commitParams();
    if (needSynthOff) audioEngine.synthAllNotesOff();
    if (pendArpHold >= 0) audioEngine.setArpHold(pendArpHold != 0);
    if (pendTrPlay  >= 0) audioEngine.setTrPlay(pendTrPlay != 0);
    if (pendTbPlay  >= 0) audioEngine.setTbPlay(pendTbPlay != 0);
    if (pendNote >= 0) {
        appState.lastNote = static_cast<uint8_t>(pendNote);
        appState.noteFlashUntil = millis() + 180;
        audioEngine.noteOn(static_cast<uint8_t>(pendNote));
    }
    if (pendRel >= 0 && pendRel <= 19) {
        audioEngine.noteOff(static_cast<uint8_t>(pendRel));
    }
    if (pendNoteOff != -2) {
        if (pendNoteOff < 0 || pendNoteOff > 19) audioEngine.releaseAllKeys();
        else audioEngine.noteOff(static_cast<uint8_t>(pendNoteOff));
    }

    server.send(200, "text/plain", "OK");
}

void handleTbSync() {
    if (!requireOwner()) return;
    if (server.hasArg("s")) {
        const String& s = server.arg("s");
        const char* cur = s.c_str();
        for (int i = 0; i < 16 && cur && *cur; ++i) {
            char* end = nullptr;
            long note  = strtol(cur, &end, 10);
            if (!end || *end != '.') break;
            long oct   = strtol(end + 1, &end, 10);
            if (!end || *end != '.') break;
            long acc   = strtol(end + 1, &end, 10);
            if (!end || *end != '.') break;
            long slide = strtol(end + 1, &end, 10);
            TbStep& st = audioEngine.params.tb.steps[i];
            st.note  = static_cast<uint8_t>(note < 0 ? 0 : (note > 13 ? 13 : note));
            st.oct   = static_cast<int8_t>(oct < -1 ? -1 : (oct > 1 ? 1 : oct));
            st.acc   = (acc != 0) ? 1 : 0;
            st.slide = (slide != 0) ? 1 : 0;
            cur = (*end == ',') ? (end + 1) : nullptr;
        }
        audioEngine.commitParams();
    }
    server.send(200, "text/plain", "OK");
}

void handleTrSync() {
    if (!requireOwner()) return;
    if (server.hasArg("trig")) {
        int ti = parseIntClamped(server.arg("trig").c_str(), -1, TR_NUM_TRACKS - 1, -1);
        if (ti >= 0) audioEngine.triggerDrum(static_cast<TrInstrument>(ti), false);
    }
    if (server.hasArg("all")) {
        const String& all = server.arg("all");
        const char* cur = all.c_str();
        for (int ti = 0; ti < TR_NUM_TRACKS && cur && *cur; ++ti) {
            char* end = nullptr;
            long lvl = strtol(cur, &end, 10);
            if (!end || *end != '.') break;
            long ton = strtol(end + 1, &end, 10);
            if (!end || *end != '.') break;
            long dec = strtol(end + 1, &end, 10);
            if (!end || *end != '.') break;
            const char* patPtr = end + 1;
            TrTrack& tr = audioEngine.params.tr.tracks[ti];
            tr.level = static_cast<uint8_t>(lvl < 0 ? 0 : (lvl > 100 ? 100 : lvl));
            tr.tone  = static_cast<uint8_t>(ton < 0 ? 0 : (ton > 100 ? 100 : ton));
            tr.decay = static_cast<uint8_t>(dec < 0 ? 0 : (dec > 100 ? 100 : dec));
            int s = 0;
            while (s < 16 && *patPtr && *patPtr != '.' && *patPtr != ';') {
                char ch = *patPtr++;
                tr.pat[s++] = (ch == '2') ? 2 : ((ch == '1') ? 1 : 0);
            }
            while (s < 16) tr.pat[s++] = 0; // Remise à zéro si pattern court
            while (*patPtr && *patPtr != '.' && *patPtr != ';') ++patPtr;
            if (*patPtr == '.') {
                long altVal = strtol(patPtr + 1, &end, 10);
                tr.alt = (altVal != 0);
                patPtr = end;
            }
            if (patPtr && *patPtr == '.') {
                long extVal = strtol(patPtr + 1, &end, 10);
                tr.extra = static_cast<uint8_t>(extVal < 0 ? 0 : (extVal > 100 ? 100 : extVal));
                patPtr = end;
            }
            while (patPtr && *patPtr && *patPtr != ';') ++patPtr;
            cur = (patPtr && *patPtr == ';') ? (patPtr + 1) : nullptr;
        }
        audioEngine.commitParams();
    }
    server.send(200, "text/plain", "OK");
}

void handleWifiScan() {
    if (!requireOwner()) return;
    int n = WiFi.scanNetworks();
    String json = "[";
    for (int i = 0; i < n; ++i) {
        if (i > 0) json += ",";
        json += "{\"ssid\":\"" + jsonEscape(WiFi.SSID(i)) + "\",\"rssi\":" + String(WiFi.RSSI(i)) + "}";
    }
    json += "]";
    WiFi.scanDelete();
    server.send(200, "application/json", json);
}

void handleWifiSave() {
    if (!requireOwner()) return;
    String ssid = server.arg("ssid");
    String pass = server.arg("pass");
    if (ssid.isEmpty()) {
        server.send(400, "text/plain", "SSID manquant");
        return;
    }
    prefs.begin("wifi", false);
    prefs.putString("ssid", ssid);
    prefs.putString("pass", pass);
    prefs.end();
    appState.staSsid = ssid;

    server.send(200, "text/plain", "OK");
    delay(200);
    MDNS.end();
    appState.mdnsStarted = false;
    WiFi.disconnect(false);
    WiFi.setHostname(MDNS_HOST);
    WiFi.begin(ssid.c_str(), pass.c_str());
    LOG_PRINTF("[WiFi] Nouvelle config sauvegardée : '%s'\n", ssid.c_str());
}

void handleWifiForget() {
    if (!requireOwner()) return;
    prefs.begin("wifi", false);
    prefs.clear();
    prefs.end();
    appState.staSsid = "";
    MDNS.end();
    appState.mdnsStarted = false;
    WiFi.disconnect(false);
    server.send(200, "text/plain", "OK");
    LOG_PRINTLN("[WiFi] Identifiants oubliés.");
}

void handleCaptiveRedirect() {
    if (server.client().localIP() == AP_IP) {
        server.sendHeader("Location", String("http://") + AP_IP.toString() + "/", true);
        server.send(302, "text/plain", "");
    } else {
        server.send(404, "text/plain", "Not found");
    }
}

void setup() {
    Serial.begin(115200);
    delay(400);
    Serial.println("\n=== Stylophone ESP32-S3-Zero : Studio DSP Core 1 + Wi-Fi + Contrôle Exclusif ===");

    pinMode(PIN_BTN_AUX, INPUT_PULLUP);
    loadAuthFromNvs();
    setLedRGB(45, 35, 5);

    // 1. Démarrage du moteur audio C++ temps réel sur Core 1 (I2S 44.1 kHz stéréo -> PCM5102A)
    audioEngine.begin();

    // 2. Mode hybride AP + STA : le portail captif reste toujours accessible en secours
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAPConfig(AP_IP, AP_IP, IPAddress(255, 255, 255, 0));
    WiFi.softAP(AP_SSID);
    dnsServer.start(DNS_PORT, "*", AP_IP);

    // 3. Connexion automatique au Wi-Fi domestique si déjà enregistré
    connectSavedWifi();

    // 4. Routes HTTP + collecte de l'en-tête X-Stylo-Token (obligatoire sur ESP32 WebServer !)
    const char* headerKeys[] = { "X-Stylo-Token" };
    server.collectHeaders(headerKeys, 1);

    server.on("/", HTTP_GET, handleRoot);
    server.on("/api/state", HTTP_GET, handleState);
    server.on("/api/auth/claim", HTTP_POST, handleAuthClaim);
    server.on("/api/auth/release", HTTP_POST, handleAuthRelease);
    server.on("/api/auth/pin", HTTP_POST, handleAuthPin);
    server.on("/api/set", HTTP_POST, handleSet);
    server.on("/api/tb", HTTP_POST, handleTbSync);
    server.on("/api/tr", HTTP_POST, handleTrSync);
    server.on("/api/wifi/scan", HTTP_GET, handleWifiScan);
    server.on("/api/wifi/save", HTTP_POST, handleWifiSave);
    server.on("/api/wifi/forget", HTTP_POST, handleWifiForget);
    server.on("/generate_204", HTTP_GET, handleCaptiveRedirect);
    server.on("/hotspot-detect.html", HTTP_GET, handleCaptiveRedirect);
    server.on("/connecttest.txt", HTTP_GET, handleCaptiveRedirect);
    server.onNotFound(handleCaptiveRedirect);
    server.begin();

    Serial.printf("AP actif : %s -> http://%s/ (UI gzip: %u octets)\n",
                  AP_SSID, AP_IP.toString().c_str(), static_cast<unsigned>(WEB_UI_HTML_GZ_LEN));
    Serial.println("Commandes Série : [Entrée]=Statut | p=Appairage 25s | r=Révoquer contrôleur | 0=Reset PIN 1972 | c/x=Audio USB ON/OFF");
}

void printNetworkInfo() {
    Serial.println("--- Statut Stylophone ESP32-S3 ---");
    Serial.printf("DSP : %s | CPU Core 1 : %.1f%% | Comp GR : -%.1f dB | Engine : %s\n",
                  audioEngine.isI2sRunning() ? "I2S 44.1kHz ON" : "OFF",
                  audioEngine.getCpuLoadPct(),
                  audioEngine.getCompGrDb(),
                  engineToStr(audioEngine.params.engine));
    Serial.printf("Auth: Contrôleur=%s | Appairage=%s (%lus) | PIN=%s\n",
                  appState.ownerToken.length() >= 16 ? "ACTIF (1 appareil)" : "AUCUN (tous invités)",
                  isPairingActive() ? "OUVERT" : "fermé",
                  static_cast<unsigned long>(pairingRemainingSec()),
                  appState.masterPin.c_str());
    Serial.printf("AP  : %s -> http://%s/\n", AP_SSID, AP_IP.toString().c_str());
    if (WiFi.status() == WL_CONNECTED) {
        Serial.printf("STA : %s -> http://%s/ (ou http://%s.local/)\n",
                      WiFi.SSID().c_str(), WiFi.localIP().toString().c_str(), MDNS_HOST);
    } else {
        Serial.println("STA : Non connecté");
    }
}

void loop() {
    dnsServer.processNextRequest();
    server.handleClient();
    pollAuxButton();
    startMdnsIfReady();
    updateLed();
    int streamed = audioEngine.pumpUsbStream();
    while (Serial.available()) {
        char cmd = static_cast<char>(Serial.read());
        if (cmd == '\r' || cmd == '\n') continue;
        if (cmd == 'c' || cmd == 'C') {
            audioEngine.setUsbStream(true);
        } else if (cmd == 'x' || cmd == 'X') {
            audioEngine.setUsbStream(false);
            Serial.println("\n[AUDIO] Capture USB-CDC arrêtée.");
        } else if (cmd == 'p' || cmd == 'P') {
            startPairingWindow("moniteur Série");
        } else if (cmd == 'r' || cmd == 'R') {
            saveOwnerTokenToNvs("");
            audioEngine.allNotesOff();
            LOG_PRINTLN("[Auth] Contrôleur révoqué -> mode Invité pour tous.");
        } else if (cmd == '0') {
            saveMasterPinToNvs(DEFAULT_PIN);
            LOG_PRINTF("[Auth] Code PIN maître réinitialisé à '%s'.\n", DEFAULT_PIN);
        } else if (!audioEngine.isUsbStreamEnabled()) {
            printNetworkInfo();
        }
    }
    static uint32_t lastYieldMs = 0;
    uint32_t nowMs = millis();
    if (streamed == 0 || (nowMs - lastYieldMs) >= 10UL) {
        lastYieldMs = nowMs;
        delay(1);
    }
}
