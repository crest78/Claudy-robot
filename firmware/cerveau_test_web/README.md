# Cerveau : page web de test de la PCA9685

Une page web servie par le cerveau (ESP32-S3-DevKitC-1 N16R8) pour tester soi-même les servos, sans recompiler.

## Flasher (une seule fois)

Fichier : `claudy_test_web.bin` (complet, à écrire à l'adresse **0x0**), dans `1_ACTUEL/firmwares/claudy_test_web/`.

**Le plus simple, dans Chrome ou Edge :**
1. Branche le cerveau sur le PC par l'USB-C marqué **UART**.
2. Ouvre https://espressif.github.io/esptool-js/ → **Connect** → choisis le port COM → **Connect**.
3. Flash Address `0x0`, choisis `claudy_test_web.bin` → **Program**. Attends 100 %.
4. Appuie sur **RST** de la carte.

(Ou avec arduino-cli : `compiler_arduino_cli.bat COM13` dans ce dossier.)

## Utiliser

1. Alim 5 V branchée sur la PCA, GND commun avec le cerveau.
2. Sur le PC : Wi-Fi **Claudy-test**, mot de passe **claudy1234**.
3. Ouvre **http://192.168.100.164**.
4. Au démarrage **rien ne bouge** (servos relâchés). Clique **Activer** ou bouge un curseur.
5. Gros bouton rouge **STOP** (ou bouton BOOT de la carte) = tout relâché.

Dans la page :
- 4 cartes (cou, tête, bras droit, bras gauche) : curseur d'angle, ±1/±5, activer/relâcher.
- **Réglages** de chaque servo : voie PCA, sens, zéro (réglage fin), butées (« butée = ici »). **Appliquer** essaie, **Enregistrer** garde dans la carte.
- **Vitesse** en °/s (40 par défaut).
- **Voie libre** : n'importe quelle prise 0-15 en microsecondes (tester un autre servo).
- **Pour Claude** : « Noter la position actuelle », puis **Copier pour Claude** → colle le texte dans la discussion. Il contient tous les réglages trouvés.
- **Wi-Fi de la maison** (optionnel) : pour garder Internet ; ensuite http://claudy.local ou l'adresse de « claudy » dans la liste des appareils de la box (aussi affichée au moniteur série, commande `w`). Si la box refuse, la carte coupe la connexion et Claudy-test reste là.
- **Perdu ?** Tiens le bouton **BOOT** de la carte **5 secondes** : le Wi-Fi maison est oublié, la carte redémarre avec seulement Claudy-test.

Câblage par défaut : I2C SDA GPIO 4 / SCL GPIO 5, PCA 0x40 ; tête voie 0, cou voie 1, bras droit voie 2, bras gauche voie 3 (sens −1).

Le moniteur série (115200) garde les commandes de l'ancien test : `m`, `d`, `x`, `i`, `v 40`, `0 45`.

## Radar LD2450 (15 déc.)

La page affiche aussi le radar du torse : plan vu de dessus, jusqu'à 3 personnes (x, y, distance, angle, vitesse), et une case « le cou suit la personne la plus proche » (STOP la coupe).

Câblage : radar TX (blanc) → GPIO 10, radar RX (rouge) ← GPIO 11, 5 V, GND. Si rien n'arrive, la carte essaie toute seule les broches inversées puis 115200 bauds (toutes les 2,5 s) : la ligne sous le plan dit ce qu'elle reçoit.

**Mise à jour sans perdre les réglages** : écrire seulement `claudy_test_web_radar_0x10000.bin` à l'adresse **0x10000** (pas 0x0). La mémoire (réglages servos + Wi-Fi maison) reste intacte.

## Moteurs depuis l'appli iPhone (15 déc.)

L'appli iPhone de la base roulante (onglet 🦾 Moteurs) parle directement à cette page (`/etat` et `/cmd` répondent avec `Access-Control-Allow-Origin: *`).
Nouvelles commandes :
- `c=stop` : tout s'arrête (démo, preset, suivi), les servos **tiennent** leur position. `c=relacher` (sans `i`) coupe aussi le couple.
- `c=jouer&p=0..7` : joue un preset. Pendant un preset le suivi radar est en pause, puis reprend.
- `c=preset&p=0..7&nom=Timide&poses=cou,tete,brasD,brasG;…` (`x` = ce servo ne bouge pas, 8 poses max) ; `poses=` vide = case effacée.
- Bouger le cou ou la tête à la main coupe le suivi.

Presets d'usine : Oui, Non, Coucou, Curieux, Tout droit. Ils sont enregistrés dans la carte (clé `presets`), à côté des réglages.
Mise à jour sans rien perdre : `claudy_test_web_moteurs_0x10000.bin` à l'adresse **0x10000**.

### Cou puis base (15 déc.)

Option du suivi (`c=suivi&...&b=1`, `binv=1` = sens de la base inversé), coupée par défaut : si la personne est à plus de 50° sur le côté, le cerveau envoie à la base un ordre ESP-NOW « tourner sur place » (`ClaudyRouesMsg`, ordre `ROUES_TOURNER`, 60 mm/s ≈ 34 °/s, 90° max) et le cou revient au centre. Pendant la rotation le radar est ignoré. STOP, relâcher, BOOT, un preset ou la fin du suivi envoient `ROUES_STOP`. Bin : `claudy_test_web_base_suit_0x10000.bin` (0x10000).

### Un seul Wi-Fi « Claudy robot » (15 déc.)

**Depuis le 24 déc. 2026** : le cerveau démarre toujours sur « Claudy robot » (celui de la base si elle est là, sinon le sien). Après 1 minute, il rejoint la box enregistrée si elle est bien captée (−76 dBm ou mieux) et si personne ne se sert de l'appli depuis 1 minute. Il quitte une box coupée ou trop faible (sous −82 dBm) au bout d'environ 30 s, sans redémarrer. Essai sans couper la box : `/cmd?c=sansbox&s=60`. Ce qui suit décrit le reste du fonctionnement ; en cas de différence, ce paragraphe compte.

Au démarrage le cerveau essaie d'abord le Wi-Fi **« Claudy robot »** (mot de passe claudy1234) créé par la base roulante, à l'adresse fixe **http://192.168.100.164** (pas de Wi-Fi Claudy-test dans ce cas). Sinon la box enregistrée, sinon son Wi-Fi de secours « Claudy-test » (192.168.100.164) ; dans ce dernier cas il regarde toutes les 30 s si « Claudy robot » est apparu et redémarre pour s'y mettre (seulement si aucun servo n'est tenu). Bin : `claudy_test_web_wifi_robot_0x10000.bin` (0x10000).

**Claudy sans sa base** : si « Claudy robot » de la base n'est pas là (ni la box), le cerveau crée lui-même le Wi-Fi **« Claudy robot »** (claudy1234) et sert l'appli iPhone sur **http://192.168.100.164** (la même V2 que sur la base, décrite dans le README de `base_roulante` ; le cerveau envoie lui-même les visages en ESP-NOW). L'ancienne page de test **/test** est retirée depuis la V2. L'appli est une copie (`appli/telecommande.html` → `appli.h` par `appli/generer_appli.py`) de celle de robot-claudy-deplacement, rangée compressée (gzip) : 41 Ko au lieu de 125.

**Serveur web plus vif** (`firmware/commun/claudy_serveur.h`) : le `WebServer` du cœur 2.0.17 ne sert qu'une liaison à la fois et attend jusqu'à 5 s qu'une liaison muette parle. `ClaudyServeur` la met de côté si quelqu'un d'autre attend, et la sert dès qu'elle parle (la fermer perdait sa demande). Essai sur PC avec le vrai code du cœur : `test/test_serveur_vif.cpp` (4,95 s avant, 0,1 s après).

**La base a la priorité** : si le cerveau a démarré avant elle (sur son Wi-Fi de secours ou sur la box), il cherche toutes les 30 s le Wi-Fi « Claudy robot » de la base et la rejoint sans redémarrer (servos tenus). L'appli ouverte sur l'iPhone se recharge alors toute seule en version complète.

Compiler avec `compiler_arduino_cli.bat` : il recopie `claudy_envoi.h` et `claudy_messages.h` de `firmware/commun` dans `src/commun`.

## LED « full upgrade » (24 déc.) — pas encore essayé sur Claudy

Effet **✨ Vivant** : le cerveau envoie à l'ESP du corps ce qui se passe (`ClaudyAmbianceMsg`, 0xD4) et tout le corps vit avec :
voix (elle part du milieu du torse et descend dans le socle), bruitages, arrivée et distance de la personne, jeux tactiles, 😈, party.
16 ambiances fondues, aux couleurs du visage choisi. Effets fixes en plus dans l'appli : flammes, océan, aurore, comètes, étoiles, cœur.
- L'auréole reste **immobile pendant un son** (grésillement dans l'ampli) : une image fixe à sa couleur. `/led?son=1` pour la laisser bouger, à l'essai.
- Limites de courant inchangées : 1 A torse + socle, 0,5 A auréole, luminosité 60 % maxi. La voix pousse la luminosité réglée de 60 % au plus.
- Contrôle : `/etat` du corps, `led.dessin_us` (calcul d'une image) et `led.ambiance` (le cerveau est entendu). Essai sur PC : `test/test_lumieres.cpp`.
- Un corps ou un cerveau d'avant reste compatible : il ignore simplement les nouveautés.

## Pièces du 19 déc. (son, micros, LED par zone, MPU6050) — pas encore testé

`pieces.h` : 2 MAX98357A (BCLK 15, LRC 16, DIN 17), micros INMP441 (12/13/14), ruban WS2812B sur GPIO 18 (auréole 17, torse 50, socle 14 + 14, 2 A maxi), MPU6050 en 0x68 sur le bus de la PCA (4/5). Tout se pilote dans l'appli, onglet 🧩 Pièces (`/pieces`, `/son`, `/micro`, `/led`, `/mpu`). Une pièce absente ne gêne rien. Bin : `claudy_test_web_pieces_0x10000.bin` à **0x10000**. Câblage et test pas à pas : `docs/pieces_19dec.md`.

## Suivi précis : pistes radar + caméra (22 déc.)

Mesure sur le vrai Claudy : pièce vide, chaise et veste devant = 0 cible en 60 s, donc le radar est sain. L'effet « aléatoire » venait du calcul : le cou attendait 0,6 s, faisait un pas, et visait une position lissée en retard.

`src/pisteur.h` (sans Arduino) : une piste lissée par personne, une seule regardée, le cou suit en continu, angle vu de l'axe du cou (radar 58 mm devant), portée 2,5 m (`/cmd?c=portee&mm=2500`), zone morte 4°, geste du cou progressif jusqu’à 130 °/s (`/cmd?c=vif&v=130`). Une personne immobile reste 4 s sans mesure ; un point figé 20 s (meuble) est ignoré. Si quelqu'un bouge, un point figé depuis 2,5 s ou à moins de 45 cm passe après lui. `/etat` → `radar.personne` = `{a, d, visage}`. L'écart d'angle entre le radar et la tête (mesuré : 9 à 18°) est appris quand un visage est vu, et gardé dans la carte (`radar.camera.decalage`). Sens, mesurés sur Claudy le 24 déc. : le radar et la caméra (réglée `miroir` = true, `vflip` = false) comptent + vers la droite de Claudy, le cou compte + vers sa gauche. Il faut donc `c=suivi&inv=1` et `c=camera&sens=-1` (`&dec=10` pour l’écart). Changer le miroir de la caméra oblige à changer `sens`.

Radar qui saute (mesuré le 24 déc.) : quand quelqu'un passe tout près, le radar le perd et donne à la place un point fixe, à 1,3 m, figé au millimètre. Tout nouveau point, aussi juste après un démarrage, doit donc bouger 2,5 s, ou se déplacer de 40 cm, avant d'être regardé (un visage vu suffit aussi). Seule exception : un point qui naît à moins de 70 cm de la personne suivie, c'est encore elle. En attendant, le cou reste tourné vers la dernière position. Après 1 min sans personne, il revient au centre une fois, doucement (20 °/s) ; une position donnée par un preset n'est pas touchée. Si la caméra voit deux fois de suite un visage à plus de 24° du point radar, ou à une distance très différente (1,6 fois), ce point est autre chose : il est ignoré tant qu'il ne s'est pas déplacé de 70 cm. L'écart radar/tête (`decalage`, `/cmd?c=camera&dec=10`) n'est plus appris tout seul : le 24 déc. il valait de -7° à 20° selon la place dans la chambre. La caméra corrige seulement la personne qu'elle voit, et sa correction reste tant que cette personne reste à moins de 50 cm de là. Tout près (moins de 45 cm) et sans visage, une main ou un enfant fait sauter le point d'un côté à l'autre : le cou attend que ce point tienne 2 s à la même place (à 8° près) avant d'y aller ; les yeux, eux, suivent toujours.

Test sur PC : `g++ -std=c++17 -O2 -o /tmp/tp test/test_pisteur.cpp && /tmp/tp test/mesure_2026-12-22.csv test/mesure_2026-12-24.csv` (rejoue les deux mesures réelles).

Quand la caméra voit un visage, elle fixe la direction (le radar se balade de ±10° à 1 m) ; le radar reprend la main si la personne marche vraiment (plus de 0,35 m/s et 20 cm) ou après 3 s sans visage.

## Suivi allumé à chaque démarrage, cou et tête (24 déc.)

Demande de matt : le suivi s'allume tout seul à la fin du démarrage. Il s'arrête avec le bouton « Claudy suit la personne » de l'appli (`c=suivi&on=0`), STOP, « Tout droit », « Relâcher », un réglage des moteurs, ou si le cou ou la tête sont bougés à la main ; il revient avec le bouton ou au prochain démarrage. Pendant une démo, un preset, une party, un réglage ou un jeu il se met en pause (`suiviLibre()`).

**La tête** (`SuiviTete` dans `src/pisteur.h`) est lourde et peine à revenir vers l'avant, donc elle n'est qu'un appoint : les yeux font déjà le haut et le bas. Elle ne bouge que si la caméra voit 2 fois de suite un visage à plus de 6° du milieu de l'image, 10° au plus vers le haut et 7° vers le bas, 12 °/s, un geste toutes les 6 s au plus, et se remet droite après 8 s sans visage. « Tête chercheuse » : si le radar sent quelqu'un à plus de 70 cm mais que la caméra ne voit aucun visage depuis 4 s, elle se lève une fois à 10° pour le chercher ; rien trouvé en 8 s, elle redescend et n'essaie plus avant 2 min.

Calcul pour une personne de 1,80 m debout (caméra à 28 cm du bas de Claudy, angle de vue vertical ±26°) : sur un tabouret de 50 cm, son visage est visible à partir de 2,1 m tête droite et de 1,4 m tête levée ; sur une table de 75 cm, à partir de 1,6 m et de 1,1 m. Au-delà de 2,5 m le visage est trop petit.

 `c=tete&on=0` la garde droite (gardé dans la carte). `c=tete&sens=-1` si elle part du mauvais côté ; contrôle : `radar.haut` de `/etat` (hauteur du visage dans l'image) doit se rapprocher de 0 après un geste.

Le cou se relâche après 2 min sans mouvement, même avec quelqu'un devant (30 s sinon), et repart dès que la personne bouge.

Test sur PC : `test/test_suivi_auto.cpp` (commandes en tête du fichier).

## Le visage suit la voix (22 déc.)

`mimiques.h` : pendant une phrase (ou quand le PC parle, `/bruit/pcm`), le cerveau envoie le volume de la voix à la bouche 25 fois par seconde (`ClaudyParoleMsg`, prévu depuis le début mais jamais envoyé). Pour une phrase lancée depuis l'appli, les yeux prennent aussi l'humeur de la phrase et jouent une ou deux animations (table `TABLE`, une ligne par phrase), puis Claudy reprend son humeur d'avant. La caméra choisit elle-même l'humeur de ses réactions : le cerveau ne fait alors que les lèvres. Une animation qui démarre pendant une phrase ne coupe plus la phrase. Contrôle : `/bruit` → `visage` (`paroles` = messages envoyés à la bouche, `humeur`/`anim` = ce que dit l'œil gauche).

Rien à mettre à jour dans les yeux ni dans la bouche. Nouvelle phrase = une ligne de plus dans la table (sans ligne, seules les lèvres bougent).

## Régler les moteurs depuis l'appli (23 déc.)

`reglage.h`, onglet 🦾 Moteurs → « Régler les moteurs » : deux flèches poussent le moteur (au-delà des butées enregistrées si besoin), puis « Butée ici » ou « Droit ici » enregistrent aussitôt dans la carte.
- `c=pousser&i=0..3&d=±deg` : avance de 6° au plus (doigt levé = arrêt). Sans appui pendant 15 s, retour dans les butées. La caméra ne bouge plus les bras pendant 30 s.
- `c=butee&i=&cote=-1|1` : butée = position actuelle moins 2° de marge. `c=droit&i=` : la position actuelle devient 0°, les butées restent au même endroit en vrai. `c=essai&i=` : une butée, l'autre, puis 0. `c=vitesse&v=&garde=1` : vitesse gardée.
- `/etat` donne `course` (ce que le servo peut vraiment faire, ±20° au plus pour la tête) et `reglage` (moteur poussé, -1 = aucun).
- 🎲 **Aléatoire** (`aleatoire.h`, onglet Visage) : `/alea?anims=1|0` et `/alea?styles=1|0`, indépendants. Tout passe une fois dans le désordre, sans bruit, jusqu'à l'arrêt, en suivant 😇/😈.
- 🎮 **Jeux à toucher** (`jeux_tactiles.h`, onglet Visage) : `/jeu?n=1` souris, `2` suite de couleurs, `3` ballons, `255` menu, `0` arrêter. Sans téléphone : un doigt posé sur chaque œil 1,2 s (2 s pour quitter). Cou, tête et bras bloqués pendant le jeu et 4 s après. Règles et dessins : `commun/jeux_regles.h`, `commun/jeux_dessin.h` ; essai et aperçu sur PC : `jeux_test/`.
- Les gestes d'usine (démo, party, presets non modifiés) grandissent avec les butées, 2 fois au plus (`ample()`).
- Essai sur PC : `test/test_reglage.cpp`.

## Ma 5G : Internet par l'iPhone, loin de la box (24 déc. 2026)

Appli → Réglages → « 📶 Ma 5G » (`tel5g.h`, `src/relais.h`). Seul le cerveau entre sur le partage de connexion ;
« Claudy robot » reste allumé, et la caméra passe par le cerveau (port 8443) pour joindre Gemini.
L'iPhone qui partage ouvre `http://172.20.10.13` ; un autre appareil reste sur « Claudy robot », `http://192.168.100.164`.
Tout seul (`/tel?seul=1|0`, oui d'origine) ou par le bouton. Ordre : la box, l'iPhone enregistré, sinon « Claudy robot ».
Avec la base roulante (27 déc.) : le cerveau l'appelle en partant (ESP-NOW `ClaudySuivreMsg`, `claudy_box.h`), elle redémarre
et entre sur son « Claudy robot » en `192.168.100.121` ; l'appli la conduit par le cerveau (port 8082). Le STOP part aussi par
la radio. La 5G finie, elle refait son Wi-Fi.
Il ne bouge pas si quelqu'un joue ou se sert de l'appli. La box revenue le fait rentrer. « Revenir » loin de la box = pause jusqu'au prochain allumage.
Le bouton (`/tel?go=1`) force : il quitte même la box, qui ne le reprend que si l'iPhone n'est pas trouvé en 3 min, si le partage est coupé, sur `/tel?go=0` ou au rallumage.
Limite de l'iPhone : partage activé ne veut pas dire visible. Il s'annonce sur l'écran Partage de connexion, ou environ 90 s après l'avoir rallumé.
Essais sur PC : `test/test_relais.cpp`, `test/test_5g_auto.cpp`.

## Mode mise à jour (25 déc. 2026)

`mode_maj.h`, `commun/claudy_pause.h`. Pendant qu'une carte se met à jour, Claudy ne suit plus personne, ne bouge plus, ne parle plus, et les écrans disent « MISE À JOUR ».
- Il démarre seul avec `/maj/reveil?carte=…`, ou quand une carte à jour annonce qu'elle reçoit. Pour une série : `/maj/mode?on=1&s=300` avant (600 s au plus), `/maj/mode?on=0` après. `/maj/mode` seul = l'état.
- En pause, les adresses qui feraient bouger ou parler Claudy répondent 409 ; `/cmd` n'accepte que `stop` et `relacher`. `/etat` dit `party:true`, donc la caméra se tait sans avoir été modifiée.
- Il finit toujours seul : 15 s après la fin ou un échec, 40 s après la dernière nouvelle d'une carte, 2 min après un réveil sans envoi. Un écran qui n'entend plus le cerveau reprend au bout de 10 s. Bouton « Réveiller Claudy » dans l'appli.
- **Envoi coupé** : le serveur web du cœur ESP32 2.0.17 attend l'octet suivant sans limite. `claudy_maj.h` a donc une tâche à part : 30 s sans rien recevoir = « RATÉ », puis redémarrage sur l'ancien programme. Une carte réveillée sans envoi repart après 3 min (10 avant).
- `GET /maj` donne la mémoire interne libre (`memoire`) et son plus gros morceau (`bloc`). La bouche, qui perdait le Wi-Fi pendant l'envoi, rend d'abord son image et ses tâches (environ 130 Ko), et garde la trace de son dernier envoi (`dernier` : mémoire et signal au plus bas, coupures, raison, moment). Cette trace survit à un redémarrage, pas à une coupure de courant : la lire en réveillant la bouche à nouveau.
- Une carte n'a cette sécurité qu'après avoir reçu ce programme. La base roulante (autre dépôt) ne l'a pas encore.
- Essais sur PC : `test/test_pause.cpp`, `test/test_envoi_coupe.cpp` (le vrai code du serveur web, avec un PC qui disparaît).

## Écolage : Claudy apprend la pièce (31 déc.)

Appli → Réglages → 🎓 Écolage. Posé sans bouger dans une pièce, il compte où (carrés de 25 cm, 3 m devant) et quand (jour, heure) les gens passent, et retient les meubles : un point du radar figé 10 min en tout et 4 fois plus longtemps que vivant. Un meuble appris est caché au suivi quand il est figé depuis 5 s. Calcul sans Arduino dans `src/ecolage.h` (essai `test/test_ecolage.cpp`), heure, mémoire et page dans `ecole.h`.

- `/ecolage` lit, `?on=1|0` apprend ou s'arrête (ce qu'il sait sert toujours), `?neuf=1` oublie tout, `?bouge=1` : il a changé de place, le plan ne sert plus (envoyé par l'appli quand on conduit, et par le cerveau quand la base tourne).
- `&q=` donne l'heure de l'iPhone (minutes depuis dimanche 0 h) : sans elle et sans box, les passages comptent sur le plan mais pas par heure.
- Gardé dans la carte 4 fois par heure au plus : une coupure de courant peut perdre 15 min.
- Si on porte Claudy ailleurs à la main, il ne le sait pas : appuyer sur « Nouvel endroit ».
- Limites : portée du suivi (2,5 m), trois points au plus à la fois. Aucune photo, aucun nom.
