#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <esp_random.h>
#include "pinout.h"
#include "web_ui.h"
#include "audio_engine.h"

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
    String   ledMode = "blink";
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

// --- Helpers de parsing pour les paramètres envoyés par web/index.html ---
static OscWave parseWave(const String& s) {
    if (s == "triangle") return WAVE_TRIANGLE;
    if (s == "square")   return WAVE_SQUARE;
    if (s == "pulse")    return WAVE_PULSE_WIDE;
    if (s == "pulse_n")  return WAVE_PULSE_NARROW;
    return WAVE_SAW;
}

static DriveMode parseDriveMode(const String& s) {
    if (s == "crunch") return DRIVE_CRUNCH;
    if (s == "disto")  return DRIVE_DISTO;
    if (s == "fuzz")   return DRIVE_FUZZ;
    return DRIVE_OFF;
}

static uint8_t parseArpChord(const String& s) {
    static const char* NAMES[12] = {
        "oct","pow","maj","min","maj7","min7","dom7","sus2","sus4","min9","dim7","phryg"
    };
    for (uint8_t i = 0; i < 12; ++i) if (s == NAMES[i]) return i;
    return 3;
}

static uint8_t parseArpDir(const String& s) {
    if (s == "down")    return 1;
    if (s == "updn_ex") return 2;
    if (s == "updn_in") return 3;
    if (s == "rand")    return 4;
    return 0;
}

static uint8_t parseArpDiv(const String& s) {
    if (s == "4")  return 0;
    if (s == "8")  return 1;
    if (s == "8t") return 2;
    if (s == "32") return 4;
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
    Serial.printf("[Auth] Fenêtre d'appairage ouverte (%lus, source: %s) — LED bleue clignotante.\n",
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
            Serial.printf("[AUX] TR-808/909 -> %s\n", nextPlay ? "PLAY" : "STOP");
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

    if (now < appState.noteFlashUntil) {
        uint8_t r, g, b;
        hsvToRgb(static_cast<uint8_t>(appState.lastNote * 12), r, g, b);
        setLedRGB(r * 2, g * 2, b * 2);
        return;
    }

    if (audioEngine.params.tr.play || audioEngine.params.tb.play) {
        uint32_t beatMs = 60000UL / static_cast<uint32_t>(constrain(static_cast<int>(audioEngine.params.bpm), 60, 180));
        bool pulse = (now % beatMs) < 80;
        setLedRGB(pulse ? 55 : 4, pulse ? 18 : 2, 0);
        return;
    }

    if (appState.ledMode == "off") {
        setLedRGB(0, 0, 0);
    } else if (appState.ledMode == "blink") {
        bool on = ((now / 500) % 2) == 0;
        setLedRGB(on ? 40 : 0, on ? 30 : 0, on ? 5 : 0);
    } else if (appState.ledMode == "rainbow") {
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
        char c = s[i];
        if (c == '"' || c == '\\') out += '\\';
        out += c;
    }
    return out;
}

void startMdnsIfReady() {
    if (!appState.mdnsStarted && WiFi.status() == WL_CONNECTED) {
        if (MDNS.begin(MDNS_HOST)) {
            MDNS.addService("http", "tcp", 80);
            appState.mdnsStarted = true;
            Serial.printf("[mDNS] Actif -> http://%s.local/ (IP: %s)\n",
                          MDNS_HOST, WiFi.localIP().toString().c_str());
        } else {
            Serial.println("[mDNS] Échec démarrage mDNS");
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
    String json = "{";
    json += "\"isOwner\":" + String(owner ? "true" : "false") + ",";
    json += "\"hasOwner\":" + String(hasOwner ? "true" : "false") + ",";
    json += "\"pairing\":" + String(pairing ? "true" : "false") + ",";
    json += "\"pairingLeft\":" + String(pairingRemainingSec()) + ",";
    json += "\"octave\":" + String(p.octave) + ",";
    json += "\"wave\":" + String(p.styloWave) + ",";
    json += "\"vibrato\":" + String(p.styloVibrato) + ",";
    json += "\"reverb\":" + String(p.mixer.reverb) + ",";
    json += "\"bpm\":" + String(static_cast<int>(p.bpm)) + ",";
    json += "\"trPlay\":" + String((p.tr.play || p.tb.play) ? 1 : 0) + ",";
    json += "\"ledMode\":\"" + appState.ledMode + "\",";
    json += "\"engine\":\"" + String(engineToStr(p.engine)) + "\",";
    json += "\"audioReady\":" + String(audioEngine.isI2sRunning() ? "true" : "false") + ",";
    json += "\"audioCpu\":" + String(audioEngine.getCpuLoadPct(), 1) + ",";
    json += "\"compGr\":" + String(audioEngine.getCompGrDb(), 1) + ",";
    json += "\"wifiConnected\":" + String(connected ? "true" : "false") + ",";
    json += "\"wifiSsid\":\"" + jsonEscape(owner ? (connected ? WiFi.SSID() : appState.staSsid) : String("")) + "\",";
    json += "\"wifiIp\":\"" + (connected ? WiFi.localIP().toString() : String("")) + "\",";
    json += "\"mdns\":\"http://" + String(MDNS_HOST) + ".local\"";
    json += "}";
    server.send(200, "application/json", json);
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
                Serial.println("[Auth] Trop de tentatives PIN erronées -> verrouillage 15s.");
                server.send(429, "application/json", "{\"ok\":false,\"error\":\"locked\",\"retryAfter\":15}");
            } else {
                Serial.printf("[Auth] Code PIN refusé (%u/%u).\n",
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
        Serial.printf("[Auth] Nouveau contrôleur ESP32 autorisé (%s). Anciens appareils passés en Invité.\n", method);
        server.send(200, "application/json", "{\"ok\":true,\"token\":\"" + tok + "\"}");
    }
}

void handleAuthRelease() {
    if (!requireOwner()) return;
    saveOwnerTokenToNvs("");
    audioEngine.allNotesOff();
    Serial.println("[Auth] Contrôle libéré par le propriétaire -> mode Invité pour tous.");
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
    Serial.println("[Auth] Code PIN maître mis à jour en NVS.");
    server.send(200, "application/json", "{\"ok\":true}");
}

void handleSet() {
    if (!requireOwner()) return;
    StudioParams& p = audioEngine.params;

    // --- Global & Stylophone ---
    if (server.hasArg("ledMode")) appState.ledMode = server.arg("ledMode");
    if (server.hasArg("engine")) {
        String e = server.arg("engine");
        SynthEngine next = ENGINE_MOOG;
        if (e == "stylo")        next = ENGINE_STYLO;
        else if (e == "juno")    next = ENGINE_JUNO;
        else if (e == "odyssey") next = ENGINE_ODYSSEY;
        else if (e == "proone")  next = ENGINE_PROONE;
        if (p.engine != next) {
            audioEngine.allNotesOff();
            p.engine = next;
        }
    }
    if (server.hasArg("octave"))  p.octave       = static_cast<int8_t>(constrain(server.arg("octave").toInt(), -2, 2));
    if (server.hasArg("wave"))    p.styloWave    = static_cast<uint8_t>(constrain(server.arg("wave").toInt(), 0, 2));
    if (server.hasArg("vibrato")) p.styloVibrato = static_cast<uint8_t>(constrain(server.arg("vibrato").toInt(), 0, 100));
    if (server.hasArg("bpm"))       p.bpm       = static_cast<float>(constrain(server.arg("bpm").toInt(), 60, 180));
    if (server.hasArg("pitchBend")) p.pitchBend = constrain(server.arg("pitchBend").toFloat() * 0.01f, -1.0f, 1.0f);
    if (server.hasArg("modWheel"))  p.modWheel  = constrain(server.arg("modWheel").toFloat() * 0.01f, 0.0f, 1.0f);

    // --- Clavier temps réel ---
    if (server.hasArg("note")) {
        uint8_t idx = static_cast<uint8_t>(constrain(server.arg("note").toInt(), 0, 19));
        appState.lastNote = idx;
        appState.noteFlashUntil = millis() + 180;
        audioEngine.noteOn(idx);
    }
    if (server.hasArg("noteOff")) {
        int idx = server.arg("noteOff").toInt();
        if (idx < 0 || idx > 19) audioEngine.allNotesOff();
        else audioEngine.noteOff(static_cast<uint8_t>(idx));
    }

    // --- Minimoog / Model D ---
    MoogParams& m = p.moog;
    if (server.hasArg("o1Range"))   m.o1Range   = static_cast<int8_t>(server.arg("o1Range").toInt());
    if (server.hasArg("o2Range"))   m.o2Range   = static_cast<int8_t>(server.arg("o2Range").toInt());
    if (server.hasArg("o3Range"))   m.o3Range   = static_cast<int8_t>(server.arg("o3Range").toInt());
    if (server.hasArg("o1Wave"))    m.o1Wave    = parseWave(server.arg("o1Wave"));
    if (server.hasArg("o2Wave"))    m.o2Wave    = parseWave(server.arg("o2Wave"));
    if (server.hasArg("o3Wave"))    m.o3Wave    = parseWave(server.arg("o3Wave"));
    if (server.hasArg("o1Vol"))     m.o1Vol     = static_cast<uint8_t>(constrain(server.arg("o1Vol").toInt(), 0, 100));
    if (server.hasArg("o2Vol"))     m.o2Vol     = static_cast<uint8_t>(constrain(server.arg("o2Vol").toInt(), 0, 100));
    if (server.hasArg("o3Vol"))     m.o3Vol     = static_cast<uint8_t>(constrain(server.arg("o3Vol").toInt(), 0, 100));
    if (server.hasArg("o1On"))      m.o1On      = (server.arg("o1On").toInt() != 0);
    if (server.hasArg("o2On"))      m.o2On      = (server.arg("o2On").toInt() != 0);
    if (server.hasArg("o3On"))      m.o3On      = (server.arg("o3On").toInt() != 0);
    if (server.hasArg("o2Detune"))  m.o2Detune  = static_cast<int16_t>(constrain(server.arg("o2Detune").toInt(), -1200, 1200));
    if (server.hasArg("o3Detune"))  m.o3Detune  = static_cast<int16_t>(constrain(server.arg("o3Detune").toInt(), -1200, 1200));
    if (server.hasArg("o3KbCtrl"))  m.o3KbCtrl  = (server.arg("o3KbCtrl").toInt() != 0);
    if (server.hasArg("noiseOn"))   m.noiseOn   = (server.arg("noiseOn").toInt() != 0);
    if (server.hasArg("noiseVol"))  m.noiseVol  = static_cast<uint8_t>(constrain(server.arg("noiseVol").toInt(), 0, 100));
    if (server.hasArg("noiseType")) m.noisePink = (server.arg("noiseType") == "pink");
    if (server.hasArg("overload"))  m.overload  = static_cast<uint8_t>(constrain(server.arg("overload").toInt(), 0, 100));
    if (server.hasArg("glide"))     m.glide     = static_cast<uint16_t>(constrain(server.arg("glide").toInt(), 0, 1000));
    if (server.hasArg("lfoRate"))   m.lfoRate   = constrain(server.arg("lfoRate").toFloat(), 0.1f, 200.0f);
    if (server.hasArg("lfoWave"))   m.lfoSquare = (server.arg("lfoWave") == "square");
    if (server.hasArg("lfoDepth"))  m.lfoDepth  = static_cast<uint8_t>(constrain(server.arg("lfoDepth").toInt(), 0, 100));
    if (server.hasArg("oscMod"))    m.oscMod    = (server.arg("oscMod").toInt() != 0);
    if (server.hasArg("modSrcA"))   m.modSrcFeg = (server.arg("modSrcA") == "feg");
    if (server.hasArg("modSrcB"))   m.modSrcNoise = (server.arg("modSrcB") == "noise");
    if (server.hasArg("modMix"))    m.modMix    = static_cast<uint8_t>(constrain(server.arg("modMix").toInt(), 0, 100));
    if (server.hasArg("filterMode")) m.filterHp = (server.arg("filterMode") == "highpass");
    if (server.hasArg("filterMod")) m.filterMod = (server.arg("filterMod").toInt() != 0);
    if (server.hasArg("kbCtrl1"))   m.kbCtrl1   = (server.arg("kbCtrl1").toInt() != 0);
    if (server.hasArg("kbCtrl2"))   m.kbCtrl2   = (server.arg("kbCtrl2").toInt() != 0);
    if (server.hasArg("fDecayOn"))  m.fDecayOn  = (server.arg("fDecayOn").toInt() != 0);
    if (server.hasArg("lDecayOn"))  m.lDecayOn  = (server.arg("lDecayOn").toInt() != 0);
    if (server.hasArg("cutoff"))    m.cutoff    = constrain(server.arg("cutoff").toFloat(), 40.0f, 14000.0f);
    if (server.hasArg("reso"))      m.reso      = static_cast<uint8_t>(constrain(server.arg("reso").toInt(), 0, 100));
    if (server.hasArg("contour"))   m.contour   = static_cast<uint8_t>(constrain(server.arg("contour").toInt(), 0, 100));
    if (server.hasArg("fAttack"))   m.fAttack   = static_cast<uint16_t>(constrain(server.arg("fAttack").toInt(), 1, 3000));
    if (server.hasArg("fDecay"))    m.fDecay    = static_cast<uint16_t>(constrain(server.arg("fDecay").toInt(), 10, 4000));
    if (server.hasArg("fSustain"))  m.fSustain  = static_cast<uint8_t>(constrain(server.arg("fSustain").toInt(), 0, 100));
    if (server.hasArg("attack"))    m.attack    = static_cast<uint16_t>(constrain(server.arg("attack").toInt(), 1, 3000));
    if (server.hasArg("decay"))     m.decay     = static_cast<uint16_t>(constrain(server.arg("decay").toInt(), 10, 4000));
    if (server.hasArg("sustain"))   m.sustain   = static_cast<uint8_t>(constrain(server.arg("sustain").toInt(), 0, 100));

    // --- Roland Juno-6/106 ---
    JunoParams& j = p.juno;
    if (server.hasArg("j_range"))    j.range    = static_cast<int8_t>(constrain(server.arg("j_range").toInt(), -1, 1));
    if (server.hasArg("j_sqr"))      j.sqr      = (server.arg("j_sqr").toInt() != 0);
    if (server.hasArg("j_saw"))      j.saw      = (server.arg("j_saw").toInt() != 0);
    if (server.hasArg("j_pwmm")) {
        String pm = server.arg("j_pwmm");
        j.pwmMode = (pm == "man") ? PWM_MAN : ((pm == "env") ? PWM_ENV : PWM_LFO);
    }
    if (server.hasArg("j_pwm"))      j.pwm      = static_cast<uint8_t>(constrain(server.arg("j_pwm").toInt(), 0, 100));
    if (server.hasArg("j_sub"))      j.sub      = static_cast<uint8_t>(constrain(server.arg("j_sub").toInt(), 0, 100));
    if (server.hasArg("j_noise"))    j.noise    = static_cast<uint8_t>(constrain(server.arg("j_noise").toInt(), 0, 100));
    if (server.hasArg("j_lfoRate"))  j.lfoRate  = constrain(server.arg("j_lfoRate").toFloat(), 0.1f, 30.0f);
    if (server.hasArg("j_lfoDelay")) j.lfoDelay = static_cast<uint16_t>(constrain(server.arg("j_lfoDelay").toInt(), 0, 2000));
    if (server.hasArg("j_lfoDepth")) j.lfoDepth = static_cast<uint8_t>(constrain(server.arg("j_lfoDepth").toInt(), 0, 100));
    if (server.hasArg("j_hpf"))      j.hpf      = static_cast<uint8_t>(constrain(server.arg("j_hpf").toInt(), 0, 3));
    if (server.hasArg("j_cutoff"))   j.cutoff   = constrain(server.arg("j_cutoff").toFloat(), 40.0f, 14000.0f);
    if (server.hasArg("j_reso"))     j.reso     = static_cast<uint8_t>(constrain(server.arg("j_reso").toInt(), 0, 100));
    if (server.hasArg("j_pol"))      j.envPol   = (server.arg("j_pol").toInt() < 0) ? -1 : 1;
    if (server.hasArg("j_envMod"))   j.envMod   = static_cast<uint8_t>(constrain(server.arg("j_envMod").toInt(), 0, 100));
    if (server.hasArg("j_vcfLfo"))   j.vcfLfo   = static_cast<uint8_t>(constrain(server.arg("j_vcfLfo").toInt(), 0, 100));
    if (server.hasArg("j_kybd"))     j.kybd     = static_cast<uint8_t>(constrain(server.arg("j_kybd").toInt(), 0, 100));
    if (server.hasArg("j_vca"))      j.vcaGate  = (server.arg("j_vca") == "gate");
    if (server.hasArg("j_chorus"))   j.chorus   = static_cast<uint8_t>(constrain(server.arg("j_chorus").toInt(), 0, 3));
    if (server.hasArg("j_a"))        j.a        = static_cast<uint16_t>(constrain(server.arg("j_a").toInt(), 1, 3000));
    if (server.hasArg("j_d"))        j.d        = static_cast<uint16_t>(constrain(server.arg("j_d").toInt(), 10, 4000));
    if (server.hasArg("j_s"))        j.s        = static_cast<uint8_t>(constrain(server.arg("j_s").toInt(), 0, 100));
    if (server.hasArg("j_r"))        j.r        = static_cast<uint16_t>(constrain(server.arg("j_r").toInt(), 10, 4000));
    if (server.hasArg("j_km")) {
        String km = server.arg("j_km");
        j.keyMode = (km == "unison") ? JUNO_UNISON : ((km == "poly2") ? JUNO_POLY2 : JUNO_POLY1);
    }
    if (server.hasArg("j_porta"))    j.porta    = static_cast<uint16_t>(constrain(server.arg("j_porta").toInt(), 0, 600));
    if (server.hasArg("j_bendDco"))  j.bendDco  = static_cast<uint8_t>(constrain(server.arg("j_bendDco").toInt(), 0, 12));
    if (server.hasArg("j_bendVcf"))  j.bendVcf  = static_cast<uint8_t>(constrain(server.arg("j_bendVcf").toInt(), 0, 100));
    if (server.hasArg("j_modDco"))   j.modDco   = static_cast<uint8_t>(constrain(server.arg("j_modDco").toInt(), 0, 100));
    if (server.hasArg("j_modVcf"))   j.modVcf   = static_cast<uint8_t>(constrain(server.arg("j_modVcf").toInt(), 0, 100));
    if (server.hasArg("j_modPwm"))   j.modPwm   = static_cast<uint8_t>(constrain(server.arg("j_modPwm").toInt(), 0, 100));

    // --- ARP Odyssey Rev 3 / Behringer (Miroir 1:1 de tous les contrôles de la façade) ---
    OdysseyParams& o = p.odyssey;
    if (server.hasArg("a_lfoRate"))      o.lfoRate      = constrain(server.arg("a_lfoRate").toFloat(), 0.2f, 20.0f);
    if (server.hasArg("a_lfoKeySync"))   o.lfoKeySync   = (server.arg("a_lfoKeySync").toInt() != 0);
    if (server.hasArg("a_lfoTempoSync")) o.lfoTempoSync = (server.arg("a_lfoTempoSync").toInt() != 0);
    if (server.hasArg("a_sh1"))          o.sh1          = static_cast<uint8_t>(constrain(server.arg("a_sh1").toInt(), 0, 100));
    if (server.hasArg("a_sh1Src"))       o.sh1Sqr       = (server.arg("a_sh1Src") == "vco1_sqr");
    if (server.hasArg("a_sh2"))          o.sh2          = static_cast<uint8_t>(constrain(server.arg("a_sh2").toInt(), 0, 100));
    if (server.hasArg("a_sh2Src"))       o.sh2Vco2      = (server.arg("a_sh2Src") == "vco2_sqr");
    if (server.hasArg("a_shTrig"))       o.shTrigKybd   = (server.arg("a_shTrig") == "kybd");
    if (server.hasArg("a_lag"))          o.lag          = static_cast<uint16_t>(constrain(server.arg("a_lag").toInt(), 0, 500));
    if (server.hasArg("a_noiseType"))    o.noisePink    = (server.arg("a_noiseType") == "pink");
    if (server.hasArg("a_porta"))        o.porta        = static_cast<uint16_t>(constrain(server.arg("a_porta").toInt(), 0, 600));
    if (server.hasArg("a_duo"))          o.duo          = (server.arg("a_duo").toInt() != 0);

    if (server.hasArg("a_v1Coarse"))     o.v1Coarse     = static_cast<int8_t>(constrain(server.arg("a_v1Coarse").toInt(), -24, 24));
    if (server.hasArg("a_v1Fine"))       o.v1Fine       = static_cast<int16_t>(constrain(server.arg("a_v1Fine").toInt(), -400, 400));
    if (server.hasArg("a_v1Kybd"))       o.v1Kybd       = (server.arg("a_v1Kybd").toInt() != 0);
    if (server.hasArg("a_v1Wav"))        o.v1Wav        = (server.arg("a_v1Wav") == "pulse") ? WAVE_PULSE_WIDE : WAVE_SAW;
    if (server.hasArg("a_v1Fm1"))        o.v1Fm1        = static_cast<uint8_t>(constrain(server.arg("a_v1Fm1").toInt(), 0, 100));
    if (server.hasArg("a_v1Fm1Src"))     o.v1Fm1Sqr     = (server.arg("a_v1Fm1Src") == "lfo_sqr");
    if (server.hasArg("a_v1Fm2"))        o.v1Fm2        = static_cast<uint8_t>(constrain(server.arg("a_v1Fm2").toInt(), 0, 100));
    if (server.hasArg("a_v1Fm2Src"))     o.v1Fm2Adsr    = (server.arg("a_v1Fm2Src") == "adsr");
    if (server.hasArg("a_v1Pw"))         o.v1Pw         = static_cast<uint8_t>(constrain(server.arg("a_v1Pw").toInt(), 0, 100));
    if (server.hasArg("a_v1Pwm"))        o.v1Pwm        = static_cast<uint8_t>(constrain(server.arg("a_v1Pwm").toInt(), 0, 100));
    if (server.hasArg("a_v1PwmSrc"))     o.v1PwmAdsr    = (server.arg("a_v1PwmSrc") == "adsr");

    if (server.hasArg("a_v2Coarse"))     o.v2Coarse     = static_cast<int8_t>(constrain(server.arg("a_v2Coarse").toInt(), -24, 24));
    if (server.hasArg("a_v2Fine"))       o.v2Fine       = static_cast<int16_t>(constrain(server.arg("a_v2Fine").toInt(), -400, 400));
    if (server.hasArg("a_sync"))         o.sync         = (server.arg("a_sync").toInt() != 0);
    if (server.hasArg("a_v2Wav"))        o.v2Wav        = (server.arg("a_v2Wav") == "pulse") ? WAVE_PULSE_WIDE : WAVE_SAW;
    if (server.hasArg("a_v2Fm1"))        o.v2Fm1        = static_cast<uint8_t>(constrain(server.arg("a_v2Fm1").toInt(), 0, 100));
    if (server.hasArg("a_v2Fm1Src"))     o.v2Fm1ShMix   = (server.arg("a_v2Fm1Src") == "sh_mix");
    if (server.hasArg("a_v2Fm2"))        o.v2Fm2        = static_cast<uint8_t>(constrain(server.arg("a_v2Fm2").toInt(), 0, 100));
    if (server.hasArg("a_v2Fm2Src"))     o.v2Fm2Adsr    = (server.arg("a_v2Fm2Src") == "adsr");
    if (server.hasArg("a_v2Pw"))         o.v2Pw         = static_cast<uint8_t>(constrain(server.arg("a_v2Pw").toInt(), 0, 100));
    if (server.hasArg("a_v2Pwm"))        o.v2Pwm        = static_cast<uint8_t>(constrain(server.arg("a_v2Pwm").toInt(), 0, 100));
    if (server.hasArg("a_v2PwmSrc"))     o.v2PwmAdsr    = (server.arg("a_v2PwmSrc") == "adsr");

    if (server.hasArg("a_m1"))           o.mV1          = static_cast<uint8_t>(constrain(server.arg("a_m1").toInt(), 0, 100));
    if (server.hasArg("a_mV1"))          o.mV1          = static_cast<uint8_t>(constrain(server.arg("a_mV1").toInt(), 0, 100));
    if (server.hasArg("a_m2"))           o.mV2          = static_cast<uint8_t>(constrain(server.arg("a_m2").toInt(), 0, 100));
    if (server.hasArg("a_mV2"))          o.mV2          = static_cast<uint8_t>(constrain(server.arg("a_mV2").toInt(), 0, 100));
    if (server.hasArg("a_mAux"))         o.mAux         = static_cast<uint8_t>(constrain(server.arg("a_mAux").toInt(), 0, 100));
    if (server.hasArg("a_auxSrc")) {
        String as = server.arg("a_auxSrc");
        if (as == "ring")       o.auxRing = true;
        else if (as == "noise") o.auxRing = false;
        else if (as == "pink")  { o.auxRing = false; o.noisePink = true; }
        else if (as == "white") { o.auxRing = false; o.noisePink = false; }
    }
    if (server.hasArg("a_rev"))          o.vcfRev       = static_cast<uint8_t>(constrain(server.arg("a_rev").toInt(), 1, 3));
    if (server.hasArg("a_vcfRev"))       o.vcfRev       = static_cast<uint8_t>(constrain(server.arg("a_vcfRev").toInt(), 1, 3));
    if (server.hasArg("a_cut"))          o.cut          = constrain(server.arg("a_cut").toFloat(), 16.0f, 16000.0f);
    if (server.hasArg("a_res"))          o.res          = static_cast<uint8_t>(constrain(server.arg("a_res").toInt(), 0, 95));
    if (server.hasArg("a_vcfM0Src"))     o.vcfM0ShMix   = (server.arg("a_vcfM0Src") == "sh_mix");
    if (server.hasArg("a_kybd"))         o.kybd         = static_cast<uint8_t>(constrain(server.arg("a_kybd").toInt(), 0, 100));
    if (server.hasArg("a_vcfM1Src"))     o.vcfM1Src     = (server.arg("a_vcfM1Src") == "lfo") ? 1 : 0;
    if (server.hasArg("a_vcfM1"))        o.vcfM1        = static_cast<uint8_t>(constrain(server.arg("a_vcfM1").toInt(), 0, 100));
    if (server.hasArg("a_vcfM2Src"))     o.vcfM2Ar      = (server.arg("a_vcfM2Src") == "ar");
    if (server.hasArg("a_vcfM2"))        o.vcfM2        = static_cast<uint8_t>(constrain(server.arg("a_vcfM2").toInt(), 0, 100));
    if (server.hasArg("a_hpf"))          o.hpf          = constrain(server.arg("a_hpf").toFloat(), 16.0f, 16000.0f);
    if (server.hasArg("a_drive"))        o.drive        = (server.arg("a_drive").toInt() != 0 || server.arg("a_drive") == "true");
    if (server.hasArg("a_vcaGain"))      o.vcaGain      = static_cast<uint8_t>(constrain(server.arg("a_vcaGain").toInt(), 0, 100));
    if (server.hasArg("a_vcaLvl"))       o.vcaLvl       = static_cast<uint8_t>(constrain(server.arg("a_vcaLvl").toInt(), 0, 100));
    if (server.hasArg("a_vcaEnv"))       o.vcaAr        = (server.arg("a_vcaEnv") == "ar");
    if (server.hasArg("a_adsrTrig"))     o.adsrLfoRpt   = (server.arg("a_adsrTrig") == "lfo");
    if (server.hasArg("a_arTrig"))       o.arLfoRpt     = (server.arg("a_arTrig") == "lfo");
    if (server.hasArg("a_repeatMode"))   o.autoRepeat   = (server.arg("a_repeatMode") == "auto");
    if (server.hasArg("a_a"))            o.a            = static_cast<uint16_t>(constrain(server.arg("a_a").toInt(), 1, 3000));
    if (server.hasArg("a_d"))            o.d            = static_cast<uint16_t>(constrain(server.arg("a_d").toInt(), 10, 4000));
    if (server.hasArg("a_s"))            o.s            = static_cast<uint8_t>(constrain(server.arg("a_s").toInt(), 0, 100));
    if (server.hasArg("a_r"))            o.r            = static_cast<uint16_t>(constrain(server.arg("a_r").toInt(), 10, 4000));
    if (server.hasArg("a_arA"))          o.arA          = static_cast<uint16_t>(constrain(server.arg("a_arA").toInt(), 1, 2000));
    if (server.hasArg("a_arR"))          o.arR          = static_cast<uint16_t>(constrain(server.arg("a_arR").toInt(), 10, 3000));

    // --- Sequential Circuits Pro-One ---
    ProOneParams& po = p.proone;
    if (server.hasArg("p_mFilAmt"))   po.mFilAmt   = static_cast<uint8_t>(constrain(server.arg("p_mFilAmt").toInt(), 0, 100));
    if (server.hasArg("p_mFilWh"))    po.mFilWh    = (server.arg("p_mFilWh").toInt() != 0);
    if (server.hasArg("p_mOscBAmt"))  po.mOscBAmt  = static_cast<uint8_t>(constrain(server.arg("p_mOscBAmt").toInt(), 0, 100));
    if (server.hasArg("p_mOscBWh"))   po.mOscBWh   = (server.arg("p_mOscBWh").toInt() != 0);
    if (server.hasArg("p_mLfoAmt"))   po.mLfoAmt   = static_cast<uint8_t>(constrain(server.arg("p_mLfoAmt").toInt(), 0, 100));
    if (server.hasArg("p_mLfoWh"))    po.mLfoWh    = (server.arg("p_mLfoWh").toInt() != 0);
    if (server.hasArg("p_dAFreq"))    po.dAFreq    = static_cast<uint8_t>(constrain(server.arg("p_dAFreq").toInt(), 0, 2));
    if (server.hasArg("p_dAPw"))      po.dAPw      = static_cast<uint8_t>(constrain(server.arg("p_dAPw").toInt(), 0, 2));
    if (server.hasArg("p_dBFreq"))    po.dBFreq    = static_cast<uint8_t>(constrain(server.arg("p_dBFreq").toInt(), 0, 2));
    if (server.hasArg("p_dBPw"))      po.dBPw      = static_cast<uint8_t>(constrain(server.arg("p_dBPw").toInt(), 0, 2));
    if (server.hasArg("p_dFilt"))     po.dFilt     = static_cast<uint8_t>(constrain(server.arg("p_dFilt").toInt(), 0, 2));
    if (server.hasArg("p_aFreq"))     po.aFreq     = static_cast<int16_t>(constrain(server.arg("p_aFreq").toInt(), -1200, 1200));
    if (server.hasArg("p_aOct"))      po.aOct      = static_cast<uint8_t>(constrain(server.arg("p_aOct").toInt(), 0, 3));
    if (server.hasArg("p_aSaw"))      po.aSaw      = (server.arg("p_aSaw").toInt() != 0);
    if (server.hasArg("p_aPulse"))    po.aPulse    = (server.arg("p_aPulse").toInt() != 0);
    if (server.hasArg("p_aPw"))       po.aPw       = static_cast<uint8_t>(constrain(server.arg("p_aPw").toInt(), 0, 100));
    if (server.hasArg("p_sync"))      po.sync      = (server.arg("p_sync").toInt() != 0);
    if (server.hasArg("p_bFreq"))     po.bFreq     = static_cast<int16_t>(constrain(server.arg("p_bFreq").toInt(), -1200, 1200));
    if (server.hasArg("p_bOct"))      po.bOct      = static_cast<uint8_t>(constrain(server.arg("p_bOct").toInt(), 0, 3));
    if (server.hasArg("p_bSaw"))      po.bSaw      = (server.arg("p_bSaw").toInt() != 0);
    if (server.hasArg("p_bTri"))      po.bTri      = (server.arg("p_bTri").toInt() != 0);
    if (server.hasArg("p_bPulse"))    po.bPulse    = (server.arg("p_bPulse").toInt() != 0);
    if (server.hasArg("p_bPw"))       po.bPw       = static_cast<uint8_t>(constrain(server.arg("p_bPw").toInt(), 0, 100));
    if (server.hasArg("p_bLoFreq"))   po.bLoFreq   = (server.arg("p_bLoFreq").toInt() != 0);
    if (server.hasArg("p_bKybd"))     po.bKybd     = (server.arg("p_bKybd").toInt() != 0);
    if (server.hasArg("p_lfoRate"))   po.lfoRate   = constrain(server.arg("p_lfoRate").toFloat(), 0.1f, 25.0f);
    if (server.hasArg("p_lfoSaw"))    po.lfoSaw    = (server.arg("p_lfoSaw").toInt() != 0);
    if (server.hasArg("p_lfoTri"))    po.lfoTri    = (server.arg("p_lfoTri").toInt() != 0);
    if (server.hasArg("p_lfoSqr"))    po.lfoSqr    = (server.arg("p_lfoSqr").toInt() != 0);
    if (server.hasArg("p_mixA"))      po.mixA      = static_cast<uint8_t>(constrain(server.arg("p_mixA").toInt(), 0, 100));
    if (server.hasArg("p_mixB"))      po.mixB      = static_cast<uint8_t>(constrain(server.arg("p_mixB").toInt(), 0, 100));
    if (server.hasArg("p_mixNoise"))  po.mixNoise  = static_cast<uint8_t>(constrain(server.arg("p_mixNoise").toInt(), 0, 100));
    if (server.hasArg("p_glide"))     po.glide     = static_cast<uint16_t>(constrain(server.arg("p_glide").toInt(), 0, 600));
    if (server.hasArg("p_autoGlide")) po.autoGlide = (server.arg("p_autoGlide").toInt() != 0);
    if (server.hasArg("p_retrig"))    po.retrig    = (server.arg("p_retrig").toInt() != 0);
    if (server.hasArg("p_repeat"))    po.repeat    = (server.arg("p_repeat").toInt() != 0);
    if (server.hasArg("p_drone"))     po.drone     = (server.arg("p_drone").toInt() != 0);
    if (server.hasArg("p_cut"))       po.cut       = constrain(server.arg("p_cut").toFloat(), 30.0f, 15000.0f);
    if (server.hasArg("p_res"))       po.res       = static_cast<uint8_t>(constrain(server.arg("p_res").toInt(), 0, 100));
    if (server.hasArg("p_envAmt"))    po.envAmt    = static_cast<uint8_t>(constrain(server.arg("p_envAmt").toInt(), 0, 100));
    if (server.hasArg("p_kybd"))      po.kybd      = static_cast<uint8_t>(constrain(server.arg("p_kybd").toInt(), 0, 100));
    if (server.hasArg("p_fA"))        po.fA        = static_cast<uint16_t>(constrain(server.arg("p_fA").toInt(), 2, 2000));
    if (server.hasArg("p_fD"))        po.fD        = static_cast<uint16_t>(constrain(server.arg("p_fD").toInt(), 15, 3000));
    if (server.hasArg("p_fS"))        po.fS        = static_cast<uint8_t>(constrain(server.arg("p_fS").toInt(), 0, 100));
    if (server.hasArg("p_fR"))        po.fR        = static_cast<uint16_t>(constrain(server.arg("p_fR").toInt(), 15, 3000));
    if (server.hasArg("p_aA"))        po.aA        = static_cast<uint16_t>(constrain(server.arg("p_aA").toInt(), 2, 2000));
    if (server.hasArg("p_aD"))        po.aD        = static_cast<uint16_t>(constrain(server.arg("p_aD").toInt(), 15, 3000));
    if (server.hasArg("p_aS"))        po.aS        = static_cast<uint8_t>(constrain(server.arg("p_aS").toInt(), 0, 100));
    if (server.hasArg("p_aR"))        po.aR        = static_cast<uint16_t>(constrain(server.arg("p_aR").toInt(), 15, 3000));
    if (server.hasArg("p_vol"))       po.vol       = static_cast<uint8_t>(constrain(server.arg("p_vol").toInt(), 0, 100));
    if (server.hasArg("p_tune"))      po.tune      = static_cast<int8_t>(constrain(server.arg("p_tune").toInt(), -100, 100));

    // --- TB-303 ---
    if (server.hasArg("tbWave"))    p.tb.square = (server.arg("tbWave") == "square");
    if (server.hasArg("tb_tune"))   p.tb.tune   = static_cast<int8_t>(constrain(server.arg("tb_tune").toInt(), -12, 12));
    if (server.hasArg("tb_cutoff")) p.tb.cutoff = constrain(server.arg("tb_cutoff").toFloat(), 80.0f, 6000.0f);
    if (server.hasArg("tb_reso"))   p.tb.reso   = static_cast<uint8_t>(constrain(server.arg("tb_reso").toInt(), 0, 96));
    if (server.hasArg("tb_envMod")) p.tb.envMod = static_cast<uint8_t>(constrain(server.arg("tb_envMod").toInt(), 0, 100));
    if (server.hasArg("tb_decay"))  p.tb.decay  = static_cast<uint16_t>(constrain(server.arg("tb_decay").toInt(), 50, 1200));
    if (server.hasArg("tb_accent")) p.tb.accent = static_cast<uint8_t>(constrain(server.arg("tb_accent").toInt(), 0, 100));
    if (server.hasArg("tb_tr")) {
        String tr = server.arg("tb_tr");
        if (tr == "off") { p.tb.transposeOn = false; p.tb.transposeSt = 0; }
        else { p.tb.transposeOn = true; p.tb.transposeSt = static_cast<int8_t>(constrain(tr.toInt(), -12, 24)); }
    }
    if (server.hasArg("tbPlay"))    audioEngine.setTbPlay(server.arg("tbPlay").toInt() != 0);

    // --- TR-808 / TR-909 ---
    if (server.hasArg("trModel"))   p.tr.is909   = (server.arg("trModel") == "909");
    if (server.hasArg("trShuffle")) p.tr.shuffle = static_cast<uint8_t>(constrain(server.arg("trShuffle").toInt(), 0, 60));
    if (server.hasArg("trAccent"))  p.tr.accent  = static_cast<uint8_t>(constrain(server.arg("trAccent").toInt(), 0, 100));
    if (server.hasArg("trPlay"))    audioEngine.setTrPlay(server.arg("trPlay").toInt() != 0);

    // --- Arpégiateur Universel ---
    if (server.hasArg("arpOn")) {
        bool on = (server.arg("arpOn").toInt() != 0);
        p.arpMod.on = on;
        if (!on) audioEngine.allNotesOff();
    }
    if (server.hasArg("arpHold"))   p.arpMod.hold  = (server.arg("arpHold").toInt() != 0);
    if (server.hasArg("arp_chord")) p.arpMod.chord = parseArpChord(server.arg("arp_chord"));
    if (server.hasArg("arp_inv"))   p.arpMod.inv   = static_cast<uint8_t>(constrain(server.arg("arp_inv").toInt(), 0, 3));
    if (server.hasArg("arp_octs"))  p.arpMod.octs  = static_cast<uint8_t>(constrain(server.arg("arp_octs").toInt(), 1, 3));
    if (server.hasArg("arp_dir"))   p.arpMod.dir   = parseArpDir(server.arg("arp_dir"));
    if (server.hasArg("arp_div"))   p.arpMod.div   = parseArpDiv(server.arg("arp_div"));
    if (server.hasArg("arp_gate"))  p.arpMod.gate  = static_cast<uint8_t>(constrain(server.arg("arp_gate").toInt(), 20, 100));

    // --- Mixer + Drive + Reverb + Compresseur Master + Sidechain Kick ---
    MixerParams& mx = p.mixer;
    if (server.hasArg("mx_synth_v"))      mx.synth.vol    = static_cast<uint8_t>(constrain(server.arg("mx_synth_v").toInt(), 0, 100));
    if (server.hasArg("mx_synth_drive"))  mx.synth.drive  = (server.arg("mx_synth_drive").toInt() != 0);
    if (server.hasArg("mx_synth_reverb")) mx.synth.reverb = (server.arg("mx_synth_reverb").toInt() != 0);
    if (server.hasArg("mx_synth_m"))      mx.synth.mute   = (server.arg("mx_synth_m").toInt() != 0);
    if (server.hasArg("mx_tb_v"))         mx.tb.vol       = static_cast<uint8_t>(constrain(server.arg("mx_tb_v").toInt(), 0, 100));
    if (server.hasArg("mx_tb_drive"))     mx.tb.drive     = (server.arg("mx_tb_drive").toInt() != 0);
    if (server.hasArg("mx_tb_reverb"))    mx.tb.reverb    = (server.arg("mx_tb_reverb").toInt() != 0);
    if (server.hasArg("mx_tb_m"))         mx.tb.mute      = (server.arg("mx_tb_m").toInt() != 0);
    if (server.hasArg("mx_tr_v"))         mx.tr.vol       = static_cast<uint8_t>(constrain(server.arg("mx_tr_v").toInt(), 0, 100));
    if (server.hasArg("mx_tr_drive"))     mx.tr.drive     = (server.arg("mx_tr_drive").toInt() != 0);
    if (server.hasArg("mx_tr_reverb"))    mx.tr.reverb    = (server.arg("mx_tr_reverb").toInt() != 0);
    if (server.hasArg("mx_tr_m"))         mx.tr.mute      = (server.arg("mx_tr_m").toInt() != 0);
    if (server.hasArg("mx_dm"))           mx.driveMode    = parseDriveMode(server.arg("mx_dm"));
    if (server.hasArg("mx_drive"))        mx.drive        = static_cast<uint8_t>(constrain(server.arg("mx_drive").toInt(), 0, 100));
    if (server.hasArg("mx_reverb"))       mx.reverb       = static_cast<uint8_t>(constrain(server.arg("mx_reverb").toInt(), 0, 100));
    if (server.hasArg("mx_master"))       mx.master       = static_cast<uint8_t>(constrain(server.arg("mx_master").toInt(), 0, 100));
    if (server.hasArg("mx_compOn"))       mx.compOn       = (server.arg("mx_compOn").toInt() != 0);
    if (server.hasArg("mx_compThresh"))   mx.compThresh   = constrain(server.arg("mx_compThresh").toFloat(), -36.0f, 0.0f);
    if (server.hasArg("mx_compRatio"))    mx.compRatio    = constrain(server.arg("mx_compRatio").toFloat(), 1.0f, 20.0f);
    if (server.hasArg("mx_compAtk"))      mx.compAtkMs    = constrain(server.arg("mx_compAtk").toFloat(), 1.0f, 80.0f);
    if (server.hasArg("mx_compRel"))      mx.compRelMs    = constrain(server.arg("mx_compRel").toFloat(), 40.0f, 500.0f);
    if (server.hasArg("mx_compMakeup"))   mx.compMakeupDb = constrain(server.arg("mx_compMakeup").toFloat(), 0.0f, 12.0f);
    if (server.hasArg("mx_scDepth"))      mx.scDepth      = static_cast<uint8_t>(constrain(server.arg("mx_scDepth").toInt(), 0, 100));
    if (server.hasArg("mx_scRel"))        mx.scRelMs      = constrain(server.arg("mx_scRel").toFloat(), 60.0f, 450.0f);
    if (server.hasArg("mx_scSynth"))      mx.scSynth      = (server.arg("mx_scSynth").toInt() != 0);
    if (server.hasArg("mx_scTb"))         mx.scTb         = (server.arg("mx_scTb").toInt() != 0);

    server.send(200, "text/plain", "OK");
}

void handleTbSync() {
    if (!requireOwner()) return;
    if (server.hasArg("s")) {
        String s = server.arg("s");
        int start = 0;
        for (int i = 0; i < 16 && start <= static_cast<int>(s.length()); ++i) {
            int comma = s.indexOf(',', start);
            String tok = (comma < 0) ? s.substring(start) : s.substring(start, comma);
            int p1 = tok.indexOf('.');
            int p2 = (p1 >= 0) ? tok.indexOf('.', p1 + 1) : -1;
            int p3 = (p2 >= 0) ? tok.indexOf('.', p2 + 1) : -1;
            if (p1 > 0 && p2 > p1 && p3 > p2) {
                TbStep& st = audioEngine.params.tb.steps[i];
                st.note  = static_cast<uint8_t>(constrain(tok.substring(0, p1).toInt(), 0, 13));
                st.oct   = static_cast<int8_t>(constrain(tok.substring(p1 + 1, p2).toInt(), -1, 1));
                st.acc   = static_cast<uint8_t>(tok.substring(p2 + 1, p3).toInt() != 0 ? 1 : 0);
                st.slide = static_cast<uint8_t>(tok.substring(p3 + 1).toInt() != 0 ? 1 : 0);
            }
            if (comma < 0) break;
            start = comma + 1;
        }
    }
    server.send(200, "text/plain", "OK");
}

void handleTrSync() {
    if (!requireOwner()) return;
    if (server.hasArg("trig")) {
        int ti = server.arg("trig").toInt();
        if (ti >= 0 && ti < TR_NUM_TRACKS) {
            audioEngine.triggerDrum(static_cast<TrInstrument>(ti), false);
        }
    }
    if (server.hasArg("all")) {
        String all = server.arg("all");
        int start = 0;
        for (int ti = 0; ti < TR_NUM_TRACKS && start <= static_cast<int>(all.length()); ++ti) {
            int semi = all.indexOf(';', start);
            String tok = (semi < 0) ? all.substring(start) : all.substring(start, semi);
            int p1 = tok.indexOf('.');
            int p2 = (p1 >= 0) ? tok.indexOf('.', p1 + 1) : -1;
            int p3 = (p2 >= 0) ? tok.indexOf('.', p2 + 1) : -1;
            if (p1 > 0 && p2 > p1 && p3 > p2) {
                TrTrack& tr = audioEngine.params.tr.tracks[ti];
                tr.level = static_cast<uint8_t>(constrain(tok.substring(0, p1).toInt(), 0, 100));
                tr.tone  = static_cast<uint8_t>(constrain(tok.substring(p1 + 1, p2).toInt(), 0, 100));
                tr.decay = static_cast<uint8_t>(constrain(tok.substring(p2 + 1, p3).toInt(), 0, 100));
                String pat = tok.substring(p3 + 1);
                int p4 = pat.indexOf('.');
                if (p4 >= 0) {
                    tr.alt = (pat.substring(p4 + 1).toInt() != 0);
                    pat = pat.substring(0, p4);
                }
                for (int s = 0; s < 16 && s < static_cast<int>(pat.length()); ++s) {
                    char ch = pat[s];
                    tr.pat[s] = (ch == '2') ? 2 : ((ch == '1') ? 1 : 0);
                }
            }
            if (semi < 0) break;
            start = semi + 1;
        }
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
    Serial.printf("[WiFi] Nouvelle config sauvegardée : '%s'\n", ssid.c_str());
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
    Serial.println("[WiFi] Identifiants oubliés.");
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
    Serial.println("Commandes Série : [Entrée]=Statut | p=Appairage 25s | r=Révoquer contrôleur | 0=Reset PIN 1972");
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
    if (Serial.available()) {
        char cmd = 0;
        while (Serial.available()) {
            char c = static_cast<char>(Serial.read());
            if (c != '\r' && c != '\n' && cmd == 0) cmd = c;
        }
        if (cmd == 'p' || cmd == 'P') {
            startPairingWindow("moniteur Série");
        } else if (cmd == 'r' || cmd == 'R') {
            saveOwnerTokenToNvs("");
            audioEngine.allNotesOff();
            Serial.println("[Auth] Contrôleur révoqué -> mode Invité pour tous.");
        } else if (cmd == '0') {
            saveMasterPinToNvs(DEFAULT_PIN);
            Serial.printf("[Auth] Code PIN maître réinitialisé à '%s'.\n", DEFAULT_PIN);
        } else {
            printNetworkInfo();
        }
    }
    delay(2);
}
