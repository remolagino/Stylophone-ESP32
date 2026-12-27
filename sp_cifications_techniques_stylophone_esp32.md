# Spécifications Techniques : Stylophone Moderne sur base ESP32

Ce document synthétise les spécifications fonctionnelles, matérielles (PCB / électronique) et logicielles (firmware / interface web) pour la conception d'un Stylophone moderne conservant l'esthétique vintage du modèle original.

---

## 1. Vue d'ensemble du projet

* **Concept :** Reproduire le look et l'esprit d'un Stylophone traditionnel/ancien tout en intégrant une électronique moderne, une synthèse numérique et une connectivité sans fil.
* **Fabrication :** PCB conçu sur mesure pour fabrication chez **JLCPCB**.
* **Assemblage :** Privilégier les composants en boîtiers **SOIC** (ou formats faciles à souder à la main / prototyper) autant que possible.
* **Configuration :** Paramétrage avancé déporté sur une interface web embarquée accessible depuis un smartphone.

---

## 2. Architecture Matérielle (Hardware & PCB)

### 2.1 Microcontrôleur (MCU)
* **Cible envisagée :** `ESP32-S3-MINI` (module Waveshare).
* **Point d'attention critique (Bluetooth Audio) :**
  * L'ESP32-S3 ne supporte que le **Bluetooth Low Energy (BLE)** et ne gère pas nativement le **Bluetooth Classic (profil A2DP)** requis par la majorité des enceintes Bluetooth grand public.
  * *Solutions à arbitrer lors de la conception :*
    1. Utiliser un **ESP32 classique** (ex. ESP32-WROOM / ESP32-PICO) qui supporte nativement l'A2DP.
    2. Conserver l'**ESP32-S3-MINI** et ajouter un petit module émetteur Bluetooth audio externe connecté à la sortie audio analogique/I2S.

### 2.2 Clavier (Interface de jeu)
* **Étendue :** 1,5 octave, soit **18 à 20 touches**.
* **Intégration PCB :** Touches réalisées directement via les pistes en cuivre du PCB (JLCPCB).
* **Technologie retenue :** **Clavier capacitif** (alternative moderne sans stylet filaire, bien que le modèle historique utilise un réseau de résistances + stylet).
* **Contrôleur tactile dédié :**
  * Utilisation de puces dédiées à la détection capacitive communiquant en **I2C** avec l'ESP32 (évite les capacités parasites liées au multiplexage direct et économise les GPIO).
  * Chaînage de **2 contrôleurs sur le même bus I2C** (ex. 2 × 12 canaux ou 16 + 12 canaux) pour couvrir les 18 à 20 touches.
  * Privilégier des références disponibles en boîtier **SOIC** si possible.
  * Ajouter une résistance en série sur chaque piste capacitive si nécessaire pour la protection ESD.

### 2.3 Commandes physiques (Façade)
* **Forme d'onde :** Sélecteur (dent de scie, carré, triangle, etc.).
* **Vibrato :** Contrôle de LFO (vitesse et/ou profondeur).
* **Effets :** Contrôle de réverbe (ou délai).
* **Options recommandées :** Sélecteur d'octave, réglage d'attaque simplifiée, potentiomètre de volume principal.

### 2.4 Chaîne Audio, Haut-parleur & Prise Casque
* **Haut-parleur intégré :** Petit haut-parleur local intégré au boîtier pour une utilisation autonome à faible latence.
* **Prise casque (Jack 3,5 mm) :** Connecteur femelle 3,5 mm **à coupure (5 broches)** (ex. `PJ-320A` ou `PJ-327A`). L'insertion d'écouteurs doit **désactiver automatiquement le haut-parleur**.
* **Options d'amplification à retenir sur le PCB :**
  * **Option A (Recommandée - I2S + Ampli BTL) :**
    * Un DAC I2S alimente la prise casque et l'entrée d'un ampli Classe D (ex. `NS8002` en SOIC-8 ou `MAX98357A`).
    * La broche de détection du jack pilote directement la broche `SHUTDOWN` / `MUTE` de l'ampli haut-parleur (via pull-up/pull-down) pour une coupure instantanée et silencieuse.
    * *Note :* Ne jamais relier une sortie BTL (pontée) directement à un casque à masse commune.
  * **Option B (Tout-en-un analogique) :**
    * Amplificateur type **`LM4863`** (disponible en SOIC) qui gère nativement la bascule entre le mode ponté (BTL) pour le haut-parleur et le mode *single-ended* pour le casque via sa broche `HP-SENSE`.

---

## 3. Architecture Logicielle (Firmware & Web)

### 3.1 Moteur de synthèse audio
* Génération audio en temps réel sur l'ESP32 (formes d'onde multiples, LFO pour le vibrato, réverbe).
* Priorité à une **très faible latence** sur la sortie locale (haut-parleur / casque).
* Gestion de la diffusion audio vers une enceinte Bluetooth externe (profil A2DP ou pilotage du module émetteur).

### 3.2 Serveur Web embarqué & Interface Utilisateur
* **Accès :** Point d'accès Wi-Fi généré par l'ESP32 avec **portail captif** pour un accès direct depuis un smartphone.
* **Esthétique (UI/UX) :** Interface HTML/CSS/JS **skinnée** pour reproduire le look rétro du Stylophone.
* **Fonctionnalités de l'interface web :**
  * Scan, appairage et sélection de l'enceinte Bluetooth externe.
  * Paramétrage avancé de la synthèse et des effets (réglages fins de la réverbe, du vibrato, des formes d'onde).
  * Gestion des réglages système (sensibilité du clavier capacitif, calibration).

---

## 4. Prochaines étapes (Conception dans Antigravity)
1. Valider le choix du MCU (ESP32 classique vs ESP32-S3 + émetteur BT) selon la priorité donnée au Bluetooth A2DP.
2. Sélectionner les références exactes des contrôleurs tactiles I2C et de l'amplificateur audio (en boîtiers SOIC / disponibles dans le catalogue JLCPCB).
3. Établir le schéma électronique (pinout ESP32, bus I2C, chaîne audio + jack à coupure, alimentation/batterie).
4. Router le PCB avec le clavier capacitif intégré (18–20 touches) et les empreintes de commandes en façade.
5. Développer le firmware (lecture I2C, synthèse audio, serveur web captif skinné).