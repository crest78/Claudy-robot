"""Casque de DJ posé sur les oreilles v1.17 (rien à coller ni à ouvrir sur Claudy) + mini-chapeaux aimantés sur l'arceau.

Repère de Claudy (x côté, y arrière, z haut). Montage : une coque sur chaque oreille, puis l'arceau descend dans les
2 glissières en queue d'aronde. L'arceau verrouille les coques ; on tire vers le haut pour tout enlever.
Arceau imprimé couché sur le flanc, coques face extérieure sur le plateau, chapeaux debout : aucun support.
"""
from commun import *
from manifold3d import CrossSection as CS
import accessoires as A
YO, ZO, ZTOP = -2.0, 273.0, 344.9                                          # axe des oreilles ; dessus de l'arceau
box, hull, cylx, cyl, lathe = b18.box, b18.hull, b18.cylx, A.cyl, A.lathe
MX = 10.0                                                                  # aimants 6x3 à x = +-10
LB, LT_, EP = 10.0, 6.2, 5.0                                               # queue d'aronde : demi-largeurs dehors / côté tête, épaisseur
X0, X1, ZB, ZN = 85.3, 90.3, 296.0, 314.0

def tete2d():
    """Contour de la tête (x, z) entre y = -14 et 10, pris sur l'assemblage."""
    s = trimesh.load(os.path.join(HERE, '..', 'assemblage_claude.glb')); T, g = s.graph[[n for n in s.graph.nodes_geometry if n.startswith('tete_coque')][0]]
    m = s.geometry[g].copy().apply_transform(T); return np.concatenate([m.section([0, 0, 1], [0, 0, z]).vertices[:, :2] for z in (-13.5, -2.1, 9.5)])
def arceau():
    p = tete2d(); h = CS.hull_points(p).offset(.9, m3d_join())              # 0,9 mm d'air autour de la tête
    i = CS.hull_points(np.concatenate(h.to_polygons() + [np.array([(X0, 317), (-X0, 317), (X0, 200), (-X0, 200)])]))
    o = i.offset(EP, m3d_join()); a = (o - i) ^ CS.square([400, 200]).translate([-200, ZB + .4])
    m = a.extrude(2 * LB).rotate([90, 0, 0]).translate([0, YO + LB, 0])
    ch = []                                                                # chanfrein côté tête sur toute la glissière
    for sx in (1, -1):
        for sy in (1, -1):
            c = hull(*[box(*sorted((sx * x, sx * (x + .01))), *sorted((YO + sy * w, YO + sy * 20)), 280, 316) for x, w in ((X0 - .02, LT_), (X1 - .9, LB))]); ch.append(c)
    for c in ch: m -= c
    for x in (-MX, MX): m -= cyl(3.1, 3.1, ZTOP - 3.15, ZTOP + 3, x, YO, 48)
    return m
def m3d_join():
    from manifold3d import JoinType; return JoinType.Round
def coque():
    J = .25
    c = hull(cylx(27, 105.9, 106, YO, ZO), cylx(30, 102.9, 103, YO, ZO), cylx(30, 85.2, 85.3, YO, ZO))
    n = hull(cylx(29.9, 102.8, 102.9, YO, ZO), box(85.2, 94, YO - 14, YO + 14, 290, ZN))
    n = n ^ box(80, 110, YO - 14.0, YO + 14.0, 270, 330); m = c + n
    m -= lathe([(29, 91), (31, 89), (31, 93)]).rotate([0, 90, 0]).translate([0, YO, ZO]) ^ box(80, 100, -60, 60, 200, ZO + 24)     # couture du coussinet
    m -= cylx(20.85, 80, 97.4, YO, ZO) + hull(cylx(20.85, 97.3, 97.4, YO, ZO), cylx(16.9, 101.3, 101.4, YO, ZO))     # l'oreille
    m -= hull(*[box(x, x + .01, YO - w - J, YO + w + J, ZB, 330) for x, w in ((80, LT_), (X0 - .3, LT_))]) + hull(*[box(x, x + .01, YO - w - J, YO + w + J, ZB, 330) for x, w in ((X0 - .31, LT_), (X1 - .9, LB), (X1 + J, LB))])
    for r in (22, 15): m -= cylx(r + .6, 105.2, 107, YO, ZO) - cylx(r - .6, 105, 108, YO, ZO)       # disques gravés
    e = [(-5, 11), (3, 11), (0, 2.5), (6, 2.5), (-4, -12), (-1, -2), (-7, -2)]                        # petit éclair
    m -= CS([e]).extrude(3).rotate([90, 0, 90]).translate([105.2, YO, ZO]) if CS([e]).area() > 0 else CS([e[::-1]]).extrude(3).rotate([90, 0, 90]).translate([105.2, YO, ZO])
    return m

# ---------------------------------------------------------------- mini-chapeaux : z = 0 = dessus de l'arceau, avant = -y
def aim(m): return m - sum((cyl(3.1, 3.1, -1, 3.15, x, 0, 48) for x in (-MX, MX)), Manifold())
def sph(r, x, y, z, s=(1, 1, 1), n=96): return Manifold.sphere(1, n).scale([r * s[0], r * s[1], r * s[2]]).translate([x, y, z])
def canard():
    def f(P):
        d = ell(P, [0, 3, 11], [16.5, 21, 13]); q = P.copy()
        d = smin(d, cone(P, [0, 18, 15], [0, 25, 24], 7, 2), 6)             # queue
        d = smin(d, ell(P, [0, -7, 31], [12.5, 12.5, 12]), 4)
        d = smin(d, cone(P, [0, -10, 17], [0, -21, 27.2], 6, 2.2), 3)       # gorge : porte le bec sans support
        q[:, 0] = np.abs(q[:, 0]); d = smin(d, ell(q, [15, 6, 13], [4, 11, 6.5]), 1.5)
        return smax(d, -P[:, 2], .5)
    c = mesher(f, (-22, -24, -1), (22, 30, 46), .55, comble=False)
    def g(P):
        return smin(ell(P, [0, -20, 29.5], [6.8, 7.5, 2.3]), ell(P, [0, -17, 28], [5.5, 6, 4]), 2)
    b = mesher(g, (-9, -30, 20), (9, -8, 36), .4, comble=False)
    y = sum((sph(2.4, s * 6.63, -16.57, 34.47, n=90) for s in (1, -1)), Manifold())
    return [('corps', aim(c + hull(cyl(13, 13, 0, .1), cyl(14.5, 14.5, 3, 4)))), ('bec', b), ('yeux', y)]
def disco():
    g = Manifold()
    R = 17
    v, t = [], []
    for i in range(-5, 6):                                                 # facettes carrées : rainures horizontales et verticales
        z = i * 15; r = R * math.cos(math.radians(z)); h = R * math.sin(math.radians(z)); g += lathe([(max(r - 2, .1), h - .35), (r + 2, h - 1.2), (r + 2, h + 1.2), (max(r - 2, .1), h + .35)], 56)
    for k in range(12): g += box(-.4, .4, -30, 30, -30, 30).rotate([0, 0, k * 15 + 1.3])
    s = Manifold.sphere(R, 128) - (g - Manifold.sphere(R - .7, 100))
    return [('pied', aim(lathe([(0, 0), (15, 0), (15, 3), (13.8, 4.2), (6, 7), (6, 10), (0, 10)]))), ('boule', (s.translate([0, 0, 23]) + lathe([(0, 9), (7.5, 9), (12.6, 14), (0, 14)])) ^ box(-30, 30, -30, 30, 9.99, 60))]
def helice():
    b = lathe([(0, 0), (18, 0)] + [(18 * math.cos(a), 1.5 + 15 * math.sin(a)) for a in np.linspace(0, math.pi / 2, 24)])
    vis = hull(cyl(13, 13, 0, 2.2, 0, -9), cyl(15, 15, 0, 2.2, 0, -14)); b += vis
    dedans = sum((Manifold.cube([40, 40, 60]).translate([.03, .03, 0]).rotate([0, 0, a]) for a in (0, 180)), Manifold())
    calotte = b ^ box(-40, 40, -40, 40, 2.3, 60)
    mat = lathe([(0, 15), (3.2, 15), (3.2, 20), (2.0, 20.01), (2.0, 24.6), (2.55, 25.6), (2.0, 27.2), (0, 27.2)]) - box(-.5, .5, -5, 5, 21.5, 40)     # axe fendu : l'hélice se clipse et tourne
    p = lathe([(2.4, 0), (4.8, 0), (4.8, 4.0), (2.4, 4.0)])
    for s in (0, 180):
        q = hull(box(3.6, 4.6, -2.2, 2.2, 0, 1), box(20, 20.1, -6, 6, 0, 1), cyl(6, 6, 0, 1.0, 22, 0)); q += hull(box(3.6, 4.6, -2.2, 2.2, 0, 3.4), box(12, 12.1, -4, 0, 0, 1.0)); p += q.rotate([0, 0, s])
    j = gros(calotte - dedans - cyl(3.4, 3.4, 10, 40), 1)
    return [('rouge', aim(gros(b - j, 1) + mat)), ('jaune', j), ('pales', p.translate([0, 0, 20.3]))]
def haut_de_forme():
    m = lathe([(0, 0), (22, 0), (23, 1), (23, 2), (22, 3), (14, 3), (13.2, 5), (13.6, 18), (15.5, 31), (15, 32), (0, 32)])
    r = lathe([(12, 3), (14.6, 3), (14.6, 10.5), (12, 10.5)])
    return [('feutre', aim(gros(m - r, 5))), ('ruban', gros(r - lathe([(0, 0), (12.6, 0), (12.6, 40), (0, 40)]), 1))]
def toque():
    b = cyl(14.5, 15, 0, 15); t = Manifold()
    for i in range(7): t += sph(8.8, 10.5 * math.cos(i * 2 * math.pi / 7), 10.5 * math.sin(i * 2 * math.pi / 7), 21)
    t += sph(12, 0, 0, 23) + sph(8, 2, 0, 28)
    for i in range(18): b -= cyl(.7, .7, 2, 13).translate([15, 0, 0]).rotate([0, 0, i * 20])
    t += lathe([(0, 9), (15, 9), (18.5, 17), (0, 17)])
    return [('toque', aim(b + t))]
def oeuf():
    def f(P):
        a = np.arctan2(P[:, 1], P[:, 0]); r = np.hypot(P[:, 0], P[:, 1]); R = 23 + 2.6 * np.sin(3 * a + .5) + 1.8 * np.sin(5 * a + 2)
        return smax((r - R) * .85, np.abs(P[:, 2] - 2.4) - 2.4, 2.2)
    return [('blanc', aim(mesher(f, (-30, -30, -.6), (30, 30, 6), .5, comble=False) ^ box(-40, 40, -40, 40, .15, 10)).translate([0, 0, -.15])), ('jaune', sph(10, 2, -1, 4.2, (1, 1, .8)) ^ box(-40, 40, -40, 40, 4.4, 20))]
def net(f):
    def g():
        p = f(); o = []
        for i, (n, m) in enumerate(p):
            for _, q in p[i + 1:]: m = m - q
            o.append((n, gros(m, 1)))
        return o
    return g
CHAP = {n: net(f) for n, f in dict(canard=canard, disco=disco, helice=helice, haut_de_forme=haut_de_forme, toque=toque, oeuf=oeuf).items()}
CC = {'canard.corps': '#f2c230', 'canard.bec': '#e8792b', 'canard.yeux': '#1c1c20', 'disco.pied': '#3a3a3c', 'disco.boule': '#c9ced6', 'helice.rouge': '#c23a33', 'helice.jaune': '#efc14a', 'helice.pales': '#3f7fc4',
      'haut_de_forme.feutre': '#2c2c30', 'haut_de_forme.ruban': '#a32631', 'toque.toque': '#f7f3ea', 'oeuf.blanc': '#fbf8f0', 'oeuf.jaune': '#f2b01e', 'casque.arceau': '#2c2c30', 'casque.coque': '#a32631'}
