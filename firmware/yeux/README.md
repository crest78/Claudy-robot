# Yeux de Claudy : 2 écrans ronds AMOLED 1.43"

Chaque œil est une carte **Waveshare ESP32-S3-Touch-AMOLED-1.43** (écran rond 466 × 466, tactile).
Le même programme sert aux deux yeux. Seul le côté change, parce que les paupières sont en miroir
et que l'œil gauche guide l'œil droit.

![Aperçu des yeux](apercu_yeux.gif) ![Aperçu des animations](apercu_animations.gif)

*Aperçu calculé sur PC avec le même code de dessin que la carte. Quand on regarde Claudy, son œil droit est à gauche.*

## Ce que fait l'œil

- **Il vit tout seul** : il cligne (parfois deux fois de suite), jette des coups d'œil autour de lui et revient au centre.
  Ses paupières suivent un peu le regard.
- **7 humeurs** (les mêmes que le panneau LED) :

  | Humeur | Ce qu'on voit |
  |---|---|
  | neutre | iris bleu ciel, bien ouvert |
  | content | iris menthe, la paupière du bas remonte en arc (yeux qui sourient) |
  | triste | iris bleu foncé, paupière tombante vers l'extérieur |
  | fâché | iris rouge, paupière qui plonge vers le nez, petite pupille |
  | surpris | grand ouvert, iris plus grand, toute petite pupille |
  | endormi | mi-clos, lumière douce, clignements lents |
  | curieux | iris ambre, un œil grand ouvert et l'autre plissé |

  On passe d'une humeur à l'autre en douceur.
- **Démo** : au démarrage, les yeux enchaînent une humeur, une animation, une humeur, une animation...
  jusqu'à les avoir toutes montrées, puis recommencent. La démo s'arrête dès que le cerveau envoie une humeur
  ou une animation, ou si tu tapes `d` (ou n'importe quelle humeur ou animation) au clavier.
- **25 animations** (voir le tableau plus bas) : pompette, hoquet, larmes, colère qui fume, dodo avec des Zzz,
  cœurs, étoiles, neige, Noël, feu d'artifice... Toutes les 15 à 45 s, Claudy en joue une petite tout seul,
  et environ une fois sur huit c'est une **surprise rare** (pompette, glitch, arc-en-ciel, tournis...).
  Son humeur compte : endormi, il bâille ou s'endort ; triste, il peut pleurer ; fâché, il peut fumer.
- **Tapoter un des deux écrans** : une réaction au hasard (sursaut, rire, cœurs, clin d'œil, étoiles, hoquet).
  2 tapotements rapides : il rit. 3 : il a le tournis. 6 ou plus en 3 s : il se fâche et fume.
  Les deux yeux réagissent ensemble.
- **Il sent qu'on le penche** (accéléromètre/gyroscope QMI8658 de la carte) : la pupille roule vers le bas
  comme une bille, avec un peu d'élan, puis revient doucement au centre si on garde la position.
  Ça marche quelle que soit la position de l'œil (vertical dans la tête ou à plat sur la table) :
  seul l'écart à la **position zéro** compte. Tête penchée sur le côté = la pupille roule vers le côté bas ;
  tête qui bascule vers l'avant = la pupille descend.
  **Zéro** : une fois l'œil monté dans la tête et Claudy bien droit, tape `C` dans le moniteur série
  (sur chaque œil). C'est gardé en mémoire. Sans ça, le zéro est la position de l'œil à l'allumage.
  Une bonne secousse lui donne le tournis. Posé écran contre la table, il s'endort ; retourné, il se réveille en sursaut.
- **Le doigt sur l'écran** : le regard suit le doigt. Glisser vers le bas = dodo, vers le haut = il lève les yeux
  au ciel (ou se réveille), sur le côté = il louche ou suit du regard, appui long (1,5 s) = yeux en cœur,
  tourner le doigt en rond = tournis.
- **Il connaît l'heure** (horloge PCF85063 de la carte, remise à l'heure par le cerveau ou au clavier) :
  saisons automatiques (neige et Noël en hiver, Halloween fin octobre), feu d'artifice à minuit au nouvel an,
  fête le 3 décembre pour son anniversaire, et la nuit (23 h à 7 h) lumière douce et bâillements.
  Attention : sans batterie, l'horloge perd l'heure quand on débranche la carte.
- **Les deux yeux bougent ensemble** : l'œil gauche envoie son regard et ses clignements à l'œil droit, 10 fois par seconde, par ESP-NOW.
  Si l'œil gauche est éteint, l'œil droit vit sa vie tout seul.
- **Le cerveau commande** (plus tard, la carte ESP32-S3 DevKitC dans la tête) avec le format commun
  [`commun/claudy_messages.h`](../commun/claudy_messages.h) et les fonctions de [`commun/claudy_envoi.h`](../commun/claudy_envoi.h) :

  ```cpp
  claudyEnvoyerHumeur(EXPR_CONTENT);           // les yeux (et le panneau) sourient
  claudyEnvoyerAction(ACTION_CLIGNER, CIBLE_YEUX);
  claudyEnvoyerRegard(-60, 0, CIBLE_YEUX);     // regarder vers la gauche (vu de face)
  claudyRegardLibre(CIBLE_YEUX);               // rendre le regard libre
  claudyEnvoyerLuminosite(120, CIBLE_YEUX);
  claudyEnvoyerAnimation(ANIM_POMPETTE);       // une animation (durée normale)
  claudyEnvoyerAnimation(ANIM_REFLECHIT, CLAUDY_ANIM_EN_BOUCLE);  // pendant que Claude répond...
  claudyEnvoyerAnimation(ANIM_AUCUNE);         // ...et on arrête
  claudyEnvoyerHeure(2026, 12, 24, 18, 30, 0); // met l'horloge des yeux à l'heure (saisons, nuit)
  ```

## Révision 11 (24 déc.) : plus net, 10 visages, 9 animations et 4 jeux

- **Dessin** : bords lissés, stries de l'iris, dégradés tramés (`src/dessin_oeil.h`). Lunettes, bandeau, cils, sourcils : `src/accessoires.h`.
- **Visages 42 à 51** : pirate, premier de la classe, frimeur, bébé, diva, canard, lapin, bonhomme de neige, boules de Noël, papy ronchon (`../commun/styles_visage.h`).
- **Animations 71 à 79** : dentier, chewing-gum, essuie-glace, poussin, boule à neige, et les jeux ping-pong, dés, « Qui ? », oracle. Le résultat d'un jeu vient de la graine de l'animation : les yeux, la bouche, les lumières et le son tombent d'accord sans message de plus (`../commun/jeux.h`).
- **Images par seconde** : chaque écran envoie sa mesure au cerveau toutes les 5 s (`../commun/claudy_fluide.h`), visible dans l'appli (Réglages → Qui est connecté ?) et dans `/qui`.
- **Pas de trace** : `test/test_traces.cpp` rejoue sur PC le vrai code d'affichage de `src/main.cpp` et vérifie que rien ne reste à l'écran quand on change de visage. À relancer dès qu'on touche au dessin partiel (commande en tête du fichier).

## Les animations

![Planche des animations](planche_animations.png)

| N° | Nom (`ANIM_...`) | Ce qui se passe | Quand |
|---|---|---|---|
| 1 | CLIN_OEIL | l'œil droit fait un clin d'œil, l'autre sourit | souvent, tapotement |
| 2 | LOUCHE | les deux yeux louchent vers le nez | souvent |
| 3 | ROULE_YEUX | lève les yeux au ciel... pfff | souvent |
| 4 | POMPETTE | iris en spirale rose, regard qui tangue, hoquets, bulles dorées qui montent | surprise rare |
| 5 | TOURNIS | spirales violettes qui tournent vite | 3 tapotements, rare |
| 6 | AMOUREUX | iris en cœur qui bat, petits cœurs qui montent | tapotement, rare |
| 7 | EBLOUI | iris en étoile dorée qui tourne, étincelles | tapotement, rare |
| 8 | LARMES | triste, des larmes coulent | quand il est triste |
| 9 | COLERE | tout rouge, l'iris tremble, la fumée sort | fâché, 6 tapotements |
| 10 | DODO | les paupières tombent, des Zzz s'envolent | quand il est endormi |
| 11 | REGARD_SUIT | suit lentement quelque chose qui passe | souvent |
| 12 | SURSAUT | sursaute, puis sourit | tapotement |
| 13 | NEIGE | des flocons tombent, iris glacé | hiver |
| 14 | NOEL | iris flocon, rouge puis vert, neige et étoiles | hiver |
| 15 | HOQUET | hic ! hic ! hic ! | souvent, tapotement |
| 16 | ARC_EN_CIEL | les couleurs de l'iris tournent | rare |
| 17 | FEU_ARTIFICE | bouquets de couleurs | rare (nouvel an) |
| 18 | REFLECHIT | regarde en l'air, des points tournent autour | pour le cerveau (attente de Claude) |
| 19 | ECOUTE | des ondes partent de l'iris | pour le cerveau (micro ouvert) |
| 20 | HALLOWEEN | iris orange, pupille fendue, feux follets | saison 2 |
| 21 | BOUDE | regarde par terre, tout terne | rare |
| 22 | BAILLE | bâille longuement | quand il est endormi |
| 23 | RIRE | les yeux sautillent de rire | 2 tapotements, souvent |
| 24 | ETERNUE | a... a... atchoum ! | rare |
| 25 | GLITCH | l'écran fait semblant de buguer | très rare |

Réglages dans [`include/config_oeil.h`](include/config_oeil.h) : fréquence des animations spontanées
(`ANIM_SPONTANEE_MIN_S`/`MAX_S`), chance d'une surprise rare (`CHANCE_SURPRISE_RARE`), et saison
(`ANIMS_SAISON` : 1 = hiver, réglé pour décembre ; 2 = Halloween ; 0 = aucune).

Pour en inventer une nouvelle : ajouter son nom dans `ClaudyAnimation` (`commun/claudy_messages.h`), une ligne
dans `ANIMS[]` et un `case` dans `Animateur::appliquer()` (`src/animations.h`).

## Flasher les yeux (Windows)

Les programmes sont **déjà compilés** dans le dossier [`binaires/`](binaires/) :

| Fichier | Pour quel écran |
|---|---|
| `claudy_oeil_gauche.bin` | œil **gauche** de Claudy (à **droite** quand on le regarde) |
| `claudy_oeil_droit.bin` | œil **droit** de Claudy (à **gauche** quand on le regarde) |

Colle une étiquette « G » et « D » au dos des cartes pour ne pas les mélanger.

### Méthode simple : depuis Chrome ou Edge, sans rien installer

1. Branche **un seul œil** au PC avec un câble USB-C qui transporte les données.
2. Ouvre **https://espressif.github.io/esptool-js/** dans Chrome ou Edge.
3. Laisse « Baudrate » sur 921600 et clique sur **Connect**. Choisis le port qui apparaît
   (« USB JTAG/serial debug unit » ou « COM… »), puis **Connexion**.
   - Si rien n'apparaît ou si la connexion échoue : débranche l'œil, **maintiens le bouton BOOT**, rebranche-le,
     relâche BOOT, puis recommence l'étape 3.
4. Dans le tableau, la case **Flash Address** contient `0x1000` par défaut : **remplace-la par `0x0`**
   (sinon l'écran reste noir : il suffit alors de reflasher à `0x0`). Choisis ensuite le fichier `.bin` de cet œil.
   Dans le journal, tu dois lire « Wrote … at **0x0** ».
5. Clique sur **Program** et attends « Leaving… » (environ 30 s).
6. Débranche puis rebranche l'œil (ou appuie sur RESET). Les paupières s'ouvrent doucement, puis l'œil vit sa vie.

Recommence avec l'autre œil et l'autre fichier.

### Autre méthode : avec l'esptool installé par arduino-cli

Le cœur ESP32 d'arduino-cli contient déjà esptool. Dans une invite de commandes (remplace `COM5` par le bon port,
que tu peux trouver avec `arduino-cli board list`, et `4.5.1` par le dossier présent chez toi) :

```bat
cd chemin\vers\Claudy-robot\firmware\yeux\binaires
"%LOCALAPPDATA%\Arduino15\packages\esp32\tools\esptool_py\4.5.1\esptool.exe" --chip esp32s3 --port COM5 --baud 921600 write_flash 0x0 claudy_oeil_gauche.bin
```

## Tester sans le cerveau

- **Clavier** : ouvre un moniteur série à 115200 (`arduino-cli monitor -p COM5 -c baudrate=115200`, ou le moniteur de la méthode Chrome)
  et tape une lettre :

  | Lettre | Effet |
  |---|---|
  | `n` `c` `t` `f` `s` `e` `q` | neutre, content, triste, fâché, surpris, endormi, curieux |
  | `a` + numéro, puis Entrée | jouer une animation (ex. `a4` = pompette, `a14` = Noël) |
  | `r` | une animation au hasard |
  | `x` | arrêter l'animation |
  | `b` | cligner |
  | `d` | démo marche/arrêt |
  | `g` `h` `i` `k` | regarder à gauche, à droite, en haut, en bas |
  | `l` | regard libre |
  | `+` `-` | luminosité |
  | `C` | la position actuelle devient le zéro (pupille au centre), à faire une fois les yeux montés |
  | `m` | afficher les mesures de l'accéléromètre et du gyroscope (pour vérifier le sens) |
  | `X` `Y` `S` `Z` | inverser l'axe X, Y, échanger X/Y, inverser Z de l'accéléromètre (gardé en mémoire) |
  | `U` `V` | inverser le tactile en X ou en Y (gardé en mémoire) |
  | `T2026-12-24 18:30` puis Entrée | mettre l'horloge à l'heure |
  | `?` | état de l'œil (côté, humeur, animation, synchro, tactile) et liste des animations |

  Toutes les 10 s, l'œil écrit aussi le nombre d'images par seconde.
- **Télécommande ESP-NOW** : flashe [`exemple_robot_envoi`](../exemple_robot_envoi/) sur la DevKitC de secours.
  Elle pilote à la fois le panneau et les yeux (`a4` + Entrée = pompette sur les deux yeux).

## Si quelque chose cloche

| Problème | Solution (dans [`include/config_oeil.h`](include/config_oeil.h), puis recompiler) |
|---|---|
| Image décalée de quelques pixels, ou bande parasite sur un bord | La carte a un contrôleur SH8601 au lieu du CO5300 : mettre `ECRAN_CO5300 0` |
| Œil tourné une fois monté dans la tête | touche `O` (quart de tour, mémorisé) ou `ROTATION_OEIL` dans `include/config_oeil.h` |
| Trop lumineux ou pas assez | `LUMINOSITE_DEPART` (0 à 255), ou `+`/`-` au clavier |
| Animation un peu saccadée | `VITESSE_QSPI 80000000` (80 MHz) |
| Les deux yeux ne sont pas synchronisés | Vérifier qu'un œil a reçu le fichier gauche et l'autre le fichier droit (taper `?`) |
| En penchant l'œil, la pupille part vers le haut au lieu du bas | **au clavier, sans recompiler** : `Y` (haut/bas), `X` (gauche/droite), `S` si les axes sont croisés. C'est gardé en mémoire |
| Il s'endort écran vers le haut au lieu de contre la table | au clavier : `Z` |
| Le regard part à l'opposé du doigt | au clavier : `U` (gauche/droite) ou `V` (haut/bas) |
| Les yeux n'obéissent pas au cerveau | Taper `?` : la ligne `[canal]` dit si l'œil suit le cerveau. Les yeux le cherchent tout seuls (1 à 2 s) sur les canaux 1 à 13 : vérifier que le cerveau a aussi la révision 6 des messages |

## Recompiler

**Avec PlatformIO** (comme le panneau) : ouvre le dossier `firmware/yeux` dans VS Code + PlatformIO, choisis
`env:oeil_gauche` ou `env:oeil_droit`, puis **Upload**. Ou en ligne de commande :

```
pio run -e oeil_gauche -t upload
pio run -e oeil_droit  -t upload
```

**Avec arduino-cli** : cœur `esp32:esp32@2.0.17` et librairie « GFX Library for Arduino » **1.4.9**.
Le script [`compiler_arduino_cli.bat`](compiler_arduino_cli.bat) prépare le croquis, compile et flashe :

```bat
compiler_arduino_cli.bat gauche COM5
compiler_arduino_cli.bat droit  COM6
```

## Fichiers

```
firmware/yeux/
├── platformio.ini            2 environnements : oeil_gauche et oeil_droit
├── include/config_oeil.h     broches, type d'écran, luminosité, démo (le seul fichier à adapter)
├── src/main.cpp              vie de l'œil : clignements, regards, humeurs, ESP-NOW, tactile, clavier
├── src/humeurs.h             forme des paupières et couleur de l'iris pour chaque humeur
├── src/animations.h          les 25 animations (formes d'iris, particules, regards...)
├── src/capteurs.h            accéléromètre/gyroscope QMI8658, horloge PCF85063, tactile FT3168
├── src/dessin_oeil.h         dessin de l'œil bande par bande : iris (rond, cœur, étoile, spirale,
│                             flocon, fente), paupières, particules (sans librairie, testable sur PC)
├── binaires/                 programmes compilés, prêts à flasher à l'adresse 0x0
└── compiler_arduino_cli.bat  compilation et envoi avec arduino-cli (Windows)
```

Brochage (d'après les exemples Waveshare) : écran QSPI CS 9, SCLK 10, D0 à D3 sur 11 à 14, RESET 21 ;
tactile FT3168 en I2C (SDA 47, SCL 48, adresse 0x38).
