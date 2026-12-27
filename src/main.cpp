#include <Arduino.h>
#include "pinout.h"

static constexpr uint8_t NUM_SHIFT_REGISTERS = 3; // 3 x 8 = 24 bits (20 touches + 4 switches)

uint32_t readKeyboardRaw() {
    // Capture parallèle des entrées (impulsion basse sur SH/LD)
    digitalWrite(PIN_SR_LOAD, LOW);
    delayMicroseconds(5);
    digitalWrite(PIN_SR_LOAD, HIGH);
    delayMicroseconds(5);

    uint32_t state = 0;
    for (int i = 0; i < NUM_SHIFT_REGISTERS * 8; ++i) {
        state <<= 1;
        // Stylet à la masse : une touche appuyée lit LOW (0)
        if (digitalRead(PIN_SR_DATA) == LOW) {
            state |= 1UL;
        }
        digitalWrite(PIN_SR_CLK, HIGH);
        delayMicroseconds(2);
        digitalWrite(PIN_SR_CLK, LOW);
        delayMicroseconds(2);
    }
    return state;
}

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("Stylophone ESP32-S3-Zero — Initialisation...");

    pinMode(PIN_SR_LOAD, OUTPUT);
    pinMode(PIN_SR_CLK, OUTPUT);
    pinMode(PIN_SR_DATA, INPUT);
    digitalWrite(PIN_SR_LOAD, HIGH);
    digitalWrite(PIN_SR_CLK, LOW);
}

void loop() {
    static uint32_t lastState = 0;
    uint32_t currentState = readKeyboardRaw();

    if (currentState != lastState) {
        Serial.printf("Clavier/Switches: 0x%06lX\n", static_cast<unsigned long>(currentState));
        lastState = currentState;
    }

    delay(5);
}
