# Bruitages de Claudy

87 sons **100 % originaux** (cris, rires, bêtises, et un son par animation des yeux),
fabriqués de toutes pièces par `fabriquer_sons.py` (synthèse : aucune voix ni aucun
échantillon de quelqu'un d'autre, donc libres de droits).

- `claudy_sons.pak` : tous les sons en un paquet (voir plus bas : PCM sans compression depuis le 22 déc.).
- Envoi par Wi-Fi : `envoyer_sons.bat` (ou `curl -F paquet=@claudy_sons.pak http://claudy.local/bruit/paquet`).
  Le paquet reste dans la carte quand on met à jour le firmware.
- Refaire les sons : `python fabriquer_sons.py` (numpy, scipy) → `fichiers/*.ima`, `apercu/*.wav` (pour écouter sur le PC) et le paquet.

Les sons des animations sont calés sur le timing des yeux (`yeux/src/animations.h`,
`commun/voyages.h`) : « atchoum » à 1,5 s quand les yeux se ferment, « gloups » à 4,3 s
quand la bouche avale la balle, le résultat du jackpot (calculé avec la même graine que
les yeux), le morse bipé en même temps que les clignements…

Dans l'appli : onglet **🤪 Bruits**. Adresses du cerveau : voir `bruitages.h`.

## Phrases dites par une vraie voix (21 déc.)

`fabriquer_voix.py` (Python 3 seul) demande 20 courtes phrases à la voix « Leda » de Google
(Gemini TTS, offre gratuite), sans accent, et les ajoute aux bruitages sous les noms `v_…`
(v_coucou, v_peur, v_rire, v_chatouille…). Résultat : `claudy_sons_voix.pak`, envoyé au
cerveau avec `--envoyer claudy.local`. La clé Google se met dans `cle_gemini.txt` (jamais
versionné). La caméra les utilise dans ses réactions ; si le cerveau ne les a pas, elle joue
le bruitage le plus proche.

## La voix de Claudy : Fenrir, sans compression (22 déc.)

Matt trouvait la voix trop robotique. Les 20 phrases sont refaites avec la voix « Fenrir » (un garçon
narquois) et rangées en PCM 16 bits 24 kHz, sans compression, dans la flash du cerveau au-delà de 4 Mo
(carte N16R8, table des partitions inchangée). Le cerveau les joue avant les phrases compressées
ci-dessus, qui ne servent plus que de secours.

- `claudy_voix.pcmpak` : les 20 phrases seules. **Ne plus l'envoyer** : c'est `claudy_voix_trash.pcmpak`
  (ci-dessous) qui va dans la carte. Un envoi remplace tout.
- `fabriquer_phrases.py [--envoyer adresse]` : refait les phrases (numpy + clé Google), nettoie le son
  (coupe-bas 350 Hz, car le petit haut-parleur déforme en dessous) et relit la carte après l'envoi.
- Contrôle : `GET /bruit/voix/somme?n=<taille du paquet>` donne la somme de ce qui est en flash.
- L'auréole se fige pendant qu'il parle : son rafraîchissement toutes les 25 ms s'entendait
  (`/led?son=1` remet l'ancien comportement jusqu'au redémarrage).

## Mode 😈 trash (22 déc.)

Dans l'appli : onglet 🤪 Bruits → 😇 Normal / 😈 Trash (`/bruit?mode=0|1`). Toujours 😇 au démarrage, rien n'est
enregistré. En 😈, chaque phrase `v_xxx` (caméra, gyroscope, appli) devient sa réplique `t_xxx`.
`v_triste` reste douce. En 😇, une réplique `t_xxx` ne sort jamais, même demandée par son nom.
Si le PC de matt est en train de faire parler Claudy (`POST /bruit/pcm`), les répliques ne lui coupent pas la parole.

- `repliques_trash/` : les 20 répliques (textes dans `repliques.json`, voix Supertonic choisie par matt, 16 kHz).
  Aucune ne vise une origine, une religion, un sexe ou une orientation : garder cette règle pour les suivantes.
- `claudy_voix_trash.pcmpak` : LE paquet à envoyer (20 phrases 😇 + 53 répliques 😈) :
  `python assembler_paquet.py --envoyer claudy.local` le refait, l'envoie et relit la carte.

## Bruitages sans compression, cris dans la voix de Claudy (22 déc.)

Matt trouvait les bruitages trop robotiques. Ils sont refaits comme la voix :

- `fabriquer_cris.py` (Python 3, clé Google) fait dire 36 cris et onomatopées à **Fenrir** (hihi, atchoum, ouille,
  gloups, ronflement, bâillement…) dans `voix_cris/`. `fabriquer_sons.py` les nettoie et les cale sur les animations
  (le moment le plus fort de « atchoum » tombe quand les yeux se ferment). S'il manque un cri, l'ancienne petite voix
  synthétique le remplace.
- Les autres bruits sont plus doux (plus d'ondes carrées, prout et rot faits de vraies « vibrations » irrégulières),
  avec un soupçon de pièce, coupe-bas 350 Hz et coupe-haut 7,6 kHz comme la voix.
- **PCM 16 bits sans compression**, 16 kHz, silences sautés : `claudy_sons.pak` (~5 Mo) va dans la flash de **10 à 16 Mo**
  (zone « bruits »). Les phrases (`.pcmpak`) gardent 4 à 10 Mo, donc 6 Mo (le paquet trash en prend 5,6).
  L'ancien paquet compressé reste dans la partition « spiffs » et sert de secours tant que la zone est vide.
- Envoi : `curl -F paquet=@claudy_sons.pak http://claudy.local/bruit/paquet` (n'écrase PAS les phrases).
  Contrôle : `GET /bruit/paquet/somme?n=<taille>` = la somme affichée par `fabriquer_sons.py`. `GET /bruit` → `"pcm":true`.

## Répliques « Au boulot » (22 déc.)

12 répliques 😈 sans version 😇 (`repliques_trash/boulot.json` : nom, icône, texte). L'appli ne montre leurs boutons
qu'en 😈, et le cerveau ne les joue jamais en 😇. Pour faire de la place, les 20 phrases Fenrir sont passées de 48 à
24 kHz, le taux d'origine de la voix Google : l'écart mesuré est de -77 dB au pire, donc inaudible.
Zone des phrases : 6 291 456 octets, 96 phrases au plus (programme du 23 déc. ; 64 avant, et il refuse alors un paquet plus long). Un paquet trop gros est refusé avant tout effacement.

## Moins de répétitions et mode 🎉 party (23 déc.)

- **Variantes** : `t_coucou2`, `v_coucou2`… sont d'autres façons de dire `t_coucou`, `v_coucou`. Le cerveau tire au
  hasard dans le tiers dit il y a le plus longtemps, jamais deux fois la même à la suite.
- **Quand la caméra voit passer quelqu'un** (coucou, revoila, vu, peur), il pioche dans 36 répliques en 😈 (« Au boulot »
  compris) et 18 en 😇, et prend un visage, une humeur et une animation au hasard. Son visage habituel revient après 9 s.
- **Moins de redites (25 déc.)** : une phrase précise de la caméra (sursaut, sourire, « hein ? », au revoir...) n'a qu'une à trois
  variantes. Si elles ont toutes été dites depuis moins de 10 minutes, il dit autre chose à la place. À un passage, ou à la place d'une
  redite, il sort aussi un extrait de film court : une fois sur deux en 😈, sur trois en 😇, et là seulement la liste `FILM_SAGE` de
  `bruitages.h`. Les boutons de l'appli jouent toujours leur phrase. Essai sur PC : `test/test_repetitions.cpp`.
- **😇 = pour les enfants** : `repliques_normales/`. Aucune réplique 😈 ne peut sortir en 😇, party comprise, et repasser
  en 😇 coupe celle en cours. Une seule voix par mode : **Fenrir en 😇**, n° 3 en 😈.
  Les 11 phrases 😇 en plus (textes et tons dans `variantes.json`) sont en Fenrir aussi : `fabriquer_variantes.py`, qui rend
  plus graves les prises trop aiguës et raccourcit les longs silences (24 déc.).
- **En ajouter** : une ligne dans `variantes.json`, `fabriquer_repliques.py` (😈, hors ligne) ou `fabriquer_variantes.py` (😇, clé
  Google), puis `assembler_paquet.py`. Rien à changer dans le programme. Le paquet est PLEIN (84 phrases) : pour gagner
  de la place, les 20 premières sont passées de 24 à 19,2 kHz (écart mesuré : -26,7 dB au pire) ; les autres sont en 16 kHz.
- **Party** (`party.h`, bouton 🎉 de l'onglet Bruits, `/party?on=1|0`) : toutes les animations sauf le dodo et tous les
  visages, dans un ordre tiré au hasard, avec bruitages (même coupés dans l'appli), répliques du mode en cours, LED, bras, cou et tête. Environ
  6 minutes, puis tout revient comme avant. Les roues ne bougent jamais. Arrêt : le même bouton, STOP, ou BOOT.
- **Un seul interrupteur 😇/😈** (`/bruit?mode=0|1`, `changerMode()` dans `party.h`) : en 😈, tête de vampire, visages et
  animations insolents, répliques 😈, rots et prouts. En 😇, le visage de matt revient, et aucun visage ni animation
  méchants (listes `*_PAS_GENTILS` / `*_PAS_GENTILLES`).
- **Grand spectacle** (onglet Visage, `/party?on=1&boucle=1`, `/demo`) : la party en boucle, jusqu'à l'arrêt ou 5 tours.
- **Essai sur PC** : `test/test_party.cpp` (commande en haut du fichier).
- **Ordre d'installation** : le programme d'abord, le paquet de voix ensuite.


## 23 déc. : cris plus graves

Certains cris de Gemini sonnaient comme une voix de femme (coucou, youpi, wouhou, aïe, bâillement).
`abaisser_cris.py` (besoin de `pip install pyworld`) baisse la note des cris dont la médiane dépasse
200 Hz (vers 170 Hz, 10 demi-tons au plus), sans changer le timbre ni la durée. Les originaux restent
dans `voix_cris/originaux/`. À relancer après chaque nouvelle série de cris, avant `fabriquer_sons.py`.

## Répliques de film (25 déc.)

Des extraits en MP3 mono (24 kHz, ~29 kbit/s) dans la partition « spiffs » (1 441 792 octets), qui ne contenait plus que
l'ancien paquet de bruitages de secours. Les phrases (4 à 10 Mo) et les bruitages (10 à 16 Mo) ne bougent pas.

- **Le paquet n'est pas dans ce dépôt** : les extraits appartiennent au film. Il est dans les fichiers du projet, pour l'usage privé de matt.
- `assembler_film.py <dossier> <sortie.crp> [--adresse claudy.local]` : le fabrique, l'envoie (`POST /bruit/repliques`) et relit la carte.
- `liste.json` donne à chaque extrait un texte (le bouton de l'appli) et un niveau : 0 sage, 1 seulement en 😈, 2 seulement
  en 😈 et jamais tiré au hasard. En 😇 le cerveau refuse les niveaux 1 et 2, même demandés par leur nom.
- La party en glisse une (5 s au plus) à la place d'une réplique sur trois.
- **Party du film** (bouton « 🎉 Party » au-dessus des répliques, `/party?on=1&film=1`) : tous les extraits permis par le mode, une fois chacun, dans le désordre
  (44 en 😇, environ 4 minutes ; 118 en 😈, environ 9 minutes), avec la tête du Baratineur, les LED, les bras, le cou et la tête.
- Décodeur : `src/minimp3.h` (CC0). Essai sur PC : `test/test_repliques.cpp`.
