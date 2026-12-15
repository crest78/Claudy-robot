# Claudy v1.18 : la réimpression finale (fin décembre 2026)

Filament de matt (Bambu PLA Matte) : **Blanc Ivoire** (1 kg), **Gris Nardo** (2 kg), **Charbon** (2 kg), **Rouge foncé** (1 kg).
La couleur est dans le nom de chaque STL (`stl/v1_18/`, copié dans `1_ACTUEL`). Tout s'imprime **sans support**.

| Pièce | Couleur | Remarque |
|---|---|---|
| `tete_coque_v1_18_IVOIRE` | Ivoire | face sur le plateau |
| `tete_visage_v1_18_IVOIRE` + `tete_visage_v1_18_CHARBON` + `tete_lunettes_GRIS` | 3 couleurs | glisser les **3 STL ensemble** dans Bambu Studio → « un seul objet à plusieurs pièces » → face sur le plateau, imprimé d'un coup |
| `tete_dos_v1_18_IVOIRE` | Ivoire | face extérieure sur le plateau |
| `oreille_v1_17_x2_ROUGE` | Rouge | ×2 |
| `torse_v1_18_IVOIRE` | Ivoire | debout |
| `cou_chapeau_v1_18_GRIS` | Gris | debout |
| `socle_v1_18_GRIS`, `socle_fond_GRIS` | Gris | à l'envers |
| `module_epaule_*_v1_14e_GRIS` | Gris | |
| `bras_*_v1_14_IVOIRE` | Ivoire | |
| `main_*_ROUGE`, `rivets_x2_ROUGE` | Rouge | |
| `bouchon_camera_CHARBON` | Charbon | en attendant le support de la caméra |
| Base roulante (dépôt deplacement, v2.2) | coque **Charbon**, plateau/disque/pont/trappe Gris | |

## Ce qui change (relecture indépendante du 15 déc.)

- **Visage** : celui de `1_ACTUEL` datait d'avant la v1.12d et **ne clipsait pas** dans la coque v1.16c. Le visage v1.18 est à jour (doigts souples) ; l'insert charbon est sans jeu (plus de liseré blanc autour en multicolore).
- **Socle** : bouton « parle-moi » **supprimé** (demande de matt) → bande LED avant d'un seul arc (**32 LED conseillées**, 33 au plus) ; patte aimantée avant coupée à 45° ; chanfrein 0,5 au bord posé sur le plateau.
- **Tête** : réserve du bouton « bisou » **supprimée** ; dos du palier du cou à 45° (il pendait sur 20 mm), prolongé jusqu'au fond de la tête pour que la vis de verrou porte : **vis M3×50** (au lieu de M3×40) ; colonnes à aimants du haut retaillées hors du canal LED de l'auréole ; gousset 45° sous la butée de S1 ; colonnes à aimants du haut en vraie pente ; aimants des chapeaux 0,8 plus profonds (peau ≥ 1,2 : pas de tache à travers l'ivoire).
- **Dos de tête** : chanfrein 0,5 sur le bord posé sur le plateau.
- **Torse** : l'ancienne découpe du bouton coupait le tube du servo de cou (pont de 22 mm dans le vide) → tube entier.
- Vérifié après coup : aucun îlot, tête inclinée de −25° à +25° sans collision, pose de la tête et trajet de S1 sans collision, visage × coque 0 mm³.
- Servos Miuzei MF90 : même gabarit que le MG90S, rien à changer. Les palonniers Emax et les bras fixes ne servent plus (archivés).

## Pas encore fait

- **Support de la caméra** ESP32-S3-CAM (carte 67,6 × 28,1, module OV3660 8,2 × 8,2 sur nappe) : à dessiner quand la carte sera là (mesures : longueur de la nappe, position du connecteur).

## Générer

```
cd cad
for p in coque visage visage_noir lunettes visage_aligne dos torse cou socle socle_fond modules bras mains rivets oreille bouchon; do
  python3 v1_18_finale.py $p; done
python3 verif_impression.py ../stl/v1_18/*.stl     # surplombs > 47° et îlots
```

## Retouches du 15 déc. au soir (demandes de matt)

- **Câbles cou → tête par l'ARRIÈRE** : l'ancien passage (devant, 25 × 11) est rebouché ; nouveau passage 17 × 10 derrière la tige du chapeau (`cou_chapeau_v1_18_GRIS`, 2 fiches USB passent) et ouverture 16 × 17 dans le fond de la tête, derrière le palier (bout en pointe à 45°). On ne voit plus les fils de face.
- **Cerveau 3 mm plus profond** : rails prolongés vers l'avant, les USB-C ne touchent plus le dos.
- **Dos de tête** : fenêtre USB supprimée. Le petit trou rond Ø8 en bas reste : il laisse passer un câble USB pour flasher le cerveau sans ouvrir le dos.
- **Torse** : grille, rails et glissière d'ampli du 2ᵉ HP supprimés (Claudy reste en mono).
