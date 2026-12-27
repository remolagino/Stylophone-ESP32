# Architecture du Schéma Électronique — Stylophone ESP32-S3

Ce document détaille le câblage exact à saisir dans **EasyEDA Pro** (avec les codes LCSC de [BOM.md](BOM.md)) afin de faciliter la saisie du schéma et le routage PCB pour JLCPCB.

---

## Vue d'ensemble des blocs

```mermaid
flowchart LR
  USB["USB-C (Waveshare VBUS 5V)"] --> TP4056["TP4056 + Power-Path\n(AO3401A + SS34)"]
  LIPO["Batterie LiPo 3,7V\n(JST-PH J1)"] <--> TP4056
  TP4056 --> SW1["SW1 Power ON/OFF"] --> VSYS["Rail VSYS (3,7–5V)"]
  VSYS --> U1["U1 Waveshare\nESP32-S3-Zero\n(LDO 3,3V interne)"]
  VSYS --> U7["U7 LM4863\nAmpli Audio"]

  KEYS["20 touches ENIG\n+ SW2 (3 pos) + OCT-/OCT+"] --> SR["U2..U4\n3× 74HC165D\n(SOIC-16)"]
  SR -- "GPIO10/12/13" --> U1

  U1 -- "I2S GPIO7/8/9" --> DAC["U5 PCM5102A\nDAC 32-bit"]
  DAC -- "Ligne L/R" --> VOL["RV2 Volume\n10k Log"] --> U7
  U7 -- "BTL" --> SPK["J3 Haut-parleur 8Ω"]
  U7 -- "SE + HP-SENSE" --> JACK["J2 Jack 3,5mm\n(PJ-320A 5 broches)"]

  DAC -. "Optionnel" .-> BT["U6 KCX_BT_EMITTER\n(UART GPIO43/44)"]
  U1 -. "AT + PWR" .-> BT
```

---

## Détail des connexions critiques

### 1. Chaîne de registres `74HC165D` (`U2` → `U3` → `U4`)
* **Horloge commune (`SR_CLK` → `GPIO12`) :** broche `2 (CP)` de `U2`, `U3`, `U4`.
* **Capture parallèle commune (`SR_LOAD` → `GPIO10`) :** broche `1 (~PL)` de `U2`, `U3`, `U4`.
* **Clock Enable (`~CE`, broche `15`) :** reliée à `GND` sur les 3 puces.
* **Chaînage série :**
  * `U4` (touches 17–20 + `SW2` + `OCT-`/`OCT+`) : `DS (10)` → `GND`, `Q7 (9)` → `U3 DS (10)`.
  * `U3` (touches 9–16) : `Q7 (9)` → `U2 DS (10)`.
  * `U2` (touches 1–8) : `Q7 (9)` → `SR_DATA (GPIO13)`.
* **Protection ESD & Pull-ups :** chaque entrée `D0..D7` possède un pull-up `10 kΩ` vers `+3V3` ; les 20 touches ont en plus une résistance série `1 kΩ` vers les pads ENIG. Le stylet est relié à `GND` via `R21 (100 Ω)`.

### 2. Chaîne Audio (`PCM5102A` → `RV2` → `LM4863` → `J2` / `J3`)
* **`U5` (`PCM5102APWR`) en mode I2S sans MCLK (PLL interne) :**
  * `SCK (12)` → `GND` (active la PLL interne à partir de `BCK` !).
  * `BCK (13)` → `GPIO7`, `DIN (14)` → `GPIO9`, `LRCK (15)` → `GPIO8`.
  * `FMT (16)` → `GND` (format I2S standard), `XSMT (17)` → `+3V3` (unmute), `FLT (11)` → `GND` (latence normale), `DEMP (10)` → `GND`.
  * Charge pump interne : `C10 (2,2 µF)` entre `CAPP (2)` et `CAPM (4)` ; `C11 (2,2 µF)` entre `VNEG (5)` et `GND`.
  * Filtre RC sortie : `R26/R27 (470 Ω)` + `2,2 nF` vers `GND` sur `OUTL (6)` et `OUTR (7)` → vers le potentiomètre `RV2` (Volume) et vers `U6` (`KCX_BT_EMITTER` optionnel).
* **`U7` (`LM4863` SOIC-16) :**
  * Alimenté en `VSYS` (3,7–5 V) avec découplage `100 nF + 220 µF` au plus près.
  * Gain unitaire : `R22/R23 (20 kΩ)` en entrée et `R24/R25 (20 kΩ)` en contre-réaction.
  * Broche `HP-SENSE (16)` reliée à la broche de détection du jack `J2 (PJ-320A)` avec pull-down `100 kΩ` : sans casque = mode ponté BTL vers `J3` (HP 8 Ω) ; casque inséré = bascule automatique en mode *single-ended* vers `J2` (via condensateurs de couplage `220 µF`).

### 3. Alimentation LiPo + *Power-Path* (`TP4056` + `AO3401A` + `SS34`)
* `VBUS (+5V_USB)` depuis la broche `5V` du Waveshare → entrée `VCC (4, 8)` du `TP4056` **et** anode de `D1 (SS34)` + grille de `Q1 (AO3401A)` (avec pull-down `100 kΩ` vers `GND`).
* **Sans USB :** grille de `Q1` à `0 V` → `Q1` conduit → `VBAT` alimente `VSYS` (après `SW1`).
* **Avec USB :** grille de `Q1` à `5 V` → `Q1` bloqué (la batterie charge tranquillement via le `TP4056` sans charge parasite), et `D1` alimente directement `VSYS` !
* **Mesure batterie :** `VBAT` → pont `100 kΩ / 100 kΩ` (`R30, R31`) + `C18 (100 nF)` → `GPIO6 (VBAT_SENSE)`.
