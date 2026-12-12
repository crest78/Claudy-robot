# Roues de Claudy : BTT SKR Mini E3 + 2 NEMA 17 de récup

But : faire rouler Claudy (avancer, reculer, tourner) avec une ancienne carte d'imprimante
**BigTreeTech SKR Mini E3** et 2 moteurs **NEMA 17** récupérés (Ender et CR-10S Pro).

| Fichier | Rôle |
|---|---|
| [`marlin/preparer_marlin.py`](marlin/preparer_marlin.py) | télécharge Marlin 2.1.3 et le règle pour 2 roues (une commande) |
| [`pilote/claudy_roues.py`](pilote/claudy_roues.py) | programme PC : `avancer 20`, `tourner 90`, `carre 30`, pilotage au clavier |
| [`esp32/claudy_roues_skr.h`](esp32/claudy_roues_skr.h) | la même chose pour le cerveau ESP32-S3 (liaison série vers la SKR) |

## 1. Marlin ou Klipper ? → Marlin

**Marlin**, parce que la SKR doit marcher **seule** : elle reçoit des lignes G-code par USB ou
par son port série « TFT » et fait tourner les moteurs, sans rien d'autre. Le cerveau de Claudy
est un ESP32-S3, il peut lui parler directement avec 2 fils.

**Klipper** demande un ordinateur Linux (Raspberry Pi) allumé en permanence à côté de la carte :
une carte de plus, une alim de plus, un démarrage lent. Il deviendra intéressant seulement si un
Pi arrive un jour dans Claudy (ROS, caméra, cartographie).

Le principe : la **roue gauche est l'axe X**, la **roue droite est l'axe Y**. Un seul `G1 X… Y…`
fait tourner les 2 roues **en même temps** (Marlin synchronise les moteurs), donc le robot va
droit et tourne sur place proprement. Pas de homing, pas de butées : les roues tournent sans fin.

## 2. Quelle carte as-tu ?

La version est écrite sur le circuit, près du nom « SKR MINI E3 ». La grosse puce carrée le confirme :

| Écrit sur la carte | Puce | Option du script |
|---|---|---|
| V2.0 | STM32F103RCT6 (ou RET6) | `v2` |
| V3.0 | STM32G0B1RET6 | `v3` |
| V3.0.1 | STM32F401RCT6 | `v301` |

Puce illisible sur une V3 ? Compile `v3` (la plus courante) et flashe-la. Si aucun port série
n'apparaît sur le PC après le démarrage, c'est une V3.0.1 : flashe `v301`. Le chargeur de la
carte n'est pas touché, on peut reflasher autant qu'on veut.

## 3. Matériel

- la SKR Mini E3 et une **micro-SD** (pour flasher) ;
- **2 moteurs NEMA 17 identiques de préférence** : 2 du même modèle (2 de l'Ender, ou 2 de la
  CR-10S Pro) roulent pareil. Un de chaque marche aussi (même 200 pas/tour), on règle juste un
  courant par moteur ;
- leurs câbles d'origine Creality (6 broches côté moteur, 4 broches XH côté carte) ;
- une **alim 12 à 24 V** pour la SKR. Pour les essais sur table : l'alim 24 V de l'Ender ou
  de la CR-10S Pro. Le 5 V de Claudy **ne suffit pas** pour les moteurs ;
- un câble USB adapté au connecteur de ta carte (micro-USB sur celle de matt) pour le PC ;
- pour le cerveau : 3 fils (TX, RX, GND).

## 4. Câblage

```
                        BTT SKR Mini E3 (vue de dessus)
   Alim 24 V  ──(+)──►  POWER / DCIN  +          XM  ◄── moteur roue GAUCHE
   (fusible 5 A) (−)──► POWER / DCIN  −          YM  ◄── moteur roue DROITE
                                                 ZM, EM : rien
   PC  ◄────── USB ───►  USB                     Thermistances, chauffe, ventilos : rien
                                                 Butées : rien
   Cerveau ESP32-S3 (optionnel, à la place du PC ou en plus) :
     GPIO 17 (TX) ─────► RX  ┐
     GPIO 18 (RX) ◄───── TX  ├ port « TFT » de la SKR
     GND ─────────────── GND ┘   (ne pas brancher son 5 V)
```

| De | Vers | Remarque |
|---|---|---|
| Alim 24 V **+** / **−** | bornier **POWER** (DCIN) de la SKR | **vérifier la polarité 2 fois** : une inversion grille la carte. Fusible 5 A sur le + |
| Moteur roue gauche | connecteur **XM** | câble Creality d'origine, il ne rentre que dans un sens |
| Moteur roue droite | connecteur **YM** | idem |
| PC | USB de la SKR | pour `claudy_roues.py` |
| Cerveau TX (GPIO 17) | **RX** du port TFT | 3,3 V des deux côtés, pas de convertisseur |
| Cerveau RX (GPIO 18) | **TX** du port TFT | TX va toujours sur RX |
| GND cerveau | **GND** du port TFT | masse commune obligatoire |

Les noms RX, TX, GND et 5V sont écrits à côté du port TFT : suis l'inscription de **ta** carte
plutôt qu'un schéma trouvé en ligne, l'ordre change d'une version à l'autre. GPIO 17/18 sont un
choix par défaut, à changer dans `claudy_roues_skr.h` si le plan de broches du cerveau les prend.

**Règles qui sauvent la carte :**

1. **Jamais** brancher ou débrancher un moteur carte allumée (alim ou USB) : le TMC2209 meurt.
2. Les pilotes TMC2209 de la SKR sont soudés : s'ils grillent, c'est la carte entière.
3. Un moteur bloqué ou sous-alimenté « claque » au lieu de tourner : baisser la vitesse ou
   monter un peu le courant (section 6), pas l'inverse.

## 5. Firmware : préparer, compiler, flasher

Il faut **git** et **PlatformIO** (`pip install platformio`, ou l'extension PlatformIO de VS Code).

```bash
cd firmware/roues/marlin
python3 preparer_marlin.py v3                      # ou v2 / v301 selon ta carte
cd build_marlin/Marlin && pio run                  # 3 à 10 min la première fois
```

Ce que change le script, par rapport à la config officielle « Ender-3 + SKR Mini E3 » de Marlin :

| Réglage | Valeur | Pourquoi |
|---|---|---|
| `TEMP_SENSOR_0`, `TEMP_SENSOR_BED` | 998 (factice, 25 °C) | sans thermistance, Marlin s'arrête au démarrage (« MINTEMP ») |
| `MIN/MAX_SOFTWARE_ENDSTOPS` | désactivés | les roues tournent sans fin, sans homing |
| `DEFAULT_AXIS_STEPS_PER_UNIT` X/Y | ≈ 17 pas/mm (roue Ø60) | le programme renvoie la vraie valeur (M92) à chaque connexion |
| vitesse max / accélération | 300 mm/s / 300 mm/s² | démarrages doux, le robot ne se cabre pas |
| `INVERT_Y_DIR` | `true` | la roue droite est montée en miroir |
| `X_CURRENT`, `Y_CURRENT` | 700 mA (options du script) | voir section 6 |
| `DEFAULT_STEPPER_TIMEOUT_SEC` | 60 s | roues libres après 1 min sans ordre (moteurs moins chauds) |
| `ADVANCED_PAUSE_FEATURE` | désactivé | changement de filament, inutile ici |

Déjà actifs dans la config d'origine et gardés : port USB **et** port TFT à 115200 bauds,
`EMERGENCY_PARSER` (M410 et M112 traités tout de suite, même en plein mouvement).

**Flasher** : copier `build_marlin/Marlin/.pio/build/<env>/firmware.bin` (le script affiche le
chemin) à la racine de la micro-SD, carte **éteinte** insérer la SD, allumer, attendre 30 s.
Le fichier devient `FIRMWARE.CUR` : c'est réussi. Puis, une fois, dans un terminal série
(Pronterface, ou le moniteur de PlatformIO) : `M502` puis `M500` pour effacer les réglages de
l'ancienne imprimante gardés en mémoire.

**Sens des roues** : `python3 claudy_roues.py --port COM5 avancer 10`. Si une roue recule,
relancer le script avec `--inverser-gauche` ou `--inverser-droite`, recompiler, reflasher.

## 6. Courant des TMC2209

`X_CURRENT` / `Y_CURRENT` sont en **mA efficaces (RMS)**. La règle :

> **courant = 0,7 × courant nominal écrit sur l'étiquette du moteur**, sans dépasser **1000 mA**.

| Moteur | Où lire | Exemple |
|---|---|---|
| Ender (étiquette « 42-40 » ou « 42-34 ») | étiquette sur le flanc du moteur | 1,0 A → **700 mA** |
| CR-10S Pro | idem | 1,5 A → 1050 → **1000 mA** (plafond) |

Les vendeurs donnent des chiffres différents pour le même « 42-40 Creality » (1,0 à 1,5 A) :
**l'étiquette de ton moteur fait foi**. Si elle est illisible, commence à 600 mA.

Pourquoi 1000 mA au plus : les TMC2209 de la SKR sont refroidis par le circuit seulement, sans
radiateur. Au-delà, ils chauffent et coupent. Si un jour il faut plus de couple, ajouter un petit
ventilateur sur la carte plutôt que monter le courant.

Réglage sans recompiler, depuis un terminal série ou le programme :

```
M906 X700 Y700     ; courant gauche / droite en mA (perdu au redémarrage, sauf M500)
M122               ; état des pilotes : vérifier « Driver registers » sans erreur, courants lus
M500               ; garder les valeurs
```

Méthode : faire `carre 30` puis toucher les moteurs après 5 min. **Tièdes à chauds** (on peut
garder le doigt) = bien. Brûlants = baisser de 100 mA. Le robot rate des pas ou claque dans les
démarrages = monter de 100 mA ou baisser l'accélération. À l'arrêt, Marlin réduit déjà le courant
de moitié (`HOLD_MULTIPLIER 0,5`), et le coupe après 60 s.

## 7. Le programme de déplacement (PC)

```bash
pip install pyserial
cd firmware/roues/pilote
python3 claudy_roues.py --simulation carre 30        # sans carte : affiche le G-code envoyé
python3 claudy_roues.py --port COM5 avancer 20       # Windows (voir le port dans le Gestionnaire de périphériques)
python3 claudy_roues.py --port /dev/ttyACM0 clavier  # Linux / Mac
```

| Commande | Effet |
|---|---|
| `avancer 20` / `reculer 10` | ligne droite, en cm |
| `tourner 90` / `tourner -45` | sur place, + = à gauche, − = à droite |
| `virage 30 90` | quart de cercle de rayon 30 cm vers la gauche (−90 : à droite) |
| `carre 30` | carré de 30 cm de côté, pour vérifier les réglages |
| `clavier` | pilotage interactif : `a 20`, `r 10`, `g 90`, `d 45`, `v 30 90`, `s` (stop), `l` (roue libre), `q` |
| `stop` / `libre` | arrêt immédiat (M410) / moteurs sans courant |

Ctrl+C arrête le robot tout de suite.

**Étalonnage** (en haut de `claudy_roues.py`, et dans `claudy_roues_skr.h` pour le cerveau) :

1. `DIAMETRE_ROUE_MM` : `avancer 100`, mesurer la distance réelle `d` en cm, puis
   nouveau diamètre = ancien × d / 100.
2. `ENTRAXE_MM` : distance entre les milieux des 2 pneus. `tourner 360` 5 fois de suite : si le
   robot tourne trop, augmenter un peu l'entraxe ; pas assez, le diminuer.

## 8. Depuis le cerveau ESP32-S3

```cpp
#include "claudy_roues_skr.h"
ClaudyRoues roues(Serial1);

void setup() {
  Serial.begin(115200);
  if (!roues.demarrer()) Serial.println("SKR muette : câble TX/RX, GND, alim ?");
  roues.avancer(20);
  roues.tourner(90);
  roues.attendre();     // bloque jusqu'à la fin des mouvements
}
```

Chaque fonction renvoie `false` si la SKR n'a pas répondu `ok`.

## 9. Ce qui reste ouvert

- **Firmware non compilé ici** : le serveur de paquets PlatformIO était bloqué depuis l'espace de
  travail. Le script a été testé (réglages appliqués pour v2, v3 et v301) ; la compilation se fait
  chez toi avec `pio run`. Si elle échoue, l'erreur dit quel réglage gêne.
- **Mécanique** : le socle actuel est fixe. La base à 2 roues (supports moteurs, roues, roulette
  folle, place de la SKR) reste à dessiner.
- **Alimentation en roulant** : sur table, l'alim 24 V suffit. Pour rouler sans fil, il faudra
  une batterie (par exemple 4S, 14,8 V) et un abaisseur 5 V pour le reste de Claudy.
- **Fils dans le cou** : le cerveau est dans la tête, la SKR sera dans la base. TX, RX et GND
  ajoutent 2 fils au passage du cou (la masse existe déjà).
