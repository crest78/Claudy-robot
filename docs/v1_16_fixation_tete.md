# Claudy v1.16 : la tête tenue par un palonnier vissé (servo S1)

**Le problème (v1.15)** : le palonnier restait sur le servo et tombait dans une poche ouverte du cou. Il avait du jeu, donc la tête tremblait sans s'incliner. En bout de course, le bas du visage et le dessous de la tête touchaient aussi le cou.

**La solution** : le palonnier est **vissé à plat sur le cou**. Le servo vient ensuite s'enfoncer dessus **de côté**, le long de son axe, puis il est vissé dans la tête. Il n'y a plus de jeu possible.

![Coupe](../renders/v1_16/v1_16_coupe_pivot.png)

## Pièces (`stl/v1_16/`)
| Pièce | Quoi | Impression |
|---|---|---|
| `test22_fixation_s1_BLANC` | **À imprimer d'abord** (≈ 12 g, 2 morceaux) | telle quelle, sans support |
| `cou_chapeau_v1_16_GRIS` | remplace `cou_chapeau_v1_15` | debout, sans support, 4 périmètres, 40 % |
| `tete_coque_v1_16_BLANC` | **seulement si tu réimprimes la coque** | comme avant (face sur le plateau) |

- **Coque v1.15 déjà imprimée ?** Garde-la. Coupe seulement la **griffe**, à la pince coupante ou au cutter : c'est le petit bloc qui recouvre la patte du bas du servo, côté droit. Le petit pont en dessous et la butée avant restent.
- Le **visage ne change pas**.

## Mesure d'abord au pied à coulisse (2 min)
Prends le palonnier **simple** (à un bras) du MG90S :
- épaisseur du bras : **1,8** ; Ø du moyeu : **7,0** ; largeur du bras près du moyeu : **6,0**, au bout : **4,0** ; longueur du centre au bout : **17,5** ; trous utilisés à **9** et **14 mm** du centre ;
- palonnier enfoncé à fond sur le servo, distance entre le dessus des pattes (côté axe) et la face plate du palonnier : **12,4**.

Si une cote diffère de plus de 0,3 mm, envoie-la-moi : je change une ligne en haut de `cad/v1_16_tete_servo.py`.

## Vis
- 2 vis autotaraudeuses **M2 × 6** (ou M2 × 5) pour le palonnier. Les petites vis des sachets de servos conviennent si elles font 5 à 6 mm.
- 2 vis d'origine du MG90S pour les pattes (comme avant).
- 2 vis **M3 × 40** dans la tige (broches) et 1 vis **M3 × 40** pour le verrou du palier (comme avant).
- La vis centrale du palonnier n'est **plus utilisée**.

## Montage

![Montage](../renders/v1_16/v1_16_eclate.png)

1. **Avant de poser le chapeau** : visse le palonnier double de S0 sur S0. Le canal du tournevis dans la tige est bouché.
2. Visse les 2 broches M3 × 40 par le haut de la tige.
3. Mets S1 au centre (90°), puis **retire son palonnier**.
4. Pose le palonnier simple **à plat** dans le creux de la face droite de la tige : face plate contre la tige, moyeu vers toi, bras vers le bas. Visse 2 vis M2 dans les trous du bras, sans écraser.
5. Pose la tête d'aplomb sur le cou : le moyeu passe dans la fente, l'axe gauche entre dans le palier en U. Mets la vis M3 × 40 du verrou par l'arrière.
6. Tiens la tête **bien droite**. Par le dos ouvert, glisse S1 entre ses 2 colonnes, **axe vers la tige**, câble en haut, **environ 5 mm à droite** de sa place, jusqu'à la butée avant.
7. Pousse S1 **vers la gauche** : l'axe entre de 3 mm dans le palonnier. Si ça bloque, bouge un peu la tête en avant ou en arrière jusqu'à ce que les dents s'alignent. **Ne force pas.**
8. Visse les 2 vis d'origine dans les pattes. En bas, utilise un tournevis court (moins de 39 mm). En haut, écarte d'abord le câble.
9. Le reste ne change pas : cerveau, visage, dos. Si la tête n'est pas droite au centre, corrige le neutre de S1 dans le programme.

**Démontage** : retire les 2 vis des pattes, tire S1 de 5 mm vers la droite, puis sors-le par le dos.

## Pièce de test `test22` (à faire avant le reste)
1. Visse le palonnier sur le petit morceau (le haut de la tige).
2. Passe ce morceau **par-dessous** dans le grand morceau : l'axe rond doit entrer dans le U.
3. Glisse le servo comme aux étapes 6 à 8, puis serre les 2 vis.
4. Tourne le petit morceau à la main : **le servo doit le tenir sans aucun jeu**.

Si le servo force entre les colonnes, si le palonnier ne rentre pas dans son creux, ou si l'axe n'entre pas assez, envoie-moi la mesure.

## Vérifié (`cad/v1_16_tete_servo.py`)
- Les 3 pièces sont étanches et s'impriment sans support. Les seuls ponts sont des trous ronds, les mêmes qu'en v1.15.
- Aucune collision au repos, ni avec le visage actuel.
- Trajets de montage libres : pose de la tête (le moyeu passe à 1,5 mm du bord de la fente), puis glissement du servo par le dos et vers la gauche (son axe passe à 1,5 mm du moyeu).
- Inclinaison de **−25° à +25°** : au moins **2,2 mm** de jeu avec la nouvelle coque, **1,7 mm** avec une coque v1.15 dont la griffe est coupée. En v1.15, il ne restait que 0,4 mm. Garde ±25° dans le programme, car le contact commence vers ±29°.
- Changements du cou : avant de la tige aminci en bas, arêtes arrière chanfreinées, bord du plateau plus chanfreiné, canal du tournevis rebouché, broche avant reculée de 1,5 mm.

## v1.16b (14 déc.) : palonnier recalé sur les mesures de matt
Bras 1,35 d'épaisseur, moyeu Ø6,92 × 3,19, 19,45 hors tout, trou du bout à ~14 du centre. Logement avec 0,25 de jeu, avant-trous
Ø1,5 oblongs ±1,0 (à 10,5 et 14). Si une vis tombe à côté : percer Ø1,5 à travers le trou du palonnier (ou coller).
Vérifs refaites : montage et trajet de S1 sans collision, ≥ 1,7 mm à ±25°, pièces étanches.

## v1.16d (14 déc.) : cou verrouillé sur le torse
But (matt) : un Claudy solide, qui ne se démonte pas quand on le prend par la tête.
- `cou_chapeau_v1_16d_GRIS` : gorge tout autour de la jupe (plancher plat, plafond à 45°, sans support), jupe prolongée de 2 mm.
- Col du torse : 3 trous Ø2,5 (droite, gauche, dos) à 4,8 mm sous le haut du col, pour **3 vis M3 × 6**. Le bout de la vis entre
  dans la gorge : le chapeau tourne librement mais ne peut plus monter (0,2 mm de jeu).
- Torse déjà imprimé : enfiler `gabarit_percage_col_GRIS` sur le col (encoche = avant), percer Ø2,5 dans les 3 trous.
  Nouveau torse : `torse_v1_16d_BLANC` (v1.15 + les 3 trous).
- Montage : chapeau posé (palonnier de S0 dans sa fente), puis visser les 3 vis jusqu'au contact et desserrer d'1/4 de tour.
- Vérifié : rotation sur 360° sans collision (vis, S0, torse), chapeau bloqué dès 0,25 mm de montée, paroi ≥ 1 mm derrière la gorge.
  Script : `cad/v1_16d_cou_verrou.py`, coupe : `renders/v1_16/v1_16d_cou_verrou_coupe.png`.
