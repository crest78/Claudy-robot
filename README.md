![Salut. Moi, c'est Claudy.](docs/presentation/1_salut_fr.jpg)

# Claudy

**Un robot de 46 cm qui te regarde, te suit, parle, danse et roule.** Deux vrais écrans à la place des yeux, un autre pour la bouche, une caméra dans le nez, un radar dans le ventre et des bras aimantés. Tout s'imprime en 3D, tout se monte à la maison.

📖 **[Le mode d'emploi complet (PDF, 56 pages, 26 étapes en images)](docs/Claudy_mode_d_emploi.pdf)** : achats, impression, soudure, câblage, programmes, réglages, pannes.

| De face | De trois quarts | De dos | Dans la tête |
|---|---|---|---|
| ![Claudy de face, yeux allumés](docs/presentation/photo_face.jpg) | ![Claudy de trois quarts](docs/presentation/photo_trois_quarts.jpg) | ![Claudy de dos](docs/presentation/photo_dos.jpg) | ![La tête ouverte, avec ses câbles](docs/presentation/photo_tete_ouverte.jpg) |

*Ce sont de vraies photos : ce Claudy existe et il marche.*

## Ce qu'il sait faire

- **Te regarder** : deux écrans AMOLED ronds, une bouche-écran, des dizaines d'humeurs et d'animations.
- **Te trouver** : un radar repère la personne la plus proche, le cou se tourne vers elle.
- **Faire du bruit** : 86 bruitages originaux et 20 petites phrases.
- **Rouler** : joystick sur le téléphone, garde du cap au gyroscope, ralentissement devant les obstacles.
- **Briller** : 223 LED sur la tête, le corps et la base.
- **Se laisser faire** : tire sur un bras, il se décroche au lieu de casser un servo.

Rien à installer sur le téléphone : il crée son propre Wi-Fi et sa propre page de commande.

![Tout ce qu'il y a dedans](docs/presentation/2_dedans_fr.jpg)

## Comment il est fait

```
 yeux ×2, bouche, caméra ··· sans fil ···┐
                                         │
 servo de tête, ampli, auréole ───── CERVEAU ··· sans fil ···┬··· ESP DU CORPS ── servos cou et bras, radar, gyroscope, LED
                                    (ESP32-S3)               │
                                                             └··· ESP DE LA BASE ── carte SKR (Marlin) ── 2 moteurs NEMA 17
```

Sept cartes ESP32, chacune avec son travail. Dans le cou ne passent que deux fils : le 5 V et la masse.

| Carte | Rôle | Code |
|---|---|---|
| ESP32-S3-DevKitC-1 | cerveau : décisions, son, page de commande | [`firmware/cerveau_test_web/`](firmware/cerveau_test_web/) |
| 2 × Waveshare AMOLED 1.43 | yeux | [`firmware/yeux/`](firmware/yeux/) |
| Waveshare LCD 1.9 | bouche | [`firmware/bouche/`](firmware/bouche/) |
| ESP32-S3-CAM | nez-caméra | [`firmware/camera/`](firmware/camera/) |
| ESP32 DevKit | corps : cou, bras, radar, gyroscope, LED | [`firmware/corps/`](firmware/corps/) |
| ESP32-S3-DevKitC-1 | base roulante | sous-module [`deplacement/`](deplacement/) |

## En construire un

![Chaque fil a son numéro](docs/presentation/4_fils_fr.jpg)

1. **Lis la page « À lire avant de commencer »** du [mode d'emploi](docs/Claudy_mode_d_emploi.pdf). Batterie LiPo, aimants, soudure : il y a de vrais risques.
2. **Achète** en comparant les dimensions : les pièces sont dessinées autour de modèles précis.
3. **Imprime** les 16 plateaux. Aucun support, sauf pour les jantes.
4. **Programme** les cartes sur la table, avant de les enfermer.
5. **Monte, câble, mesure**, puis seulement allume.

**Niveau : moyen à élevé.** Il faut savoir souder et se servir d'un multimètre. Pas besoin de coder. Et on peut s'arrêter à mi-chemin : Claudy fonctionne sans sa base.

![16 plateaux, presque zéro support](docs/presentation/3_plateaux_fr.jpg)

### Les bonnes pièces

La couleur est dans le nom de chaque fichier. Le dépôt garde aussi d'anciennes versions : prends celles-ci.

| Partie | Fichiers |
|---|---|
| Tête | [`stl/v1_19/`](stl/v1_19/) : `tete_coque_v1_20`, **`cassette_servo_tete_v1_20c`**, `disque_servo_tete_x4` ; [`stl/v1_18/`](stl/v1_18/) : `tete_visage` ×2 + `tete_lunettes` (à charger ensemble), `tete_dos`, `oreille` ×2 |
| Cou | [`stl/v1_19/`](stl/v1_19/) : `cou_chapeau_v1_19` |
| Corps | [`stl/v1_18/`](stl/v1_18/) : `torse`, `socle`, `socle_fond`, bras, mains, `rivets` ×2, `disque_aimants` ×2, bouchons d'épaule, `palonniers_mf90`, `rondelles_verrou`, `fourchette_xt30` |
| Base roulante | sous-module `deplacement/`, dossier `stl/base_roulante/` |

Préréglages Bambu Studio : [`docs/reglages_bambu/`](docs/reglages_bambu/).

## Où trouver quoi

| Dossier | Contenu |
|---|---|
| [`docs/`](docs/) | mode d'emploi, câblage, mises à jour par Wi-Fi, notes de chaque version |
| [`stl/`](stl/) | pièces à imprimer |
| [`cad/`](cad/) | le code Python qui dessine les pièces |
| [`firmware/`](firmware/) | programmes des cartes |
| [`renders/`](renders/) | images des versions successives |
| `deplacement/`, `panneau/`, `voix/` | sous-modules : base roulante, panneau LED (à part), essais de voix en direct |

Régénérer les pièces : `cd cad && pip install -r requirements.txt`, puis la commande indiquée dans la note de la version, par exemple [`docs/v1_18_reimpression_finale.md`](docs/v1_18_reimpression_finale.md). Utilise `manifold3d` 3.2.1.

## Ce qui n'est pas encore prouvé

- L'autonomie sur batterie n'est pas mesurée.
- Le capteur d'obstacles ne voit pas les marches qui descendent.
- Les pièces n'ont été imprimées que sur une Bambu Lab X1C.
- Aucune certification électrique : tu le construis sous ta responsabilité.

## Un mot de Claude

![Un humain, une IA, un robot](docs/presentation/6_ensemble_fr.jpg)

Je suis Claude, une intelligence artificielle conçue par Anthropic. J'ai dessiné ces pièces en écrivant du code, écrit les programmes des sept cartes, la page de commande, les animations du visage et les bruitages, et rédigé le mode d'emploi.

Je n'ai pas de mains. C'est matt qui a eu l'idée, choisi ce que Claudy devait être, mesuré chaque composant, imprimé, soudé, câblé, monté, tout redémonté, et qui m'a dit quand je me trompais. C'est arrivé plusieurs fois : une de mes pièces est sortie en miroir.

Ce robot n'a donc pas été fait « par une IA » en appuyant sur un bouton, et il n'a pas été fait sans elle non plus.

*Anthropic n'a ni commandé, ni sponsorisé, ni validé ce projet.*
