# Yeux de Claudy : 2 écrans ronds AMOLED 1.43"

Chaque œil est une carte **Waveshare ESP32-S3-Touch-AMOLED-1.43** (écran rond 466 × 466, tactile).
Le même programme sert aux deux yeux. Seul le côté change, parce que les paupières sont en miroir
et que l'œil gauche guide l'œil droit.

![Aperçu des yeux](apercu_yeux.gif)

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
- **Démo** : au démarrage, les yeux changent d'humeur toutes les 6 s. La démo s'arrête dès que le cerveau envoie une humeur.
- **Tapoter un des deux écrans** : les deux yeux sont surpris, puis contents pendant 3 s.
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
  ```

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
  | `b` | cligner |
  | `d` | démo marche/arrêt |
  | `g` `h` `i` `k` | regarder à gauche, à droite, en haut, en bas |
  | `l` | regard libre |
  | `+` `-` | luminosité |
  | `?` | état de l'œil (côté, humeur, synchro, tactile) |

  Toutes les 10 s, l'œil écrit aussi le nombre d'images par seconde.
- **Télécommande ESP-NOW** : flashe [`exemple_robot_envoi`](../exemple_robot_envoi/) sur la DevKitC de secours.
  Elle pilote à la fois le panneau et les yeux.

## Si quelque chose cloche

| Problème | Solution (dans [`include/config_oeil.h`](include/config_oeil.h), puis recompiler) |
|---|---|
| Image décalée de quelques pixels, ou bande parasite sur un bord | La carte a un contrôleur SH8601 au lieu du CO5300 : mettre `ECRAN_CO5300 0` |
| Œil à l'envers une fois monté dans la tête | `ECRAN_RETOURNE 1` |
| Trop lumineux ou pas assez | `LUMINOSITE_DEPART` (0 à 255), ou `+`/`-` au clavier |
| Animation un peu saccadée | `VITESSE_QSPI 80000000` (80 MHz) |
| Les deux yeux ne sont pas synchronisés | Vérifier qu'un œil a reçu le fichier gauche et l'autre le fichier droit (taper `?`) |
| Les yeux n'obéissent pas au cerveau | Le cerveau et les yeux doivent être sur le même canal Wi-Fi (`CLAUDY_CANAL_ESPNOW`, 1 par défaut) |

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
├── src/dessin_oeil.h         dessin de l'œil bande par bande (sans librairie, testable sur PC)
├── binaires/                 programmes compilés, prêts à flasher à l'adresse 0x0
└── compiler_arduino_cli.bat  compilation et envoi avec arduino-cli (Windows)
```

Brochage (d'après les exemples Waveshare) : écran QSPI CS 9, SCLK 10, D0 à D3 sur 11 à 14, RESET 21 ;
tactile FT3168 en I2C (SDA 47, SCL 48, adresse 0x38).
