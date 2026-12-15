"""Claudy v1.18 — bras « baïonnette + aimants » (choix de matt, 15 déc.).

Principe (côté droit, +x ; le gauche est le miroir) :
- BOUCHON D'ÉPAULE (gris) : le servo MG90S / MF90 s'y visse sur la table (2 vis d'origine). On entre le bouchon dans le
  trou rond du torse, servo penché de 40°, puis on tourne de 40° : 3 ergots passent derrière l'anneau du torse (baïonnette),
  une languette souple clique dans un creux (anti-retour), des butées arrêtent la rotation. Pas de clip précis, pas de colle.
- DISQUE (gris) : vissé sur le palonnier du servo (vis centrale d'origine) ; 3 dents en V + 3 aimants 6×3.
- BRAS (ivoire) : dôme d'épaule + aileron, 3 aimants 6×3 + 3 rainures en V dessous. Il se pose et se colle tout seul.
  Si on force le bras, les dents en V le soulèvent contre les aimants : il saute d'un cran (ou se décroche) au lieu
  de casser les pignons du servo. Le poids du bras (≈ 20 g) est négligeable pour l'axe.
- MAIN (rouge) + RIVET (rouge) : comme avant.
Tout s'imprime sans support. Lancer : python3 v1_18_bras.py <piece|verif>  (une pièce par processus).
"""
import os, sys, math
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import v1_14_servos as v14
import v1_16d_cou_verrou as c16
g = v14.g
M = g['M'] if 'M' in g else None
from manifold3d import Manifold as M, CrossSection as CS
box, cylx, cylz, hull, U = g['box'], g['cylx'], g['cylz'], g['hull'], g['U']
MG, ZS = g['MG'], g['ZS']
torso_out = g['torso_out']

# ------------------------------------------------------------------ cotes
SEAT = 59.0                    # face d'appui (plane) de l'anneau du torse, côté extérieur
BOSS0 = 53.0                   # face arrière de l'anneau (6 mm d'épaisseur)
R_HOLE = 24.8                  # trou de l'anneau
R_TUBE = 24.5                  # tube du bouchon (le servo, pattes comprises, tient dans r 22,5)
R_LUG = 27.5                   # ergots
R_NOTCH = 27.9                 # encoches de passage
LUG_W, NOTCH_W = 22.0, 27.0    # largeur angulaire (°)
LUG_A = (90.0, 210.0, 330.0)   # ergots/encoches à l'entrée (angle dans le plan yz : y = r cos, z = r sin)
TURN = 40.0                    # quart de tour (40°)
R_FL = 27.4                    # collerette du bouchon (x SEAT → SEAT + 2)
FL1 = SEAT + 2.0
HT = FL1                       # dessus du boîtier du servo, à fleur de la collerette
F_REEL = v14.F_REEL
TT = HT - (MG['C'] - F_REEL - MG['TAB']); TB = TT - MG['TAB']        # pattes
HB = HT - MG['C']
ZH0, ZH1 = ZS - (MG['B'] - MG['SHAFT']), ZS + MG['SHAFT']              # boîtier (z)
ZT0, ZT1 = ZH0 - (MG['A'] - MG['B']) / 2, ZH1 + (MG['A'] - MG['B']) / 2   # pattes (z)
W2 = 6.2
SH_TIP = HT + (MG['E'] - MG['C'])
D0, D1 = HT + 0.4, HT + 5.4    # disque (x)
ARM0 = D1 + 0.2                # face intérieure du bras (plan d'impression)
R_ARM = 33.0                   # dôme d'épaule
R_CONE0 = R_NOTCH              # creux conique de l'épaule : r 27,9 à x SEAT, puis 45° vers l'extérieur
MAG_R, MAG_D, MAG_H = 12.0, 6.3, 3.0
MAG_DEPTH = 4.2                # aimant 1,2 sous la surface : entrefer ≈ 2,6 → débrayage avant le couple de calage du servo
TEETH_A = (30.0, 150.0, 270.0); MAG_A = (90.0, 210.0, 330.0)
TOOTH_H = 1.5
TONGUE_A = 30.0; BUMP_R = 26.0  # languette anti-retour (position verrouillée)
HORN_A = 30.0                  # palonnier orienté sous une dent (loin des aimants)
AXH = ARM0                     # plan des mains (face plate)

def tear_x(r, x0, x1, up=True, y=0.0, z=ZS):
    """Cylindre d'axe x en goutte (pointe en haut si up) : imprimable debout (torse) sans support."""
    k = r * math.sqrt(2.0)
    p = box(x0, x1, y - 0.01, y + 0.01, z + (k if up else -k) - 0.01, z + (k if up else -k) + 0.01)
    return hull(cylx(r, x0, x1, y, z), p)

def sector(r0, r1, x0, x1, a_c, w):
    """Secteur annulaire autour de l'axe (x, y=0, z=ZS), centré sur l'angle a_c (°), largeur w (°)."""
    ring = cylx(r1, x0, x1, 0, ZS) - cylx(r0, x0 - 1, x1 + 1, 0, ZS)
    H = lambda th: rot(box(x0 - 1, x1 + 1, -100, 100, ZS, ZS + 100), th)     # demi-espace à gauche du rayon d'angle th
    a1, a2 = a_c - w / 2, a_c + w / 2
    wedge = H(a1) ^ H(a2 + 180.0)
    return ring ^ wedge

def rot(m, a):
    """Rotation autour de l'axe de l'épaule (x, à z = ZS)."""
    return m.translate([0, 0, -ZS]).rotate([a, 0, 0]).translate([0, 0, ZS])

# ------------------------------------------------------------------ servo (repère global, verrouillé)
def servo_body(cable=True):
    b = box(HB, HT, -W2, W2, ZH0, ZH1) + box(TB, TT, -W2, W2, ZT0, ZT1)
    b += cylx(2.4, HT, SH_TIP, 0, ZS) + cylx(5.9, HT - 0.1, HT + 0.3, 0, ZS)
    if cable: b += box(HB + 2, HB + 6, -1.6, 1.6, ZH0 - 3, ZH0 + 0.1)          # départ du câble (bout bas du boîtier)
    return b

# ------------------------------------------------------------------ torse
def boss():
    """Anneau intérieur (x BOSS0..paroi) en goutte vers le BAS (dessous à 45°), soudé à la paroi."""
    return tear_x(32.0, BOSS0, 70.0, up=False) ^ torso_out

def shoulder_cut():
    c = tear_x(R_HOLE, BOSS0 - 5, SEAT + 0.01, up=True) ^ box(0, 100, -50, 50, 0, ZS + R_HOLE + 4.0)   # trou en goutte (sans support), pointe tronquée : ne perce pas la peau au-dessus de l'épaule
    for a in LUG_A:
        c += sector(R_HOLE - 1, R_NOTCH, BOSS0 - 5, SEAT + 0.01, a, NOTCH_W)          # encoches de passage des ergots
    c += M.cylinder(3.0 + 0.01, R_HOLE, R_HOLE + 3.0, 96).rotate([0, -90, 0]).translate([BOSS0 + 3.0, 0, ZS])   # chanfrein 45° derrière (appui des ergots)
    c += M.cylinder(20.0, R_CONE0, R_CONE0 + 20.0, 128).rotate([0, 90, 0]).translate([SEAT, 0, ZS])          # creux conique 45° de l'épaule
    c += M.sphere(1.0, 32).translate([SEAT + 0.1, BUMP_R * math.cos(math.radians(TONGUE_A)), ZS + BUMP_R * math.sin(math.radians(TONGUE_A))])  # creux du cliquet
    return c

def stops():
    """Butées derrière l'anneau : la rotation de 40° s'arrête quand l'ergot les touche."""
    s = M()
    for a in LUG_A:
        s += sector(R_HOLE + 0.3, 30.5, BOSS0 - 2.5, BOSS0 + 0.5, a + TURN + LUG_W / 2 + 0.6 + 4.0, 8.0)
    return s

def torso_v118():
    t = g['parts']['torse_BLANC'][0] + v14.mpu_rails()
    for sx in (1, -1):
        add = boss() + stops()
        cut = shoulder_cut()
        if sx < 0: add, cut = add.mirror([1, 0, 0]), cut.mirror([1, 0, 0])
        t = t + add - cut
    return t - c16.holes()

# ------------------------------------------------------------------ bouchon d'épaule (repère verrouillé)
_dbg = []
def plug():
    j = 0.25
    p = cylx(R_FL, SEAT, FL1, 0, ZS)                                                    # collerette
    p += cylx(R_TUBE, TT, SEAT + 0.01, 0, ZS)                                          # tube (de la face des pattes à la collerette)
    p -= cylx(R_TUBE - 1.6, TT - 1, SEAT, 0, ZS) - box(TT, SEAT, -W2 - 2.2, W2 + 2.2, ZT0 - 3, ZT1 + 3)   # tube creux sauf autour du servo
    # ergots : face avant conique 45° (parallèle au chanfrein de l'anneau, jeu 0,3), dos plat (imprimés au-dessus de la collerette)
    lug_pts = [(R_TUBE - 0.5, BOSS0 - 3.0), (R_LUG, BOSS0 - 3.0), (R_LUG, BOSS0 - 0.3), (R_TUBE - 0.5, BOSS0 + 2.7)]   # (r, x) sens direct
    lug_solid = M.revolve(CS([lug_pts]), 96)
    lug_solid = lug_solid.rotate([0, 90, 0]).translate([0, 0, ZS])
    for a in LUG_A:
        p += lug_solid ^ sector(R_TUBE - 1, R_LUG + 1, BOSS0 - 4, BOSS0 + 4, a + TURN, LUG_W)
    p += cylx(R_TUBE, BOSS0 - 3.0, TT + 0.01, 0, ZS) - cylx(R_TUBE - 1.6, BOSS0 - 4, TT + 1, 0, ZS)   # tube jusqu'aux ergots
    # logement du servo : boîtier traverse la collerette ; poteaux sous la collerette pour les 2 vis des pattes
    p -= box(HB - 1, HT + 1, -W2 - j, W2 + j, ZH0 - j, ZH1 + j)
    p -= box(TB - 3, TT, -W2 - j, W2 + j, ZT0 - j, ZT1 + j)                             # pattes (contre la face TT)
    p -= box(HB + 1, HB + 7, -2.2, 2.2, ZH0 - 6, ZH0)                                   # câble
    for z in (ZT0 + 2.4, ZT1 - 2.4):
        p -= cylx(0.9, TT - 1, TT + 7, 0, z)                                           # avant-trous Ø1,8 des vis d'origine
    # languette anti-retour : fendue sur 3 côtés (12 mm de long, 2 d'épaisseur : fléchit de 0,6 sans casser), bossage Ø1,6 vers l'anneau
    ta = math.radians(TONGUE_A); u = (math.cos(ta), math.sin(ta)); v = (-u[1], u[0])
    def at(r, s, x0, x1, hw=0.4):
        cx, cz = r * u[0] + s * v[0], r * u[1] + s * v[1]
        return cylx(hw, x0, x1, cx, ZS + cz)
    slot = M()
    for s in (-3.0, 3.0):
        slot += hull(at(15.0, s, SEAT - 1, FL1 + 1), at(R_FL + 1, s, SEAT - 1, FL1 + 1))
    tongue_zone = hull(at(15.0, -2.6, SEAT - 1, FL1 + 1, 0.01), at(15.0, 2.6, SEAT - 1, FL1 + 1, 0.01),
                       at(R_FL + 1, -2.6, SEAT - 1, FL1 + 1, 0.01), at(R_FL + 1, 2.6, SEAT - 1, FL1 + 1, 0.01))
    p -= slot
    p -= (tongue_zone ^ box(SEAT - 1, SEAT + 1.2, -40, 40, 0, 300)) ^ (cylx(R_TUBE + 0.4, SEAT - 2, FL1 + 2, 0, ZS) - cylx(15.0, SEAT - 2, FL1 + 2, 0, ZS))   # libre au-dessus du tube
    bump = M.sphere(0.8, 24).translate([SEAT, BUMP_R * u[0], ZS + BUMP_R * u[1]]) ^ box(SEAT - 1, SEAT, -60, 60, 0, 300)
    p += bump
    return U(*[c for c in p.decompose() if c.volume() > 50])

# ------------------------------------------------------------------ disque (vissé sur le palonnier)
def disc():
    R_D = 19.0
    d = cylx(R_D, D0, D1, 0, ZS)
    for a in TEETH_A:                                                                  # dents en V (flancs 45°)
        aa = math.radians(a); c, s = math.cos(aa), math.sin(aa)
        prof = CS([[(-TOOTH_H, 0.0), (0.0, TOOTH_H), (TOOTH_H, 0.0)]]).extrude(R_D - 1.5 - 5.0)   # (u, v) ; extrudé le long de w
        tooth = prof.rotate([0, 90, 0])                                                # w → x ? on construit plutôt par hull :
        tooth = hull(box(D1 - 0.01, D1, -TOOTH_H, TOOTH_H, 5.0, R_D - 1.5), box(D1, D1 + TOOTH_H, -0.01, 0.01, 5.0, R_D - 1.5))
        tooth = tooth.translate([0, 0, 0]).rotate([a - 90, 0, 0]).translate([0, 0, ZS])
        d += tooth
    d -= cylx(1.1, D0 - 1, D1 + 2, 0, ZS) + cylx(2.3, D1 - 1.5, D1 + 2, 0, ZS)          # vis centrale du palonnier (tête noyée)
    # palonnier simple : moyeu Ø6,92 (jeu 0,25) + bras (1,35 d'épaisseur, ≈ 16 du centre au bout), sous la face
    ha = math.radians(HORN_A)
    hub = cylx(3.71, D0 - 1, D0 + 3.6, 0, ZS)
    armh = hull(cylx(2.95, D0 - 1, D0 + 3.6, 0, ZS), cylx(2.25, D0 - 1, D0 + 3.6, 16.4 * math.cos(ha), ZS + 16.4 * math.sin(ha)))
    d -= hub + armh
    for a in MAG_A:
        aa = math.radians(a)
        d -= cylx(MAG_D / 2, D1 - MAG_DEPTH, D1 + 1, MAG_R * math.cos(aa), ZS + MAG_R * math.sin(aa))
    return d

# ------------------------------------------------------------------ bras + main
def arm():
    a0 = ARM0
    dome = M.revolve(CS([[(0, 0), (R_ARM, 0), (R_ARM, 1.2), (R_ARM - 3.0, 5.5), (R_ARM - 9.0, 9.0), (0, 10.0)]]), 128)
    dome = dome.rotate([0, 90, 0]).rotate([180, 0, 0]) if False else M.revolve(CS([[(0, 0), (R_ARM, 0), (R_ARM, 1.2), (R_ARM - 3.0, 5.5), (R_ARM - 9.0, 9.0), (0, 10.0)]]), 128)
    dome = dome.rotate([0, 90, 0])                    # axe z → axe x (le profil v devient −x)
    dome = dome.translate([a0, 0, ZS])
    # aileron : 2 sections arrondies (face intérieure plane, dessus en pente douce), jusqu'à la main
    def sec(w, h, z, t):
        return hull(cylx(h, a0, a0 + 0.01, 0, z) ^ box(a0 - 1, a0 + 1, -w, w, z - h, z + h),
                    cylx(h - 3.0, a0 + t - 0.01, a0 + t, 0, z) ^ box(a0 + t - 1, a0 + t + 1, -w + 3, w - 3, z - h, z + h))
    fl = hull(cylx(14.0, a0, a0 + 0.01, 0, ZS - 22), cylx(11.0, a0 + 8.0, a0 + 8.01, 0, ZS - 22),
              cylx(11.0, a0, a0 + 0.01, 0, ZS - 44), cylx(8.0, a0 + 7.0, a0 + 7.01, 0, ZS - 44))
    a = hull(dome, fl)
    hand_cav = M.sphere(1.0, 192).scale([7.8, 12.8, 15.8]).translate([AXH, 0, ZS - 54])
    a -= hand_cav
    for t in TEETH_A:                                                                  # rainures en V (jeu 0,2)
        groove = hull(box(a0 - 0.01, a0, -TOOTH_H - 0.25, TOOTH_H + 0.25, 4.5, 18.0), box(a0, a0 + TOOTH_H + 0.25, -0.25, 0.25, 4.5, 18.0))
        a -= groove.rotate([t - 90, 0, 0]).translate([0, 0, ZS])
    for t in MAG_A:
        aa = math.radians(t)
        a -= cylx(MAG_D / 2, a0 - 1, a0 + MAG_DEPTH, MAG_R * math.cos(aa), ZS + MAG_R * math.sin(aa))
    a -= cylx(2.25, a0 + 5.8, a0 + 11, 0, ZS)                                         # trou du rivet rouge (déco, au centre du dôme)
    return a

def hand():
    return M.sphere(1.0, 192).scale([7.5, 12.5, 15.5]).translate([AXH, 0, ZS - 54]) ^ box(AXH, AXH + 20, -20, 20, 0, 200)

def rivet():
    return cylx(4.0, 0, 2.0) + cylx(2.2, -4.5, 0.01)

# ------------------------------------------------------------------ export / vérifs
def to_tm(m):
    import numpy as np, trimesh
    mm = m.to_mesh(); return trimesh.Trimesh(np.asarray(mm.vert_properties)[:, :3], np.asarray(mm.tri_verts), process=False)
def flat(m, face_x_down):
    """Pose la face plane d'équerre à x sur le plateau : face x = min (face_x_down = 'min') ou x = max."""
    import trimesh, numpy as np
    t = to_tm(m)
    R = trimesh.transformations.rotation_matrix(math.radians(-90 if face_x_down == 'min' else 90), [0, 1, 0])
    t.apply_transform(R)
    t.apply_translation([-t.bounds[:, 0].mean(), -t.bounds[:, 1].mean(), -t.bounds[0, 2]])
    return t

OUT = os.path.join(HERE, '..', 'stl', 'v1_18')
if __name__ == '__main__':
    part = sys.argv[1] if len(sys.argv) > 1 else 'verif'
    os.makedirs(OUT, exist_ok=True)
    out = {}
    if part == 'torse':   out['torse_v1_18_IVOIRE'] = to_tm(torso_v118())
    if part == 'bouchon':
        p = plug(); out['bouchon_epaule_droit_GRIS'] = flat(p, 'max'); out['bouchon_epaule_gauche_GRIS'] = flat(p.mirror([1, 0, 0]), 'min')   # collerette sur le plateau
    if part == 'disque':  out['disque_aimants_x2_GRIS'] = flat(disc(), 'min')            # dents vers le haut
    if part == 'bras':
        a = arm(); out['bras_droit_v1_18_IVOIRE'] = flat(a, 'min'); out['bras_gauche_v1_18_IVOIRE'] = flat(a.mirror([0, 1, 0]), 'min')
    if part == 'mains':
        h = hand(); out['main_droite_v1_18_ROUGE'] = flat(h, 'min'); out['main_gauche_v1_18_ROUGE'] = flat(h.mirror([0, 1, 0]), 'min')
    if part == 'rivets': out['rivets_x2_ROUGE'] = flat(rivet(), 'max')
    for n, t in out.items():
        t.export(os.path.join(OUT, n + '.stl')); print(n, round(t.volume / 1000, 1), 'cm³', t.bounds.round(1).tolist(), 'étanche', t.is_watertight)
    if part == 'verif':
        t = torso_v118(); p = plug(); s = servo_body(); d = disc(); a = arm()
        print('bouchon × torse (verrouillé)', round((t ^ p).volume(), 3))
        print('servo × torse', round((t ^ s).volume(), 3), ' servo × bouchon', round((s ^ p).volume(), 3))
        print('disque × bouchon', round((d ^ p).volume(), 3), ' disque × torse', round((d ^ t).volume(), 3))
        print('bras × disque', round((a ^ d).volume(), 3), ' main × bras', round((hand() ^ a).volume(), 3))
        worst = 0
        for k in range(0, 41, 5):                                                     # rotation baïonnette
            ang = -TURN + k
            v = (rot(p + s, ang) ^ t).volume(); worst = max(worst, v)
            print(f'  rotation {ang:+5.1f}°  bouchon+servo × torse {v:.3f}')
        for dx in (12, 8, 4, 1):                                                      # entrée droite (servo penché de 40°)
            v = (rot(p + s, -TURN).translate([dx, 0, 0]) ^ t).volume(); worst = max(worst, v)
            print(f'  entrée +{dx} mm  {v:.3f}')
        for ang in range(-90, 91, 15):                                                # le bras tourne (servo)
            v = (rot(a + hand(), ang) ^ t).volume(); worst = max(worst, v)
            print(f'  bras {ang:+4d}°  × torse {v:.3f}')
        print('pire', round(worst, 3))
