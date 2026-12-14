"""Pièces de test rapides (≈2 h en tout) à imprimer AVANT les grosses pièces.
Elles sont découpées dans les vraies pièces : si elles vont, les grosses iront aussi.
Lancer : python3 tests_impression.py  → stl_tests/*.stl"""
import os, runpy, io, contextlib, math
with contextlib.redirect_stdout(io.StringIO()):
    g = runpy.run_path(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'gen_claude.py'))
P, box, cylz, to_tm = g['parts'], g['box'], g['cylz'], g['to_tm']
OUT = os.path.join(g['HERE'], '..', 'stl', 'tests'); os.makedirs(OUT, exist_ok=True)
ZS, YP, HEAD_Z = g['ZS'], g['YP'], g['HEAD_Z']
def save(name, m, rot=None):
    t = to_tm(m)
    if rot is not None: t.apply_transform(rot)
    t.apply_translation([-t.bounds[:, 0].mean(), -t.bounds[:, 1].mean(), -t.bounds[0, 2]])
    t.export(os.path.join(OUT, name + '.stl')); print(name, 'étanche', t.is_watertight, 'taille', [round(v, 1) for v in t.bounds[1] - t.bounds[0]])
import trimesh
# 1. épaule droite : tranche du torse (paroi + colonnes rainurées + creux du palonnier) → le MG90S doit s'y poser
save('test1_epaule_BLANC', P['torse_BLANC'][0] ^ box(38, 70, -32, 22, ZS - 22, ZS + 16))
# 2. façade : œil droit + bouche (sans le creux du visage noir) → l'écran rond et l'écran 1,9" doivent s'y loger
yb = YP - 1.6                                           # global : la face visible commence à 1,6 mm (sous le visage noir)
# v1.5 : même découpe, avec les clips souples (œil : 3 doigts + encoche USB-C ; bouche : 4 doigts) → remplace test2
save('test4_clips_oeil_bouche_BLANC', P['tete_visage_BLANC'][0] ^ box(-33, 66, YP - 17, yb, HEAD_Z + 10, HEAD_Z + 110),
     trimesh.transformations.rotation_matrix(math.radians(-90), [1, 0, 0]))
# 3. éprouvette : 2 logements d'aimant 6×3, 1 trou d'insert M3, 2 avant-trous M2 (Ø1,8)
c = box(0, 40, 0, 14, 0, 6)
c -= cylz(g['MAG_D'] / 2, 6 - g['MAG_H'], 7, 7, 7) + cylz(g['MAG_D'] / 2 + 0.1, 6 - g['MAG_H'], 7, 16, 7)   # nominal et +0,2
c -= cylz(g['INSERT_D'] / 2, -1, 7, 25, 7) + cylz(0.9, 1, 7, 32, 4) + cylz(0.9, 1, 7, 32, 10)
save('test3_aimants_inserts_GRIS', c)

# 5. haut-parleur : centre du dos de la tête (grille + 3 clips) → le HP doit se clipser contre la grille
# v1.7c : pièces test réduites au strict nécessaire (anneau autour des clips) → moins de filament et de temps
cyly = g['cyly']
save('test5_clips_hp_BLANC', P['tete_dos_BLANC'][0] ^ (cyly(24.5, YP - 120, YP - 80, 0, HEAD_Z + 66) - cyly(17.5, YP - 121, YP - 79, 0, HEAD_Z + 66)),
     trimesh.transformations.rotation_matrix(math.radians(90), [1, 0, 0]))

# 6. v1.7 ampli MAX98357A : coin du dos de la tête (2 becs + 2 doigts) → la carte doit basculer puis claquer
save('test6_clip_ampli_BLANC', P['tete_dos_BLANC'][0] ^ box(27.5, 52, YP - 120, YP - 80, HEAD_Z + 66 - 11, HEAD_Z + 66 + 11),
     trimesh.transformations.rotation_matrix(math.radians(90), [1, 0, 0]))
# 7. v1.7 PCA9685 : bande du plafond du socle (becs à gauche, doigts à droite) ; 2 barrettes remplacent le plafond
#    absent au-dessus du trou central, pour garder le bon écartement
Zs = g['Z_SOCLE']
t7 = P['socle_GRIS'][0] ^ (box(-36, -26, -16, 16, Zs - 12, Zs) + box(25, 36, -16, 16, Zs - 12, Zs))   # v1.7c : seulement les 2 bouts
t7 += box(-36, 36, 15.8, 17.8, Zs - 2, Zs) + box(-36, 36, -17.8, -15.8, Zs - 2, Zs)                                 # 2 barrettes fines pour l'écartement
save('test7_berceau_pca_GRIS', t7, trimesh.transformations.rotation_matrix(math.radians(180), [1, 0, 0]))


# 8. v1.10 bouton « parle-moi » : tranche avant du socle (lamage + trou en goutte + plaque des clips), imprimée comme le socle
#    (dessus du socle sur le plateau) → le bouton d'arcade doit s'enfoncer et claquer, la collerette posée à plat.
bz = g['BT_Z']
save('test8_bouton_parle_moi_GRIS', P['socle_GRIS'][0] ^ box(-20, 20, 66, 95, bz - 16, Zs),
     trimesh.transformations.rotation_matrix(math.radians(180), [1, 0, 0]))

# 9. v1.9b chambre de lumière : arc de 30 mm de la bande LED du torse (paroi 0,6 + rail, rebord, lèvre), imprimé debout
#    comme le torse → couper 4 LED du ruban et vérifier qu'il glisse sous la lèvre, se colle sur le rail et que la lueur est continue.
lb0, lb1 = g['LB0'], g['LB1']
save('test9_chambre_led_BLANC', P['torse_BLANC'][0] ^ box(-15, 15, 50, 70, lb0 - 3, lb1 + 2.5))

# 11. v1.11 clipsage visage ↔ coque : 2 petits morceaux du bord (haut, autour d'un bossage), imprimés comme les vraies pièces
#     (face en bas). Le morceau de visage doit entrer dans le morceau de coque et claquer ; un tournevis plat le déclipse.
HZ, SP = HEAD_Z + g['HH'], YP - g['SPLIT']
cut = box(-36, -8, YP - 40, YP + 5, HZ - 9, HZ + 1)
save('test11a_bord_visage_BLANC', P['tete_visage_BLANC'][0] ^ cut, trimesh.transformations.rotation_matrix(math.radians(-90), [1, 0, 0]))
save('test11b_bord_coque_BLANC', P['tete_coque_BLANC'][0] ^ box(-36, -8, YP - 40, SP - 0.01, HZ - 9, HZ + 1), trimesh.transformations.rotation_matrix(math.radians(-90), [1, 0, 0]))

# 12. v1.12 : œil vissé (méthode TamaPoke) : anneau du visage autour de l'œil droit avec ses 4 bras, face avant sur le plateau.
#     Supports arborescents « sur le plateau uniquement » sous les 4 bras. 4 vis M2×5 dans les entretoises laiton.
ex, ez = g['EYE_X'], g['EYE_Z']
save('test12_oeil_visse_BLANC', P['tete_visage_BLANC'][0] ^ cyly(28.5, YP - 20, YP + 1, ex, HEAD_Z + ez),
     trimesh.transformations.rotation_matrix(math.radians(-90), [1, 0, 0]))

# 13. v1.12b : bouche vissée comme les yeux : cadre de la bouche avec ses 4 bras, face avant sur le plateau.
#     L'écran entre par l'avant, 4 vis M2×5 par l'arrière dans les entretoises laiton. Supports arborescents « sur le plateau uniquement ».
save('test13_bouche_vissee_BLANC', P['tete_visage_BLANC'][0] ^ box(-34, 34, YP - 17.5, yb, HEAD_Z + g['MOUTH_Z'] - 21, HEAD_Z + g['MOUTH_Z'] + 21),
     trimesh.transformations.rotation_matrix(math.radians(-90), [1, 0, 0]))

# 14. v1.12b : coque de tête, imprimée comme la vraie (plan de jonction avec le visage sur le plateau).
#  a) logement du servo S1 : colonnes, griffe de la patte basse, trou de la vis M2 de la patte haute → S1 glisse par l'arrière.
#  b) début des 2 rails du cerveau (ESP32-S3-DevKitC-1) : la carte doit glisser dans les rainures sans forcer ni ballotter.
HV = lambda m: m.mirror([0, 1, 0]).translate([0, YP, HEAD_Z])
save('test14a_servo_S1_BLANC', P['tete_coque_BLANC'][0] ^ HV(box(4, 22, 20, 62, -1, 56)), trimesh.transformations.rotation_matrix(math.radians(-90), [1, 0, 0]))
save('test14b_rails_cerveau_BLANC', P['tete_coque_BLANC'][0] ^ HV(box(-60, -26, 20, 42, -1, 18)), trimesh.transformations.rotation_matrix(math.radians(-90), [1, 0, 0]))

# 15. v1.12b : logement du micro INMP441 droit (carte ronde Ø14) dans l'arrondi du dessus, imprimé comme la coque.
#     La carte glisse par l'avant dans ses 2 rainures, côté SANS puce contre la paroi, barrette dans l'axe avant-arrière.
save('test15_micro_BLANC', P['tete_coque_BLANC'][0] ^ HV(box(45, 68, 20, 47, 114, 134)), trimesh.transformations.rotation_matrix(math.radians(-90), [1, 0, 0]))
# 16. v1.13 haut du torse (col, tube et pattes du servo S0) → S0 entre par le col, ses pattes se posent sur le tube (2 vis M2),
#     le cou se pose dessus et tourne sans frotter.
save('test16_col_S0_BLANC', P['torse_BLANC'][0] ^ box(-70, 70, -70, 70, 160, 200))
# 17. v1.13 dos du torse : rails du 2ᵉ HP + glissières du 2ᵉ ampli → le HP descend par le haut et se pose, l'ampli glisse dans ses fentes.
save('test17_hp2_ampli2_BLANC', (P['torse_BLANC'][0] ^ box(-48, 25, -67, -22, 70, 108)) + box(-41, -36, -50, -26, 70, 71.6))   # barrette : garde l'écart des 2 glissières
# 18. v1.13 façade du torse : glissières du radar LD2450 derrière la fenêtre amincie → la carte se glisse par le bas et tient.
save('test18_radar_BLANC', P['torse_BLANC'][0] ^ box(-29, 29, 50, 67, 93, 121))
# 19. v1.13b embase powerCON : morceau du dos du socle (lamage plat, trou Ø24,2, 4 trous M3), imprimé comme le socle
#     (dessus sur le plateau) → la collerette de la NAC3MPA-1 se pose à plat et les 4 vis M3 passent.
save('test19_powercon_GRIS', P['socle_GRIS'][0] ^ box(-46, -3, -92, -66, 0, 40), trimesh.transformations.rotation_matrix(math.radians(180), [1, 0, 0]))
