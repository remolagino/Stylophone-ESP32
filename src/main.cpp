#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include "pinout.h"
#include "web_ui.h"

// --- Configuration Réseau : AP + STA + mDNS (stylophone.local) ---
static const char* AP_SSID   = "Stylophone-S3";
static const char* MDNS_HOST = "stylophone";
static const byte  DNS_PORT  = 53;
static const IPAddress AP_IP(192, 168, 4, 1);

DNSServer dnsServer;
WebServer server(80);
Preferences prefs;

// --- État partagé du synthétiseur & réseau ---
struct SynthState {
    int octave = 0;         // -2 .. +2
    int wave = 0;           // 0 = Saw, 1 = Square, 2 = Triangle
    int vibrato = 25;       // 0 .. 100
    int reverb = 30;        // 0 .. 100
    int bpm = 120;          // 60 .. 180
    bool trPlay = false;    // Séquenceur TR-808 actif (bat la LED !)
    String ledMode = "blink";
    String engine = "moog";
    uint32_t noteFlashUntil = 0;
    uint8_t lastNote = 0;

    String staSsid = "";
    bool mdnsStarted = false;
} state;

// --- Pilotage LED RGB WS2812 intégrée sur Waveshare ESP32-S3-Zero (GPIO21) ---
void setLedRGB(uint8_t r, uint8_t g, uint8_t b) {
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

void updateLed() {
    uint32_t now = millis();

    if (now < state.noteFlashUntil) {
        uint8_t r, g, b;
        hsvToRgb(static_cast<uint8_t>(state.lastNote * 12), r, g, b);
        setLedRGB(r * 2, g * 2, b * 2);
        return;
    }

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
        setLedRGB(on ? 40 : 0, on ? 30 : 0, on ? 5 : 0);
    } else if (state.ledMode == "rainbow") {
        uint8_t r, g, b;
        hsvToRgb(static_cast<uint8_t>((now / 15) & 0xFF), r, g, b);
        setLedRGB(r, g, b);
    } else {
        switch (state.octave) {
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
    if (!state.mdnsStarted && WiFi.status() == WL_CONNECTED) {
        if (MDNS.begin(MDNS_HOST)) {
            MDNS.addService("http", "tcp", 80);
            state.mdnsStarted = true;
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

    state.staSsid = ssid;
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
    server.send_P(200, "text/html", WEB_UI_HTML);
}

void handleState() {
    bool connected = (WiFi.status() == WL_CONNECTED);
    String json = "{";
    json += "\"octave\":" + String(state.octave) + ",";
    json += "\"wave\":" + String(state.wave) + ",";
    json += "\"vibrato\":" + String(state.vibrato) + ",";
    json += "\"reverb\":" + String(state.reverb) + ",";
    json += "\"bpm\":" + String(state.bpm) + ",";
    json += "\"trPlay\":" + String(state.trPlay ? 1 : 0) + ",";
    json += "\"ledMode\":\"" + state.ledMode + "\",";
    json += "\"engine\":\"" + state.engine + "\",";
    json += "\"wifiConnected\":" + String(connected ? "true" : "false") + ",";
    json += "\"wifiSsid\":\"" + jsonEscape(connected ? WiFi.SSID() : state.staSsid) + "\",";
    json += "\"wifiIp\":\"" + (connected ? WiFi.localIP().toString() : String("")) + "\",";
    json += "\"mdns\":\"http://" + String(MDNS_HOST) + ".local\"";
    json += "}";
    server.send(200, "application/json", json);
}

void handleSet() {
    if (server.hasArg("ledMode")) {
        state.ledMode = server.arg("ledMode");
        Serial.printf("[WEB] LED mode -> %s\n", state.ledMode.c_str());
    }
    if (server.hasArg("engine")) {
        state.engine = server.arg("engine");
        Serial.printf("[WEB] Moteur -> %s\n", state.engine.c_str());
    }
    if (server.hasArg("trModel")) {
        Serial.printf("[WEB] Drum Machine -> TR-%s\n", server.arg("trModel").c_str());
    }
    if (server.hasArg("octave")) {
        state.octave = constrain(server.arg("octave").toInt(), -2, 2);
        Serial.printf("[WEB] Octave -> %d\n", state.octave);
    }
    if (server.hasArg("wave")) {
        state.wave = constrain(server.arg("wave").toInt(), 0, 2);
    }
    if (server.hasArg("vibrato")) {
        state.vibrato = constrain(server.arg("vibrato").toInt(), 0, 100);
    }
    if (server.hasArg("reverb")) {
        state.reverb = constrain(server.arg("reverb").toInt(), 0, 100);
    }
    if (server.hasArg("bpm")) {
        state.bpm = constrain(server.arg("bpm").toInt(), 60, 180);
    }
    if (server.hasArg("trPlay")) {
        state.trPlay = (server.arg("trPlay").toInt() != 0);
    }
    if (server.hasArg("note")) {
        state.lastNote = static_cast<uint8_t>(constrain(server.arg("note").toInt(), 0, 19));
        state.noteFlashUntil = millis() + 180;
        Serial.printf("[WEB] Note touche #%u (oct %d)\n", state.lastNote, state.octave);
    }
    server.send(200, "text/plain", "OK");
}

void handleWifiScan() {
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
    state.staSsid = ssid;

    server.send(200, "text/plain", "OK");
    delay(200);
    MDNS.end();
    state.mdnsStarted = false;
    WiFi.disconnect(false);
    WiFi.setHostname(MDNS_HOST);
    WiFi.begin(ssid.c_str(), pass.c_str());
    Serial.printf("[WiFi] Nouvelle config sauvegardée : '%s'\n", ssid.c_str());
}

void handleWifiForget() {
    prefs.begin("wifi", false);
    prefs.clear();
    prefs.end();
    state.staSsid = "";
    MDNS.end();
    state.mdnsStarted = false;
    WiFi.disconnect(false);
    server.send(200, "text/plain", "OK");
    Serial.println("[WiFi] Identifiants oubliés.");
}

void handleCaptiveRedirect() {
    // Redirection portail captif uniquement si la requête vient de l'interface AP (192.168.4.1)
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
    Serial.println("\n=== Stylophone ESP32-S3-Zero : AP + Wi-Fi + stylophone.local ===");

    setLedRGB(45, 35, 5);

    // Mode hybride AP + STA : le portail captif reste toujours accessible en secours
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAPConfig(AP_IP, AP_IP, IPAddress(255, 255, 255, 0));
    WiFi.softAP(AP_SSID);
    dnsServer.start(DNS_PORT, "*", AP_IP);

    // Connexion automatique au Wi-Fi domestique si déjà enregistré
    connectSavedWifi();

    // Routes HTTP
    server.on("/", HTTP_GET, handleRoot);
    server.on("/api/state", HTTP_GET, handleState);
    server.on("/api/set", HTTP_POST, handleSet);
    server.on("/api/wifi/scan", HTTP_GET, handleWifiScan);
    server.on("/api/wifi/save", HTTP_POST, handleWifiSave);
    server.on("/api/wifi/forget", HTTP_POST, handleWifiForget);
    server.on("/generate_204", handleCaptiveRedirect);
    server.on("/hotspot-detect.html", handleCaptiveRedirect);
    server.on("/connecttest.txt", handleCaptiveRedirect);
    server.onNotFound(handleCaptiveRedirect);
    server.begin();

    Serial.printf("AP actif : %s -> http://%s/\n", AP_SSID, AP_IP.toString().c_str());
}

void printNetworkInfo() {
    Serial.println("--- Statut Réseau Stylophone S3 ---");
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
    startMdnsIfReady();
    updateLed();
    if (Serial.available()) {
        while (Serial.available()) Serial.read();
        printNetworkInfo();
    }
    delay(2);
}
