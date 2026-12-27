# Stylophone DIY Moderne (ESP32-S3)

Synthétiseur portable au look rétro de **Stylophone classique** (stylet métallique filaire sur clavier PCB doré ENIG, 20 touches / 1,5 octave), motorisé par un **Waveshare ESP32-S3-Zero** avec synthèse numérique temps réel et interface web embarquée.

## Fonctionnalités prévues
* **Clavier rétro (20 touches, ENIG) :** Lecture via 3× `74HC165` (SOIC-16) + stylet filaire à la masse.
* **Façade stand-alone épurée :** Switch 3 positions (forme d'onde / presets), potentiomètre Vibrato, boutons `OCT-` / `OCT+`, molette Volume, Power ON/OFF.
* **Audio haute qualité :** Bus I2S → DAC `PCM5102A` → Ampli `LM4863` (SOIC-16) avec bascule automatique haut-parleur interne / prise casque 3,5 mm.
* **Moteurs de synthèse (ESP32-S3 Dual-Core) :**
  * Mode **Stylophone** classique + réverbe/délai
  * Émulation **Minimoog** (3 oscillateurs, filtre Ladder 24 dB/oct, ADSR, glide)
  * Boîte à rythmes **TR-808** (séquenceur 16 pas)
* **Interface Web embarquée :** Point d'accès Wi-Fi + portail captif skinné rétro (WebSockets temps réel).
* **Connectivité :** USB-C (flashage, recharge LiPo, USB-MIDI) + empreinte optionnelle pour module Bluetooth A2DP `KCX_BT_EMITTER`.

## Structure du projet
* `SPECIFICATIONS.md` : Spécifications techniques consolidées.
* `platformio.ini`, `include/`, `src/` : Firmware ESP32-S3 (PlatformIO / Arduino).
* `hardware/` : BOM JLCPCB (`BOM.md`, `bom_jlcpcb.csv`), architecture du schéma et fichiers **EasyEDA Pro**.
* `enclosure/` *(à venir)* : Boîtier 3D imprimable (PLA/PETG).
