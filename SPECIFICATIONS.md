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
* **Gestion Gate / Pitch CV (Legato Single-Trigger) :**
  * **Glissando sans soulever le stylet :** seul le **Pitch CV** (+ Glide/Portamento et suivi clavier du filtre) est mis à jour — **aucune nouvelle Gate** n'est relancée (les enveloppes ADS/ADSR en cours continuent sans redéclenchement, comme sur un vrai Minimoog).
  * **Pont anti-coupure entre deux touches (matériel) :** le scanner `74HC165` applique une fenêtre de maintien de Gate d'environ **15–25 ms** lorsqu'aucune touche n'est détectée, afin que le passage de la pointe du stylet sur l'interstice isolant de `0,25 mm` entre deux touches dorées ne coupe pas la Gate. La Gate ne retombe (`Release`) que lorsqu'on soulève réellement le stylet (> 25 ms).

---

## 3. Audio, Haut-parleur & Prise Casque / Sortie Ligne
* **Sortie numérique :** Bus **I2S** de l'ESP32-S3 (`BCK=GPIO7`, `LRCK=GPIO8`, `DOUT=GPIO9`, **44,1 kHz stéréo 16 bits**) vers un DAC externe **`PCM5102A`** (TSSOP-20 ou mini module GY-PCM5102 soudable à la main).
* **Amplification & Bascule Casque / Ligne :** **`LM4863`** (boîtier **SOIC-16**) :
  * **Sans jack branché :** pilote le haut-parleur interne ($8\,\Omega$, $0,5\,\text{W}$–$1\,\text{W}$) en mode ponté (**BTL**) pour maximiser le volume (⚠️ ne jamais relier une sortie BTL à une masse externe).
  * **Jack inséré (`PJ-320A` 5 broches à coupure) :** le contact interne bascule la broche `HP-IN` (`HP-SENSE`) à `HIGH` → coupe automatiquement le HP interne et passe le `LM4863` en mode **stéréo Single-Ended référencé à `GND`** (restitue la vraie stéréo du Chorus BBD Juno et de la Réverbe).
  * **Compatibilité Casque + Enceinte AUX + Table de mixage (pas de 2e jack Line Out nécessaire) :** cette sortie *Single-Ended* alimente indifféremment un casque (16–300 Ω), l'entrée AUX d'une enceinte amplifiée ou une entrée ligne stéréo de console/carte son (régler le volume vers 60–80 % pour sortir ~0,5–1 Vrms en niveau ligne).
  * **Précautions schéma EasyEDA Pro sur la sortie Jack 3,5 mm (L et R) :**
    * **Condensateurs de liaison AC `220 µF`** (ou `470 µF`) en série sur L et R pour bloquer la composante continue (`VDD/2`).
    * **Résistance série `22–33 Ω`** sur chaque voie (protection anti-court-circuit à l'insertion du jack et adaptation d'impédance).
    * **Résistance de rappel `10 kΩ` vers `GND` après chaque condensateur** (décharge DC → supprime le « PLOC » lors du branchement sur une table de mixage ou enceinte).
    * **Avantage batterie LiPo :** fonctionnement isolé du secteur → zéro boucle de masse / ronflette 50 Hz sur une sono ou table de mixage.
* **Volume principal :** Potentiomètre logarithmique double $10\,\text{k}\Omega$ analogique en entrée d'ampli (zéro latence, zéro bruit numérique).

---

## 4. Commandes physiques, Synthèse & Connectivité
* **Façade épurée (mode stand-alone) :**
  * Switch à glissière 3 positions (forme d'onde / presets favoris).
  * **Mod Wheel** (remplace le potard Vibrato classique) : potentiomètre linéaire 10 kΩ avec molette crantée imprimée en 3D (reste en position quand on lâche le pouce). Destination par défaut intelligente selon le moteur (et assignable depuis l'interface web) : *Vibrato* sur Stylophone, *Mod Depth* sur Minimoog, *PWM Manuel* (quand `PWM: MAN`) ou *VCF/LFO* sur Juno, *VCF/Sync Sweep* sur ARP Odyssey.
  * **Pitch Bend** : mini joystick plat type **PSP-1000/2000** (~19 × 19 × 5 mm, retour au centre par ressort intégré) sous le pouce gauche (axe X = Pitch Bend ±2 / ±12 demi-tons avec calibration zéro + deadzone ±3 % ; axe Y bonus exploitable en ouverture Cutoff / *aftertouch* momentané).
  * 2 petits boutons poussoirs **`OCT-`** et **`OCT+`** (avec retour visuel discret possible via la LED RGB du Waveshare).
  * **Bouton `AUX` (`GPIO11`, actif bas avec `INPUT_PULLUP`) :** appui court = **Play/Stop TR-808/909** ; appui long (**~2 s**) = **Appairage physique Contrôle ESP32** (ouvre une fenêtre de 25 s signalée par la LED RGB clignotante en bleu/cyan).
* **Tranche / côté :** Interrupteur Power ON/OFF, molette/potentiomètre Volume (10 kΩ log), prise Jack 3,5 mm à coupure, port USB-C.
* **Moteurs audio C++ embarqués (Core 1 à 44,1 kHz stéréo, Control Rate 5,5 kHz — mesuré à 0,1 % CPU à vide / ~24 % à pleine charge) :**
  * **Stylophone** classique (PolyBLEP Saw/Square/Tri + Vibrato + filtre vocal).
  * **Minimoog / Behringer Model D** (3 oscs incl. Pulse Large/Étroit, Noise blanc/rose, Mod Bus A/B normalisé, boucle Ext-In/Overload chaude, Ladder 24 dB/oct + Contour 1V/oct).
  * **Roland Juno-6 / 106** (polyphonie 3 voix `POLY 1/2` + `UNISON`, vrai PWM 3 modes `LFO/MAN/ENV`, Sub, HPF 4 pos. incl. Bass Boost +6 dB, Chorus BBD stéréo I / II / I+II).
  * **ARP Odyssey Rev 3** (VCO 1/2 + Hard Sync, Ring Modulator, S/H + Lag, VCF Rev I 12 dB / Rev II-III 24 dB, HPF, ADSR + AR, Drone).
  * **TB-303 Bass Line** (Slide 60 ms, Accent, Key Transpose live) + **TR-808 / TR-909** (10 fûts synthétisés, Accents, Shuffle) + **Arpégiateur universel** (12 accords, renversements, synchro horloge).
  * **Mixer 3 tranches + FX Master** : Sends Drive 70s (Crunch/Disto/Fuzz), Réverbe stéréo 70s, **Master Bus Compressor** (avec Makeup + limiteur doux) et **Sidechain Kick** (pompage French Touch).
* **Interface Web embarquée (Wi-Fi AP + STA + `stylophone.local`) :** Interface HTML/CSS/JS rétro complète avec aperçu WebAudio (hébergée aussi en démo autonome sur GitHub Pages), gestion de banques A–H / mode Song ReBirth, enregistreur audio WebAudio et export/import JSON de session complète. L'interface embarquée est **compressée en gzip dans `include/web_ui.h`** (~90 Ko en flash au lieu de ~390 Ko, service 4× plus rapide pour plusieurs clients Wi-Fi).
* **Sécurité & Contrôle Exclusif ESP32-S3 (1 contrôleur maître, visiteurs en mode Invité WebAudio) :**
  * **Jeton de session unique (`ownerToken`, 128 bits `esp_random()`, persisté en NVS) :** transmis via l'en-tête HTTP `X-Stylo-Token` (stocké en `localStorage` côté navigateur). Seul l'appareil détenteur du jeton actif peut piloter l'ESP32 (`POST /api/set`, `/api/tb`, `/api/tr`, `/api/wifi/*`, `/api/auth/pin`) ; toute autre requête reçoit `HTTP 403`.
  * **Mode Invité automatique :** tout autre téléphone/PC qui ouvre la page (en portail captif AP ou sur le Wi-Fi domestique) bascule automatiquement en **`🎧 Mode Invité · WebAudio`** (zéro requête `POST` envoyée à l'ESP32, tiroir de config Wi-Fi masqué, WebAudio local activé automatiquement au premier appui pour jouer sans perturber le boîtier physique).
  * **Prise de contrôle (2 voies, qui révoquent automatiquement l'ancien contrôleur) :**
    1. **Appairage physique (recommandé) :** appui long **2 s** sur le bouton **`AUX` (`GPIO11`)** (ou touche `p` dans le moniteur Série) → ouvre une fenêtre de **25 s** avec clignotement bleu/cyan de la LED RGB (`GPIO21`) → clic sur *« Associer cet appareil »* dans l'interface (confirmation par flash vert).
    2. **Code PIN maître (secours, 4–8 chiffres en NVS, défaut `1972`) :** utilisable si le boîtier est hors de portée, avec verrouillage anti-bruteforce de 15 s après 5 échecs (modifiable par le propriétaire via l'UI ; réinitialisable à `1972` par USB Série touche `0`).
  * **Libération manuelle :** le propriétaire peut libérer le contrôle à tout moment depuis le tiroir *Contrôle & Wi-Fi* (`POST /api/auth/release`).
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
