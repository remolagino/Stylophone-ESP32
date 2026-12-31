# Stylo-S3 — Studio Synthé DIY Moderne (ESP32-S3)

Synthétiseur portable au look rétro (stylet métallique filaire sur clavier PCB doré ENIG, 20 touches / 1,5 octave), motorisé par un **Waveshare ESP32-S3-Zero** avec synthèse numérique temps réel 44,1 kHz stéréo et interface web embarquée.

## Fonctionnalités
* **Clavier rétro (20 touches, ENIG) :** Lecture via 3× `74HC165` (SOIC-16) + stylet filaire à la masse.
* **Façade stand-alone épurée :** Switch 3 positions (forme d'onde / presets), Mod Wheel crantée, mini-joystick Pitch Bend PSP, boutons `OCT-` / `OCT+`, `AUX`, molette Volume, Power ON/OFF.
* **Audio haute qualité :** Bus I2S 44,1 kHz stéréo → DAC `PCM5102A` → Ampli `LM4863` (SOIC-16) avec bascule automatique haut-parleur interne / prise casque & ligne 3,5 mm.
* **7 moteurs de synthèse (ESP32-S3 Core 1 + miroir WebAudio 1:1) :**
  * **Stylo-S3** : moteur rétro à stylet + réverbe/délai
  * **Mini-D** : 3 VCO, filtre Ladder 24 dB/oct, boucle Overload, Mod Bus, ADSR, glide
  * **Jun-106** : polyphonie 3–4 voix + Unison, PWM continu, HPF 4 pos., Chorus BBD stéréo
  * **Odyssey Mk3** : 2 VCO, Hard Sync, Ring Mod, S/H Mixer + Lag, 3 filtres (4023/4035/4075), Duophonie, Drone
  * **Pro-1** : 2 VCO (CEM3340), Hard Sync, matrice de modulation 2 bus (`DIRECT`/`WHEEL`) + Poly-Mod, filtre 24 dB (CEM3320), Auto-Glide, Retrig, Repeat, Drone
  * **Acid-303** : ligne de basse acide 16 pas (Slide, Accent, transposition live)
  * **Beat-808 / 909** : boîte à rythmes 10 instruments, banques A–H, mode Song, arpégiateur sample-accurate, Mixer 3 tranches + Compresseur / Sidechain
* **Interface Web embarquée (gzippée en Flash) :** Point d'accès Wi-Fi + portail captif + mDNS, avec verrouillage **Mode Maître / Mode Invité** (appairage bouton `AUX` ou PIN NVS).
* **Connectivité :** USB-C (flashage, recharge LiPo, USB-MIDI prévu) + empreinte optionnelle pour module Bluetooth A2DP `KCX_BT_EMITTER`.

## Structure du projet
* `SPECIFICATIONS.md` : Spécifications techniques consolidées.
* `platformio.ini`, `include/`, `src/` : Firmware ESP32-S3 (PlatformIO / Arduino).
* `web/` & `docs/` : Interface studio WebAudio + page de présentation GitHub Pages.
* `hardware/` : BOM JLCPCB (`BOM.md`, `bom_jlcpcb.csv`), architecture du schéma et fichiers **EasyEDA Pro**.
* `enclosure/` *(à venir)* : Boîtier 3D imprimable (PLA/PETG).

---

> **Mention légale / Disclaimer :** Projet DIY open-source, non commercial et non affilié. Les noms, façades et architectures de synthèse (**Stylo-S3**, **Mini-D**, **Jun-106**, **Odyssey Mk3**, **Pro-1**, **Acid-303**, **Beat-808/909**) sont des hommages inspirés des synthétiseurs analogiques classiques. Toutes les marques éventuellement mentionnées appartiennent à leurs propriétaires respectifs.
