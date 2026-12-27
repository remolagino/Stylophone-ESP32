# Nomenclature (BOM) — Stylophone DIY Moderne (ESP32-S3)

Cette BOM est conçue pour un **assemblage majoritairement manuel** (boîtiers SOIC, ESOP-8, TSSOP-20, passifs **0805** et traversants), tout en incluant les références **LCSC / JLCPCB** exactes pour réaliser facilement une **simulation PCBA chez JLCPCB** (voir [bom_jlcpcb.csv](bom_jlcpcb.csv)).

> **Finition PCB obligatoire :** **ENIG (Or chimique)** — indispensable pour les 20 touches du clavier au stylet.

---

## 1. Microcontrôleur & Connectivité

| Réf. | Composant | Qté | Boîtier / Format | Réf. LCSC / Source | Assemblage conseillé | Notes |
| :--- | :--- | :---: | :--- | :--- | :--- | :--- |
| `U1` | **Waveshare ESP32-S3-Zero** (`ESP32-S3FH4R2`) | 1 | Module 23,5×18 mm (2×9 broches, pas 2,54 mm) | Déjà possédé | **Manuel** (barrettes ou crénelé) | 4 Mo Flash, 2 Mo PSRAM, USB-C + LDO 3,3 V 800 mA intégrés |
| `U6` | **KCX_BT_EMITTER** *(optionnel)* | 1 | Module 23,5×15 mm (crénelé) | AliExpress (~2–4 €) | **Manuel (DNP par défaut)** | Émetteur Bluetooth A2DP piloté en AT via UART (`GPIO43/44`) |
| `Q2` | **AO3401A** (P-MOSFET) *(optionnel BT)* | 1 | SOT-23 | `C15127` (Basic) | PCBA ou Manuel | Coupe l'alim 5 V du `KCX_BT_EMITTER` via `GPIO4` |

---

## 2. Clavier 20 touches (ENIG) & Contrôles façade

| Réf. | Composant | Qté | Boîtier / Format | Réf. LCSC / Source | Assemblage conseillé | Notes |
| :--- | :--- | :---: | :--- | :--- | :--- | :--- |
| `U2, U3, U4` | **74HC165D** (Registre à décalage 8 bits PISO) | 3 | **SOIC-16** | `C49364490` / `C7427351` | PCBA ou Manuel | 3×8 = 24 entrées (20 touches + switch 3 pos + `OCT-`/`OCT+`) |
| `RN1..RN6` | **Réseau 4× 10 kΩ** (ou 24× R 10 kΩ 0805) | 6 (ou 24) | 0603×4 ou **0805** | `C17414` (10k 0805 Basic) | PCBA ou Manuel | Pull-up sur les 24 entrées des `74HC165` |
| `R1..R20` | **Résistances 1 kΩ** (protection ESD touches) | 20 | **0805** | `C17513` (Basic) | PCBA ou Manuel | En série entre chaque pad ENIG et le `74HC165` |
| `R21` | **Résistance 100 Ω** (protection stylet) | 1 | **0805** | `C17408` (Basic) | PCBA ou Manuel | En série sur le fil du stylet vers `GND` |
| `SW2` | **Switch à glissière 3 positions** (ON-OFF-ON) | 1 | Traversant (ex. `SS-13D07` / `SK-13D07`) | LCSC / AliExpress | **Manuel** | Sélecteur Forme d'onde / Presets (2 bits sur `U4`) |
| `SW3, SW4` | **Boutons poussoirs tactiles** (`OCT-`, `OCT+`) | 2 | Traversant 6×6 mm | `C318884` | **Manuel** | Changement d'octave (-2 à +2 ; les 2 ensemble = reset) |
| `SW5` | **Bouton poussoir tactile** *(optionnel Aux)* | 1 | Traversant 6×6 mm | `C318884` | **Manuel** | Play/Stop TR-808 (appui court) / Wi-Fi ON-OFF (appui long) |
| `RV1` | **Potentiomètre 10 kΩ Linéaire (B10K)** | 1 | Traversant (ex. RK09 / WH148) | AliExpress / LCSC | **Manuel** | Quantité de **Vibrato** (sur `GPIO1` / ADC1) |

---

## 3. Chaîne Audio (DAC I2S + Ampli HP/Casque)

| Réf. | Composant | Qté | Boîtier / Format | Réf. LCSC / Source | Assemblage conseillé | Notes |
| :--- | :--- | :---: | :--- | :--- | :--- | :--- |
| `U5` | **PCM5102APWR** (DAC I2S 32 bits) | 1 | **TSSOP-20** | `C107671` / `C17598262` | **PCBA conseillé** *(ou module GY-PCM5102)* | Sortie ligne très propre 2,1 Vrms sans condensateur de sortie DC |
| `U7` | **LM4863** (Ampli BTL HP + Casque `HP-SENSE`) | 1 | **SOIC-16** | `C5145279` | PCBA ou Manuel | Pilote HP 8 Ω en ponté (BTL) et bascule seul en mode casque |
| `J2` | **Jack 3,5 mm femelle à coupure (5 broches)** | 1 | Traversant (`PJ-320A`) | `C22355837` / `C7501806` | **Manuel** | Détection d'insertion reliée à `HP-SENSE` du `LM4863` |
| `RV2` | **Potentiomètre 10 kΩ Logarithmique (A10K)** | 1 | Traversant (molette ou rotatif) | AliExpress / LCSC | **Manuel** | **Volume principal** analogique en entrée du `LM4863` |
| `LS1` | **Mini Haut-parleur 8 Ω, 0,5 W à 1 W** | 1 | Ø 30 à 40 mm (fils sur connecteur `J3`) | AliExpress / Amazon | **Manuel** | Branché sur `J3` (JST-PH 2P ou pads soudés) |
| `C10..C15` | **Condensateurs 2,2 µF / 10 µF** (charge pump DAC & bias ampli) | 6 | **0805** | `C49257` (2.2µF) / `C15850` (10µF Basic) | PCBA ou Manuel | Requis par `PCM5102A` (CAPP/CAPM, VNEG) et `LM4863` (BYPASS) |
| `C16, C17` | **Condensateurs 220 µF / 10 V** (couplage casque + découplage ampli) | 2 | Électrolytique Ø 6,3 mm ou Tantale | `C72504` | **Manuel** | Couplage sortie casque + réserve courant pics audio |
| `R22..R27` | **Résistances 20 kΩ (×4) & 470 Ω (×2)** | 6 | **0805** | `C4328` (20k Basic) / `C17710` (470Ω Basic) | PCBA ou Manuel | Gain `LM4863` (20k/20k = gain unitaire) + filtre passe-bas sortie DAC |

---

## 4. Alimentation LiPo + Recharge USB-C (*Power-Path*)

| Réf. | Composant | Qté | Boîtier / Format | Réf. LCSC / Source | Assemblage conseillé | Notes |
| :--- | :--- | :---: | :--- | :--- | :--- | :--- |
| `U8` | **TP4056** (Chargeur Li-Ion 1 A) | 1 | **ESOP-8** | `C16581` / `C382139` | **PCBA conseillé** *(pad thermique dessous)* | Alimenté depuis la broche `5V` (`VBUS`) du Waveshare |
| `R_PROG` | **Résistance 2,4 kΩ** (courant de charge ~500 mA) | 1 | **0805** | `C17530` | PCBA ou Manuel | Protège les batteries LiPo 1000–1500 mAh (charge à ~0,5 C) |
| `Q1` | **AO3401A** (P-MOSFET *Power-Path*) | 1 | SOT-23 | `C15127` (Basic) | PCBA ou Manuel | Isole la batterie quand l'USB-C est branché |
| `D1` | **SS34** (Diode Schottky 40 V 3 A) | 1 | SMA | `C8678` (Basic) | PCBA ou Manuel | Empêche le retour de courant vers VBUS |
| `J1` | **Connecteur JST-PH 2 broches** (batterie) | 1 | Traversant 2,0 mm (`S2B-PH-K-S`) | `C157932` | **Manuel** | Pour batterie LiPo 3,7 V protégée (ex. 103040, 1200 mAh) |
| `SW1` | **Interrupteur à glissière Power ON/OFF** | 1 | Traversant (SPDT 1 A) | AliExpress / LCSC | **Manuel** | Coupe `VSYS` vers le Waveshare et l'ampli |
| `D2, D3` | **LEDs Charge (Rouge) & Fin de charge (Verte)** | 2 | **0805** | `C84256` / `C2297` (Basic) | PCBA ou Manuel | Avec résistances 1 kΩ (`R28, R29`) |
| `R30, R31` | **Pont diviseur 100 kΩ / 100 kΩ** (mesure `VBAT`) | 2 | **0805** | `C149504` (Basic) | PCBA ou Manuel | Vers `GPIO6` (ADC1) + capa 100 nF (`C18`) |
| `C1..C9` | **Condensateurs de découplage 100 nF** | 9 | **0805** | `C49678` (Basic) | PCBA ou Manuel | 1 par CI (`U2..U5`, `U7`, `U8`) + rails d'alim |

---

## 5. Mécanique, Stylet & Batterie (hors PCB)

| Élément | Qté | Notes |
| :--- | :---: | :--- |
| **Batterie LiPo 3,7 V 1000–1500 mAh** (avec BMS intégré + prise JST-PH 2P) | 1 | Format plat ex. `103040` (40 × 30 × 10 mm) |
| **Stylet métallique** (pointe arrondie en laiton) + câble souple ~30 cm | 1 | Ne doit pas rayer le plaquage ENIG |
| **Boîtier imprimé en 3D** (PLA/PETG) + 4× entretoises/vis M3 | 1 | ~160 × 95 × 30 mm avec logement stylet |

---

## Estimation rapide pour la simulation PCBA JLCPCB
* **PCB 2 couches (~150 × 85 mm), finition ENIG (5 ex.) :** ~20–28 € (l'option ENIG ajoute ~15–20 € par rapport au HASL, mais elle est obligatoire pour le clavier).
* **Simulation PCBA hybride (JLCPCB soude uniquement les CMS : `PCM5102A`, `LM4863`, `TP4056`, 3× `74HC165`, `AO3401A`, `SS34`, passifs 0805) :**
  * La majorité des passifs + `AO3401A` + `SS34` sont en **Basic Parts** (0 $ de frais de chargement).
  * 4 références en **Extended Parts** (`PCM5102A`, `LM4863`, `74HC165`, `TP4056`) → 4 × 3 $ = **12 $ de frais de setup** pour toute la série + coût des puces (~5–7 $/carte).
  * Tu soudes ensuite à la main en 15 min : le **Waveshare ESP32-S3-Zero**, les potards, les switches, le jack, les connecteurs JST et le stylet !
* **Option 100 % soudure manuelle :** tout est faisable au fer à pointe fine + flux, le seul composant un peu serré étant le **`PCM5102A` (TSSOP-20, pas 0,65 mm)** — que tu peux facilement contourner en soudant un mini module **GY-PCM5102** (2 €) si tu préfères éviter le TSSOP-20.
