# Panneau LED de Claudy : 3 dalles 64x64 (192x64)

Grand visage de Claudy sur 3 dalles P3 64x64 HUB75 (1/32 scan, réf. P3-6464-32S-V1.0) chaînées côte à côte,
pilotées par un **ESP32-S3 DevKitC-1 N16R8 dédié** sur un adaptateur HUB75 (remplace la carte Huidu HD-D16).

Pourquoi un ESP32 à part : une dalle HUB75 demande 14 GPIO et un flux continu de données, impossible à
caser sur la bouche (ESP32-S3-Touch-LCD-1.9), qui pilote déjà l'écran, les servos, le son et les LED.
Comme les yeux, le panneau reçoit donc ses ordres de la bouche **sans fil, par ESP-NOW**.

## Ce que contient le projet

```
firmware/
├── commun/claudy_messages.h  format des messages ESP-NOW (partagé avec la bouche et les yeux)
└── panneau/
├── platformio.ini            réglages carte ESP32-S3 N16R8 + librairies
├── include/config_panneau.h  BROCHES, luminosité, réglages des dalles (le seul fichier à adapter)
├── src/test/main.cpp         programme 1 : mire de test des dalles
└── src/visage/main.cpp       programme 2 : visage animé de Claudy
```

## 1. Installer les outils (une seule fois)

1. Installe **Visual Studio Code** : https://code.visualstudio.com
2. Dans VS Code, onglet Extensions (carrés à gauche), cherche **PlatformIO IDE** et installe-la. Redémarre VS Code.
3. Dans PlatformIO : **Open Project** et choisis le dossier `firmware/panneau` du dépôt
   (garde le dossier `firmware/commun` à côté, il est utilisé à la compilation).
   La première ouverture télécharge la plateforme ESP32 et les librairies (quelques minutes).

## 2. Adaptateur : Seengreat V2.x

Le code est réglé pour l'adaptateur **Seengreat « RGB Matrix Adapter Board (E) »** pour ESP32-S3-DevKitC-1,
en **version V2.x** ([wiki Seengreat](https://seengreat.com/wiki/186/rgb-matrix-adapter-board-e)).
L'ESP32 se branche directement dessus, il n'y a aucun fil de données à faire.

| HUB75 | R1 | G1 | B1 | R2 | G2 | B2 | A | B | C | D | **E** | LAT | OE | CLK |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| GPIO (V2.x) | 18 | 8 | 17 | 16 | 1 | 15 | 7 | 48 | 6 | 47 | **2** | 21 | 4 | 5 |

- **Vérifie que la carte porte bien « V2.x ».** La V1.x relie R1/B1/R2 aux GPIO 37/36/35, qui sont réservés à la
  PSRAM du N16R8 : elle ne peut pas marcher avec ce modèle d'ESP32.
- La ligne **E** (obligatoire pour ces dalles 1/32) est câblée d'origine sur le GPIO 2, il n'y a rien à souder.
- Le GPIO 48 pilote aussi la petite LED RGB de certaines DevKitC-1 : elle peut clignoter, c'est sans effet.
- Autre adaptateur : recopie son brochage dans les `#define PIN_...` de `include/config_panneau.h`, sans jamais
  utiliser les GPIO 26 à 37 sur un N16R8.

## 3. Câblage

![Plan de câblage](../../docs/panneau/plan_cablage_panneau.png)

(plan aussi en SVG : [`docs/panneau/plan_cablage_panneau.svg`](../../docs/panneau/plan_cablage_panneau.svg))

- **Données** : nappe de la sortie HUB75 de l'adaptateur vers l'entrée **IN** de la dalle 1, puis **OUT** 1 → **IN** 2,
  puis OUT 2 → IN 3. Au dos, la petite flèche ▷ va de IN vers OUT et la grande flèche ↑ montre le haut.
  Vue de face, la dalle 1 est à gauche.
- **Alim des dalles en étoile** : alim 5 V → fusible 10 A → bornier, puis une paire rouge/noire (1,5 mm²) par dalle.
  Les 2 sorties VH-4P de l'adaptateur sont limitées à 4 A chacune et ne suffisent pas pour 3 dalles : ne t'en sers pas.
- **Alim de l'ESP32** : une fiche jack (DC-044, 5,5 × 2,1 mm) depuis le même bornier vers l'entrée DC 5 V de l'adaptateur.
  Ça fait aussi la **masse commune** entre l'ESP32 et les dalles (indispensable).
- **Condensateur 1000 µF 16 V sur CX11** (conseillé) : la patte **+** (la plus longue) va sur la pastille marquée « + »,
  la bande blanche (−) de l'autre côté. Un condensateur à l'envers peut éclater.
- Ne branche ou débranche rien sous tension (consigne Seengreat). Pour flasher par l'USB de l'ESP32, coupe d'abord
  l'alim 5 V : le wiki ne dit pas si l'adaptateur protège l'USB quand les deux sont branchés.

## 4. Envoyer un programme

En bas de VS Code, clique sur l'icône d'environnement PlatformIO pour choisir `env:test` ou `env:visage`, puis **Upload** (la flèche →).
Ou dans un terminal PlatformIO :

```
pio run -e test -t upload      # la mire
pio run -e visage -t upload    # le visage
pio device monitor             # voir les messages (115200)
```

Si l'envoi échoue : maintiens **BOOT**, appuie sur **RESET**, relâche BOOT, puis relance l'envoi. Utilise le port USB marqué « USB » (natif) de la DevKitC-1.

## 5. Programme de test : quoi regarder

Les étapes changent toutes les 4 s (dans le moniteur série : `n` = suivante, `p` = pause, `+`/`-` = luminosité).

| Étape | Tu dois voir | Si ce n'est pas le cas |
|---|---|---|
| 1. Numéros | **1 2 3** de gauche à droite, chacun dans un cadre | Ordre inversé : échange les nappes ou l'emplacement des dalles |
| 2-5. Rouge, vert, bleu, blanc | Écran uni | Un point noir ou d'une autre couleur = pixel mort. Note la dalle |
| 6. Dégradés | 4 bandes : rouge, vert, bleu, arc-en-ciel | Couleurs échangées : R/G/B mal recopiés dans `config_panneau.h` |
| 7. Grille | Carré rouge en haut à gauche, bleu en bas à gauche | Le bas recopie le haut : **ligne E** mauvaise ou non connectée |
| 8. Balayage | Une ligne qui descend puis une colonne qui traverse | Ligne qui saute : vérifie A, B, C, D, E |

### Tes dalles : DP5125D + 7262

Le dos des dalles (P3-64*64-32S-V1.0, étiquette « 5125/7262 ») montre des drivers de colonnes **DP5125D**.
C'est un registre à décalage classique, **compatible** avec la librairie (v3.1.3, figée dans `platformio.ini`).
Son tableau des dalles donne `clkphase = false` pour les 64x64 1/32 à DP5125D : c'est le réglage par défaut (n°0)
dans `include/config_panneau.h`. Le « 7262 » est le décodeur de lignes (TC7262), câblé comme un 74HC138.

### Si l'image n'est pas bonne : les réglages de secours

Pas besoin de recompiler. Dans la mire de test, tape **`k`** dans le moniteur série : la carte redémarre avec le
réglage suivant (son numéro `R0`, `R1`... s'affiche en bas à gauche de l'étape 1). Tape **`0`** pour revenir au
standard. Le réglage qui marche reste en mémoire, et le programme visage le reprend tout seul.

| N° | Réglage | À essayer si… |
|---|---|---|
| R0 | standard DP5125D : décodeur 138, phase `false`, 10 MHz | (par défaut) |
| R1 | horloge plus lente 8 MHz, latch 4 | pixels qui scintillent, traînées, couleurs sales sur la 3ᵉ dalle |
| R2 | décodeur de lignes `TYPE595` | une seule ligne allumée, ou lignes mélangées alors que A-E sont bien câblés |
| R3 | phase d'horloge `true` | image décalée d'un pixel, colonnes doublées |
| R4 | init `FM6126A` | écran noir alors que tout est bien câblé |
| R5 | init `FM6124` | idem, si R4 ne donne rien |

Avant de changer de réglage, vérifie le câblage :
- **Le bas de chaque dalle recopie le haut** : la ligne **E** n'arrive pas (GPIO 2 sur le Seengreat V2.x, broche 8 du connecteur HUB75).
- **Bandes de 16 lignes mélangées** : ligne **D**. Sur certaines dalles 64x64, la broche 12 du connecteur est marquée `GND` alors que c'est D.
- **Visage à l'envers** : `ECRAN_RETOURNE 1` dans `config_panneau.h`.

## 6. Programme visage

![Aperçu simulé des expressions](../../renders/panneau/apercu_expressions.png)

*Aperçu calculé sur PC avec le vrai code de dessin (une image par expression, puis un dialogue et l'écran sans acolyte).*

### Pixel, l'acolyte, les répliques et le décor

Trois extras, chacun activable dans `src/visage/main.cpp` (`AVEC_ACOLYTE`, `AVEC_REPLIQUES`, `AVEC_DECOR`)
ou en direct par le moniteur série (`1`, `2`, `3`) :

- **Pixel**, un chat orange, vit sur la dalle de droite (`acolyte.h`). Quand il est là, le visage de Claudy se
  resserre sur les deux autres dalles. Pixel suit l'humeur de Claudy : il sautille quand Claudy est content,
  baisse les oreilles s'il est triste, se hérisse s'il est fâché, fait un bond s'il est surpris, se met en boule
  quand il dort et penche la tête s'il est curieux.
- **Répliques** (`repliques.h`) : à un changement d'humeur, Claudy lance parfois une phrase (texte cyan qui défile
  en haut) et Pixel répond (texte orange). Pendant que Claudy parle, sa bouche bouge ; quand Pixel répond, Claudy
  le regarde. Les accents français sont gérés. Ajoute tes phrases dans les tableaux `R_NEUTRE`, `R_CONTENT`...
- **Décor** (`decor.h`) : pluie si triste, flammes si fâché, confettis si content, étoiles et « z » s'il dort,
  étincelles s'il est surpris, « ? » s'il est curieux. Couleurs sombres pour que les yeux restent lisibles.

Le tout reste léger : moins de 2 Ko de RAM en plus, aucune image stockée.


Au démarrage les yeux s'ouvrent, puis Claudy cligne, regarde autour de lui et change d'expression tout seul (mode démo),
jusqu'à ce que la bouche prenne la main.

Dans le moniteur série :

| Touche | Action |
|---|---|
| `n` `c` `t` `f` `s` `e` `q` | neutre, content, triste, fâché, surpris, endormi, curieux |
| `b` | cligner |
| `r` | une réplique entre Claudy et Pixel |
| `1` / `2` / `3` | acolyte / répliques / décor : marche-arrêt |
| `d` | mode démo marche/arrêt |
| `+` / `-` | luminosité |

### Piloter le panneau depuis la bouche (ESP-NOW)

Au démarrage, le moniteur série affiche `MAC du panneau : xx:xx:xx:xx:xx:xx`. La bouche envoie une
structure `ClaudyMessage` (voir `firmware/commun/claudy_messages.h`) à cette adresse, ou en diffusion
à `FF:FF:FF:FF:FF:FF`. Exemple côté bouche :

```cpp
#include "claudy_messages.h"
ClaudyMessage m = { CLAUDY_MSG_MAGIC, CLAUDY_MSG_VERSION, CIBLE_TOUS,
                    EXPR_CONTENT, ACTION_CLIGNER, 0, 0, 0, 0 };
esp_now_send(adresseDuPanneau, (uint8_t*)&m, sizeof(m));
```

- Le premier message reçu arrête le mode démo ; `ACTION_DEMO_ON` le relance.
- `CIBLE_TOUS` : le même message fait réagir les yeux et le panneau en même temps.
- Toutes les cartes doivent être sur le **même canal Wi-Fi** (`CLAUDY_CANAL_ESPNOW`, 1 par défaut).
  Quand la bouche se connectera à la box Wi-Fi, il faudra mettre ici le canal de la box.

### Côté robot : envoyer l'humeur

`firmware/commun/claudy_envoi.h` contient tout ce qu'il faut côté robot (bouche) :

```cpp
#include "claudy_envoi.h"
void setup() { claudyEnvoiDemarrer(); }
// puis, quand Claudy change d'humeur :
claudyEnvoyerHumeur(EXPR_CONTENT);
claudyEnvoyerAction(ACTION_REPLIQUE, CIBLE_PANNEAU);
```

Pour tester le panneau sans le robot, flashe `firmware/exemple_robot_envoi/` sur n'importe quel autre ESP32-S3 :
il change l'humeur toutes les 8 s, ou à la demande avec les mêmes lettres que ci-dessous.

### Réglages du visage

Réglages en haut de `src/visage/main.cpp` : couleur des yeux (`COULEUR_R/V/B`), bouche on/off (`AVEC_BOUCHE`), position des yeux.

## 7. Luminosité et alimentation

Les dalles consomment bien plus que le reste de Claudy : elles ne passent **pas** par le bornier de la
PCA9685 ni par le fusible 5 A du robot. Prévois une ligne 5 V séparée depuis l'alim, avec son propre fusible
adapté au courant des dalles, et une masse commune avec l'ESP32 du panneau.

Par défaut, `LUMINOSITE_DEFAUT 40` (sur 255, environ 16 %). Le visage n'allume qu'une petite partie des LED, donc la consommation reste faible.
Monte progressivement en surveillant l'alim : la mire « blanc plein » est l'étape la plus gourmande.
