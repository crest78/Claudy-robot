"""Claudy v1.16 — servo de tête S1 : palonnier VISSÉ sur la tige du cou, servo engagé de côté (le long de son axe).

Problème v1.15 (robot de matt) : le palonnier, resté sur S1, tombait dans une poche ouverte de la tige → jeu, la tête
tremblait sans s'incliner ; la tige touchait aussi le bord de la fente du fond de tête en bout de course.

v1.16 :
- Tige du cou : le palonnier simple du MG90S est posé à plat dans un logement de sa forme (3,0 de profondeur : le bras est
  1,2 sous la face, ce qui garde les colonnes de S1 de la coque à leur place), coaxial au pivot, bras vers le bas, et VISSÉ
  par 2 vis autotaraudeuses M2 × 6 (avant-trous Ø1,5 oblongs ±0,6). Le canal vertical Ø5,2 (ancien accès à la vis du
  palonnier de S0, inutile depuis le chapeau v1.14) est rebouché : la tige est pleine là où vont les vis. Section 10 × 24
  + 2 vis M3×40 (broches, l'avant reculée de 1,5) gardées. Palier passif côté −x inchangé.
- Balayage ±25° : avant de la tige aminci entre z 197 et 208 (la languette du bas du visage passait à 0,4 mm), arêtes
  arrière chanfreinées, plateau chanfreiné jusqu'à r 20 (le dessous de la tête passait à 0,7 mm) → ≥ 2,2 mm partout.
- Coque de tête : S1 n'est plus posé avec son palonnier. On le glisse par le dos 4,5 mm à droite de sa place, puis on le
  pousse vers la gauche (le long de son axe) : l'axe cannelé entre dans le palonnier vissé sur le cou. 2 vis d'origine dans
  les pattes, comme avant. Seule la griffe v1.12d est enlevée (elle barrait ce trajet) ; fente du fond plus longue
  (bouts carrés, y 24,5..81). Une coque v1.15 déjà imprimée sert telle quelle, griffe coupée (vérifié aussi, ≥ 1,7 mm à ±25°).
- La tête ne peut pas glisser vers +x (palier gauche à 0,3 mm de la tige) : l'axe ne peut pas sortir du palonnier,
  la vis centrale du palonnier n'est pas nécessaire.

Le visage (tete_visage_BLANC) ne change pas : la coque ne fait que perdre de la matière (vérifié : 0 mm³ avec le visage).
Lancer : python3 v1_16_tete_servo.py [stl] [verif] [rendus]   (manifold3d 3.2.1) → ../stl/v1_16/, ../renders/v1_16/
"""
import os, sys, math
import numpy as np, trimesh
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
_argv, sys.argv = sys.argv, [sys.argv[0]]
import v1_14_servos as v14                     # chapeau du cou v1.15 (neck_cap), tm(), place()
sys.argv = _argv
# tête complète (sans export ni vérifs) : même source que gen_claude.py
_src = open(os.path.join(HERE, 'gen_claude.py'), encoding='utf-8').read()
g = {'__file__': os.path.join(HERE, 'gen_claude.py'), '__name__': 'gen'}
exec(compile(_src[:_src.index('# =================================================================== export')], 'gen_claude', 'exec'), g)
from manifold3d import Manifold as M
box, cylx, cyly, cylz, hull, U = g['box'], g['cylx'], g['cyly'], g['cylz'], g['hull'], g['U']
MG, YP, ZP, HEAD_Z, PZ = g['MG'], g['YP'], g['ZP'], g['HEAD_Z'], g['PIV_Z']
DZ, ZT_ = g['DISC_Z'], g['ZT']
OUT = os.path.join(HERE, '..', 'stl', 'v1_16')
REN = os.path.join(HERE, '..', 'renders', 'v1_16')

# ------------------------------------------------------------------ cotes à vérifier au pied à coulisse (voir docs/v1_16_fixation_tete.md)
# Palonnier SIMPLE du MG90S (celui à un bras). Face « plate » = face extérieure (côté vis centrale), le bras y affleure ;
# le moyeu dépasse de l'autre côté (côté servo).
HORN = dict(ARM_T=1.35,     # épaisseur du bras (mesuré matt 14/12)
            H=3.19,         # hauteur totale (mesuré) (face plate → dessous du moyeu)
            HUB_D=6.92,     # Ø du moyeu (mesuré)
            W0=6.0,         # largeur du bras au niveau du moyeu
            W1=4.0,         # largeur du bras au bout
            R_TIP=14.0,     # centre → centre de l'arrondi du bout (mesuré : 19,45 hors tout → 16,0 du centre au bout)
            HOLES=(10.5, 14.0))  # vis : trou du bout 14 « ± » (mesuré), l'autre ≈ 10,5 → avant-trous oblongs ±1,0
J = 0.25                    # jeu du logement (par côté)
# Q = palonnier enfoncé à fond sur le servo : dessus des pattes (face côté axe) → face plate du palonnier.
# (C − F − TAB = 28,4 − 18,0 mesuré − 2,5 = 7,9) + axe cannelé 3,7 + fond du moyeu 0,6 : c'est le bout de l'axe qui fait butée
# (moyeu de 3,19 mesuré → 1,3 mm entre le moyeu et le boîtier)
Q = 7.9 + 3.7 + 0.6
F_REEL = 18.0               # mesuré par matt (v1.14) : dessous du boîtier → dessous des pattes
DELTA = 4.5                 # recul du servo avant l'engagement (dégagement axe ↔ moyeu ≥ 1,3)

X_F = 5.0                                  # face +x de la tige (inchangée)
X_TAB = g['S1_TABTOP']                     # face des colonnes = face des pattes côté axe : 14,6, INCHANGÉE (coque v1.15 réutilisable)
X_RB = X_TAB - 0.2 - Q                     # fond du logement = face plate du palonnier (servo 0,2 moins enfoncé qu'« à fond »)
X_TOP = X_TAB - (MG['C'] - F_REEL - MG['TAB'])   # dessus du boîtier
X_BOT = X_TAB + MG['TAB'] + F_REEL               # dessous du boîtier
SCREW_Z = (ZP - MG['SHAFT'] - 2.4, ZP + MG['B'] - MG['SHAFT'] + 2.4)   # vis des pattes (repère tête)

# ------------------------------------------------------------------ palonnier (repère global, pivot en y=0, z=PZ)
def horn_outline(x0, x1, grow=0.0):
    h = HORN
    arm = hull(cylx(h['W0'] / 2 + grow, x0, x1, 0, PZ), cylx(h['W1'] / 2 + grow, x0, x1, 0, PZ - h['R_TIP']))
    return arm + cylx(h['HUB_D'] / 2 + grow, x0, x1, 0, PZ)

def horn_model():
    """Palonnier posé dans son logement (pour les vérifs et les rendus) + têtes des 2 vis."""
    h = HORN
    m = horn_outline(X_RB, X_RB + h['ARM_T']) + cylx(h['HUB_D'] / 2, X_RB, X_RB + h['H'], 0, PZ)
    m -= cylx(2.45, X_RB + 0.6, X_RB + h['H'] + 1, 0, PZ) + cylx(1.2, X_RB - 1, X_RB + 1, 0, PZ)   # empreinte cannelée + vis centrale
    for r in h['HOLES']:
        m += cylx(1.8, X_RB + h['ARM_T'], X_RB + h['ARM_T'] + 1.4, 0, PZ - r)   # tête de vis Ø3,6 × 1,4 (dans le logement)
    return m

# ------------------------------------------------------------------ chapeau du cou v1.16 (repère global)
BROCHES_Y = (-8.5, 6.0)      # v1.16 : broche avant reculée de 1,5 (face avant de la tige amincie en bas)
TIGE_YF = 9.0                # face avant de la tige entre z 197 et 208 (v1.15 : 11,5) : dégage la languette du visage à −25°
PLAT_R = 20.0                # rayon du dessus du plateau (v1.15 : 23,5) : le dessous de la tête passe à ±25° avec ≈ 2 mm

def neck_cap_v116():
    v14.RENFORT = True
    v14.BROCHES_Y = BROCHES_Y
    c = v14.neck_cap()                                            # chapeau v1.15 (tige 10 × 24 + broches)
    tige = box(-5, 5, -12.5, 11.5, DZ + 5, PZ + 7)
    keep = U(hull(cylz(5.5, ZT_ - 10, ZT_ + 7, -7, 15.5), cylz(5.5, ZT_ - 10, ZT_ + 7, 7, 15.5)),   # passage des câbles
             cylx(2.3, -16, 6, 0, PZ),                            # alésage de l'axe passif (Ø4,6, dégage aussi le centre du palonnier)
             *[cylz(1.25, ZT_ + 0.5, PZ - 1, 0, y) + cylz(2.9, PZ - 1, PZ + 8, 0, y) for y in v14.BROCHES_Y])
    c += tige - keep                                              # rebouche l'ancienne poche ouverte et le canal vertical
    # avant de la tige aminci de 2,5 entre le gousset (z 197) et z 208, remontée en pente raide (pas de surplomb à 45°)
    c -= hull(box(-6, 6, TIGE_YF, 13, DZ + 9, DZ + 20), box(-6, 6, 11.6, 13, DZ + 9, DZ + 23.6))
    # arêtes arrière de la tige chanfreinées (2,5 à 45°) au-dessus du gousset : le bout de la fente passe à +25°
    for sx in (-1, 1):
        c -= hull(box(sx * 5 - 0.01, sx * 5 + 0.01, -13, -10.0, DZ + 9, PZ - 10), box(sx * 2.5 - 0.01, sx * 2.5 + 0.01, -13, -12.5, DZ + 9, PZ - 10),
                  box(sx * 6, sx * 6 + 0.01, -14, -9.0, DZ + 9, PZ - 10))
    # plateau : chanfrein plus large (r 28 → PLAT_R), le dessous de la tête et du visage passe à ±25° avec ≈ 2 mm
    c -= cylz(31, ZT_ + 1.5, ZT_ + 6.01) - cylz(28.0, ZT_ + 1.5, ZT_ + 6.01, r2=PLAT_R - 0.01 * (28.0 - PLAT_R) / 4.5)
    c -= horn_outline(X_RB, X_F + 1, J)                           # logement du palonnier (3,0 de profondeur : bras 1,2 sous la face)
    for r in HORN['HOLES']:                                       # avant-trous Ø1,5 oblongs ±1,0 (cotes du palonnier approximatives)
        c -= hull(cylx(0.75, X_RB - 4.8, X_F + 1, 0, PZ - r - 1.0), cylx(0.75, X_RB - 4.8, X_F + 1, 0, PZ - r + 1.0))
    return c

# ------------------------------------------------------------------ coque de tête v1.16 (repère tête)
# La griffe v1.12d (bloc qui recouvre la patte basse côté +x) barre le trajet latéral : c'est la SEULE pièce de S1 à enlever
# (coque v1.15 déjà imprimée : la couper à la pince coupante / au cutter). Le pont sous la patte et la butée avant restent.
GRIFFE = box(X_TAB + MG['TAB'] + 0.1, X_TAB + MG['TAB'] + 2.6, YP - MG['D'] / 2 - 0.05, YP + MG['D'] / 2 - 1.8,
             ZP - MG['SHAFT'] - (MG['A'] - MG['B']) / 2 - 0.2, ZP - MG['SHAFT'] + 0.05)

def floor_slot():
    """Fente du fond v1.16 : même largeur (x ±7,5), bouts carrés repoussés (y 24,5..81 au lieu de 25,5..78,5 arrondis)."""
    sl = hull(*[cylz(2.0, -1, 2.7, x, y) for x in (-5.5, 5.5) for y in (26.5, 79.0)])
    # v1.18 (matt : les fils se voyaient devant) : passage des câbles À L'ARRIÈRE, 16 de large, bout haut en pointe à 45°
    # (la coque s'imprime face en bas : y monte) ; derrière le palier en U (y > 75), en face du passage arrière du chapeau
    sl += hull(box(-11, 11, 75.5, 84, -1, 2.7), box(-0.01, 0.01, 75.5, 95, -1, 2.7))   # 22 de large (4 câbles USB-C passent)
    return sl - g['brg']                                          # le palier en U garde son pied

def head_v116(head=None, slot=True):
    h = g['head'] if head is None else head
    h -= GRIFFE
    if slot: h -= floor_slot()
    return U(*[c for c in h.decompose() if c.volume() > 50])

def servo_model(dx=0.0, dy=0.0, grow=0.0, cable=True):
    """MG90S S1 (repère tête) : boîtier, pattes, axe, départ du câble. dx/dy : décalage sur le trajet de montage."""
    zl, zh = ZP - MG['SHAFT'], ZP + MG['B'] - MG['SHAFT']
    zc = (zl + zh) / 2
    y0, y1 = YP - MG['D'] / 2, YP + MG['D'] / 2
    s = box(X_TOP + grow, X_BOT - grow, y0 + grow, y1 - grow, zl + grow, zh - grow)
    s += box(X_TAB + grow, X_TAB + MG['TAB'] - grow, y0 + grow, y1 - grow, zc - MG['A'] / 2 + grow, zc + MG['A'] / 2 - grow)
    s += cylx(2.4, X_TOP - (MG['E'] - MG['C']), X_TOP + 0.5, YP, ZP)                          # axe cannelé (3,7)
    if cable: s += box(X_BOT - 4.5, X_BOT - 1.0, YP - 1.6, YP + 1.6, zh - 0.5, zh + 2.0)      # départ du câble (bout opposé à l'axe, plié ensuite)
    return s.translate([dx, dy, 0])

def to_head(m):  # global → repère tête
    return m.translate([0, -YP, -HEAD_Z]).mirror([0, 1, 0])
def h2g(m): return g['head_to_global'](m)
def rot_head(m, a):  # rotation d'inclinaison (global) autour de l'axe du pivot
    return m.translate([0, 0, -PZ]).rotate([a, 0, 0]).translate([0, 0, PZ])

def test_piece(cap, head):
    """test22 : (1) tranche de coque autour de S1 + palier gauche, fermée par un cadre (imprimée comme la coque, y vers le haut)
    (2) haut de la tige avec logement du palonnier et axe passif (imprimé debout comme le chapeau).
    Montage d'essai : visser le palonnier sur (2), passer (2) par-dessous dans (1) (axe dans le U), glisser le servo, le pousser
    sur le palonnier, 2 vis. La tige doit alors être tenue sans jeu par le servo."""
    y0, y1 = 44.3, 59.0
    a = head ^ box(-15.6, 19.5, y0, y1, 0.0, 51.0)
    a += box(-15.6, -5.3, y0, y1, 29.0, 51.0) + box(-15.6, 19.5, y0, y1, 47.0, 51.0)   # cadre : colonne sur le palier + traverse
    a += box(g['S1_HOUSE'] + 2, X_TAB, y0, YP - MG['D'] / 2 - 0.15, ZP - MG['SHAFT'] - 0.1, ZP + MG['B'] - MG['SHAFT'] + 0.1)   # voile devant le boîtier (relie les 2 colonnes, sur le plateau)
    b = cap ^ box(-15.0, 8.0, -6.0, 6.0, PZ - 21.0, PZ + 8.0)
    return a, b

# ------------------------------------------------------------------ outils
def to_print_head(m):        # comme print_orient(..., 'tete') de gen_claude : avant (+y global) vers le bas
    t = v14.tm(m); t.apply_transform(trimesh.transformations.rotation_matrix(math.radians(-90), [1, 0, 0]))
    t.apply_translation([-t.bounds[:, 0].mean(), -t.bounds[:, 1].mean(), -t.bounds[0, 2]]); return t
def to_print_up(m):
    return v14.tm(v14.place(m))
def overhangs(t):
    n, c, a = t.face_normals, t.triangles_center, t.area_faces
    bad = (n[:, 2] < -0.72) & (c[:, 2] > 0.25)
    groups = {}
    for z, ar in zip(np.round(c[bad, 2]), a[bad]): groups[z] = groups.get(z, 0) + ar
    big = sorted(((ar, z) for z, ar in groups.items() if ar > 15), reverse=True)[:6]
    return a[bad].sum(), [(round(z), round(ar)) for ar, z in big]

def min_gap(A, B, n=60000, excl=None):
    """Distance mini (mm, ≈ ±0,1) entre les surfaces de 2 solides disjoints, par échantillonnage. excl(points) → masque à ignorer."""
    from scipy.spatial import cKDTree
    if A.is_empty() or B.is_empty(): return 99.0, None
    pa, _ = trimesh.sample.sample_surface_even(v14.tm(A), n); pb, _ = trimesh.sample.sample_surface_even(v14.tm(B), n)
    if excl is not None: pa = pa[~excl(pa)]
    d, _ = cKDTree(pb).query(pa); i = int(np.argmin(d)); return float(d[i]), np.round(pa[i], 1)

TILTS = (-30, -27.5, -25, -20, -10, 0, 10, 20, 25, 27.5, 30)
def frozen(m): return M(m.to_mesh())             # coupe l'arbre CSG (manifold3d 3.2 : résultats faux sinon sur les longues séries)

def verif(cap, head, label='coque v1.16'):
    print(f'\n======== {label}')
    cap, head = frozen(cap), frozen(head)
    face = frozen(g['parts']['tete_visage_BLANC'][0])
    H, S, Hn = frozen(h2g(head)), frozen(h2g(servo_model(grow=0.05))), frozen(horn_model())
    old = frozen(g['parts']['tete_coque_BLANC'][0])
    print('\n--- compatibilité du visage v1.15 (mm³, 0 attendu)')
    print(f'  visage × coque v1.15 {(face ^ old).volume():.2f}   visage × coque v1.16 {(face ^ H).volume():.2f}   visage × S1 {(face ^ S).volume():.2f}')
    print('--- assemblage au repos (mm³, 0 attendu)')
    for n, a, b in (('coque × chapeau', H, cap), ('coque × S1', H, S), ('coque × palonnier', H, Hn), ('chapeau × palonnier', cap, Hn),
                    ('chapeau × S1', cap, S), ('palonnier × S1', Hn, S)):
        print(f'  {n:22s} {(a ^ b).volume():8.3f}')
    d, p = min_gap(Hn - box(-1, 1e3, -4, 4, PZ - 4, PZ + 4), S - box(-1e3, 1e3, -3, 3, PZ - 3, PZ + 3))
    print(f'  jeu palonnier (hors moyeu) ↔ boîtier S1 : {d:.2f} mm ; moyeu ↔ dessus du boîtier : {X_TOP - X_RB - HORN["H"]:.2f} mm')
    # ---- 1. pose de la tête (coque + visage) d'aplomb sur le cou, palonnier déjà vissé
    worst = 0.0
    for dz in np.arange(45, -0.01, -1.0):
        worst = max(worst, ((H + face).translate([0, 0, dz]) ^ (cap + Hn)).volume())
    d, p = min_gap((H ^ box(-30, 30, -40, 40, HEAD_Z - 1, HEAD_Z + 4)), Hn ^ box(-30, 30, -40, 40, HEAD_Z - 30, HEAD_Z + 30))
    print(f'--- pose de la tête de +45 mm à 0 : collision max {worst:.3f} mm³ ; moyeu du palonnier ↔ bord de la fente (x 7,5) au passage : {7.5 - (X_RB + HORN["H"]):.2f} mm')
    # ---- 2. trajet du servo (repère tête) : par le dos à x + DELTA, puis vers −x
    capH, hornH = to_head(cap), to_head(Hn)
    obst = head + capH + hornH
    col = []
    for dy in np.arange(60, -0.01, -1.0):
        v = (servo_model(DELTA, dy, 0.05) ^ obst).volume()
        if v > 0.01: col.append(('y', dy, v))
    for dx in np.arange(DELTA, -0.01, -0.25):
        v = (servo_model(dx, 0, 0.05) ^ obst).volume()
        if v > 0.01: col.append(('x', dx, v))
    sh = cylx(2.4, X_TOP - (MG['E'] - MG['C']) + DELTA, X_TOP + DELTA, YP, ZP)
    d1, _ = min_gap(servo_model(DELTA, 0, 0) ^ box(X_TOP + DELTA - 4, X_TOP + DELTA + 0.6, 0, 100, 0, 100), hornH)
    print(f'--- trajet de S1 (dos → y = {YP} à x + {DELTA}, puis {DELTA} mm vers −x) : collisions {col or "aucune"} ;'
          f' bout d\'axe ↔ moyeu avant engagement {X_TOP - (MG["E"] - MG["C"]) + DELTA - (X_RB + HORN["H"]):.2f} mm (mesuré {d1:.2f})')
    free = {}
    for k, z in enumerate(SCREW_Z):                                     # tournevis Ø3 (tige d'un tournevis de précision) le long de x
        L = 0.0
        while L < 80 and (cylx(1.5, X_TAB + MG['TAB'] + 2.0, X_TAB + MG['TAB'] + 2.0 + L + 1, YP, z) ^ (head + servo_model(cable=False))).volume() < 0.01: L += 1
        free['basse' if k == 0 else 'haute'] = L
    print(f'--- longueur libre pour le tournevis (tige Ø3, le long de x) au-dessus des têtes de vis : {free} mm (câble du servo écarté)')
    # ---- 3. balayage d'inclinaison
    print('--- inclinaison (tête = coque + visage + S1 ; cou = chapeau + palonnier) :')
    neck = frozen(cap + Hn)
    fl = (H + face) ^ box(-30, 30, -50, 50, HEAD_Z - 1, HEAD_Z + 6)
    nk = neck ^ box(-30, 30, -30, 30, DZ, PZ - 12)
    in_brg = lambda p: (p[:, 0] > -15.5) & (p[:, 0] < -5.1)
    res = []
    for a in TILTS:
        vol = (rot_head(H + face + S, a) ^ neck).volume()
        d, p = min_gap(rot_head(fl, a), nk, 50000, in_brg)
        d2, p2 = min_gap(rot_head(fl ^ box(-30, 30, -50, 50, 0, HEAD_Z + 2.6), a), cap ^ box(-30, 30, -30, 30, DZ, PZ - 12), 50000, in_brg)
        res.append((a, vol, d, d2))
        print(f'  {a:+6.1f}°  collision {vol:7.3f} mm³   jeu mini (hors palier) {d:5.2f} mm en {p}   fond de tête ↔ tige/gousset {d2:5.2f} mm en {p2}')
    return res

def rendus(cap, head):
    import pyvista as pv
    import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
    os.makedirs(REN, exist_ok=True)
    def pvm(m):
        t = v14.tm(frozen(m)); f = np.hstack([np.full((len(t.faces), 1), 3), t.faces]).ravel()
        return pv.PolyData(np.asarray(t.vertices), f)
    GRIS, BLANC, NAVY, NOIR = '#8e959c', '#f1efe8', '#2e3157', '#222222'
    cap, head = frozen(cap), frozen(head)
    H, Hn, face = frozen(h2g(head)), frozen(horn_model()), frozen(g['parts']['tete_visage_BLANC'][0])
    S = frozen(h2g(servo_model()))
    crop = box(-26, 48, -34, 34, HEAD_Z - 2, HEAD_Z + 56)
    # 1. coupe par le plan de l'axe (y = 0), moitié avant gardée, vue de dos (+x à droite)
    p = pv.Plotter(off_screen=True, window_size=(1400, 1000)); p.set_background('#f3f4f6')
    half = box(-100, 100, 0, 100, 0, 400)
    for m, col in ((cap ^ box(-40, 40, -40, 40, 175, 260) ^ half, GRIS), (Hn ^ half, NOIR), (S ^ half, NAVY), (H ^ crop ^ half, BLANC)):
        p.add_mesh(pvm(frozen(m)), color=col, smooth_shading=False, specular=0.2)
    p.camera_position = [(8, -170, PZ + 25), (8, 0, PZ - 5), (0, 0, 1)]; p.camera.zoom(1.25)
    p.add_text('v1.16 - coupe par l\'axe d\'inclinaison (vue de dos)\n'
               'gris : tige du cou   noir : palonnier visse a plat (2 vis M2)   bleu : servo S1 visse dans la tete\n'
               f'cannelures engagees {X_RB + HORN["H"] - (X_TOP - (MG["E"] - MG["C"])):.1f} mm ; palier passif a gauche (jeu 0,3)', font_size=11, color='black')
    p.screenshot(os.path.join(REN, 'v1_16_coupe_pivot.png')); p.close()
    # 2. éclaté : ordre de montage (palonnier → tête posée → S1 par le dos puis vers −x)
    p = pv.Plotter(off_screen=True, window_size=(1400, 1000)); p.set_background('#f3f4f6')
    p.add_mesh(pvm(cap ^ box(-40, 40, -40, 40, 175, 260)), color=GRIS)
    p.add_mesh(pvm(Hn.translate([14, 0, 0])), color=NOIR)
    for r in HORN['HOLES']:
        p.add_mesh(pvm(cylx(1.0, X_F + 14 + 1.4, X_F + 24, 0, PZ - r) + cylx(1.8, X_F + 24, X_F + 25.4, 0, PZ - r)), color='#c0a030')
    lift = [0, 0, 45]
    p.add_mesh(pvm((H ^ crop).translate(lift)), color=BLANC, opacity=0.55)
    p.add_mesh(pvm(h2g(servo_model(DELTA + 22, 0)).translate(lift)), color=NAVY)
    for z in SCREW_Z:
        p.add_mesh(pvm(h2g(cylx(0.95, X_TAB + DELTA + 22 + 4, X_TAB + DELTA + 22 + 12, YP, z) + cylx(1.9, X_TAB + DELTA + 22 + 12, X_TAB + DELTA + 22 + 13.5, YP, z)).translate(lift)), color='#c0a030')
    p.camera_position = [(150, 160, PZ + 90), (14, 0, PZ + 15), (0, 0, 1)]; p.camera.zoom(1.05)
    p.add_text('v1.16 - montage : 1. palonnier visse sur la tige (2 vis)   2. tete posee d\'aplomb + vis M3x40\n'
               f'3. S1 glisse par le dos, {DELTA:.1f} mm a droite, puis pousse vers la gauche sur le palonnier   4. 2 vis dans les pattes',
               font_size=11, color='black')
    p.screenshot(os.path.join(REN, 'v1_16_eclate.png')); p.close()
    # 3. coupe x = 0 : tête à −25°, 0, +25° autour de la tige (vérif du balayage)
    fig, axs = plt.subplots(1, 3, figsize=(15, 5.6))
    neck_t = v14.tm(cap ^ box(-40, 40, -40, 40, 180, 245))
    for ax, a in zip(axs, (-25, 0, 25)):
        hd = v14.tm(rot_head((H + face) ^ box(-30, 30, -60, 60, HEAD_Z - 2, HEAD_Z + 34), a))
        for t, col, ec in ((hd, BLANC, '#777777'), (neck_t, GRIS, '#444444')):
            sec = t.section(plane_origin=[0.01, 0, 0], plane_normal=[1, 0, 0])
            if sec is None: continue
            pl, _ = sec.to_2D(to_2D=np.array([[0, 1, 0, 0], [0, 0, 1, 0], [1, 0, 0, 0], [0, 0, 0, 1]], float))
            for poly in pl.polygons_full:
                xs, ys = poly.exterior.xy; ax.fill(xs, ys, color=col, ec=ec, lw=0.8)
                for it in poly.interiors:
                    xi, yi = it.xy; ax.fill(xi, yi, color='white', ec=ec, lw=0.5)
        ax.plot([0], [PZ], 'k+', ms=12)
        ax.set_xlim(-45, 45); ax.set_ylim(182, 250); ax.set_aspect('equal'); ax.grid(alpha=0.3)
        ax.set_title(f'tete a {a:+d} deg (avant a droite)'); ax.set_xlabel('y (mm)')
    fig.suptitle('v1.16 - coupe au milieu de la tige : jeu mini 2,2 mm a +/-25 deg (v1.15 : 0,4 mm)')
    fig.tight_layout(); fig.savefig(os.path.join(REN, 'v1_16_inclinaison.png'), dpi=110); plt.close(fig)

def build():
    cap = neck_cap_v116()
    head = head_v116()
    return cap, head

if __name__ == '__main__':
    what = sys.argv[1:] or ['stl', 'verif', 'rendus']
    cap, head = build()
    print(f'X_RB {X_RB:.2f} (logement {X_F - X_RB:.1f})  X_TAB {X_TAB:.2f}  dessus boîtier {X_TOP:.2f}  bout d\'axe {X_TOP - (MG["E"] - MG["C"]):.2f}'
          f'  dessous moyeu {X_RB + HORN["H"]:.2f}  → prise des cannelures {X_RB + HORN["H"] - (X_TOP - (MG["E"] - MG["C"])):.2f} mm')
    if 'stl' in what:
        os.makedirs(OUT, exist_ok=True)
        ta, tb = test_piece(cap, head)
        A = to_print_head(h2g(ta))
        B = to_print_up(tb)
        B.apply_translation([A.bounds[1, 0] + 6 - B.bounds[0, 0], 0, 0])
        out = {'cou_chapeau_v1_16_GRIS': to_print_up(cap), 'tete_coque_v1_16_BLANC': to_print_head(h2g(head)),
               'test22_fixation_s1_BLANC': trimesh.util.concatenate([A, B])}
        for n, t in out.items():
            t.export(os.path.join(OUT, n + '.stl'))
            ov, zones = overhangs(t)
            print(f'{n:28s} étanche={t.is_watertight}  morceaux={len(t.split(only_watertight=False))}  {t.volume / 1000:6.1f} cm³'
                  f' ≈ {t.volume / 1000 * 1.24:5.1f} g plein  taille {np.round(t.bounds[1] - t.bounds[0], 1)}  surplomb>45° {ov:6.1f} mm² zones>15 {zones}')
    if 'verif' in what:
        verif(cap, head)
        verif(cap, head_v116(g['head'], slot=False), 'coque v1.15 déjà imprimée, griffe coupée')
    if 'rendus' in what:
        rendus(cap, head)
