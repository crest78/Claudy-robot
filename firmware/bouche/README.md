# La bouche de Claudy

Firmware pour la **Waveshare ESP32-S3-Touch-LCD-1.9** (écran IPS 170 × 320, utilisé à l'horizontale).

![Aperçu du visage](apercu_visage.gif)

La bouche est dessinée **dans le style des yeux** : un trait lumineux de la couleur de l'iris (bleu quand Claudy est neutre, vert quand il est content, rouge quand il est fâché…), avec le même anneau sombre autour et le même petit reflet blanc en haut à gauche. Elle reprend aussi des **classiques des dessins animés des années 50-60**, dans un dessin original : le grand sourire en D avec ses dents et sa langue, les fossettes en parenthèses aux coins, le « oh ! » tout rond, la grimace aux dents serrées et la bouche de citrouille.

![Les 7 humeurs](visages_humeurs.png)

## Ce qu'elle fait

- **Elle suit l'œil gauche** par ESP-NOW. Elle prend la même humeur et joue les **mêmes 25 animations au même moment**, et elle glisse un peu du côté où Claudy regarde. Elle penche aussi quand on penche la tête, grâce au gyroscope des yeux.
- **Elle parle** : le cerveau lui envoie le volume de la voix, environ 25 fois par seconde, avec `claudyEnvoyerParole(volume)`, et les lèvres bougent avec le son (a, é, o, m, f). Un Claudy triste parle avec une bouche triste.
- **On peut la chatouiller** : si on la touche, tout le visage réagit (rire, hoquet, clin d'œil…). Un appui long d'1,5 seconde lui fait faire un bisou, et les yeux passent en cœur.
- **Sans les yeux**, elle vit sa vie toute seule : elle change d'humeur, joue des animations et marmonne de temps en temps.

![Les 25 animations, yeux et bouche ensemble](visages_anims.png)

| Animation | La bouche… |
|---|---|
| clin d'œil | sourire en coin, petite étincelle |
| louche | tire la langue, blblbl |
| roule les yeux | « pfff » sur le côté |
| pompette | sourire de travers qui ondule, hic !, bulles |
| tournis | zigzag qui tourne |
| amoureux | bisous et petits cœurs |
| ébloui | « waouh ! » avec des étincelles |
| larmes | lèvre qui tremble et qui avance |
| colère | dents serrées, ça tremble et ça fume |
| dodo | petit « o » qui respire, Zzz |
| sursaut | grand « O ! » puis sourire |
| neige | claque des dents |
| Noël | sourire rouge et vert, neige |
| hoquet | hic ! hic ! hic ! |
| arc-en-ciel | sourire aux couleurs qui tournent |
| feu d'artifice | « ooooh ! » « aaaah ! » |
| réfléchit | « hmmm… » pincée, qui va et vient |
| écoute | petit sourire, hoche la tête |
| Halloween | bouche de citrouille |
| boude | lèvre du bas qui avance |
| bâille | grand bâillement |
| rire | ha ! ha ! ha ! avec des petites notes |
| éternue | a… a… a… TCHOUM ! |
| glitch | lignes qui buguent |

## Tester la carte d'abord

`binaires/claudy_test_bouche.bin` vérifie l'écran, le tactile, le gyroscope, le bus I2C et le son, puis montre la bouche. Le mode d'emploi est dans [`test_carte/README.md`](test_carte/README.md).

## Flasher (sans rien installer)

1. Brancher la carte en USB-C sur le PC.
2. Ouvrir **https://espressif.github.io/esptool-js/** dans Chrome ou Edge, puis cliquer sur **Connect** et choisir le port.
3. Mettre **Flash Address = `0x0`** (et **pas** 0x1000), puis choisir `binaires/claudy_bouche.bin`.
4. Cliquer sur **Program**. À la fin, appuyer sur le bouton RST de la carte, ou la débrancher puis la rebrancher.

**Pensez à reflasher les deux yeux aussi** avec les nouveaux `yeux/binaires/*.bin` : c'est cette version des yeux qui réagit quand on chatouille la bouche.

## Si quelque chose cloche

| Problème | Solution |
|---|---|
| Écran tout noir mais la carte répond au moniteur série | Le rétroéclairage est peut-être câblé à l'envers sur votre carte : mettre `RETRO_ACTIF_BAS 0` dans `include/config_bouche.h` |
| Bouche à l'envers | Taper `r` dans le moniteur série : l'image tourne de 180°, et le réglage reste en mémoire |
| La bouche ne suit pas les yeux | Les yeux doivent avoir la nouvelle version, et tout le monde doit être sur le même canal : `?` sur chaque carte affiche son canal ESP-NOW |
| Le toucher ne fait rien | Le moniteur série affiche « Tactile : … » au démarrage |

## Clavier (moniteur série 115200)

| Touche | Effet |
|---|---|
| `n c t f s e q` | neutre, content, triste, fâché, surpris, endormi, curieux |
| `a4` | jouer l'animation n° 4 (pompette) ; `x` l'arrête |
| `p` | parler 4 secondes (pour de faux) |
| `d` | démo oui ou non |
| `+` / `-` | luminosité |
| `r` | tourner l'image de 180° |
| `?` | état et liste des animations |

## Les dalles LED WLED (pont)

La bouche peut prévenir les dalles LED (WLED-MM, `192.168.100.124`) de tout ce que fait le visage :
humeur → preset 1 à 7, animation → preset 31 à 55 (puis retour à l'humeur), scènes et messages de la
télécommande → presets 11 à 26 (le texte défile). Presets à importer dans WLED : `dalle-led-/wled/presets.json`.

1. Moniteur série (115200), tape une fois : `#wifi NomDeTaBox|motdepasse` (gardé en mémoire).
2. Si l'adresse des dalles change : `#wled 192.168.x.y` (`#wled off` pour couper).
3. `?` affiche l'état : Wi-Fi, canal ESP-NOW, envois réussis.

**Claudy rend la main** : si tu choisis un autre effet ou preset dans WLED, la bouche n'envoie plus rien
(`?` affiche « EN PAUSE »). Elle reprend dès que tu relances un preset de Claudy (1–7, 11–16, 21–26,
31–55, 60, 61 — par exemple « Claudy neutre »). Un message de la télécommande reste 30 s, puis retour à
l'humeur. Les humeurs sont plein écran, sans texte ; la phrase n'apparaît que pendant les animations.

**Canal** : connectée à la box, la bouche parle ESP-NOW sur le canal de la box. Depuis la révision 6,
elle envoie une balise et les yeux la rejoignent tout seuls sur ce canal, quel qu'il soit
(`commun/claudy_canal.h`). Plus besoin de régler la box sur le canal 11. Le cerveau doit seulement être
sur la même box que la bouche.

## Pour le cerveau

```cpp
#include "claudy_envoi.h"
claudyEnvoyerHumeur(EXPR_CONTENT);           // yeux + bouche
claudyEnvoyerAnimation(ANIM_RIRE);           // yeux + bouche, ensemble
claudyEnvoyerParole(volume);                 // ~25 fois/s pendant que Claudy parle (0..255)
claudyEnvoyerParole(0, VOY_M, false);        // fini de parler
```

## Compiler soi-même

- PlatformIO : `pio run -t upload` dans ce dossier ;
- ou `compiler_arduino_cli.bat COM7` (cœur ESP32 2.0.17 et GFX Library for Arduino 1.4.9).

Fichiers : `test_carte/test_carte.cpp` (le programme de test), `src/dessin_bouche.h` (le dessin, qui sert aussi aux aperçus sur PC), `src/animations_bouche.h` (les 25 animations), `src/parole.h` (les lèvres qui suivent la voix), `src/main.cpp`, `include/config_bouche.h` (réglages).
