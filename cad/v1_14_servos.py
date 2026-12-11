"""Claudy v1.14 — nouvelles fixations des servos (épaules + cou), sans toucher à la tête v1.12.
- Module d'épaule : le MG90S se visse (2 vis d'origine) dans un petit cadre gris, sur la table ; le module entre dans le torse
  PAR LE CÔTÉ, par le trou d'épaule agrandi vers le bas (fente 12,9 mm, gabarit fourni) et se pose sur sa collerette.
- Bras v1.14 : tourillon Ø23,9 qui tourne dans le trou Ø24,4 du torse = palier. Le servo ne porte plus le bras, il le tourne.
  Palonnier simple raccourci à 10 mm de l'axe.
- Chapeau de cou : il tourne SUR le bord du col (le poids de la tête va sur le torse, pas sur l'axe du servo) ; le palonnier
  double (≤ 44 mm) coulisse dans une fente verticale → aucune charge axiale sur le servo, hauteur réelle du palonnier sans importance.
Lancer : python3 v1_14_servos.py  (manifold3d 3.x ; la 4.x casse gen_claude.py) → ../stl/v1_14/*.stl
"""
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(HERE, 'gen_claude.py'), encoding='utf-8').read()
g = {'__file__': os.path.join(HERE, 'gen_claude.py'), '__name__': 'gen'}
code = src[:src.index('# =================================================================== TÊTE')]
# v1.14 : les vieilles colonnes rainurées des épaules (servos glissés par le bas) disparaissent du torse
a = code.index("for sx in (-1, 1):\n    cols = U(")
b = code.index("    torso -= pk if sx > 0 else pk.mirror([1, 0, 0])\n") + len("    torso -= pk if sx > 0 else pk.mirror([1, 0, 0])\n")
code = code[:a] + "pass  # v1.14 : épaules → modules montés par l'extérieur (v1_14_servos.py)\n" + code[b:]
# v1.14 : haut du col = siège conique à 45° (r 25 → 27) sur lequel tourne le chapeau du cou (ancienne lèvre Ø46,4 supprimée)
_lip = "(RK - 3, ZT - 2.6), (RK - 4.8, ZT + 0.01)"
assert _lip in code
code = code.replace(_lip, "(RK - 3, ZT - 2.0), (RK - 1.0, ZT + 0.01)")
exec(compile(code, 'gen_claude', 'exec'), g)
globals().update({k: v for k, v in g.items() if not k.startswith('__')})
import numpy as np, trimesh
ZS = g['ZS']; MG = g['MG']
HT = 61.0                         # dessus du boîtier (comme v1.13 : axe et bras inchangés)
SH_TIP = HT + (MG['E'] - MG['C']) # 64.7
HB = HT - MG['C']                 # fond du boîtier 32.6
TT = HT - (MG['C'] - MG['F'] - MG['TAB']); TB = TT - MG['TAB']   # pattes 51.1..53.6
W2 = 6.2                          # demi-largeur boîtier
ZH0, ZH1 = ZS - (MG['B'] - MG['SHAFT']), ZS + MG['SHAFT']        # boîtier en z : ZS-16.9 .. ZS+5.9
ZT0, ZT1 = ZH0 - (MG['A'] - MG['B']) / 2, ZH1 + (MG['A'] - MG['B']) / 2   # pattes
WIN_Y = 6.45; WIN_Z0, WIN_Z1 = ZT0 - 2.3, ZT1 + 2.6

def servo_body():
    b = box(HB, HT, -W2, W2, ZH0, ZH1) + box(TB, TT, -W2, W2, ZT0, ZT1)
    b += cylx(2.4, HT, SH_TIP, 0, ZS) + cylx(5.9, HT - 0.1, HT + 0.0, 0, ZS)
    return b

window = cylx(12.2, 55, 72, 0, ZS) + box(55, 72, -WIN_Y, WIN_Y, WIN_Z0, WIN_Z1)
torso_out = g['torso_out']
skin_zone = torso_out - cylz(63.6, 0, 300)             # coquille r 63.6..66 (zone verticale)

def module():
    """Module d'épaule droit (repère global). Imprimé couché sur le flanc (y = -6 sur le plateau) : sans support."""
    fw = 0.15                                          # jeu dans la fenêtre
    HW = 6.25                                          # demi-largeur 6,25 partout (fenêtre 12,9) → imprimé sur le flanc, à plat
    inner = box(55, 72, -HW, HW, WIN_Z0 + fw, WIN_Z1 - fw)
    # peau (dans la fenêtre) + collerette du bas (dépasse de 1,0, recouvre 2 mm sous la fenêtre) en UNE seule pièce
    fz = box(64.0, 67.0, -HW, HW, WIN_Z0 - 2.0, ZS) - cylx(13.4, 50, 80, 0, ZS)
    zone = box(63.0, 67.0, -HW, HW, WIN_Z0 - 2.0, WIN_Z1 - fw)
    front = (zone - cylz(63.6, 0, 300)) ^ (torso_out + fz)
    front = front - box(60, 70, -10, 10, WIN_Z0 - 3, WIN_Z0 + fw) + ((fz - torso_out) ^ box(60, 70, -10, 10, WIN_Z0 - 3, WIN_Z0 + fw))   # sous la fenêtre : collerette seule, posée sur la peau du torse
    skin = front - cylx(12.2, 50, 80, 0, ZS)
    fl = None
    W = HW
    bp = box(TT, 64.2, -W, W, WIN_Z0 + fw, ZH0 - 0.3)                                   # poteau de la patte du bas
    tp = box(TT, 61.6, -W, W, ZH1 + 0.3, WIN_Z1 - fw)                                   # poteau de la patte du haut
    top_bar = box(HB - 3.0, TT + 0.5, -W, W, ZT1 + 0.3, WIN_Z1 - fw)
    spine = box(HB - 3.0, HB - 0.3, -W, W, WIN_Z0 + fw, WIN_Z1 - fw)
    bot_bar = box(HB - 3.0, TT + 0.5, -W, W, WIN_Z0 + fw, ZT0 - 0.3) - box(HB - 4, TB, -2.8, 2.8, WIN_Z0, ZT0)   # fente du câble
    m = U(skin, bp, tp, top_bar, spine, bot_bar)
    for z in (ZT0 + 2.4, ZT1 - 2.4):                   # avant-trous des vis d'origine MG90S (entraxe 27,7)
        m -= cylx(0.8, TB - 1, TT + 8, 0, z)
    m -= cylx(12.2, 61.7, 80, 0, ZS)                   # alésage du palier (continuité avec le trou Ø24,4 du torse)
    return U(*[c for c in m.decompose() if c.volume() > 100])   # le copeau au-dessus du trou est retiré

def gabarit():
    """Gabarit de découpe (plat, 1,6) : l'anneau se plante dans le trou Ø24,4 de l'épaule, on trace l'intérieur de la fenêtre."""
    p = box(0, 1.6, -13, 13, WIN_Z0 - 8, WIN_Z1 + 6)
    win = box(-1, 3, -WIN_Y, WIN_Y, WIN_Z0, WIN_Z1)
    ring = (cylx(12.0, -2.5, 0.01, 0, ZS) - cylx(10.6, -3, 1, 0, ZS)) - box(-3, 1, -WIN_Y - 0.6, WIN_Y + 0.6, 0, 300)
    return (p - win + ring)

def torso_cut():
    return g['parts']['torse_BLANC'][0] - window - window.mirror([1, 0, 0])

PAD_R = 61.6                                           # renfort intérieur de l'épaule : paroi 4,4 autour du palier
def torso_v114():
    """Torse v1.14 : sans colonnes d'épaule ; fenêtre (trou Ø24,4 + fente 12,9 vers le bas) dans un renfort de 4,4 mm
    qui sert de palier au tourillon du bras et de guide au module. Dessous du renfort à 45° (imprimé debout, sans support)."""
    t = g['parts']['torse_BLANC'][0]
    pad = box(50, 70, -17, 17, ZS - 27, ZS + 15) ^ (cylz(64.6, 0, 300) - cylz(PAD_R, 0, 300))   # noyé dans la paroi (r 63,6..64,6)
    pad -= cylz(64.7, ZS - 25.1, ZS - 20, r2=59.6) + cylz(64.7, ZS - 40, ZS - 25.1)    # dessous à 45°
    for sx in (1, -1):
        p = pad if sx > 0 else pad.mirror([1, 0, 0])
        t += p
    return t - window - window.mirror([1, 0, 0])

def arm_v114():
    AX = 67.5
    s2 = lambda w: hull(cylx(w / 2, 0, 0.01, 0, 0), cylx(w / 2, 0, 0.01, 0, -41))
    a = hull(s2(22).translate([AX, 0, ZS]), s2(22).translate([AX + 7, 0, ZS]), s2(14).translate([AX + 11, 0, ZS]))
    a += cylx(11.95, 62.0, AX + 0.1, 0, ZS)                         # tourillon Ø23,9 qui tourne dans l'alésage Ø24,4
    a -= cylx(4.2, 61.9, 66.0, 0, ZS) + box(61.9, 64.3, -3.1, 3.1, ZS - 10.2, ZS)   # palonnier simple raccourci à 10 mm
    a -= cylx(2.4, 60, 90, 0, ZS)
    hand_cav = M.sphere(1.0, 192).scale([7.8, 12.8, 15.8]).translate([AX, 0, ZS - 54])
    return a - hand_cav

# ---------------- chapeau de cou
ZT_ = g['ZT']; DZ = g['DISC_Z']
SEAT = 2.0                                           # siège conique du col : r 25 à z ZT-2 → r 27 à ZT
def neck_cap():
    """Chapeau du cou : cône à 45° posé dans le siège du col (palier qui se centre tout seul, porte la tête),
    plateau Ø56 au ras du col, fente pour le palonnier double (≤ 43 mm, monte et descend librement → aucune
    charge sur l'axe du servo), passage des câbles 25 × 11, tige d'inclinaison v1.11 inchangée au-dessus.
    Imprimé debout tel quel : le cône s'élargit vers le haut (45°), sans support."""
    j = 0.15
    c = cylz(25.0 - j, ZT_ - SEAT - 1.4, ZT_ - SEAT)                                   # bout de centrage
    c += cylz(25.0 - j, ZT_ - SEAT, ZT_, r2=27.0 - j)                                   # cône du palier
    c += cylz(28.0, ZT_, ZT_ + 6)                                                       # plateau (dessus à 193 comme avant)
    c -= box(-21.5, 21.5, -3.6, 3.6, ZT_ - 5, ZT_ + 4.6) + cylz(5.0, ZT_ - 5, ZT_ + 4.6)   # fente du palonnier double
    c -= hull(cylz(5.5, ZT_ - 5, ZT_ + 7, -7, 15.5), cylz(5.5, ZT_ - 5, ZT_ + 7, 7, 15.5))  # passage des câbles
    cou = g['parts']['cou_GRIS'][0]
    c += cou ^ box(-40, 40, -40, 40, DZ + 5, 400)                                       # tige d'inclinaison (cou v1.11)
    c -= cylz(2.6, ZT_ - 5, g['PIV_Z'] + 8)                                             # tournevis → vis du palonnier
    return c

def neck_servo():
    TAB0 = g['TAB0']; SX0 = g['SX0']; tip = g['SHAFT_TIP0']
    s0 = box(SX0 - 11.4, SX0 + 11.4, -6.2, 6.2, TAB0 - MG['F'], TAB0 + 7.4) + box(SX0 - 16.25, SX0 + 16.25, -6.2, 6.2, TAB0, TAB0 + 2.5)
    return s0 + cylz(2.4, TAB0 + 7.4, tip) + box(-20, 20, -2.8, 2.8, tip, tip + 1.6) + cylz(3.8, tip - 2, tip + 1.6)

def tm(m):
    mm = m.to_mesh(); return trimesh.Trimesh(np.asarray(mm.vert_properties)[:, :3], np.asarray(mm.tri_verts), process=False)

def place(m):
    bb = m.bounding_box(); return m.translate([-(bb[0] + bb[3]) / 2, -(bb[1] + bb[4]) / 2, -bb[2]])

if __name__ == '__main__':
    OUT = os.path.join(HERE, '..', 'stl', 'v1_14'); os.makedirs(OUT, exist_ok=True)
    what = sys.argv[1:] or ['modules', 'bras', 'torse', 'test', 'cou']
    out = {}
    if 'modules' in what:
        mod = module()
        out['module_epaule_droit_GRIS'] = mod.rotate([90, 0, 0])
        out['module_epaule_gauche_GRIS'] = mod.mirror([1, 0, 0]).rotate([90, 0, 0])
    if 'bras' in what:
        arm = arm_v114()
        out['bras_droit_v1_14_BLANC'] = arm.rotate([0, 90, 0])
        out['bras_gauche_v1_14_BLANC'] = arm.mirror([1, 0, 0]).rotate([0, -90, 0])
    if 'gabarit' in what:
        out['gabarit_decoupe_epaule_GRIS'] = gabarit().rotate([0, 90, 0])
    if 'torse' in what:
        out['torse_v1_14_BLANC'] = torso_v114()
    if 'test' in what:                                 # test20 : morceau d'épaule du torse v1.14 (z 82..130), imprimé debout
        out['test20_epaule_v1_14_BLANC'] = torso_v114() ^ box(40, 70, -24, 24, ZS - 30, ZS + 18)
    if 'cou' in what:
        out['cou_chapeau_GRIS'] = neck_cap()
    for n, m in out.items():
        tm(place(m)).export(os.path.join(OUT, n + '.stl')); print(n, round(m.volume() / 1000, 1), 'cm3', [round(v, 1) for v in m.bounding_box()])
