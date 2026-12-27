# Spécifications Finales — Stylophone DIY Moderne (ESP32-S3)

Ce document consolide les choix techniques retenus pour le projet.

---

## 1. Architecture générale
* **Esprit :** Look et prise en main rétro d'un Stylophone classique (stylet métallique filaire sur touches dorées), motorisé par une synthèse numérique moderne.
* **MCU :** Module **Waveshare ESP32-S3-Zero** (ESP32-S3FH4R2, 4 Mo Flash, 2 Mo PSRAM, USB-C natif, LDO 3,3 V 800 mA intégré, bords crénelés / pas 2,54 mm).
* **Assemblage :** Priorité à la **soudure manuelle** (composants traversants, SOIC, 0805/1206, module Waveshare soudé sur la carte mère), tout en prévoyant une **simulation de PCBA chez JLCPCB** pour évaluer le coût d'un montage CMS partiel ou total.

---

## 2. Clavier, Stylet & Format (Look rétro Stylophone S-1)
* **Format cible :** Boîtier ~160 × 95 × 30 mm (proportions iconiques du Stylophone original).
* **Étendue :** **20 touches** (1,5 octave, de La à Mi, ~11 mm par touche blanche) intégrées directement sur le PCB.
* **Finition PCB :** **ENIG (Or chimique)** indispensable pour la durabilité, la conductivité et la glisse du stylet.
* **Lecture des touches :** **3× `74HC165`** (boîtier **SOIC-16**, très facile à souder à la main) chaînés en série (3 GPIOs seulement : `LOAD`, `CLK`, `DATA`), soit **24 entrées utilisées à 100 %** :
  * 20 entrées pour les touches du clavier (pull-up 10 kΩ + résistance série 1 kΩ de protection ESD).
  * 2 entrées pour le switch 3 positions (ON-OFF-ON) de forme d'onde / presets.
  * 2 entrées pour les petits boutons **`OCT-`** et **`OCT+`** (changement d'octave de -2 à +2, appui simultané = retour octave centrale).
* **Stylet :** Pointe arrondie en laiton reliée à `GND` (via résistance série 100 Ω), câble souple ~25–30 cm, logement encastré prévu dans le boîtier 3D.

---

## 3. Audio, Haut-parleur & Prise Casque
* **Sortie numérique :** Bus **I2S** de l'ESP32-S3 vers un DAC externe **`PCM5102A`** (TSSOP-20 ou mini module GY-PCM5102 soudable à la main).
* **Amplification & Bascule Casque :** **`LM4863`** (boîtier **SOIC-16**) :
  * Pilote le haut-parleur interne ($8\,\Omega$, $0,5\,\text{W}$–$1\,\text{W}$) en mode ponté (BTL).
  * Bascule automatiquement en mode *single-ended* sur la prise casque **Jack 3,5 mm à coupure (5 broches, ex. `PJ-320A`)** via la broche `HP-SENSE`.
* **Volume principal :** Potentiomètre logarithmique $10\,\text{k}\Omega$ analogique en entrée d'ampli (zéro latence, zéro bruit numérique).

---

## 4. Commandes physiques, Synthèse & Connectivité
* **Façade épurée (mode stand-alone) :**
  * Switch à glissière 3 positions (forme d'onde / presets favoris).
  * Petit potentiomètre **Vibrato** (sur ADC1, 0 = off).
  * 2 petits boutons poussoirs **`OCT-`** et **`OCT+`** (avec retour visuel discret possible via la LED RGB du Waveshare).
  * *(Optionnel)* 1 mini bouton Play/Stop TR-808 / Wi-Fi ON-OFF sur GPIO dédié.
* **Tranche / côté :** Interrupteur Power ON/OFF, molette/potentiomètre Volume (10 kΩ log), prise Jack 3,5 mm à coupure, port USB-C.
* **Moteurs audio (Core 1 à 44,1 kHz) :**
  * Mode **Stylophone** classique + réverbe/délai.
  * Émulation **Minimoog** (3 oscillateurs PolyBLEP, filtre Moog Ladder 24 dB/oct résonant, 2 ADSR, glide).
  * Boîte à rythmes **TR-808** (séquenceur 16 pas en arrière-plan).
* **Interface Web embarquée (Core 0) :** Point d'accès Wi-Fi + portail captif avec interface HTML/CSS/JS skinnée rétro (WebSockets temps réel, sauvegarde des presets et patterns 808 en LittleFS).
* **USB-C (natif ESP32-S3) :** Programmation, debug série, et possibilité d'**USB-MIDI** natif.
* **Bluetooth Audio (A2DP) — Empreinte optionnelle :** Empreinte réservée sur le PCB pour un module **`KCX_BT_EMITTER`** (23,5 × 15 mm, piloté en AT via `TX`/`RX` GPIO43/44, repiqué sur la sortie ligne du DAC, avec MOSFET de coupure d'alimentation). Non obligatoire pour le fonctionnement de la carte.

---

## 5. Alimentation (LiPo + USB-C — À évaluer)
* **Cible :** Batterie LiPo 3,7 V (ex. 1000–1500 mAh) + recharge via le port **USB-C du module Waveshare** (broche `5V` = `VBUS`).
* **Circuit envisagé :** **`TP4056`** (SOIC-8 EP, facile à souder) + connecteur JST-PH 2 broches + *power-path* simple (diode Schottky / P-MOSFET) pour alimenter l'ampli audio et l'entrée `5V` (3,7–6 V) du LDO 3,3 V du Waveshare.
* **Encombrement estimé :** ~15 × 15 mm sur le PCB (très faible par rapport au format cible ~160 × 95 mm).

---

## 6. Structure du dépôt
* `platformio.ini`, `include/`, `src/` : Firmware ESP32-S3 (PlatformIO).
* `hardware/` : BOM JLCPCB, architecture du schéma et conception PCB sous **EasyEDA Pro**.
* `enclosure/` *(à venir)* : Modélisation 3D du boîtier imprimable (PLA/PETG).
