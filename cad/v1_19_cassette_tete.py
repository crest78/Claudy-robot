"""Claudy v1.19 — servo de tête S1 dans une CASSETTE démontable par le dos (coque de tête et visage v1.18 INCHANGÉS).

Problème (matt, 20 déc.) : S1 est vissé par ses 2 pattes avec des vis dans l'axe x, au fond de la tête : aucun tournevis
n'y va (il faut des embouts + une pince). Le servo, emboîté de force sur le palonnier du cou, a fini par patiner.

v1.19 :
- CASSETTE (GRIS) : une plaque de 8 mm avec une fenêtre. On visse le servo (MF90 / MG90S) dessus SUR LA TABLE avec ses
  2 vis d'origine (tournevis droit, tout est à l'air). On met ensuite le DISQUE sur l'axe (vis du palonnier + super glue).
- La cassette entre dans la tête PAR LE DOS (dos de tête enlevé), glisse vers l'avant contre les 2 colonnes de S1 qui
  existent déjà dans la coque, et se fixe par 2 VIS M3 × 25 vissées DEPUIS L'ARRIÈRE (dans l'axe avant-arrière, chemin
  libre de 35 mm : clé Allen 2,5 ou tournevis 6 pans normal). Les vis entrent dans le dos des 2 colonnes (avant-trous
  Ø2,5 percés une fois : les tubes de la cassette (Ø2,6) guident le foret ; ensuite on repercé la cassette seule à Ø3,5).
- DISQUE à LANGUETTE (GRIS, 4 alésages au choix comme les palonniers MF90) : sa languette 16 × 9 glisse dans une RAINURE
  ouverte vers l'arrière, taillée dans la tige du COU (cou_chapeau_v1_19_GRIS, à réimprimer). Plus rien à emboîter de force :
  la languette entre toute seule pendant que la cassette glisse vers l'avant.
- Changer le servo : enlever le dos, dévisser 2 vis, tirer la cassette vers l'arrière. La tête reste sur Claudy.
- La coque v1.18 déjà imprimée sert TELLE QUELLE (rien à couper : la cassette a une rainure qui passe au-dessus du pont et
  de la butée de l'ancien montage). Le visage ne change pas.

Lancer : python3 v1_19_cassette_tete.py [stl] [verif] [rendus]   (manifold3d 3.2.1) → ../stl/v1_19/, ../renders/v1_19/
"""
import os, sys, math
import numpy as np, trimesh
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
_argv, sys.argv = sys.argv, [sys.argv[0]]
import v1_16d_cou_verrou as c16
sys.argv = _argv
t16, v14, g = c16.t16, c16.v14, c16.g
from manifold3d import Manifold as M
box, cylx, cyly, cylz, hull, U = g['box'], g['cylx'], g['cyly'], g['cylz'], g['hull'], g['U']
MG, YP, ZP, HEAD_Z, PZ = g['MG'], g['YP'], g['ZP'], g['HEAD_Z'], g['PIV_Z']
DZ, ZT_ = g['DISC_Z'], g['ZT']
frozen, to_head, h2g = t16.frozen, t16.to_head, t16.h2g
OUT = os.path.join(HERE, '..', 'stl', 'v1_19')
REN = os.path.join(HERE, '..', 'renders', 'v1_19')

# ------------------------------------------------------------------ existant dans la coque v1.18 (repère tête : avant y=0, arrière y=100, z=0 dessous)
COL_X0, COL_X1 = g['S1_HOUSE'] + 2, g['S1_TABTOP']     # colonnes de S1 : x 9,2 → 14,6
COL_YB = YP + 6.6                                      # dos des 2 colonnes : y 58,6
COL_LOW_TOP = ZP - MG['SHAFT']                         # haut de la colonne basse 16,1
COL_UP_BOT = ZP + MG['B'] - MG['SHAFT']                # bas de la colonne haute 38,9
# pont + butée + gousset de l'ancien montage (x ≤ 19,5 ; z 9,65 → 16,0) : la cassette passe au-dessus (rainure)
OLD_X1, OLD_Z0, OLD_Z1 = g['S1_TABTOP'] + 2.4 + MG['TAB'], g['S1T0'] - 1.6, g['S1T1'] - 0.1

# ------------------------------------------------------------------ cassette
J = 0.2
P_X0 = COL_X1 + J                  # face avant de la plaque (glisse contre les colonnes) 14,8
X_TOP = P_X0 + 0.1                 # dessus du boîtier du servo (côté axe) 14,9 : il ne passe plus entre les colonnes
F_REEL = 18.0                      # mesuré par matt : dessous du boîtier → dessous des pattes
X_TAB = X_TOP + (MG['C'] - F_REEL - MG['TAB'])   # face des pattes côté axe = dos de la plaque 22,8
X_BOT = X_TAB + MG['TAB'] + F_REEL               # dessous du boîtier 43,3
P_Y0, P_Y1 = 40.0, 72.0            # plaque : de l'avant (y 40) à l'arrière (y 72)
P_Z0, P_Z1 = 2.6 + 0.1, 52.0       # posée sur le fond de la tête
WIN = (YP - MG['D'] / 2 - 0.25, YP + MG['D'] / 2 + 0.25, ZP - MG['SHAFT'] - 0.15, ZP + MG['B'] - MG['SHAFT'] + 0.15)   # revue : 0,15 en z (matière autour des vis de pattes)
SCREW_TAB_Z = (ZP - MG['SHAFT'] - 2.4, ZP + MG['B'] - MG['SHAFT'] + 2.4)   # vis d'origine des pattes (13,7 / 41,3)
CH_X1 = OLD_X1 + 0.4               # rainure au-dessus du pont/de la butée : x 14,8 → 19,9, z 9,4 → 16,3
CH_Z0, CH_Z1 = OLD_Z0 - 0.25, OLD_Z1 + 0.3
CH_Y1 = YP + MG['D'] / 2 - 2.0 + 0.6   # le pont s'arrête à y 56,2 : la plaque derrière ne passe jamais au-dessus
# passants de colliers du fond de tête (v1.18f) à x 19 → 25, z ≤ 7,6, y 30-43 et 60-73 : la plaque passe par-dessus
PT_X0, PT_Z1 = 18.6, 8.2
# 2 vis M3 dans l'axe y, dans le dos des colonnes
SX = 10.8                          # v1.20 : axe des vis/inserts (colonnes épaissies vers le cou dans la coque v1.20)
SZ = (11.5, 45.0)                  # colonne basse (z 2 → 16,1) et colonne haute (z 38,9 → 50,9) ; v1.19b : basse remontée à 11,5
                                   # → le mandrin de la perceuse (Ø16) passe au-dessus du fond de tête dès y 74 : foret standard
T_R = 3.8                          # tubes Ø7,6
T_Y0 = COL_YB + 0.1                # les tubes butent sur le dos des colonnes
GUIDE_D = 3.4                      # v1.20 : passage libre de la vis M3 (les avant-trous sont imprimés dans la coque v1.20)
VIS_L = 20.0                       # M3 × 20 (CHC inox du coffret) → 6,6 mm dans la colonne (insert 6,5)

def cassette():
    c = box(P_X0, X_TAB, P_Y0, P_Y1, P_Z0, P_Z1)
    c -= box(P_X0 - 1, X_TAB + 1, *WIN[:2], *WIN[2:])                              # fenêtre du boîtier
    c -= box(P_X0 - 1, CH_X1, P_Y0 - 1, CH_Y1, CH_Z0, CH_Z1)                       # rainure (pont + butée de la coque), ouverte devant
    c -= box(PT_X0, X_TAB + 1, P_Y0 - 1, P_Y1 + 1, P_Z0 - 1, PT_Z1)                # rainure au-dessus des passants de colliers x +22
    for z in SZ:
        c += cyly(T_R, T_Y0, P_Y1, SX, z) + box(SX, P_X0 + 1, T_Y0, P_Y1, z - T_R, z + T_R)
    c = c - box(-50, 50, -50, 150, -10, P_Z0)                                      # dessous plat
    for z in SZ:
        c -= cyly(GUIDE_D / 2, T_Y0 - 1, P_Y1 + 1, SX, z)                          # Ø2,6 = guide du foret Ø2,5 ; repercer ensuite à Ø3,5 (cassette seule)
    for z in SCREW_TAB_Z:
        c -= cylx(0.9, P_X0 - 1, X_TAB + 1, YP, z)                                 # avant-trous Ø1,8 (vis d'origine du servo)
    # repère « AVANT » : chanfrein sur le coin avant-haut, côté pattes
    c -= hull(box(X_TAB - 3, X_TAB + 1, P_Y0 - 1, P_Y0 + 3, P_Z1 - 0.01, P_Z1 + 1), box(X_TAB - 0.01, X_TAB + 1, P_Y0 - 1, P_Y0 + 3, P_Z1 - 3, P_Z1 + 1))
    return frozen(c)

# ------------------------------------------------------------------ disque à languette (repère tête, axe x)
DF = 5.4                           # face côté cou (la tige du cou est à x 5)
TG_X = 3.2                         # bout de la languette (2,2 de saillie)
TG_L, TG_H = 16.0, 9.0             # languette 16 (y) × 9 (z)
DB = X_TOP - 0.5                   # dos du moyeu (0,5 avant le boîtier) 14,4
BORE_D = 4.0                       # profondeur de l'alésage cannelé (axe 3,7 + 0,3) → vis M2×5/×6 : ≥ 3 mm de filet
HUB_R = 5.0                        # moyeu Ø10 : passe entre les 2 colonnes (z 16,1 / 38,9 ; 1,1 de jeu en bas)
DISC_R = 9.0
CONE_X = 9.6                       # cône 45° r 9 → 5 de x 5,6 à 9,6 (imprimé moyeu en bas, sans support ; r ≤ 5,4 à x 9,2 = colonnes)
CB_X = DB - BORE_D - 1.5           # fond du lamage de la vis centrale (plancher 1,5)

def disque(bore=4.5, notches=0):
    d = cylx(DISC_R, DF, CONE_X - (DISC_R - HUB_R), YP, ZP)
    d += hull(cylx(DISC_R, CONE_X - (DISC_R - HUB_R) - 0.01, CONE_X - (DISC_R - HUB_R), YP, ZP), cylx(HUB_R, CONE_X, CONE_X + 0.01, YP, ZP))
    d += cylx(HUB_R, CONE_X, DB, YP, ZP)
    d += box(TG_X, DF + 0.5, YP - TG_L / 2, YP + TG_L / 2, ZP - TG_H / 2, ZP + TG_H / 2)
    for sz in (-1, 1):                                                             # chanfreins 45° des 2 coins du bout (languette symétrique)
        za, zb = sorted((ZP + sz * (TG_H / 2 - TG_CH), ZP + sz * (TG_H / 2 + 1)))
        zc, zd = sorted((ZP + sz * TG_H / 2, ZP + sz * (TG_H / 2 + 1)))
        d -= hull(box(TG_X - 1, TG_X, YP - 9, YP + 9, za, zb), box(TG_X - 1, TG_X + TG_CH, YP - 9, YP + 9, zc, zd))
    d -= cylx(bore / 2, DB - BORE_D, DB + 1, YP, ZP)                               # alésage (axe cannelé, Ø à choisir)
    d -= cylx(1.1, CB_X - 1, DB, YP, ZP)                                           # passage de la vis du palonnier (M2)
    d -= cylx(2.5, TG_X - 1, CB_X, YP, ZP)                                         # lamage Ø5 (tête de vis + tournevis)
    for k in range(notches):                                                       # repère : 1 à 4 encoches sur le moyeu
        a = math.radians(90 + 25 * k)
        d -= cylx(0.6, DB - 3, DB + 1, YP + HUB_R * math.cos(a), ZP + HUB_R * math.sin(a))
    return frozen(d)

# ------------------------------------------------------------------ cou v1.19 (repère global) : rainure pour la languette
SL_X = TG_X - 0.8                  # fond de la rainure 2,4 (revue : jeu 0,8)
SL_CH = 1.2                        # chanfrein 45° dans le coin haut du fond : plafond en porte-à-faux 1,4 au lieu de 2,6
TG_CH = 1.4                        # chanfrein du coin haut du bout de la languette
SL_H = TG_H / 2 + 0.2              # jeu 0,2 par côté en z (FDM) ; ≈ ±1,3° de jeu à la tête
SL_STOP = YP - (YP - TG_L / 2 - 1.5)   # butée avant de la rainure (global y = 9,5 ; jeu 1,5, paroi avant 2)

def cou_v119():
    c = c16.cap_v116d()
    tige = box(-5, 5, -12.5, 11.5, DZ + 5, PZ + 7)
    keep = U(cylx(2.3, -16, 6, 0, PZ), *[cylz(1.25, ZT_ + 0.5, PZ + 8, 0, y) for y in t16.BROCHES_Y],
             hull(cylz(5.5, ZT_ - 10, ZT_ + 7, -7, 15.5), cylz(5.5, ZT_ - 10, ZT_ + 7, 7, 15.5)))
    # 1. rebouche le logement de l'ancien palonnier + ses 2 avant-trous M2, et le bas des lamages des broches M3×40
    fill = t16.horn_outline(t16.X_RB - 5, 5.0, t16.J + 0.05)
    fill += U(*[cylz(3.0, PZ - 1.1, PZ + SL_H + 0.6, 0, y) for y in t16.BROCHES_Y])
    c += (fill ^ tige) - keep
    for y in t16.BROCHES_Y:                                                        # lamage remonté au-dessus de la rainure
        c -= cylz(2.9, PZ + SL_H + 0.6, PZ + 8, 0, y)
    # 2. rainure ouverte vers l'arrière de la tête (global −y), butée à l'avant
    c -= box(SL_X, 6, -30, SL_STOP, PZ - SL_H, PZ + SL_H)
    c += hull(box(SL_X, SL_X + 0.01, -30, SL_STOP, PZ + SL_H - SL_CH, PZ + SL_H), box(SL_X, SL_X + SL_CH, -30, SL_STOP, PZ + SL_H - 0.01, PZ + SL_H)) ^ \
         box(-5, 5, -12.5, 11.5, 0, 400)                                           # chanfrein 45° (imprimable sans support)
    # entrée en V à l'arrière (la languette trouve la rainure seule, ±1,5)
    c -= hull(box(SL_X, 6, -12.6, -12.5, PZ - SL_H - 1.5, PZ + SL_H + 1.5), box(SL_X, 6, -10.5, -10.4, PZ - SL_H, PZ + SL_H))
    return frozen(c)

# ------------------------------------------------------------------ modèles pour les vérifs
def servo_model(dy=0.0, grow=0.0, cable=True):
    zl, zh = ZP - MG['SHAFT'], ZP + MG['B'] - MG['SHAFT']
    zc = (zl + zh) / 2
    y0, y1 = YP - MG['D'] / 2, YP + MG['D'] / 2
    s = box(X_TOP + grow, X_BOT - grow, y0 + grow, y1 - grow, zl + grow, zh - grow)
    s += box(X_TAB + grow, X_TAB + MG['TAB'] - grow, y0 + grow, y1 - grow, zc - MG['A'] / 2 + grow, zc + MG['A'] / 2 - grow)
    s += cylx(2.4, X_TOP - (MG['E'] - MG['C']), X_TOP + 0.5, YP, ZP)
    if cable: s += box(X_BOT - 4.5, X_BOT - 1.0, YP - 1.6, YP + 1.6, zh - 0.5, zh + 2.0)
    return s.translate([0, dy, 0])

def vis_m3(z, head=True):
    s = cyly(1.5, P_Y1 - VIS_L, P_Y1, SX, z)
    if head: s += cyly(2.75, P_Y1, P_Y1 + 3, SX, z)
    return s

def coque_v118():
    return frozen(t16.head_v116())                                              # coque v1.18 (= ce qui est imprimé chez matt)

# v1.20 (21 déc., matt : « on arrête de percer ») : coque neuve = v1.18 + les 2 avant-trous DÉJÀ IMPRIMÉS dans le dos des
# colonnes (Ø2,5 × 14, entrée chanfreinée) + colonnes épaissies vers le cou là où le disque ne passe pas. Visage, dos, cou v1.19,
# disques : inchangés. Cassette v1.20 = tubes Ø3,4 (plus rien à percer).
INS_D, INS_L, PIL_L = 4.0, 6.5, 14.0      # insert laiton M3 à chaud (Ø4 × 6,5) puis passage Ø3,2 pour le bout de la vis
# v1.20b (21 déc., matt : le ruban de l'auréole « vient contre la paroi mais rien pour le coller » → scotch + glu) :
# le ruban (12 mm, dos à 5,9 de la surface) se pose sur un REBORD le long du flanc avant et glisse par l'ARRIÈRE sous
# 6 DOIGTS verticaux (1,2 × 3, partent du haut du flanc avant, imprimés debout : ni pont ni support) qui l'empêchent de tomber.
DOIGTS_X = (-48.0, -28.0, -9.0, 9.0, 28.0, 48.0)
def halo_tenue():
    sh, ya, yb, ob, ow, LJ = g['shell_xz'], g['ya'], g['yb'], g['ob'], g['ow'], g['LJ']
    y0 = ya - LJ - 0.01                                                       # haut du flanc avant existant
    r = sh(2.5, ob - g['LED_PCB'] - 0.1, y0, ya + 1.5)                        # rebord sous le bord avant du ruban (hors des LED)
    for x in DOIGTS_X:
        r += sh(ob + 0.3, ow, y0, yb + 0.5) ^ box(x - 1.5, x + 1.5, 0, 200, 0, 200)
    return r ^ box(-72, 72, 40, 90, g['HH'] - 11.5, 140)

def coque():
    h = t16.head_v116()
    h += hull(box(7.0, COL_X1, 33.2, COL_YB, 2.0, 13.5), box(COL_X0, COL_X1, 31.0, COL_YB, 2.0, 13.5))                            # colonne basse épaissie (disque : z ≥ 14,4 à x ≥ 7) ; paroi de l'insert ≥ 1,8
    h += hull(box(6.5, COL_X1, 33.7, COL_YB, COL_UP_BOT, 50.9), box(COL_X0, COL_X1, 31.0, COL_YB, COL_UP_BOT, 50.9))   # départ à 45° (impression)                     # colonne haute épaissie
    for z in SZ:
        h -= cyly(INS_D / 2, COL_YB - INS_L, COL_YB + 1, SX, z) + cyly(1.6, COL_YB - PIL_L, COL_YB, SX, z)
    h += halo_tenue()
    return frozen(h)

def rot_head(m, a): return t16.rot_head(m, a)
min_gap = t16.min_gap

def verif():
    head, cas, cap = coque(), cassette(), cou_v119()
    dsk, srv = disque(), frozen(servo_model(grow=0.05))
    face = frozen(to_head(g['parts']['tete_visage_BLANC'][0]))
    dos = frozen(to_head(g['parts']['tete_dos_BLANC'][0]))
    capH = frozen(to_head(cap))
    ok = True
    def chk(n, v, lim=0.01):
        nonlocal ok
        ok &= v <= lim
        print(f'  {n:34s} {v:8.3f} {"OK" if v <= lim else "<<< COLLISION"}')
    print(f'--- coque v1.20 vs v1.18 : +{(head - coque_v118()).volume():.0f} mm³ / −{(coque_v118() - head).volume():.0f} mm³ (colonnes + avant-trous)')
    print('--- assemblage au repos (mm³, 0 attendu)')
    for n, a, b in (('coque × cassette', head, cas), ('coque × servo', head, srv), ('coque × disque', head, dsk),
                    ('visage × cassette', face, cas), ('visage × servo', face, srv), ('dos × cassette', dos, cas),
                    ('cassette × servo', cas, srv), ('cassette × disque', cas, dsk), ('servo × disque (hors axe)', srv - cylx(2.5, 0, 20, YP, ZP), dsk),
                    ('cou × disque', capH, dsk), ('cou × cassette', capH, cas), ('cou × servo', capH, srv),
                    ('vis × coque (hors avant-trou)', head - U(*[cyly(2.05, 0, 100, SX, z) for z in SZ]), U(*[vis_m3(z, False) for z in SZ]))):
        chk(n, (a ^ b).volume())
    d, p = min_gap(dsk, capH - box(-30, 30, YP - 10, YP + 10, ZP - 6, ZP + 6))
    print(f'  jeu disque ↔ cou (hors rainure) {d:.2f} mm en {p}')
    d, p = min_gap(dsk, head); print(f'  jeu disque ↔ coque {d:.2f} mm en {p}')
    d, p = min_gap(cas, head); print(f'  jeu cassette ↔ coque {d:.2f} mm en {p}')
    # prise de la languette dans la rainure
    print(f'  languette : {TG_H} dans rainure {2 * SL_H:.2f} (jeu {SL_H - TG_H / 2:.2f}/côté), {5 - TG_X:.1f} mm dans la tige, butée avant à {YP - TG_L / 2 - (YP - SL_STOP):.1f} mm')
    print(f'  axe : boîtier x {X_TOP:.1f}, bout d\'axe x {X_TOP - (MG["E"] - MG["C"]):.1f}, fond d\'alésage x {DB - BORE_D:.1f} (marge {X_TOP - (MG["E"] - MG["C"]) - (DB - BORE_D):.1f})')
    # ---- trajet de montage : cassette + servo + disque glissés de l'arrière (y +40) vers leur place, tête droite
    moving = frozen(cas + servo_model(grow=0.05) + dsk)
    obst = frozen(head + capH)
    worst = 0.0
    for dy in np.arange(45, -0.01, -0.5):
        worst = max(worst, (moving.translate([0, dy, 0]) ^ obst).volume())
    print(f'--- trajet de la cassette (dos → place, 45 mm) : collision max {worst:.3f} mm³'); ok &= worst <= 0.01
    # ---- accès tournevis / clé Allen : cylindre Ø7 (tige + jeu) dans l'axe de chaque vis, de la tête de vis au dos (y 100)
    for z in SZ:
        tool = cyly(3.5, P_Y1 + 3, 104, SX, z)
        v = (tool ^ (head + capH)).volume(); print(f'  outil Ø7 vers la vis z {z} : collision {v:.3f} mm³ (libre sur {104 - P_Y1 - 3:.0f} mm)'); ok &= v <= 0.01
    # ---- perçage : mandrin Ø16 de la perceuse dans l'axe de chaque trou, à partir de y 74 (foret standard ≈ 30 mm utiles)
    for z in SZ:
        v = (cyly(8.0, 74, 130, SX, z) ^ (head + capH)).volume(); print(f'  mandrin Ø16 dès y 74 vers le trou z {z} : collision {v:.3f} mm³'); ok &= v <= 0.01
    # ---- tournevis des vis d'origine du servo (sur la table, le long de x) : rien derrière les pattes
    for z in SCREW_TAB_Z:
        tool = cylx(2.0, X_TAB + MG['TAB'] + 1.5, 80, YP, z)
        v = (tool ^ (cas + servo_model(cable=False))).volume(); print(f'  tournevis Ø4 vers la patte z {z} (sur la table) : {v:.3f} mm³'); ok &= v <= 0.01
    # ---- inclinaison : tête (coque + visage + cassette + servo) autour de l'axe, cou + disque fixes
    print('--- inclinaison :')
    Hd = frozen(h2g(head + face + cas + servo_model(grow=0.05) - cylx(2.6, 0, 20, YP, ZP)))
    Nk = frozen(cap + h2g(dsk))
    for a in (-30, -27.5, -25, -15, 0, 15, 25, 27.5, 30):
        v = (rot_head(Hd, a) ^ Nk).volume()
        dd, pp = min_gap(rot_head(frozen(h2g(cas + head ^ box(5, 30, 30, 75, 0, 55))), a), frozen(h2g(dsk)), 30000)
        print(f'  {a:+6.1f}°  collision {v:7.3f} mm³   jeu disque ↔ cassette/colonnes {dd:5.2f} mm')
        if abs(a) <= 25: ok &= v <= 0.01
    print('BILAN :', 'OK' if ok else 'PROBLÈME')
    return ok

# ------------------------------------------------------------------ export
def to_print(m, mode):
    # v1.20c : h2g = repère RÉEL (le repère tête est en miroir : sans h2g la cassette v1.19/v1.20 sortait EN MIROIR)
    t = v14.tm(h2g(m)); R = trimesh.transformations.rotation_matrix
    if mode == 'cassette': t.apply_transform(R(math.radians(90), [1, 0, 0]))      # debout, face ARRIÈRE (y 72) sur le plateau : tout est extrudé en y
    if mode == 'disque': t.apply_transform(R(math.radians(90), [0, 1, 0]))         # moyeu (x 14,4) sur le plateau, languette en haut
    t.apply_translation([-t.bounds[:, 0].mean(), -t.bounds[:, 1].mean(), -t.bounds[0, 2]])
    return t

def export():
    os.makedirs(OUT, exist_ok=True)
    out = {}
    out['cassette_servo_tete_v1_20c_GRIS'] = to_print(cassette(), 'cassette')
    ds = []
    for k, b in enumerate((4.2, 4.35, 4.5, 4.65)):
        t = to_print(disque(b, k + 1), 'disque'); t.apply_translation([k * 21.0, 0, 0]); ds.append(t)
    out['disque_servo_tete_x4_GRIS'] = trimesh.util.concatenate(ds)
    out['cou_chapeau_v1_19_GRIS'] = v14.tm(v14.place(cou_v119()))
    t = v14.tm(h2g(coque())); t.apply_transform(   # = orient 'tete' de v1_18_finale (avant sur le plateau)
        trimesh.transformations.rotation_matrix(math.radians(-90), [1, 0, 0]))
    t.apply_translation([-t.bounds[:, 0].mean(), -t.bounds[:, 1].mean(), -t.bounds[0, 2]])
    out['tete_coque_v1_20_IVOIRE'] = t
    for n, t in out.items():
        t.export(os.path.join(OUT, n + '.stl'))
        print(f'{n:30s} {t.volume / 1000:6.1f} cm³  taille {np.round(t.bounds[1] - t.bounds[0], 1)}  étanche={t.is_watertight}')

# ------------------------------------------------------------------ rendus (pyvista)
def rendus():
    import pyvista as pv
    import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
    os.makedirs(REN, exist_ok=True)
    def pvm(m):
        t = v14.tm(frozen(m)); f = np.hstack([np.full((len(t.faces), 1), 3), t.faces]).ravel()
        return pv.PolyData(np.asarray(t.vertices), f)
    GRIS, IVOIRE, NAVY, NOIR, OR, ROUGE = '#8e959c', '#efe9da', '#2e4a8f', '#26282b', '#d4a72c', '#c0392b'
    head, cas, cap = coque(), cassette(), frozen(to_head(cou_v119()))
    dsk, srv = disque(), servo_model()
    cut = box(-2, 90, 20, 105, -1, 72)                                   # moitié droite, sans le dessus
    headc = frozen(head ^ cut)
    capc = frozen(cap ^ box(-40, 40, 20, 90, -30, 40))
    def vis(z, dy=0.0): return vis_m3(z).translate([0, dy, 0])
    def vis_tab(z, dx):
        return cylx(0.9, X_TAB + MG['TAB'] - 6 + dx, X_TAB + MG['TAB'] + dx, YP, z) + cylx(1.9, X_TAB + MG['TAB'] + dx, X_TAB + MG['TAB'] + 1.5 + dx, YP, z)
    cam = [(150, 190, 120), (22, 55, 22), (0, 0, 1)]
    shots = []
    def shot(name, items, campos=cam, zoom=1.0):
        p = pv.Plotter(off_screen=True, window_size=(1000, 800)); p.set_background('white')
        for m, col, op in items: p.add_mesh(pvm(m), color=col, opacity=op, smooth_shading=False, specular=0.15)
        p.camera_position = campos; p.camera.zoom(zoom)
        fn = os.path.join(REN, f'_{name}.png'); p.screenshot(fn); p.close(); shots.append(fn)
    bench = [(100, -60, 90), (25, 52, 25), (0, 0, 1)]
    # 1. sur la table : servo → cassette, 2 vis d'origine
    shot('1', [(cas, GRIS, 1), (srv.translate([28, 0, 0]), NAVY, 1)] + [(vis_tab(z, 40), OR, 1) for z in SCREW_TAB_Z], bench, 1.1)
    # 2. disque sur l'axe, languette horizontale
    shot('2', [(cas, GRIS, 1), (srv, NAVY, 1), (dsk.translate([-14, 0, 0]), NOIR, 1),
               (cylx(1.0, -16, -11, YP, ZP) + cylx(2.0, -18, -16, YP, ZP), OR, 1)], [(-90, -50, 70), (8, 52, 25), (0, 0, 1)], 1.15)
    # 3. glisser par le dos (tête coupée pour voir)
    shot('3', [(headc, IVOIRE, 0.35), (capc, GRIS, 1), (cas.translate([0, 40, 0]), GRIS, 1),
               (srv.translate([0, 40, 0]), NAVY, 1), (dsk.translate([0, 40, 0]), NOIR, 1)], cam, 1.0)
    # 4. 2 vis M3×25 par l'arrière
    shot('4', [(headc, IVOIRE, 0.35), (capc, GRIS, 1), (cas, GRIS, 1), (srv, NAVY, 1), (dsk, NOIR, 1)] +
              [(vis(z, 22), OR, 1) for z in SZ] + [(cyly(1.2, P_Y1 + 30, P_Y1 + 60, SX, z) + cyly(5, P_Y1 + 60, P_Y1 + 85, SX, z), ROUGE, 1) for z in SZ[1:]],
         [(160, 230, 110), (22, 62, 25), (0, 0, 1)], 1.0)
    titles = ['1. Sur la table : servo dans la fenetre,\n    2 vis d\'origine (tournevis normal)',
              '2. Disque sur l\'axe (celui qui serre) :\n    vis du palonnier + 1 goutte de colle.\n    Languette a plat (horizontale)',
              '3. Dos de tete enleve, tete droite :\n    glisser la cassette vers l\'avant.\n    La languette entre dans la rainure du cou',
              '4. 2 vis M3 x 25 par l\'arriere\n    (cle Allen 2,5). Brancher, remettre le dos.\n    Demonter = l\'inverse']
    fig, axs = plt.subplots(2, 2, figsize=(16, 13))
    for ax, fn, t in zip(axs.ravel(), shots, titles):
        ax.imshow(plt.imread(fn)); ax.axis('off'); ax.set_title(t, fontsize=17, loc='left', fontweight='bold')
    fig.suptitle('Claudy v1.19 - cassette du servo de tete (coque et visage gardes, cou a reimprimer)\n'
                 'Une seule fois avant : percer 2 trous O2,5 dans le dos des 2 colonnes, guides par les tubes de la cassette,\npuis repercer la cassette seule a O3,5', fontsize=18)
    fig.tight_layout(); fig.savefig(os.path.join(REN, 'montage_cassette_tete.png'), dpi=80); plt.close(fig)
    for fn in shots: os.remove(fn)
    # vue d'ensemble seule (cassette en place)
    p = pv.Plotter(off_screen=True, window_size=(1300, 1000)); p.set_background('white')
    for m, col, op in ((headc, IVOIRE, 0.3), (capc, GRIS, 1), (cas, GRIS, 1), (srv, NAVY, 1), (dsk, NOIR, 1), (vis(SZ[0]) + vis(SZ[1]), OR, 1)):
        p.add_mesh(pvm(m), color=col, opacity=op, smooth_shading=False, specular=0.15)
    p.camera_position = [(140, 200, 95), (15, 55, 25), (0, 0, 1)]
    p.add_text('v1.19 : cassette (gris) + servo (bleu) + disque a languette (noir) dans la rainure du cou.\n2 vis M3x25 (or) vissees depuis l\'arriere dans les 2 colonnes de la coque v1.18.', font_size=12, color='black')
    p.screenshot(os.path.join(REN, 'cassette_en_place.png')); p.close()

if __name__ == '__main__':
    what = sys.argv[1:] or ['stl', 'verif']
    if 'stl' in what: export()
    if 'verif' in what: verif()
    if 'rendus' in what: rendus()
