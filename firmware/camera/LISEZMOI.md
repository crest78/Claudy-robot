# Caméra de Claudy (ESP32-S3-CAM GOOUUU V1.5 + OV3660)

Carte reçue le 19 déc., pas encore testée. Fiche de test : `docs/pieces_19dec.md`, étapes 8 et 9.

- **Flasher** : `claudy_camera_COMPLET_0x0.bin` à l'adresse **0x0** (esptool-js dans Chrome, port USB de la carte ; si elle ne se connecte pas : tenir BOOT, appuyer RST, lâcher BOOT).
- **Wi-Fi** : la box si elle est enregistrée (Internet, http://claudy-cam.local), sinon « Claudy robot » en **192.168.100.201**, sinon son propre Wi-Fi « Claudy-cam » (claudy1234) → http://192.168.4.1.
- **Page** `/` : image, « Qu'est-ce que tu vois ? », réglages (clé API, modèle, plafond de photos par jour, Wi-Fi de la box, retourner/miroir).
- **Adresses** pour l'appli : `/photo` (JPEG), `/decris?q=...` (JSON `texte`), `/etat`, `/reglages`.
- **API Claude** : modèle `claude-opus-5-5` par défaut, effort bas, 2 phrases max. Une photo ≈ 1 centime ; `claude-haiku-5-5` (à taper dans « Modèle ») coûte beaucoup moins. Plafond par défaut : 30 photos par jour, compté dans la carte.
- **Brochage** : vérifié le 19 déc. = celui de la GOOUUU (même que S3-EYE / Freenove). OV3660 reconnu tout seul : image retournée + couleurs réglées d'office (bouton ↕︎ si elle est à l'envers). Brancher le câble sur la prise USB-C marquée **COM / CH340** pour flasher. Si l'image ne vient jamais (« caméra : erreur 0x… » au moniteur série 115200) : envoyer une photo des deux faces de la carte dans le fil, on adapte.
- **Compiler** : cœur ESP32 2.0.17, carte ESP32S3 Dev Module, Flash 16 Mo, PSRAM OPI, bibliothèque ArduinoJson 7.

## Réactions, tour d'horizon, gyroscope (20 déc.)

Sur la page de la caméra (http://claudy-cam.local), deux nouveaux blocs :

- **😄 Réactions** : bouton ▶️. Quand quelqu'un est devant, Claudy regarde toutes les 5 s et réagit avec humour : sourire → il sourit / rit, peur → sursaut + bras levés, grimace → il louche, bisou → cœurs, coucou de la main → coucou avec le bras droit, cache-cache… + une petite phrase en bruxellois sur la bouche. Personne devant : aucun appel (il guette juste un mouvement, en comparant la taille des photos). Ne bouge **jamais le cou ni la tête**, seulement les 2 bras (par le cerveau, `/cmd?c=angle&i=2|3`).
- **Gyroscope** (même bouton) : la caméra lit le MPU6050 par le cerveau (`/pieces`, toutes les 0,7 s). Secoué → tournis + « Hé ! Doucement fieu ! », penché, couché, relevé : réactions et phrases toutes prêtes, gratuites. Claude sait aussi comment son corps est posé.
- **🗺️ Tour d'horizon** : la base tourne 8 × 45° (ordre ESP-NOW `claudyRouesTourner`, comme le cerveau), une photo à chaque arrêt, puis Claude fait la carte (ce qu'il y a dans chaque direction, dessinée en cercle). Gardée dans la carte, Claudy s'en sert pour ses réactions. Attente après chaque 45° réglable (3500 ms).
- **Bruitages** : chaque réaction peut jouer un des sons du cerveau (`/bruit?n=`), juste avant l'animation (qui a déjà son propre son). Le gyroscope aussi (cri, ouille, hein, youpi).
- **Gemini gratuit** : si une clé Gemini (aistudio.google.com → Get API key) est enregistrée, elle passe avant Claude (modèle `gemini-flash-latest`, réglable). Effacer la clé Gemini = retour à Claude.
- **Radar + base** : le radar du torse (via le cerveau /etat) dit où est la personne : pas d'appel quand il ne voit personne, regard immédiat quand quelqu'un arrive, sursaut instantané (gratuit) quand on surgit, coucou du bras du bon côté, la base se tourne vers la personne (bouton 🛞, mêmes sens que le suivi du cerveau, jamais le cou). Capteur de distance de la base : main tout près → il glousse.
- **Plafond** : réactions comptées à part, 150 par jour par défaut (réglable). Le modèle est celui des réglages (`claude-opus-5-5` par défaut, environ 1 centime par réaction ; `claude-haiku-5-5` coûte bien moins).
- **Adresses** : `/reaction?on=1|0&sec=5&max=150&cerveau=IP` (`&bras=coucou|leves|tada` pour tester), `/tour` (lance), `/tour?ms=3500&juste=1` (réglage), `/tourphoto?k=0..7`. Le cerveau est trouvé tout seul (claudy.local sur la box, 192.168.100.164 sur « Claudy robot »).

- **Compiler avec arduino-cli** : si « 'Photo' does not name a type » apparaît, copier le contenu du `.ino` dans un `principal.cpp` (avec `#include <Arduino.h>` en tête) et laisser le `.ino` presque vide.
- **Wi-Fi lent (réglé le 22 déc.)** : l’horloge du capteur à 20 MHz brouillait le Wi-Fi (canal 6). Elle est à 8 MHz, sortie la plus faible : photo en 0,1 s au lieu de 1 à 8 s. Ne pas remonter sans mesurer. `/etat` donne le signal (`rssi`). L’antenne externe est nécessaire (sans elle : presque plus de liaison).

## Visages : la caméra aide le radar (22 déc.)

`src/visages.h` cherche les visages dans la carte (détecteur [pico](https://github.com/nenadmarkus/pico), licence MIT, copié et adapté dans `src/pico/`) et envoie leur **angle** au cerveau en ESP-NOW (`ClaudyVisageMsg`). Gratuit, sans Internet, aucune photo gardée ni envoyée, et il ne sait pas qui c'est. Le cerveau mélange avec le radar (`cerveau_test_web/src/pisteur.h`) : distance = radar, angle = caméra. Il apprend tout seul si l'image est en miroir.

- **Mise à jour par Wi-Fi comme d'habitude** (`binaires/claudy_camera_0x10000.bin`) : la caméra est collée, donc pas de version à flasher par USB. Attention, l'appli occupe 99 % de sa place (1,30 Mo sur 1,31) : le prochain gros ajout demandera de déplacer le modèle (210 Ko) dans la partition spiffs, vide.
- **Retour tout seul après une mise à jour (24 déc.)** : le programme reçu par Wi-Fi est « à l'essai » (`"essai":true` dans `/etat`). Il est gardé au premier appel de `/etat` après 1 min, si la caméra marche et analyse des images. Sinon (plantage, coupure de courant, ou 6 min sans y arriver), la carte redémarre sur l'ancien. Donc après chaque envoi : **lire `/etat` une fois entre 1 et 6 min**. Essayé dans l'émulateur ESP32-S3 d'Espressif, avec le même démarrage que la carte (bon programme, plantage, blocage, caméra absente, redémarrage).
- **Essais sur PC** : visages trouvés 100 % à 26 px (~1,8 m), 91 % à 22 px (~2,1 m), 62 % à 18 px ; aucune fausse alerte sur 14 images et 100 vignettes sans visage. Visages de face seulement, pas de profil.
- **Sur Claudy (22 déc.)** : visage de matt, de face, vu sur 12 images sur 12 à 1 m, 7 sur 7 à 1,5 m, 7 sur 8 à 2 m ; environ 1 image par seconde. 900 images sans visage : aucune fausse alerte.
- **Sur Claudy (22 déc.)** : visage de matt, de face, vu sur 12 images sur 12 à 1 m, 7 sur 7 à 1,5 m, 7 sur 8 à 2 m ; environ 1 image par seconde. 900 images sans visage : aucune fausse alerte.
- **Caméra et cerveau se mettent à jour ensemble** quand `ClaudyVisageMsg` change (taille vérifiée à la réception).
- **Garde-fou** : si la carte plante pendant la 1re minute de détection, elle redémarre sans, pour rester joignable (`/etat` : `visages.bloque`).
- `/reglages?visages=0|1` coupe ou rallume, `/reglages?fov=67` règle l'angle de vue de l'objectif (67 = mesuré le 24 déc. ; ne change que l'angle, pas la distance). Un visage déjà vu reste cru avec une note plus basse au même endroit (`src/visage_seuil.h`, essai `test/test_visage_seuil.cpp`). `/etat`, bloc `visages` : `n`, `angle`, `note`, `images`, `calcul_ms`.

« La base se tourne vers toi » est maintenant **coupé** au départ (bouton 🛞).
