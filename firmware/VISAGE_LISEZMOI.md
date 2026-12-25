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

Claudy a maintenant 30 « tenues » (24 + 6 humains, voir plus bas) pour son visage : Claudy (d'origine), Néon, Dessin animé, Pixel 8 bits, Matrice LED, Écran vert, Terminal ambre, Robot, Losange, Pastel, Bonbon, Glacier, Chat de nuit, Viseur, Éclipse, Arc-en-ciel, Minuit, Fantôme, Mosaïque, Alarme, Grands yeux, Lumignon, Rétro TV et Bulle (aperçu : `apercu_styles_visage.png`). Les yeux et la bouche changent ensemble, et les humeurs et les animations marchent dans tous les styles.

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

## Nouveautés de décembre : un visage qui étonne (messages rev 7)

Aperçus : `apercu_visages_humains.png`, `apercu_voyages.png`, `apercu_icones_texte.png`.

- **6 visages humains réalistes** (styles 24 à 29) : peau, cils, sourcils qui bougent avec l'humeur, iris strié, vraies lèvres. Yeux bleus, verts, marron, noisette, gris, ou qui changent de couleur avec l'humeur. Ce sont des visages inventés, de personne en particulier.
- **Des objets qui passent d'un écran à l'autre** (`commun/voyages.h`) :
  - **Balle** : elle sort d'un œil, rebondit sur l'autre, revient, puis tombe dans la bouche qui l'avale, mâche et fait un petit rot.
  - **Luciole** : elle vole partout, les yeux la suivent, puis la bouche la gobe et brille.
  - **Comète** : elle traverse les deux yeux puis la bouche, et Claudy a des étoiles plein les yeux.
  - **Bisou volant** : la bouche envoie un cœur qui monte et se partage entre les deux yeux.
- **Icônes dans les yeux** : `?`, `!`, **l'heure** (heures dans un œil, minutes dans l'autre, et l'heure dans la bouche si la télécommande l'a donnée) et **musique** (notes, la bouche chante).
- **Message dans la bouche** : le « Message qui défile » de l'appli s'affiche aussi dans la bouche, en grosses perles lumineuses. Console de la bouche : `#texte Bonjour !`.
- **Grand spectacle** : le bouton de l'appli (ancien « Vit sa vie ») enchaîne toutes les humeurs, toutes les animations et change de visage toutes les 2 animations. En l'arrêtant, Claudy reprend son visage habituel. (La démo du démarrage, elle, ne change pas de visage.)
- **Les yeux suivent les gens** (cerveau, radar LD2450) : ils regardent la personne même quand le cou ne la suit pas, avec de petits coups d'œil ailleurs de temps en temps. Quelqu'un arrive après 20 s sans personne : sursaut. Trop près (< 35 cm) : il louche. Personne pendant 5 min : il s'endort, et le suivant le réveille. Réglage dans l'appli, onglet Moteurs, « Les yeux suivent la personne » (+ « sens inversé » s'il regarde du mauvais côté).

À flasher ensemble : les 2 yeux, la bouche (0x0), la télécommande (0x0) et le cerveau (`claudy_test_web_visage_vivant_0x10000.bin` à 0x10000, ce qui garde ses réglages et son Wi-Fi).

## Le Baratineur (style 52)

Un personnage inventé pour Claudy : grosses lunettes dorées à verres prune et ambre, sourcils épais, moustache en guidon qui frétille quand il parle, dent en or, grande bouche de travers et barbe de trois jours. Le cerveau le montre **seulement pendant les répliques de film** (`party.h`, `baratineur()`), puis rend le visage d'avant. Il n'est ni dans la liste de l'appli, ni dans le 🎲, ni dans la party.
