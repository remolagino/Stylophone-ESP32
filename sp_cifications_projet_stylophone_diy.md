# Spécifications Techniques — Projet Stylophone DIY

## 1. Présentation du projet
* **Nom du projet :** Stylophone DIY
* **Objectif :** Concevoir et fabriquer un synthétiseur miniature monophonique contrôlé par un stylet sur un clavier métallique (PCB).
* **Public / Usage :** Projet d'électronique DIY, instrument portable, apprentissage de la synthèse sonore et du routage PCB.

---

## 2. Architecture technique (Choix à valider)

Le projet peut être décliné selon deux architectures principales. *Cocher l'option retenue :*

- [ ] **Option A : 100 % Analogique (Esprit rétro)**
  * **Cœur :** Oscillateur astable à base de **NE555** (ou **NE556** pour intégrer le vibrato) ou **CD40106**.
  * **Clavier :** Chaîne de résistances en série (précision 1 % ou potentiomètres ajustables par touche pour l'accordage).
  * **Avantages :** Simplicité, charme analogique pur, pas de programmation.
  * **Défis :** Calibration des notes, stabilité de l'accordage selon la tension de la pile (régulateur de tension recommandé).

- [ ] **Option B : Numérique / Hybride (Microcontrôleur)**
  * **Cœur :** Microcontrôleur type **ATmega328P**, **RP2040** ou **ESP32**.
  * **Clavier :** Lecture numérique via registres à décalage (**74HC165**) ou multiplexeur (stylet relié à la masse `GND`).
  * **Avantages :** Justesse parfaite, formes d'ondes multiples (carrée, dent de scie, triangle), ajout facile d'effets (portamento, arpégiateur) et de sortie **MIDI / CV-Gate**.

---

## 3. Spécifications matérielles

### 3.1. Clavier et Stylet
* **Étendue :** 20 touches (1,5 octave, de La à Mi, sur le modèle de l'original) ou 13 touches (1 octave complète).
* **Technologie du clavier :** Plages de cuivre dénudées directement intégrées sur le PCB principal.
* **Finition PCB (Critique) :** **ENIG (Or chimique)** obligatoire pour éviter l'oxydation, assurer une glisse fluide et éviter les faux contacts/crachotements.
* **Stylet :**
  * Pointe arrondie en laiton ou fiche banane modifiée (ne doit pas rayer le plaquage or).
  * Câble souple et fin relié au boîtier (longueur ~25–30 cm) avec passe-fil anti-arrachement.
  * Logement prévu sur le boîtier pour ranger le stylet.

### 3.2. Audio et Amplification
* **Haut-parleur intégré :** Mini haut-parleur $8\,\Omega$ (puissance $0,5\,\text{W}$ à $1\,\text{W}$).
* **Amplificateur :** Circuit intégré **LM386** (classique, facile à souder en traversant) ou **PAM8403** (classe D, meilleur rendement).
* **Sortie externe :** Prise Jack $3,5\,\text{mm}$ femelle à coupure (coupe automatiquement le haut-parleur interne lorsqu'un casque ou un câble ligne est branché).
* **Contrôle de volume :** Potentiomètre logarithmique ($10\,\text{k}\Omega$) intégré en façade.

### 3.3. Contrôles et Interface utilisateur
* **Interrupteur d'alimentation :** ON / OFF (avec LED témoin).
* **Sélecteur d'octave :** Interrupteur à glissière 3 positions (Grave / Médium / Aigu).
* **Vibrato :** Interrupteur ON / OFF (et optionnellement un potentiomètre de vitesse/profondeur).
* **Accordage global (Tune) :** Potentiomètre rotatif accessible pour ajuster la hauteur globale (indispensable en version analogique).

### 3.4. Alimentation
* **Source :** Pile $9\,\text{V}$ (format 6LR61) ou batterie Li-Ion $3,7\,\text{V}$ rechargeable en USB-C (via module TP4056 + convertisseur boost si nécessaire).
* **Régulation :** Régulateur linéaire $5\,\text{V}$ (ex. LM7805 ou LDO) pour stabiliser la fréquence de l'oscillateur ou alimenter le microcontrôleur.

---

## 4. Contraintes mécaniques et Boîtier
* **Dimensions cibles :** Environ $160\,\text{mm} \times 95\,\text{mm} \times 30\,\text{mm}$ (format poche/portable).
* **Fabrication :** Boîtier imprimé en 3D (PLA/PETG) en deux parties (fond + coque supérieure avec découpe pour le clavier PCB) ou assemblage en sandwich de PCB.
* **Fixation :** Entretoises M3 et visserie standard.

---

## 5. Nomenclature préliminaire (BOM)

| Catégorie | Composant | Quantité | Notes |
| :--- | :--- | :---: | :--- |
| **PCB** | Carte principale + clavier | 1 | Finition ENIG (Or) |
| **Cœur** | NE556 / CD40106 *ou* MCU | 1 | Selon l'architecture choisie |
| **Audio** | Ampli LM386 (ou PAM8403) | 1 | Avec condensateurs de découplage |
| **Audio** | Haut-parleur $8\,\Omega$, $0,5\,\text{W}$ | 1 | Diamètre 30 à 40 mm |
| **Audio** | Prise Jack $3,5\,\text{mm}$ à coupure | 1 | Montage PCB |
| **Contrôles** | Potentiomètre $10\,\text{k}\Omega$ (Log) | 1 | Volume |
| **Contrôles** | Interrupteurs à glissière | 2 à 3 | Power, Vibrato, Octave |
| **Passifs** | Résistances, condensateurs | Lot | Précision 1 % pour l'analogique |
| **Alim** | Coupleur pile $9\,\text{V}$ + Régulateur $5\,\text{V}$ | 1 | Ou module USB-C + LiPo |
| **Mécanique** | Stylet + câble souple | 1 | Pointe douce en laiton |

---

## 6. Feuille de route (Jalons)
1. **Validation de l'architecture** (Analogique vs Numérique).
2. **Prototypage sur breadboard** : validation de l'oscillateur, de l'amplification et de la justesse des notes.
3. **Conception électronique (KiCad)** : saisie du schéma et routage du PCB avec le clavier intégré.
4. **Commande** : fabrication du PCB (finition ENIG) et achat des composants.
5. **Assemblage & Tests** : soudure, accordage (ou flashage du firmware) et tests audio.
6. **Conception mécanique** : modélisation 3D et impression du boîtier final.