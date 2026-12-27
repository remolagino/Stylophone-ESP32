#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include "pinout.h"
#include "web_ui.h"

// --- Configuration Point d'accès & Portail Captif ---
static const char* AP_SSID = "Stylophone-S3";
static const byte DNS_PORT = 53;
static const IPAddress AP_IP(192, 168, 4, 1);

DNSServer dnsServer;
WebServer server(80);

// --- État partagé du synthétiseur & test LED ---
struct SynthState {
    int octave = 0;         // -2 .. +2
    int wave = 0;           // 0 = Saw, 1 = Square, 2 = Triangle
    int vibrato = 25;       // 0 .. 100
    int reverb = 30;        // 0 .. 100
    int bpm = 120;          // 60 .. 180
    bool trPlay = false;    // Séquenceur TR-808 actif (bat la LED !)
    String ledMode = "blink";
    uint32_t noteFlashUntil = 0;
    uint8_t lastNote = 0;
} state;

// --- Pilotage LED RGB WS2812 intégrée sur Waveshare ESP32-S3-Zero (GPIO21) ---
void setLedRGB(uint8_t r, uint8_t g, uint8_t b) {
    neopixelWrite(PIN_ONBOARD_LED, r, g, b);
}

void hsvToRgb(uint8_t h, uint8_t& r, uint8_t& g, uint8_t& b) {
    uint8_t region = h / 43;
    uint8_t rem = (h - (region * 43)) * 6;
    uint8_t val = 45; // Luminosité douce pour le bureau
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

void updateLed() {
    uint32_t now = millis();

    // Flash lumineux quand une touche virtuelle est pressée sur l'interface web
    if (now < state.noteFlashUntil) {
        uint8_t r, g, b;
        hsvToRgb(static_cast<uint8_t>(state.lastNote * 12), r, g, b);
        setLedRGB(r * 2, g * 2, b * 2);
        return;
    }

    // Si la TR-808 tourne, la LED bat la mesure au BPM !
    if (state.trPlay) {
        uint32_t beatMs = 60000UL / static_cast<uint32_t>(constrain(state.bpm, 60, 180));
        bool pulse = (now % beatMs) < 80;
        setLedRGB(pulse ? 55 : 4, pulse ? 18 : 2, 0);
        return;
    }

    if (state.ledMode == "off") {
        setLedRGB(0, 0, 0);
    } else if (state.ledMode == "blink") {
        bool on = ((now / 500) % 2) == 0;
        setLedRGB(on ? 40 : 0, on ? 30 : 0, on ? 5 : 0); // Doré Stylophone
    } else if (state.ledMode == "rainbow") {
        uint8_t r, g, b;
        hsvToRgb(static_cast<uint8_t>((now / 15) & 0xFF), r, g, b);
        setLedRGB(r, g, b);
    } else {
        // Mode "octave" : couleur dédiée de -2 (bleu) à +2 (rouge)
        switch (state.octave) {
            case -2: setLedRGB(0,  10, 45); break;
            case -1: setLedRGB(0,  35, 35); break;
            case  0: setLedRGB(40, 30,  5); break;
            case  1: setLedRGB(45, 18,  0); break;
            default: setLedRGB(50,  5,  5); break;
        }
    }
}

// --- Handlers HTTP & Portail Captif ---
void handleRoot() {
    server.send_P(200, "text/html", WEB_UI_HTML);
}

void handleState() {
    String json = "{";
    json += "\"octave\":" + String(state.octave) + ",";
    json += "\"wave\":" + String(state.wave) + ",";
    json += "\"vibrato\":" + String(state.vibrato) + ",";
    json += "\"reverb\":" + String(state.reverb) + ",";
    json += "\"bpm\":" + String(state.bpm) + ",";
    json += "\"trPlay\":" + String(state.trPlay ? 1 : 0) + ",";
    json += "\"ledMode\":\"" + state.ledMode + "\"";
    json += "}";
    server.send(200, "application/json", json);
}

void handleSet() {
    if (server.hasArg("ledMode")) {
        state.ledMode = server.arg("ledMode");
        Serial.printf("[WEB] LED mode -> %s\n", state.ledMode.c_str());
    }
    if (server.hasArg("octave")) {
        state.octave = constrain(server.arg("octave").toInt(), -2, 2);
        Serial.printf("[WEB] Octave -> %d\n", state.octave);
    }
    if (server.hasArg("wave")) {
        state.wave = constrain(server.arg("wave").toInt(), 0, 2);
        Serial.printf("[WEB] Wave -> %d\n", state.wave);
    }
    if (server.hasArg("vibrato")) {
        state.vibrato = constrain(server.arg("vibrato").toInt(), 0, 100);
    }
    if (server.hasArg("reverb")) {
        state.reverb = constrain(server.arg("reverb").toInt(), 0, 100);
    }
    if (server.hasArg("bpm")) {
        state.bpm = constrain(server.arg("bpm").toInt(), 60, 180);
        Serial.printf("[WEB] TR-808 BPM -> %d\n", state.bpm);
    }
    if (server.hasArg("trPlay")) {
        state.trPlay = (server.arg("trPlay").toInt() != 0);
        Serial.printf("[WEB] TR-808 -> %s\n", state.trPlay ? "PLAY" : "STOP");
    }
    if (server.hasArg("note")) {
        state.lastNote = static_cast<uint8_t>(constrain(server.arg("note").toInt(), 0, 19));
        state.noteFlashUntil = millis() + 180;
        Serial.printf("[WEB] Note touche #%u (oct %d)\n", state.lastNote, state.octave);
    }
    server.send(200, "text/plain", "OK");
}

void handleCaptiveRedirect() {
    server.sendHeader("Location", String("http://") + AP_IP.toString() + "/", true);
    server.send(302, "text/plain", "");
}

void setup() {
    Serial.begin(115200);
    delay(400);
    Serial.println("\n=== Stylophone ESP32-S3-Zero : Portail Captif & Test LED ===");

    // Petit flash d'accueil doré sur la LED WS2812
    setLedRGB(45, 35, 5);

    // Démarrage du Point d'accès Wi-Fi (ouvert pour accès direct smartphone)
    WiFi.mode(WIFI_AP);
    WiFi.softAPConfig(AP_IP, AP_IP, IPAddress(255, 255, 255, 0));
    WiFi.softAP(AP_SSID);

    // DNS captif : redirige tous les noms de domaine vers 192.168.4.1
    dnsServer.start(DNS_PORT, "*", AP_IP);

    // Routes HTTP + détection portail captif Android / iOS / Windows
    server.on("/", HTTP_GET, handleRoot);
    server.on("/api/state", HTTP_GET, handleState);
    server.on("/api/set", HTTP_POST, handleSet);
    server.on("/generate_204", handleCaptiveRedirect);        // Android
    server.on("/hotspot-detect.html", handleCaptiveRedirect); // iOS / macOS
    server.on("/connecttest.txt", handleCaptiveRedirect);     // Windows
    server.onNotFound(handleCaptiveRedirect);
    server.begin();

    Serial.printf("AP Wi-Fi actif : %s -> http://%s/\n", AP_SSID, AP_IP.toString().c_str());
}

void loop() {
    dnsServer.processNextRequest();
    server.handleClient();
    updateLed();
    delay(2);
}
