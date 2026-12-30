#pragma once

// ============================================================================
// Pinout préliminaire — Stylophone DIY sur Waveshare ESP32-S3-Zero
// À valider lors de la saisie du schéma EasyEDA Pro.
// ============================================================================

// --- Clavier & Contrôles façade (3x 74HC165 chaînés en SOIC-16 = 24 bits) ---
// Bits 0..19 : 20 touches du clavier (1,5 octave, La -> Mi, stylet à GND)
// Bit  20    : Switch 3 positions (position A : forme d'onde / preset 1)
// Bit  21    : Switch 3 positions (position C : forme d'onde / preset 3 ; milieu = B)
// Bit  22    : Bouton OCT- (octave inférieure)
// Bit  23    : Bouton OCT+ (octave supérieure)
constexpr int PIN_SR_LOAD = 10;  // SH/LD (actif bas)
constexpr int PIN_SR_CLK  = 12;  // CLK
constexpr int PIN_SR_DATA = 13;  // QH (données série entrantes)

// --- Audio I2S (vers DAC PCM5102A -> Ampli LM4863 SOIC-16) ---
constexpr int PIN_I2S_BCK  = 7;
constexpr int PIN_I2S_LRCK = 8;
constexpr int PIN_I2S_DOUT = 9;

// --- Commandes analogiques & boutons dédiés (ADC1 obligatoire pour coexister avec le Wi-Fi) ---
constexpr int PIN_MOD_WHEEL   = 1;   // ADC1_CH0 : Mod Wheel 10k lin (remplace le potard Vibrato)
constexpr int PIN_PITCH_BEND  = 2;   // ADC1_CH1 : Pitch Bend X (mini joystick plat PSP-1000/2000)
constexpr int PIN_VBAT_SENSE  = 6;   // ADC1_CH5 : mesure tension batterie LiPo (pont diviseur)
constexpr int PIN_BTN_AUX     = 11;  // Bouton AUX : appui court = Play/Stop TR-808/909 · appui long 2 s = Appairage Contrôle ESP32 (25 s, LED bleue)
// Note : si l'axe Y du joystick PSP est aussi câblé (ex. Aftertouch/Cutoff), il utilisera ADC1 (GPIO4/5, en décalant BT_PWR/LINK).
// Alias de compatibilité firmware :
constexpr int PIN_POT_VIBRATO = PIN_MOD_WHEEL;

// --- Module Bluetooth A2DP optionnel (KCX_BT_EMITTER) ---
constexpr int PIN_BT_TX   = 43;  // UART TX -> RX du KCX_BT_EMITTER
constexpr int PIN_BT_RX   = 44;  // UART RX <- TX du KCX_BT_EMITTER
constexpr int PIN_BT_PWR  = 4;   // Commande MOSFET alimentation module BT
constexpr int PIN_BT_LINK = 5;   // Entrée état connexion BT (HIGH = connecté)

// --- Divers ---
// GPIO3 : broche de strapping (non utilisée)
// GPIO21 : LED RGB WS2812 intégrée sur le Waveshare ESP32-S3-Zero (ex. indicateur d'octave)
constexpr int PIN_ONBOARD_LED = 21;
