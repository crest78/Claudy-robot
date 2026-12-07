# Claudy : flasher le visage (2 yeux + bouche)

Les 3 cartes se flashent à l'adresse **0x0** avec https://espressif.github.io/esptool-js/ (Chrome ou Edge).

| Carte | Fichier | Montage dans la tête |
|---|---|---|
| Œil **gauche** de Claudy (à **droite** quand on le regarde) | `claudy_oeil_gauche.bin` | tête v1.12 (vissé par l'avant) |
| Œil **droit** de Claudy (à **gauche** quand on le regarde) | `claudy_oeil_droit.bin` | tête v1.12 (vissé par l'avant) |
| Bouche (écran 1,9") | `claudy_bouche.bin` | à l'horizontale, USB-C à droite vu de face |
| Télécommande M5StickC Plus2 (facultatif) | `claudy_telecommande.bin` (dans `telecommande/binaires/`) | nouveau mode VISAGES |

Les yeux tournent leur image d'un quart de tour pour la tête v1.12. Si un œil est encore de travers : console à 115200, touche **`O`** (un quart de tour à chaque appui, gardé en mémoire). Ensuite, Claudy bien droit, touche **`C`** sur chaque œil pour refaire le zéro de l'inclinaison.

**Les 3 cartes doivent être flashées avec ces fichiers-ci** : ils parlent la même version des messages (au démarrage, chaque carte écrit `messages rev 4` dans la console à 115200).

## Comment ils se synchronisent

- L'**œil gauche est le chef** : 20 fois par seconde, il envoie par ESP-NOW son humeur, son regard, ses clignements, l'animation en cours et l'inclinaison de la tête.
- L'œil droit et la bouche suivent : même humeur et mêmes animations au même moment. La bouche glisse un peu du côté où Claudy regarde, et elle penche avec la tête.
- Si on tapote l'œil droit ou la bouche, l'œil gauche réagit, et donc tout le visage.
- Sans l'œil gauche (éteint ou pas encore flashé), l'œil droit et la bouche vivent chacun leur vie : ce n'est pas une panne.

## Changer de visage (24 styles)

Claudy a maintenant 24 « tenues » pour son visage : Claudy (d'origine), Néon, Dessin animé, Pixel 8 bits, Matrice LED, Écran vert, Terminal ambre, Robot, Losange, Pastel, Bonbon, Glacier, Chat de nuit, Viseur, Éclipse, Arc-en-ciel, Minuit, Fantôme, Mosaïque, Alarme, Grands yeux, Lumignon, Rétro TV et Bulle (aperçu : `apercu_styles_visage.png`). Les yeux et la bouche changent ensemble, et les humeurs et les animations marchent dans tous les styles.

- **Glisser le doigt d'un bout à l'autre de la bouche** : style suivant (dans l'autre sens : précédent).
- **Télécommande**, mode **VISAGES** : A = suivant, A long = précédent.
- Console à 115200 (œil gauche ou bouche) : `w` suivant, `W` précédent, `v5` pour le style n° 5, `?` pour la liste.

Le style choisi est gardé en mémoire : Claudy le reprend au prochain allumage.

## Vérifier en 1 minute

1. Allumer les 3 cartes ensemble.
2. Attendre une animation spontanée (15 à 45 s) : les yeux et la bouche doivent la jouer en même temps.
3. Tapoter la bouche : tout le visage réagit (rire, hoquet, clin d'œil...). Un appui long de 1,5 s sur la bouche : bisou et yeux en cœur.
4. Pencher la tête : les pupilles roulent vers le bas et la bouche penche.

Si la bouche ne suit pas les yeux : reflasher les 3 cartes avec ces fichiers (même `messages rev`).

Les fichiers sont dans `yeux/binaires/` et `bouche/binaires/`.
