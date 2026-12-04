# Tester la carte de la bouche

`../binaires/claudy_test_bouche.bin` vérifie toute la carte **Waveshare ESP32-S3-Touch-LCD-1.9**, page par page. On passe d'une page à la suivante avec le **bouton BOOT**.

## Flasher

1. Brancher la carte en USB-C.
2. Ouvrir **https://espressif.github.io/esptool-js/** dans Chrome ou Edge, puis cliquer sur **Connect** et choisir le port.
3. Mettre **Flash Address = `0x0`** (pas 0x1000), puis choisir `claudy_test_bouche.bin` et cliquer sur **Program**.
4. Appuyer sur **RST** (ou débrancher puis rebrancher la carte).
5. *(Facultatif mais utile)* Dans esptool-js, cliquer sur **Disconnect**, puis ouvrir la **Console** à 115200 et appuyer sur RST : tout ce que la carte trouve s'affiche en texte. Copie-le-moi.

Si la carte ne se laisse pas connecter : maintenir **BOOT** enfoncé, appuyer sur **RST**, puis relâcher BOOT.

## Les 6 pages

| Page | Ce qu'on doit voir | Si ça ne va pas |
|---|---|---|
| **1. Écran** | Rouge, vert, bleu et blanc pendant 1 s chacun, puis des dégradés, un cadre et **un repère jaune dans chaque coin**. La bande noire autour de l'image est le bord de la vitre : on l'a mesuré, l'écran n'allume que 170 × 320 pixels et ils sont tous utilisés | Écran tout noir : le rétroéclairage est inversé, il faut mettre `RETRO_ACTIF_BAS 0`. Cadre coupé d'un côté : le décalage de colonnes est faux. Couleurs inversées (noir ↔ blanc) : le réglage « ips » est à changer. Image à l'envers : c'est normal, la touche `r` de la bouche la retourne |
| **2. Tactile** | Un trait bleu suit le doigt, et le compteur de touches monte | Le trait est décalé ou part dans le mauvais sens : note les chiffres « brut » et « écran » en haut. Rien ne se passe : regarde si la page 4 montre bien `0x15` |
| **3. Gyroscope** | Tenir la carte **debout**, comme dans la tête (USB-C à droite). Un fil à plomb part du centre, avec l'angle en degrés : quand on penche la carte de côté, le fil doit continuer à pointer vers le sol. Les barres bougent quand on tourne la carte, et on voit la température de la puce | « QMI8658 absent » : regarde la page 4 |
| **4. Bus I2C** | La liste des puces trouvées (attendu : `0x15` tactile et `0x6B` gyroscope) | Une puce en plus ou en moins : envoie-moi la liste |
| **5. Son** | La barre monte quand on parle ou qu'on souffle sur la carte. Toucher l'écran fait un double bip | Rien ne bouge : la carte n'a sans doute ni micro ni haut-parleur, ce n'est pas grave (Claudy a son propre ampli et ses micros) |
| **6. Bouche** | La bouche de Claudy passe par ses humeurs et joue ses animations l'une après l'autre. Tenue debout, elle penche quand on penche la carte, et elle rit quand on la touche | — |

Ensuite, flasher la vraie bouche : `claudy_bouche.bin` à `0x0`.
