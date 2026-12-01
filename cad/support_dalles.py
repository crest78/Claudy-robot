#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Support « creux de vague » pour l'écran de Claudy
=================================================
3 dalles LED P3 64x64 (192 x 192 mm) côte à côte = 576 x 192 mm.

Modèle paramétrique en Python (moteur géométrique : manifold3d).
    pip install manifold3d numpy
    python3 cad/support_dalles.py            -> écrit les STL dans stl/support_dalles/
    python3 cad/support_dalles.py --apercu   -> écrit aussi les pièces montées (avec dalles) dans cad/_apercu_support/

Repère (mm) :
    X = longueur (gauche -> droite), 0 au centre de l'écran
    Y = hauteur (bas -> haut), 0 au centre de l'écran
    Z = profondeur VERS L'ARRIÈRE, 0 = face avant des dalles

Architecture : 3 MODULES (un par dalle), tout d'une pièce chacun (liseré + dos en vague).
    - Les dalles se posent PAR L'AVANT et tiennent par AIMANTS : 4 vis M3 acier + rondelle dans les
      inserts laiton de chaque dalle, attirées par 4 aimants Ø6×3 collés dans les rails du module.
      On les retire avec une ventouse. Aucune vis visible, nulle part.
    - Les modules s'assemblent PAR L'INTÉRIEUR (accès par la fenêtre de la dalle, avant de la poser) :
      une bague de jonction intégrée à chaque bout, boulonnée M3 + écrou. Le joint tombe pile sur la
      jonction des dalles et se loge dans une fine rainure de style : il se lit comme une ligne voulue.
    - Pièces annexes : plateau électronique (vissé aux rails depuis l'avant), plaque connectique amovible
      (niche au dos, en bas au centre).
"""
import math, os, sys
import numpy as np
from manifold3d import Manifold, CrossSection, Mesh, JoinType, triangulate

# ============================================================================
# PARAMÈTRES  (tout est en mm)
# ============================================================================
NB_DALLES   = 3
DALLE       = 192.0     # côté d'une dalle P3 64x64
EP_DALLE    = 14.2      # épaisseur dalle, face LED -> dos du cadre plastique (mesuré par matt sur réglet : ~14,1 mm)
JEU         = 0.3       # jeu autour des dalles
BORD        = 12.0      # largeur du liseré visible autour de l'écran
PAROI       = 2.4       # épaisseur des parois (6 périmètres de 0.4)
GUIDE       = 2.4       # épaisseur de la paroi qui guide les dalles
BUTEE       = 3.0       # débord de la butée arrière sur le bord des dalles
EP_RAIL     = 7.0       # épaisseur des rails haut/bas
RAIL_Y0     = 79.0      # bord intérieur des rails (|y|)
# Inserts laiton M3 au dos des dalles (mesurés au réglet par matt, précision ~±1 mm) :
# 8 inserts en (±INSERT_X, ±INSERT_Y) et (±INSERT_Y, ±INSERT_X). On utilise les 4 du haut et du bas.
INSERT_X    = 56.0      # |x| des inserts du haut/bas (entraxe mesuré ~111-112 mm)
INSERT_Y    = 87.5      # |y| des inserts du haut/bas (centre de l'insert à ~8,5 mm du bord)
AIMANT_D    = 6.2       # logement des aimants néodyme Ø6 × 3 dans les rails (collés), 1 par point
AIMANT_H    = 3.0
CUVETTE_D   = 12.5      # lamage devant l'aimant : tête de vis M3 + rondelle Ø9 (jeu ±1,7 mm)
CUVETTE_H   = 4.0       # profondeur du lamage (rondelle 1,6 + tête 2,4 max)
Y_PLATEAU   = 85.0      # |y| des vis du plateau électronique (dans les rails, vissées par l'avant)
BAGUE_L     = 8.0       # largeur de la bague de jonction (vers l'intérieur de la coque)
BAGUE_EP    = 4.0       # épaisseur de chaque moitié de bague (en X)
NB_BOULONS  = 6         # boulons M3 par jonction
RAINURE_L   = 2.0       # rainure de style qui cache le joint entre modules
RAINURE_P   = 1.0
R_FACE      = 6.0       # arrondi des arêtes avant
R_BOUT      = 22.0      # arrondi des extrémités gauche/droite
CRETE       = 4.0       # hauteur moyenne de la crête au-dessus du liseré
CRETE_ONDE  = 5.0       # amplitude de l'ondulation de la crête le long de l'écran
ONDE_LONG   = 300.0     # longueur d'onde de l'ondulation
CREUX       = 1.0       # profondeur du creux de vague (1 = normal, 0 = dos droit, 1.5 = très creusé)
PROF_MILIEU = 1.0       # facteur de profondeur au centre (électronique)
PROF_BOUTS  = 0.6       # facteur de profondeur aux extrémités
PERCAGE_VIS = 2.7       # avant-trou pour vis M3 auto-taraudeuse (ou 4.2 pour insert laiton)
PASSAGE_VIS = 3.4       # trou de passage M3
INSERT      = 4.2       # trous des inserts M3 de fixation sous le cadre
TETE_VIS    = 6.5       # lamage tête M3
TIGE_FIL    = 1.9       # trous pour pions en filament 1.75 (alignement des segments)

# Plateau d'impression (Bambu Lab X1C)
PLATEAU     = (256.0, 256.0, 256.0)

# Découpes : aux jonctions des dalles
COUPES = [-96.0, 96.0]

# Ouvertures du capot (segment du milieu, face inférieure)
# Niche connectique : au dos, en bas, AU CENTRE (le câble tire au ras du pied, dans l'axe : pas de
# déséquilibre). Ouverte vers l'arrière et vers le bas, elle cache les prises. Une plaque amovible
# (pièce séparée, réimprimable) porte les prises.
NICHE_L     = 60.0                # largeur (X) au fond de la niche
NICHE_Y     = -62.0               # haut de la niche (Y) ; elle descend jusqu'au dessous
NICHE_Z     = 70.0                # profondeur du fond de la niche (plan de la plaque)
NICHE_PENTE = 1.0                 # évasement des flancs (1.0 = 45°, imprimable sans support)
EP_FOND     = 5.0                 # épaisseur du fond de la niche (vis de la plaque)
PLAQUE      = (58.0, 40.0, 3.0)   # plaque connectique L x H x ép.
PLAQUE_Y    = -84.0               # centre de la plaque (Y)
FENETRE     = (42.0, 24.0)        # fenêtre dans le fond de la niche, derrière la plaque
# Prises sur la plaque : (type, x, y relatifs au centre de la plaque, dimensions)
PRISES = [
    ("rond", -11.0, 0.0, 16.2),          # GX16 (ou presse-étoupe PG9 : 15.2) : alim 5 V
    ("usbc", 12.0, 0.0, (12.5, 7.0)),    # rallonge USB-C femelle en traversée (ajuster à la tienne)
]
VIS_PLATEAU_X = [-28.0, 28.0]
INSERTS_PIED = 50.0               # inserts de fixation sous chaque module : centre ±50

ICI = os.path.dirname(os.path.abspath(__file__))
DOSSIER_STL    = os.path.join(ICI, "..", "stl", "support_dalles")   # pièces orientées pour l'impression
DOSSIER_APERCU = os.path.join(ICI, "_apercu_support")                # pièces montées, pour les rendus (non versionné)

RESOLUTION  = 1.0                 # 1 = normal ; 0.5 = brouillon rapide ; 2 = très lisse

# ============================================================================
# Grandeurs dérivées
# ============================================================================
L     = NB_DALLES * DALLE
XP    = L / 2 + JEU              # demi-longueur de la poche des dalles
YP    = DALLE / 2 + JEU          # demi-hauteur de la poche
ZP    = EP_DALLE + JEU           # dos des dalles
ZR0   = ZP                       # face avant des rails = dos des dalles (contre les inserts)
ZC    = ZR0 + EP_RAIL            # plan de séparation cadre / capot
HT    = YP + BORD                # demi-hauteur du liseré
XR0   = XP + GUIDE               # début de l'arrondi des extrémités
PENTE_BOUT = 0.8                   # chanfrein final des bouts : 0.8 = 39° de surplomb (module posé sur son bout)
_TH = math.atan(PENTE_BOUT)
U_RACC = R_BOUT * math.sin(_TH)    # raccord arrondi -> chanfrein
S_RACC = R_BOUT * (1 - math.cos(_TH))
XEND  = XR0 + U_RACC + (R_BOUT - S_RACC) / PENTE_BOUT
CENTRES = [(-L / 2 + DALLE * (i + 0.5)) for i in range(NB_DALLES)]

N_PROF = int(220 * RESOLUTION)   # points par profil


# ============================================================================
# Outils géométriques
# ============================================================================
def box(x0, x1, y0, y1, z0, z1):
    return Manifold.cube([x1 - x0, y1 - y0, z1 - z0]).translate([x0, y0, z0])


def cyl_z(x, y, z0, z1, d, n=None):
    n = n or max(16, int(24 * RESOLUTION))
    return Manifold.cylinder(z1 - z0, d / 2, d / 2, n).translate([x, y, z0])


def goutte_z(x, y, z0, z1, d):
    """Cylindre le long de Z en « double goutte » (pointes à 45° vers ±X) :
    s'imprime sans support quand X est la verticale (capot imprimé debout)."""
    r = d / 2
    cs = CrossSection.circle(r, max(16, int(24 * RESOLUTION))) + CrossSection(
        [[(-r * 1.414, 0), (0, -r * 0.7071), (r * 1.414, 0), (0, r * 0.7071)]])
    cs = CrossSection.hull(cs)
    return Manifold.extrude(cs, z1 - z0).translate([x, y, z0])


def oblong_z(x, y, z0, z1, l, h):
    """Trou oblong (stadium) le long de Z, allongé en X."""
    cs = CrossSection.hull(CrossSection.circle(h / 2, 24).translate([-(l - h) / 2, 0])
                           + CrossSection.circle(h / 2, 24).translate([(l - h) / 2, 0]))
    return Manifold.extrude(cs, z1 - z0).translate([x, y, z0])


def niche(marge):
    """Volume de la niche (agrandi de `marge`) : fond plat à NICHE_Z, flancs évasés vers l'arrière."""
    h = 200.0
    a = NICHE_L / 2 + marge
    cs = CrossSection([[(-a, 0), (a, 0), (a + h * NICHE_PENTE, h), (-a - h * NICHE_PENTE, h)]])
    # profil en X-Z (profondeur vers +Z), extrudé vers le bas depuis le haut de la niche
    vol = Manifold.extrude(cs, NICHE_Y + marge + HT + 40).rotate([90, 0, 0])
    return vol.translate([0, NICHE_Y + marge, NICHE_Z - marge])


def vis_plaque():
    l, h, _ = PLAQUE
    return [(sx * (l / 2 - 5), PLAQUE_Y + sy * (h / 2 - 5)) for sx in (-1, 1) for sy in (-1, 1)]


def plaque_connectique(vierge=False):
    l, h, e = PLAQUE
    p = Manifold.extrude(CrossSection.square([l, h], center=True).offset(-3, JoinType.Round)
                         .offset(3, JoinType.Round), e)
    for (x, y) in vis_plaque():
        p = p - cyl_z(x, y - PLAQUE_Y, -1, e + 1, PASSAGE_VIS)
    if not vierge:
        for (typ, x, y, d) in PRISES:
            if typ == "rond":
                p = p - cyl_z(x, y, -1, e + 1, d, 48)
            else:
                w, hh = d
                p = p - oblong_z(x, y, -1, e + 1, w, hh)
    return p


def cyl_y(x, z, y0, y1, d):
    c = Manifold.cylinder(y1 - y0, d / 2, d / 2, max(16, int(24 * RESOLUTION)))
    # cylindre le long de Z -> le long de Y : rotation -90 autour de X  (z -> y)
    return c.rotate([-90, 0, 0]).translate([x, y0, z])


def cyl_x(y, z, x0, x1, d):
    c = Manifold.cylinder(x1 - x0, d / 2, d / 2, 16)
    return c.rotate([0, 90, 0]).translate([x0, y, z])


def catmull(pts, n_per=12):
    """Spline de Catmull-Rom (centripète simple) ouverte passant par pts."""
    p = np.asarray(pts, float)
    p = np.vstack([2 * p[0] - p[1], p, 2 * p[-1] - p[-2]])
    out = []
    for i in range(1, len(p) - 2):
        p0, p1, p2, p3 = p[i - 1], p[i], p[i + 1], p[i + 2]
        for t in np.linspace(0, 1, n_per, endpoint=False):
            t2, t3 = t * t, t * t * t
            out.append(0.5 * ((2 * p1) + (-p0 + p2) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t2
                              + (-p0 + 3 * p1 - 3 * p2 + p3) * t3))
    out.append(p[-2])
    return np.array(out)


def facteur_prof(x):
    """Profondeur : maximale au centre, réduite aux extrémités (courbe en cloche douce)."""
    u = min(1.0, abs(x) / XEND)
    return PROF_BOUTS + (PROF_MILIEU - PROF_BOUTS) * 0.5 * (1 + math.cos(math.pi * u))


def profil_base(x):
    """Profil (y, z) de la coque extérieure à l'abscisse x, polygone fermé CCW."""
    c = CRETE + CRETE_ONDE * math.sin(2 * math.pi * x / ONDE_LONG + 0.6)
    k = facteur_prof(x)
    tr = 3.0 * math.sin(2 * math.pi * x / (ONDE_LONG * 0.8) + 1.9)   # ondulation du creux
    cr = CREUX

    def zz(z):  # mise à l'échelle de la profondeur au-delà du plan cadre/capot
        return z if z <= ZC else ZC + (z - ZC) * k

    # dos : de la crête (haut-avant) vers le pied (bas-arrière) en « creux de vague »
    dos = [
        (HT, 0.0),
        (HT + 0.55 * c + 0.8, 6.0),
        (HT + c, 17.0),                       # sommet de la crête
        (HT + 0.85 * c, 30.0),
        (HT - 3 + 0.3 * c, 46.0),
        (88.0, 54.0 - 2 * cr + tr * 0.3),
        (45.0, 58.0 - 6 * cr + tr * 0.6),     # fond du creux
        (0.0, 64.0 - 7 * cr + tr),
        (-40.0, 72.0 - 5 * cr + tr),
        (-75.0, 84.0 - 2 * cr + tr * 0.6),
        (-97.0, 94.0),                        # lèvre de la vague, au-dessus du pied
        (-HT + 1.0, 92.0),
        (-HT, 80.0),
        (-HT, 40.0),
        (-HT, 0.0),
    ]
    dos = [(y, zz(z)) for (y, z) in dos]
    pts = catmull(dos, n_per=14)
    # le bas doit rester plat : on force y = -HT pour les derniers points
    pts[pts[:, 1] < 0, 1] = 0.0
    # polygone (y,z) — le segment avant (z = 0) ferme le contour
    poly = pts[:, [0, 1]]
    if signed_area(poly) < 0:
        poly = poly[::-1]
    cs = CrossSection([poly.tolist()])
    cs = cs.offset(-R_FACE, JoinType.Round).offset(R_FACE, JoinType.Round)   # arrondit les angles vifs
    return cs


def signed_area(p):
    x, y = p[:, 0], p[:, 1]
    return 0.5 * np.sum(x * np.roll(y, -1) - np.roll(x, -1) * y)


def resample(cs, n):
    polys = cs.to_polygons()
    poly = max(polys, key=lambda q: abs(signed_area(np.asarray(q))))
    p = np.asarray(poly, float)
    if signed_area(p) < 0:
        p = p[::-1]
    i0 = int(np.argmin(p[:, 0] + p[:, 1]))          # coin avant-bas = départ stable
    p = np.roll(p, -i0, axis=0)
    seg = np.linalg.norm(np.diff(np.vstack([p, p[:1]]), axis=0), axis=1)
    s = np.concatenate([[0], np.cumsum(seg)])
    t = np.linspace(0, s[-1], n, endpoint=False)
    pc = np.vstack([p, p[:1]])
    return np.column_stack([np.interp(t, s, pc[:, 0]), np.interp(t, s, pc[:, 1])])


def loft(retrait, rayon_bout, chanfrein=False):
    """Balaye le profil le long de X, décalé vers l'intérieur de `retrait`.
    Extrémités : quart de cercle de rayon `rayon_bout` démarrant à XR0 (coque extérieure),
    ou cône à 45° (`chanfrein`, volume intérieur) pour que le dedans des bouts arrondis
    s'imprime sans support quand le capot est imprimé debout."""
    xs_mid = np.linspace(-XR0, XR0, int(90 * RESOLUTION) + 1)
    m = int(14 * RESOLUTION) + 4
    if chanfrein:
        xs_end = XR0 + np.linspace(0, 0.85 * R_BOUT, m)[1:]
    else:
        xs_end = XR0 + np.linspace(0, XEND - XR0, m + 6)[1:]
    xs = np.concatenate([-xs_end[::-1], xs_mid, xs_end])
    slices = []
    for x in xs:
        ax = abs(x)
        if ax <= XR0:
            s = 0.0
        elif chanfrein:
            s = 0.8 * (ax - XR0)      # pente 39° : imprimable sans support
        else:
            # quart de cercle jusqu'à 45°, puis chanfrein à 45° jusqu'au bout plat :
            # le module d'extrémité s'imprime posé sur son bout, sans support
            u, r = ax - XR0, rayon_bout
            s = r - math.sqrt(max(0.0, r * r - u * u)) if u <= U_RACC else S_RACC + PENTE_BOUT * (u - U_RACC)
        cs = profil_base(x)
        d = retrait + s
        if d > 0:
            cs = cs.offset(-d, JoinType.Round)
        slices.append((x, resample(cs, N_PROF)))
    return mesh_from_slices(slices)


def mesh_from_slices(slices):
    n = N_PROF
    verts, tris = [], []
    for i, (x, p) in enumerate(slices):
        for (y, z) in p:
            verts.append((x, y, z))
    S = len(slices)
    for i in range(S - 1):
        a0, b0 = i * n, (i + 1) * n
        for j in range(n):
            j1 = (j + 1) % n
            tris.append((a0 + j, b0 + j, b0 + j1))
            tris.append((a0 + j, b0 + j1, a0 + j1))
    # bouchons
    for idx, flip in ((0, False), (S - 1, True)):
        p = slices[idx][1]
        t = np.asarray(triangulate([p.astype(np.float32)]))
        t = t + idx * n
        for tri in t:
            tris.append(tuple(tri[::-1]) if flip else tuple(tri))
    V = np.asarray(verts, np.float32)
    T = np.asarray(tris, np.uint32)
    if signed_volume(V, T) < 0:
        T = T[:, ::-1].copy()
    man = Manifold(Mesh(vert_properties=V, tri_verts=T))
    if man.status().name != "NoError":
        raise RuntimeError("maillage invalide : %s" % man.status())
    return man


def signed_volume(V, T):
    a, b, c = V[T[:, 0]], V[T[:, 1]], V[T[:, 2]]
    return float(np.sum(np.einsum("ij,ij->i", a, np.cross(b, c))) / 6.0)


def union(parts):
    parts = [p for p in parts if p is not None]
    return Manifold.batch_boolean(parts, __import__("manifold3d").OpType.Add) if parts else None


# ============================================================================
# Construction
# ============================================================================
def bague(c, ext):
    """Bague de jonction à l'abscisse c : bande collée à la paroi intérieure, BAGUE_EP de chaque côté
    du joint, puis chanfrein à 45° (imprimable quand le joint est en haut). Percée de NB_BOULONS trous."""
    BIG = 1000.0
    morceaux = []
    for k in range(int(BAGUE_L) + 1):
        larg = BAGUE_L - k                       # bande de plus en plus étroite en s'éloignant du joint
        if larg <= 0:
            break
        demi = BAGUE_EP + k + 1
        interieur = loft(PAROI - 0.01, R_BOUT - PAROI, chanfrein=True)
        coeur = loft(PAROI + larg, R_BOUT - PAROI, chanfrein=True)
        morceaux.append((interieur - coeur) ^ box(c - demi, c + demi, -BIG, BIG, ZC, BIG))
    b = union(morceaux)
    # trous de boulons répartis sur la ligne médiane de la bande, partie arrière seulement
    mid = resample(profil_base(c).offset(-(PAROI + BAGUE_L / 2), JoinType.Round), 600)
    mid = mid[mid[:, 1] > ZC + 6]
    mid = mid[np.argsort(np.arctan2(mid[:, 1] - 40, mid[:, 0]))]
    trous = []
    for i in range(NB_BOULONS):
        y, z = mid[int((i + 0.5) * len(mid) / NB_BOULONS)]
        trous.append(cyl_x(y, z, c - 30, c + 30, PASSAGE_VIS))
    return b - union(trous)


def construire():
    print("· coque extérieure…")
    ext = loft(0.0, R_BOUT)
    print("· volume intérieur…")
    inte = loft(PAROI, R_BOUT - PAROI, chanfrein=True)
    BIG = 1000.0

    # ---- coque d'une pièce : liseré + rails (plein à l'avant) et dos en vague (paroi mince)
    print("· coque…")
    avant = ext ^ box(-BIG, BIG, -BIG, BIG, -1, ZC)
    poche = box(-XP, XP, -YP, YP, -10, ZP)
    entre_rails = box(-(XP - BUTEE), XP - BUTEE, -RAIL_Y0, RAIL_Y0, ZR0 - 0.02, ZC + 0.01)
    zone = box(-BIG, BIG, -BIG, BIG, ZC, BIG)
    corps = (avant - poche - entre_rails) + ((ext - inte) ^ zone)

    trous = []
    for xc in CENTRES:   # aimants : lamage (tête de vis + rondelle de la dalle) puis logement de l'aimant
        for sx in (-1, 1):
            for sy in (-1, 1):
                x, y = xc + sx * INSERT_X, sy * INSERT_Y
                trous.append(goutte_z(x, y, ZR0 - 1, ZR0 + CUVETTE_H, CUVETTE_D))
                trous.append(goutte_z(x, y, ZR0 + CUVETTE_H - 0.01, ZR0 + CUVETTE_H + AIMANT_H, AIMANT_D))
    for x in VIS_PLATEAU_X:   # vis du plateau électronique, posées par l'avant (fenêtre de la dalle du milieu)
        for sy in (-1, 1):
            trous.append(goutte_z(x, sy * Y_PLATEAU, ZR0 - 1, ZC + 1, PASSAGE_VIS))
            trous.append(goutte_z(x, sy * Y_PLATEAU, ZR0 - 1, ZR0 + 3, TETE_VIS))
    bornes = [-XEND - 1] + COUPES + [XEND + 1]
    for a, b in zip(bornes[:-1], bornes[1:]):   # inserts de fixation sous chaque module (pied / robot)
        xm = 0.5 * (max(a, -XR0) + min(b, XR0))
        for dx in (-INSERTS_PIED, INSERTS_PIED):
            trous.append(cyl_y(xm + dx, (ZR0 + ZC) / 2, -HT - 5, -HT + 9, INSERT))
    for xcut in COUPES:   # pions d'alignement (filament 1.75) dans le liseré : joint avant bien affleurant
        for (y, z) in ((YP + GUIDE + 2.5, 9.0), (-(YP + GUIDE + 2.5), 9.0)):
            trous.append(cyl_x(y, z, xcut - 8, xcut + 8, TIGE_FIL))
    corps = corps - union(trous)

    # ---- aérations : fentes dessus (sortie d'air chaud) et dessous (entrée)
    fentes = []
    x = -XR0 + 14
    while x < XR0 - 14:
        if all(abs(x - c) > 14 for c in COUPES):
            k = facteur_prof(x)
            fentes.append(box(x - 1.6, x + 1.6, HT - 12, HT + 40, ZC + 5, ZC + 5 + 10 * k))
            if abs(x) > NICHE_L / 2 + 8:
                fentes.append(box(x - 1.6, x + 1.6, -HT - 40, -HT + PAROI + 0.5, ZC + 8, ZC + 8 + 40 * k))
        x += 9.0
    corps = corps - union(fentes)

    # ---- niche connectique (au dos, en bas, au centre)
    creux = niche(0.0)
    parois = (niche(PAROI) + box(-NICHE_L / 2 - PAROI, NICHE_L / 2 + PAROI, -HT - 5, NICHE_Y + PAROI,
                                  NICHE_Z - EP_FOND, NICHE_Z + 0.01)) ^ ext ^ zone
    corps = corps + parois - creux
    fx, fy = FENETRE
    corps = corps - box(-fx / 2, fx / 2, PLAQUE_Y - fy / 2, PLAQUE_Y + fy / 2, NICHE_Z - EP_FOND - 1, NICHE_Z + 1)
    for (x, y) in vis_plaque():
        corps = corps - goutte_z(x, y, NICHE_Z - EP_FOND - 1, NICHE_Z + 1, PERCAGE_VIS)

    # ---- jonctions : bagues intérieures boulonnées + rainure de style sur le joint
    print("· jonctions…")
    for c in COUPES:
        corps = corps + bague(c, ext)
        rainure = (ext - loft(RAINURE_P, R_BOUT)) ^ box(c - RAINURE_L / 2, c + RAINURE_L / 2, -BIG, BIG, -BIG, BIG)
        corps = corps - rainure
    return ext, corps


def plateau():
    """Plaque perforée posée sur 4 entretoises (6 mm) : vissée aux rails, voie B."""
    ep, h_ent = 3.0, 6.0
    p = box(-68, 68, -88, 70, h_ent, h_ent + ep)
    bras = []
    for x in VIS_PLATEAU_X:
        for sy in (-1, 1):
            y = sy * Y_PLATEAU
            bras.append(box(x - 6, x + 6, min(y, 0), max(y, 0), h_ent, h_ent + ep))
            bras.append(cyl_z(x, y, 0, h_ent + ep, 10.0))
    p = p + union(bras)
    grille = []
    for gx in np.arange(-60, 61, 10):
        for gy in np.arange(-80, 61, 10):
            grille.append(cyl_z(gx, gy, -1, 20, 3.3, 12))
    # grandes lumières pour l'air derrière la dalle du milieu
    for gx in (-35, 35):
        grille.append(box(gx - 8, gx + 8, 15, 55, -1, 20))
    for x in VIS_PLATEAU_X:
        for sy in (-1, 1):
            grille.append(cyl_z(x, sy * Y_PLATEAU, -1, 20, PERCAGE_VIS))
    return p - union(grille)


def couper(piece, coupes):
    bornes = [-1e4] + list(coupes) + [1e4]
    out = []
    for a, b in zip(bornes[:-1], bornes[1:]):
        out.append(piece ^ box(a, b, -1e4, 1e4, -1e4, 1e4))
    return out


def ecrire_stl(man, chemin):
    """Écrit un STL binaire propre : sans triangles dégénérés ni éclats laissés par les booléens."""
    import trimesh
    morceaux = [p for p in man.decompose() if p.volume() > 1.0]
    man = Manifold.compose(morceaux) if len(morceaux) > 1 else morceaux[0]
    m = man.to_mesh()
    tm = trimesh.Trimesh(np.asarray(m.vert_properties)[:, :3], np.asarray(m.tri_verts), process=True)
    tm.update_faces(tm.nondegenerate_faces(height=1e-5))
    tm.update_faces(tm.unique_faces())
    tm.remove_unreferenced_vertices()
    corps = [c for c in tm.split(only_watertight=False) if c.area > 50.0]
    tm = trimesh.util.concatenate(corps) if len(corps) > 1 else corps[0]
    if not tm.is_watertight:
        trimesh.repair.fill_holes(tm)
    tm.export(chemin)


def poser(man, rot=None):
    """Oriente pour l'impression : rot = liste de rotations [rx, ry, rz] puis pose à z=0, centré."""
    if rot:
        man = man.rotate(rot)
    (x0, y0, z0, x1, y1, z1) = man.bounding_box()
    return man.translate([-(x0 + x1) / 2, -(y0 + y1) / 2, -z0])


def verifier_plateau(nom, man):
    x0, y0, z0, x1, y1, z1 = man.bounding_box()
    d = (x1 - x0, y1 - y0, z1 - z0)
    ok = d[0] <= PLATEAU[0] and d[1] <= PLATEAU[1] and d[2] <= PLATEAU[2]
    print("  %-26s %6.1f x %6.1f x %6.1f mm  %5.0f cm3  %s" % (
        nom, d[0], d[1], d[2], man.volume() / 1000, "OK" if ok else "!! TROP GRAND pour le plateau"))
    return ok


def main():
    out = DOSSIER_STL
    os.makedirs(out, exist_ok=True)
    for f in os.listdir(out):            # repart d'un dossier propre (les anciennes pièces disparaissent)
        if f.endswith(".stl"):
            os.remove(os.path.join(out, f))
    ext, corps = construire()
    noms_seg = ["gauche", "milieu", "droite"] if NB_DALLES == 3 else None
    modules = couper(corps, COUPES)
    pieces = {}
    for i, s in enumerate(modules):
        n = noms_seg[i] if noms_seg else str(i + 1)
        # module d'extrémité : posé sur son bout (chanfrein 45°), joint en haut ;
        # module du milieu : debout sur une face de joint. Aucun support.
        if i == 0:
            rot = [0, -90, 0]
        elif i == len(modules) - 1:
            rot = [0, 90, 0]
        else:
            rot = [0, -90, 0]
        pieces["module_%d_%s" % (i + 1, n)] = (s, poser(s, rot))
    pieces["plateau_electronique"] = (None, poser(plateau(), [180, 0, 0]))
    pieces["plaque_connectique"] = (None, poser(plaque_connectique()))
    pieces["plaque_connectique_vierge"] = (None, poser(plaque_connectique(vierge=True)))
    print("Pièces (orientées pour l'impression) :")
    ok = True
    for nom, (_, m) in pieces.items():
        ok &= verifier_plateau(nom, m)
        ecrire_stl(m, os.path.join(out, nom + ".stl"))
    if "--apercu" in sys.argv:
        assemblage(modules)
    print("STL écrits dans", out, "" if ok else "(ATTENTION : pièce(s) trop grande(s))")


def assemblage(modules):
    """Exporte les éléments montés (repère du modèle) pour les rendus."""
    pl = plateau().translate([0, 0, ZC]) + plaque_connectique().translate([0, PLAQUE_Y, NICHE_Z])
    dalles = union([box(xc - DALLE / 2 + 0.15, xc + DALLE / 2 - 0.15, -DALLE / 2, DALLE / 2, 0.0, EP_DALLE)
                    for xc in CENTRES])
    for f in os.listdir(DOSSIER_APERCU):
        os.remove(os.path.join(DOSSIER_APERCU, f))
    for i, m in enumerate(modules):
        ecrire_stl(m, os.path.join(DOSSIER_APERCU, "vue_module%d.stl" % (i + 1)))
    ecrire_stl(pl, os.path.join(DOSSIER_APERCU, "vue_plateau.stl"))
    ecrire_stl(dalles, os.path.join(DOSSIER_APERCU, "vue_dalles.stl"))


if __name__ == "__main__":
    os.makedirs(DOSSIER_APERCU, exist_ok=True)
    main()
