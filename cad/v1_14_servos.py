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
# v1.14b : tube du servo de cou S0 abaissé de 2,5 (boîtier jusqu'à 28,4 au-dessus du fond → reste sous le chapeau)
_tab = "TAB0 = SHAFT_TIP0 - (MG['E'] - MG['F'])"
assert _tab in code
code = code.replace(_tab, _tab + " - 2.5")
exec(compile(code, 'gen_claude', 'exec'), g)
globals().update({k: v for k, v in g.items() if not k.startswith('__')})
import numpy as np, trimesh
ZS = g['ZS']; MG = g['MG']
HT = 61.0                         # dessus du boîtier (comme v1.13 : axe et bras inchangés)
SH_TIP = HT + (MG['E'] - MG['C']) # 64.7
HB = HT - MG['C']                 # fond du boîtier 32.6
F_REEL = 18.0                     # mesuré par matt (11 déc.) : dessous du boîtier → dessous des pattes (fiche : 18,5)
TT = HT - (MG['C'] - F_REEL - MG['TAB']); TB = TT - MG['TAB']   # pattes 50.6..53.1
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
    fw = 0.15                                          # jeu dans la fenêtre (bas, côtés)
    ft = 0.4                                           # jeu en haut (v1.14e : 0,4 ; le cran fait 2,0 → 1,6 de prise)
    HW = 6.25                                          # demi-largeur 6,25 partout (fenêtre 12,9) → imprimé sur le flanc, à plat
    inner = box(55, 72, -HW, HW, WIN_Z0 + fw, WIN_Z1 - ft)
    # peau (dans la fenêtre) + collerette du bas (dépasse de 1,0, recouvre 2 mm sous la fenêtre) en UNE seule pièce
    fz = box(64.0, 67.0, -HW, HW, WIN_Z0 - 2.0, ZS) - cylx(13.4, 50, 80, 0, ZS)
    zone = box(63.0, 67.0, -HW, HW, WIN_Z0 - 2.0, WIN_Z1 - ft)
    front = (zone - cylz(63.6, 0, 300)) ^ (torso_out + fz)
    front = front - box(60, 70, -10, 10, WIN_Z0 - 3, WIN_Z0 + fw) + ((fz - torso_out) ^ box(60, 70, -10, 10, WIN_Z0 - 3, WIN_Z0 + fw))   # sous la fenêtre : collerette seule, posée sur la peau du torse
    skin = front - cylx(12.2, 50, 80, 0, ZS)
    fl = None
    W = HW
    bp = box(TT, 64.2, -W, W, WIN_Z0 + fw, ZH0 - 0.3)                                   # poteau de la patte du bas
    tp = box(TT, 61.6, -W, W, ZH1 + 0.3, WIN_Z1 - ft)                                   # poteau de la patte du haut
    top_bar = box(HB - 3.0, TT + 0.5, -W, W, ZT1 + 0.3, WIN_Z1 - ft)
    spine = box(HB - 3.0, HB - 0.3, -W, W, WIN_Z0 + fw, WIN_Z1 - ft)
    bot_bar = box(HB - 3.0, TT + 0.5, -W, W, WIN_Z0 + fw, ZT0 - 0.3) - box(HB - 4, 41.0, -2.8, 2.8, WIN_Z0, ZT0)   # fente du câble
    m = U(skin, bp, tp, top_bar, spine, bot_bar)
    # v1.14e : butée du haut (le module ne peut plus basculer vers l'intérieur) : lèvre de 1 mm posée sur la peau du torse
    # au-dessus de la fenêtre, reliée au module par les coins de la peau autour du trou du tourillon
    lip = box(63.8, 67.0, -HW, HW, WIN_Z1 - 2.5, WIN_Z1 + 1.5) - (torso_out ^ box(50, 80, -10, 10, WIN_Z1 - ft, 300))
    m += lip + box(61.0, 64.5, 2.2, HW, ZS + 11.6, WIN_Z1 - ft)   # pont côté +y : poteau du haut → coins de la peau → lèvre (au-dessus du tourillon)
    m -= box(HB - 4, 41.0, -2.8, 2.8, WIN_Z0, ZT0)     # fente du câble (v1.14e : jusqu'à x 41, le câble sort du boîtier vers x 36) aussi à travers le dos (sinon le câble est écrasé dans la fenêtre)
    m -= box(HB - 4, HB + 0.5, -2.5, 2.5, WIN_Z0, ZT0 + 2.4)   # fente et trou du tournevis réunis (trou de serrure, pas de copeau)
    for z in (ZT0 + 2.4, ZT1 - 2.4):                   # vis d'origine MG90S (autotaraudeuses ~2 mm, entraxe 27,7)
        m -= cylx(0.9, TB - 1, TT + 8 if z < ZS else 60.5, 0, z)   # avant-trou Ø1,8 (celui du haut s'arrête à x 60,5 : la vis ne touche pas le bras)
        m -= cylx(2.5, HB - 4, HB + 0.5, 0, z)         # trou Ø5 dans le dos : passage du tournevis
    m -= cylx(12.4, 61.0, 80, 0, ZS)                   # dégagement du tourillon du bras
    # doigt à cliquet sur le dessus : il passe sous le haut de la fenêtre puis claque derrière le renfort (x 60)
    zt = WIN_Z1 - ft
    # doigt de 8,25 de large posé côté plateau (y −6,25 → 2,0 ; imprimé sur le flanc, il part du plateau), 1,2 d'épaisseur,
    # libre sur x 40 → 59,6, fente de 1,5 dessous ; un rail (y 3,2 → 6,25) garde le poteau du haut relié au cadre
    m -= box(40, 62, -7, 2.0, zt - 2.7, zt - 1.2)                                       # fente sous le doigt (1,5 : le doigt plie de 1,3 ; 1 mm de paroi au-dessus de la vis)
    m -= box(40, 62, 2.0, 3.2, zt - 2.7, zt + 1)                                        # fente sur le côté (1,2 : pas de soudure par affaissement)
    m -= box(59.4, 62, -7, 2.0, zt - 1.3, zt + 1)                                       # bout du doigt
    m += hull(box(55.6, 59.3, -HW, 2.0, zt - 0.01, zt), box(57.3, 59.3, -HW, 2.0, zt, zt + 1.7))   # v1.14e : cran 1,7 (1,3 de prise derrière le renfort, 0,4 à 0,7 de jeu), part du plateau
    # v1.14e : 2ᵉ doigt EN BAS : libre de x 43 à 63,1, son cran descend de 1,6 et claque derrière la
    # peau du torse (r 63,6) sous la fenêtre ; avec la collerette dehors, la peau est pincée (jeu 0,2 à 0,5)
    zb = WIN_Z0 + fw
    # doigt de 8,25 de large côté plateau (y −6,25 → 2,0 : imprimé sur le flanc, il part du plateau) ; un rail (y 2,8 → 6,25)
    # relie le poteau du bas au cadre (y 3,2 → 6,25)
    m -= box(43, 63.9, -7, 2.0, zb + 1.2, zb + 2.65)                                    # fente au-dessus du doigt (1,45 ; 1 mm de paroi sous la vis)
    m -= box(43, 63.9, 2.0, 3.2, zb - 1, zb + 2.65)                                     # fente sur le côté (1,2)
    m -= box(63.0, 63.9, -7, 2.0, zb - 1, zb + 2.65)                                    # bout du doigt séparé de la peau
    m += hull(box(59.8, 63.0, -HW, 2.0, zb, zb + 0.01), box(61.2, 63.0, -HW, 2.0, zb - 1.4, zb + 0.01))   # cran 1,4 (1,25 de prise), face à x 63,0 : 0,3 à 0,6 de jeu
    return U(*[c for c in m.decompose() if c.volume() > 100])   # le copeau au-dessus du trou est retiré

def gabarit():
    """Gabarit de découpe (plat, 1,6) : l'anneau se plante dans le trou Ø24,4 de l'épaule, on trace l'intérieur de la fenêtre."""
    p = box(0, 1.6, -13, 13, WIN_Z0 - 8, WIN_Z1 + 6)
    win = box(-1, 3, -WIN_Y, WIN_Y, WIN_Z0, WIN_Z1)
    ring = (cylx(12.0, -2.5, 0.01, 0, ZS) - cylx(10.6, -3, 1, 0, ZS)) - box(-3, 1, -WIN_Y - 0.6, WIN_Y + 0.6, 0, 300)
    return (p - win + ring)

def torso_cut():
    return g['parts']['torse_BLANC'][0] - window - window.mirror([1, 0, 0])

PAD_R = 60.0                                           # renfort intérieur de l'épaule : paroi 6 autour du palier
def torso_v114():
    """Torse v1.14 : sans colonnes d'épaule ; fenêtre (trou Ø24,4 + fente 12,9 vers le bas) dans un renfort de 4,4 mm
    qui sert de palier au tourillon du bras et de guide au module. Dessous du renfort à 45° (imprimé debout, sans support)."""
    t = g['parts']['torse_BLANC'][0]
    pad = box(50, 70, -17, 17, ZS - 27, ZS + 15) ^ (cylz(64.6, 0, 300) - cylz(PAD_R, 0, 300))   # noyé dans la paroi (r 63,6..64,6)
    pad -= cylz(64.7, ZS - 25.1, ZS - 20, r2=59.6) + cylz(64.7, ZS - 40, ZS - 25.1)    # dessous à 45°
    for sx in (1, -1):
        p = pad if sx > 0 else pad.mirror([1, 0, 0])
        t += p
    # le rail intérieur de l'ampli (g_in, x −47..−35) était soudé à la colonne d'épaule v1.13 : nervure vers la paroi,
    # au-dessus de la bande LED (z > 66) et sous la carte (z < 86), dessous à 45°
    rib = hull(box(-48.0, -46.5, -28.0, -26.0, 70.0, 84.0), box(-64.5, -63.0, -28.0, -26.0, 84.9, 85.0) + box(-48.0, -46.5, -28.0, -26.0, 84.9, 85.0))
    t += rib ^ torso_out
    return t - window - window.mirror([1, 0, 0])

# ---------------- v1.15 (13 déc.) : évolutions prévues dès la réimpression
# MPU6050 (GY-521, 21,2 × 16,4 × 1,6) : carte debout dans 2 glissières, côté droit (x +38), en miroir de la glissière du
# 2ᵉ ampli (x −38). Couchée sur son grand côté (21 à l'horizontale), rangée de broches EN HAUT (accessible), glissée par
# le haut et posée sur le fond des fentes (z 86). Écart entre fonds de fentes 21,8 ; point de colle chaude si jeu.
MPU_X, MPU_Z, MPU_Y0, MPU_W = 38.0, 86.0, -47.3, 21.8
def mpu_rails():
    gx0, gx1 = MPU_X - 1.0, MPU_X + 1.0
    y1 = MPU_Y0 + MPU_W                                                        # fond de la fente intérieure (−25,5)
    go = hull(box(35, 41, -54, -45.5, MPU_Z - 2, MPU_Z + 17), box(35, 41, -54, -52.5, MPU_Z - 9, MPU_Z + 17))   # côté paroi, dessous à 45°
    go -= box(gx0, gx1, MPU_Y0, -40, MPU_Z, MPU_Z + 30)
    gi = box(35, 47, y1 - 1.8, y1 + 5.4, g['Z0'], MPU_Z + 17)                        # côté intérieur : ailette debout depuis le bas (comme côté ampli)
    gi += hull(box(46.5, 48.0, -28.0, -26.0, 70.0, 84.0), box(63.0, 64.5, -28.0, -26.0, 84.9, 85.0) + box(46.5, 48.0, -28.0, -26.0, 84.9, 85.0))  # nervure vers la paroi
    gi -= box(gx0, gx1, -40, y1, MPU_Z, MPU_Z + 30)
    return (go + gi) ^ g['torso_out']
def torso_v115():
    return torso_v114() + mpu_rails()

def arm_v114():
    AX = 67.5
    s2 = lambda w: hull(cylx(w / 2, 0, 0.01, 0, 0), cylx(w / 2, 0, 0.01, 0, -41))
    a = hull(s2(22).translate([AX, 0, ZS]), s2(22).translate([AX + 7, 0, ZS]), s2(14).translate([AX + 11, 0, ZS]))
    a += cylx(11.95, 61.2, AX + 0.1, 0, ZS)                         # tourillon Ø23,9 qui tourne dans l'alésage Ø24,4 (≈ 4-5 mm de portée)
    a -= cylx(4.2, 61.1, 67.0, 0, ZS) + box(61.1, 65.5, -3.4, 3.4, ZS - 10.2, ZS)   # palonnier simple raccourci à 10 mm (moyeu jusqu'à 6 mm au-dessus du boîtier)
    a -= cylx(2.4, 60, 90, 0, ZS)
    hand_cav = M.sphere(1.0, 192).scale([7.8, 12.8, 15.8]).translate([AX, 0, ZS - 54])
    return a - hand_cav

# ---------------- chapeau de cou
ZT_ = g['ZT']; DZ = g['DISC_Z']
RENFORT = False                                      # v1.15 : tige du cou renforcée (python3 v1_14_servos.py cou15)
BROCHES_Y = (-8.5, 7.5)                              # 2 vis M3×40 verticales dans la tige (de part et d'autre de l'axe)
SEAT = 2.0                                           # siège conique du col : r 25 à z ZT-2 → r 27 à ZT
def neck_cap():
    """Chapeau du cou : cône à 45° posé dans le siège du col (palier qui se centre tout seul et porte la tête),
    jupe de 6,5 mm dans le col (anti-basculement), plateau Ø56 chanfreiné, fente pour le palonnier double
    (≤ 43,5 mm, monte et descend librement → aucune charge sur l'axe du servo), passage des câbles 25 × 11,
    tige d'inclinaison v1.11 inchangée au-dessus. Imprimé debout tel quel, sans support."""
    j = 0.15
    c = cylz(25.0 - 0.3, ZT_ - 8.5, ZT_ - SEAT)                                         # jupe de 6,5 dans le col (jeu 0,3) : empêche le chapeau de basculer
    c -= cylz(26, ZT_ - 9, ZT_ - 8.0) - cylz(24.2, ZT_ - 9, ZT_ - 8.0, r2=24.71)      # chanfrein 0,5 du pied de jupe
    c += cylz(25.0 - j, ZT_ - SEAT, ZT_ + 0.85, r2=27.85 - j)                           # cône à 45° qui porte (le plateau ne touche pas le col)
    c += cylz(28.0, ZT_ + 0.85, ZT_ + 1.5) + cylz(28.0, ZT_ + 1.5, ZT_ + 6.0, r2=23.5)
    c += cylz(23.5, ZT_ + 1.5, ZT_ + 6)                                                 # plateau, bord chanfreiné à 45° (la tête passe à ±25°)
    # creux intérieur en « tente » à 45° : laisse tourner le chapeau au-dessus du boîtier de S0 (r ≤ 18, haut z 182,8)
    # et des têtes de vis des pattes (r ≤ 21,3, z ≤ 179,5) ; plafond à 45° → sans support
    c -= cylz(23.0 - j, ZT_ - 10, ZT_ - 8.0) + cylz(23.0 - j, ZT_ - 8.0, 186.5, r2=23.0 - j - (186.5 - ZT_ + 8.0))   # plafond plat à 186,5 → plateau épais sous la tige
    c -= box(-22.0, 22.0, -3.4, 3.4, ZT_ - 10, ZT_ + 5.2) + cylz(5.0, ZT_ - 10, ZT_ + 5.2)   # fente du palonnier double (≤ 43,5 × 6,5)
    c -= hull(cylz(5.5, ZT_ - 10, ZT_ + 7, -7, 15.5), cylz(5.5, ZT_ - 10, ZT_ + 7, 7, 15.5))  # passage des câbles 25 × 11
    cou = g['parts']['cou_GRIS'][0]
    c += cou ^ box(-40, 40, -40, 40, DZ + 5, 400)                                       # tige d'inclinaison (cou v1.11)
    if RENFORT:                                                                          # v1.15 : tige renforcée (demande de matt)
        PZ = g['PIV_Z']
        tige = box(-5, 5, -12.5, 11.5, DZ + 5, PZ + 7)                                   # 10 × 24 au lieu de 10 × 16 (fente de la tête v1.15 allongée : ±26°)
        tige += hull(box(-5, 5, -12.5, 11.5, DZ + 9, DZ + 9.01), box(-9, 9, -16.5, 11.5, DZ + 5, DZ + 5.01))   # gousset à 45° au pied
        tige -= hull(cylz(5.5, ZT_ - 10, ZT_ + 7, -7, 15.5), cylz(5.5, ZT_ - 10, ZT_ + 7, 7, 15.5))          # passage des câbles intact
        tige -= cylz(2.6, DZ + 2, PZ + 8)                                                # tournevis → vis du palonnier de S0
        tige -= cylx(4.0, 3.0, 6, 0, PZ) + box(3.0, 6, -2.9, 2.9, PZ - 20, PZ)           # palonnier simple de S1 (comme v1.11)
        tige -= box(3.0, 6, -4.2, 4.2, PZ, PZ + 9) + box(1.6, 6, -2.8, 2.8, PZ - 2.8, PZ + 9)
        tige -= cylx(2.3, -16, 6, 0, PZ)                                                 # axe passif
        c += tige
        for y in BROCHES_Y:                                                              # 2 vis M3×40 = broches d'acier à travers les couches
            c -= cylz(1.25, ZT_ + 0.5, PZ - 1, 0, y)                                     # avant-trou Ø2,5 (vis autotaraudeuse), finit dans le plateau
            c -= cylz(2.9, PZ - 1, PZ + 8, 0, y)                                         # lamage Ø5,8 : tête noyée (paroi ≥ 1,1)
    c -= cylz(2.6, ZT_ - 10, g['PIV_Z'] + 8)                                             # tournevis → vis du palonnier
    return c

def neck_servo():
    TAB0 = g['TAB0']; SX0 = g['SX0']; tip = g['SHAFT_TIP0']
    up = MG['F'] - F_REEL + 0.4                     # pattes 0,5 plus bas que la fiche → boîtier et axe 0,5 plus haut ; +0,4 axe plus long (revue)
    top = TAB0 + MG['C'] - F_REEL                   # haut du boîtier (bossage compris, 28,4 au-dessus du fond)
    s0 = box(SX0 - 11.4, SX0 + 11.4, -6.2, 6.2, TAB0 - F_REEL, top) + box(SX0 - 16.25, SX0 + 16.25, -6.2, 6.2, TAB0, TAB0 + 2.5)
    tip = TAB0 + (MG['E'] - MG['F']) + up             # bout de l'axe
    return s0 + cylz(2.4, top, tip) + box(-20, 20, -2.8, 2.8, tip, tip + 1.6) + cylz(3.8, tip - 2, tip + 1.6)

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
    if 'radar' in what:                                # test21 : glissières du radar LD2450 élargies (v1.14d), imprimé debout
        out['test21_radar_v1_14d_BLANC'] = torso_v114() ^ box(-30, 30, 48, 70, 92, 121)
    if 'torse15' in what:                              # v1.15 : torse v1.14d + glissière MPU6050
        out['torse_v1_15_BLANC'] = torso_v115()
    if 'cou' in what:
        out['cou_chapeau_GRIS'] = neck_cap()
    if 'cou15' in what:
        RENFORT = True
        out['cou_chapeau_v1_15_GRIS'] = neck_cap()
    for n, m in out.items():
        tm(place(m)).export(os.path.join(OUT, n + '.stl')); print(n, round(m.volume() / 1000, 1), 'cm3', [round(v, 1) for v in m.bounding_box()])
