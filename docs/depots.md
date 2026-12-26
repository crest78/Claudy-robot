# Claudy-robot, dalle-led- et robot-claudy-deplacement : comment les dépôts restent d'accord

**Claudy-robot est le projet principal.** Le panneau LED a son propre dépôt,
[crest78/dalle-led-](https://github.com/crest78/dalle-led-), mais Claudy-robot sait toujours **quelle version
exacte** du panneau va avec le robot.

## Règles de rangement

- **GitHub fait foi.** Les copies dans les fichiers du projet Claude et dans le dossier `robot claudy` du PC
  servent à télécharger, imprimer et flasher : on n'y modifie rien. Un changement passe toujours par GitHub.
- **`main` est la branche principale** des deux dépôts. On ne pousse jamais directement dessus : une branche
  et une PR par changement, puis fusion.
- **Une branche fusionnée se supprime** (GitHub propose *Restore* si on s'est trompé). On ne garde que les
  branches qui ont du travail pas encore fusionné.
- **Qui prévient qui** :
  - fichier commun changé ici → PR dans dalle-led- qui le recopie (`outils/verifier_commun.sh --copier`) ;
  - PR fusionnée dans dalle-led- → PR ici qui avance le sous-module `panneau/`.
- **Étiquettes « ça marche »** : `ok-AAAA-MM-JJ` posée dans les deux dépôts quand robot + panneau tournent
  bien ensemble sur la table.

## Le déplacement aussi

[crest78/robot-claudy-deplacement](https://github.com/crest78/robot-claudy-deplacement) (base roulante, SKR,
Marlin, ESP32 de la base) est le sous-module `deplacement/`, avec exactement les mêmes règles que `panneau/` :
on modifie dans robot-claudy-deplacement (branche + PR), puis on avance le pointeur ici :

```
cd deplacement && git pull origin main && cd ..
git add deplacement && git commit -m "Déplacement : version du JJ/MM"
```

Sa copie de `firmware/commun/` (avec `claudy_roues.h`) se vérifie avec `outils/verifier_commun.sh`, comme
celle du panneau.

## La voix aussi

[crest78/claudy-voix](https://github.com/crest78/claudy-voix) (le cerveau qui parle avec Gemini Live ou Grok)
est le sous-module `voix/`, avec les mêmes règles : on modifie dans claudy-voix (branche + PR), puis on avance
le pointeur ici :

```
cd voix && git pull origin main && cd ..
git add voix && git commit -m "Voix : version du JJ/MM"
```

Sa copie de `firmware/commun/` se vérifie avec `outils/verifier_commun.sh` (et se met à jour de son côté avec
`outils/synchro_commun.sh` de claudy-voix).

## Le panneau est un sous-module

Le dossier `panneau/` de Claudy-robot est un *sous-module* git : c'est dalle-led-, figé sur une version précise.

- Pour tout récupérer d'un coup : `git clone --recurse-submodules https://github.com/crest78/Claudy-robot`
  (déjà cloné : `git submodule update --init`). GitHub Desktop le fait tout seul.
- Quand le panneau change dans dalle-led-, Claudy-robot ne bouge pas tant qu'on n'a pas **avancé le pointeur** :
  ```
  cd panneau && git pull origin main && cd ..
  git add panneau && git commit -m "Panneau : version du JJ/MM"
  ```
  Ce commit dans Claudy-robot dit « le robot utilise maintenant cette version du panneau ».

## Les messages ESP-NOW communs

`firmware/commun/claudy_messages.h` et `claudy_envoi.h` : **la référence est ici**, dalle-led- en a une copie identique.

1. On les modifie ici et on augmente `CLAUDY_MESSAGES_REVISION`.
2. `outils/verifier_commun.sh --copier` recopie dans `panneau/` ; on commite ça dans dalle-led-, puis on avance
   le pointeur du sous-module ici.
3. Chaque carte affiche `messages rev N` au démarrage : si deux cartes n'ont pas le même N, il faut les reflasher.

`outils/verifier_commun.sh` (sans argument) dit juste si les deux copies sont identiques.

**Troisième copie : la version WLED du panneau.** [crest78/wledhub75](https://github.com/crest78/wledhub75)
(WLED 16 sur les mêmes dalles, à flasher *à la place* du firmware maison) a une copie de `claudy_messages.h`
dans `usermods/claudy_humeur/`. Elle ne lit que les formats 0xC1 (humeur), 0xC4 (heure) et 0xC7 (panneau) :
si l'un d'eux change, la recopier là aussi. Ce dépôt n'est pas un sous-module : il ne touche pas au robot.

## Revenir en arrière si erreur

Tout passe par des PR, donc tout se défait :

- **Une PR qui casse quelque chose** : bouton *Revert* sur la PR fusionnée dans GitHub (crée une PR qui l'annule).
- **Le panneau d'hier marchait mieux** : remettre le sous-module sur l'ancienne version, sans toucher à dalle-led- :
  ```
  cd panneau && git log --oneline        # choisir la bonne version
  git checkout <version> && cd ..
  git add panneau && git commit -m "Panneau : retour à <version>"
  ```
- **Versions sûres** : quand une combinaison robot + panneau marche bien sur la table, on pose une étiquette
  (tag) des deux côtés, par exemple `ok-2026-12-05`. On peut toujours y revenir.
