# Stylo-S3 — État du projet & Guide de reprise

> Document de référence maintenu dans le dépôt pour reprendre instantanément le travail sur une autre machine ou dans une nouvelle conversation Antigravity.

---

## 1. Vue d'ensemble

**Stylo-S3** (ex-Stylophone) est un studio de poche Acid / Synthwave à **7 machines + Console de mixage** tournant sur **Waveshare ESP32-S3-Zero** (`ESP32-S3FH4R2`, 240 MHz dual-core, 4 Mo Flash, 2 Mo PSRAM), avec un double moteur audio **1:1** :

- **Firmware C++ temps réel sur ESP32-S3** : 44,1 kHz stéréo 16 bits → DAC I2S **PCM5102A** (`BCK=GPIO7`, `LRCK=GPIO8`, `DOUT=GPIO9`), plus capture/écoute directe bit-exact via USB-CDC (`STYA`).
- **Interface Web & moteur WebAudio** : servie en gzip PROGMEM par l'ESP32 (`include/web_ui.h`), testable en local (`web/dev_server.py` sur `http://localhost:8080/`) et publiée en démo autonome sur GitHub Pages (`docs/studio.html`).

### Les 7 machines + Console

1. **Stylo-S3** : stylophone classique (Saw/Square/Tri, vibrato, octaves `-2..+2`, LED RGB GPIO21).
2. **Mini-D** (Minimoog Model D) : 3 oscillateurs (dont mode `LO` `-5`), bruit blanc/rose, overload pré-filtre + feedback, filtre Ladder 24 dB/oct LP/HP, modulation bus.
3. **Jun-106** (Roland Juno-6/106) : 3 voix polyphoniques (`POLY 1`, `POLY 2`, `UNISON`), DCO maître unique partagé Saw/Pulse PWM/Sub, HPF global 4 positions, VCF 24 dB/oct, VCA ENV/GATE, Chorus BBD stéréo I/II/I+II.
4. **Odyssey Mk3** (ARP Odyssey Rev 3) : 2 VCO, Duophonie, Hard Sync, Ring Mod, S/H + Lag, Cross-FM, VCF Rev 1 (12 dB) / Rev 2 / Rev 3 (24 dB), HPF, Drive, ADSR + AR, LFO/Auto Repeat.
5. **Pro-1** (Sequential Circuits Pro-One) : 2 VCO (PolyBLEP, Saw/Tri/Pulse alignés en phase), Hard Sync, matrice de modulation 2 bus (`DIRECT` / `WHEEL`), Poly-Mod audio-rate (Osc B → Osc A Freq & Filter FM), filtre CEM3320 24 dB/oct, Drone & Repeat. Inclut notamment le preset *Let's Go* (The Cars) et *Polymod Bell*.
6. **Acid-303** (Roland TB-303) : façade alu brossé, programmation moderne 16 pas (auto-next, pré-écoute, accent avec condensateur C13, slide ~60 ms, Key Transpose calé sur Do/touche 3).
7. **Beat-808 / Beat-909** : 11 pistes (`BD`, `SD`, `LT/LC`, `MT/MC`, `HT/HC`, `RS/CL`, `CP/MA`, `CB/RD`, `CY/CR`, `OH`, `CH`), switches Conga/Claves/Maracas en 808, potards 2 rangées avec **BD Attack** & **SD Tone** (`extra`) en 909, matrice repliable avec mute au clic sur le label, sons calibrés A/B contre les samples originaux Roland 808 & 909.
8. **Console 4000-G (Mixer)** : 4 faders verticaux alignés avec étiquettes cursives SVG, sends Drive/Reverb/Mute par tranche, Rack 19" 3 étages (FX Drive/Reverb, G-Series Bus Compressor avec VU-mètre aiguille `#grNeedle` branché sur WebAudio **et** télémétrie ESP32 `compGr` + badge `ESP DSP XX%`, Sidechain Kick French Touch).
9. **Patterns & Song v3 + Arpégiateur Universel** :
   - Banques **TR** (`A–H` + `—` break) et **Acid-303** (`A–H` + `—` break) indépendantes, timeline Song interactive par mesure, migration automatique v1/v2 → v3, sauvegarde/export JSON.
   - Arpégiateur synchro horloge maître : 12 accords, renversements, 1–3 octaves, 5 directions, Gate 20–100 % (Legato), **7 divisions** : `1/4`, **`3/16`** *(croches pointées calées sur la mesure : pas 1-4-7-10-13)*, `1/8`, `1/8T` *(vrais triolets réguliers 12/mesure)*, **`3/32`** *(doubles-croches pointées calées sur la mesure, tous les 1,5 pas)*, `1/16`, `1/32`.

---

## 2. Architecture des fichiers

```text
platformio.ini           # Env esp32-s3-zero : Core 0 Arduino, Core 1 DSP, pre:scripts/sync_web_ui.py
include/
  pinout.h               # Brochage ESP32-S3-Zero (I2S GPIO7/8/9, LED GPIO21, AUX GPIO11)
  synth_params.h         # Structures StudioParams (défaut ENGINE_STYLO) partagées Core 0 <-> Core 1
  dsp_blocks.h           # Blocs DSP sans libm (CTRL_DIV=16 = 2.75 kHz, PolyBLEP, Ladder, SVF, Chorus, Reverb, Comp)
  audio_engine.h         # Interface AudioEngine + atomiques + file SPSC lock-free
  web_ui.h               # AUTO-GÉNÉRÉ (gzip PROGMEM de web/*) — ne pas éditer à la main
src/
  audio_engine.cpp       # Moteur DSP Core 1 (-O2, 8 boucles chaudes 44.1 kHz en IRAM_ATTR)
  main.cpp               # Serveur HTTP Core 0, Auth contrôle exclusif (AUX 2s / PIN NVS), Wi-Fi AP+STA, USB-CDC STYA
web/
  index.html             # Structure HTML (~158 Ko)
  style.css              # Styles CSS (~110 Ko)
  app.js                 # Logique UI + WebAudio + Sync ESP32 (~296 Ko)
  dev_server.py          # Serveur local mock ESP32 (port 8080, PIN démo 1972, thread-safe)
docs/
  index.html             # Page de documentation GitHub Pages
  studio.html            # AUTO-GÉNÉRÉ (bundle autonome 1 fichier pour GitHub Pages)
  PROJECT_STATE.md       # Ce fichier
scripts/
  sync_web_ui.py         # Assemble web/{index.html,style.css,app.js}, valide, génère web_ui.h + docs/studio.html
  test_web_ui.py         # Suite E2E headless Chromium (13 tests automatisés)
  esp_capture_wav.py     # Capture .wav et écoute --live temps réel du flux I2S via USB-CDC (protocole STYA)
```

---

## 3. Performances & état validé sur matériel (ESP32-S3-Zero)

- **Mémoire firmware** : `RAM: 18.2%` (~59,5 Ko / 327 Ko), `Flash: 40.2%` (~1,26 Mo / 3,14 Mo), **0 erreur, 0 warning**.
- **Charge DSP Core 1 mesurée sur hardware** (après passage en `-O2` + 8 `renderSubBlock` en `IRAM_ATTR` + `CTRL_DIV = 16`) :
  - `TR + TB` seuls : **~25–35 %**
  - `TR + TB + Juno Unisson / Pro-1 / Odyssey` en arpège : **~50 % max** (zéro crachotement, zéro underrun, ~50 % de marge restante sur Core 1).
- **Capture USB-CDC** (`scripts/esp_capture_wav.py --live` / `-o`) : flux `STYA` découpé en tranches `availableForWrite()` compatibles avec le tampon TX 256 octets natif d'`HWCDC` (zéro blocage HTTP, zéro drop sur tests longs).
- **Démarrage & session** :
  - Mode Invité / GitHub Pages / 1ʳᵉ connexion contrôleur : démarre sur **Stylo-S3**.
  - Contrôleur (appareil authentifié) : sauvegarde automatique continue dans `localStorage` (`stylo_owner_last_session_v1`) et restauration automatique + resynchronisation complète vers l'ESP32 à la reconnexion ou après reboot.

---

## 4. Conventions & contraintes strictes à respecter

1. **Compatibilité tablette 2019 & Raspberry Pi** :
   - **Jamais** d'opérateurs ES2020 (`?.`, `??`) dans `web/app.js` (bloqué par `sync_web_ui.py`).
   - **Jamais** de CSS `inset:` ni `writing-mode: vertical-*` dans `web/style.css` (bloqué par `sync_web_ui.py`).
   - Pas de filtres SVG `feTurbulence` ni d'animations CSS infinies.
2. **Découpage `web/` sous 512 Ko** :
   - Toujours éditer `web/index.html`, `web/style.css`, `web/app.js` (chacun < 300 Ko, évite toute troncature IDE à 512 Ko).
   - Ne jamais éditer `include/web_ui.h` ni `docs/studio.html` à la main.
3. **Chaîne de validation avant flash** (toujours en séquentiel, jamais `sync_web_ui.py` en parallèle de `pio run`) :
   ```bash
   python3 scripts/sync_web_ui.py && python3 scripts/test_web_ui.py
   pio run
   ```
4. **C++ ESP32-S3** :
   - Conserver `#pragma GCC optimize("O2")` dans `src/audio_engine.cpp` (ne pas repasser en `-O3` qui déroule les boucles et sature le cache Flash).
   - Toute mutation d'état DSP Core 1 passe par la file SPSC lock-free `AudioEvent` ; les paramètres passent par `audioEngine.commitParams()`.
   - Ne pas committer ni pusher automatiquement sans demande explicite.
5. **Matériel / PCB (prochaine grande phase)** :
   - Schéma et routage PCB prévus sous **EasyEDA Pro** (ne pas créer de fichiers KiCad).
   - Intégration électronique à venir : PCB clavier stylophone capacitif/contact + stylet, DAC PCM5102A, ampli casque/HP, alimentation batterie/USB-C, bouton AUX et boîtier.

---

## 5. Commandes utiles

```bash
# Valider l'UI + régénérer include/web_ui.h & docs/studio.html + lancer les 13 tests headless
python3 scripts/sync_web_ui.py && python3 scripts/test_web_ui.py

# Serveur de dev local (http://localhost:8080/, PIN maître démo : 1972)
python3 web/dev_server.py

# Compiler / flasher l'ESP32-S3-Zero
pio run
pio run --target upload --environment esp32-s3-zero

# Écouter l'ESP32 en direct via USB-CDC (et enregistrer un WAV)
python3 scripts/esp_capture_wav.py --live
python3 scripts/esp_capture_wav.py --live -o jam_esp.wav
```
