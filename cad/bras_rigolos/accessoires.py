"""Accessoires à glisser dans le poing des bras de poulet. Repère : axe z = axe du trou, z = 0 = dessus du poing.

Tige de Ø9,5 fendue (2 lames) avec un léger renflement au bout : elle entre à la main et tient par ressort, sans colle.
Tous s'impriment debout sur la tige (bordure 5 mm conseillée), sauf la spatule (à plat), sans support : évasements à 45°.
"""
from commun import *
from manifold3d import CrossSection as CS
RT = 4.75; LT = 25.0
box = b18.box
def cyl(r0, r1, z0, z1, x=0, y=0, n=96): return Manifold.cylinder(z1 - z0, r0, r1, n).translate([x, y, z0])
def lathe(pts, n=128): return Manifold.revolve(CS([pts]), n)
def tige():
    t = lathe([(0, -LT), (4.2, -LT), (5.15, -LT + 2.2), (5.15, -LT + 4.0), (RT, -LT + 7.5), (RT, 0.2), (0, 0.2)])
    return t - box(-1.2, 1.2, -9, 9, -LT - 1, -LT + 19) - cyl(1.2, 1.2, -9, 9).rotate([90, 0, 0]).translate([0, 0, -LT + 19])

def micro():
    s = Manifold.sphere(12.2, 128)
    g = Manifold()                                                         # grille : sillons croisés
    for i in range(-3, 4):
        for r in ([90, 0, 45], [90, 0, -45]):
            t = Manifold.cylinder(1.1, 14, 14, 96, True) - Manifold.cylinder(2, *(2 * [math.sqrt(12.2 ** 2 - (i * 3.4) ** 2) - 0.7]), 96, True); g += t.translate([0, 0, i * 3.4]).rotate(r)
    s = (s - g).translate([0, 0, 33])
    c = lathe([(0, 0), (RT, 0), (RT + 1.6, 1.6), (9.4, 21), (9.4, 23), (0, 23)])
    b = lathe([(0, 22), (9.4, 22), (12.9, 25.5), (12.9, 28.5), (11, 30.4), (0, 30.4)])
    return [('tige', tige() + c), ('tete', s + b)]
def chope():
    m = lathe([(0, 0), (RT, 0), (13, 8.25), (13, 11), (12.2, 12), (12.2, 33), (13, 34), (13, 37), (0, 37)])
    for i in range(10):                                                    # côtes du verre
        a = i * 36; m -= cyl(1.7, 1.7, 14, 31).translate([13.4, 0, 0]).rotate([0, 0, a + 18])
    an = Manifold()                                                        # anse à l'avant, départ à 45°
    P = [(11, 13), (18.5, 20.5), (18.5, 27.5), (11, 33)]
    for p, q in zip(P, P[1:]):
        an += b18.hull(*[box(-2.6, 2.6, -r - 2, -r + 2, z - 2, z + 2) for r, z in (p, q)])
    b = Manifold()
    for x, y, r, z in ((0, 0, 9.5, 37), (7, 4, 5.8, 37.5), (-6, 6, 6, 37.5), (-6, -6, 5.8, 38), (5, -7, 6, 37), (1, 9, 4.6, 37), (2, -1, 7, 42)):
        b += Manifold.sphere(r, 48).translate([x, y, z])
    b = b ^ box(-14, 14, -14, 14, 36.8, 60)
    return [('verre', tige() + m + an), ('mousse', b)]
def frites():
    c = lathe([(0, 0), (RT, 0), (RT + 3.5, 3.5), (13.5, 33), (0, 33)]) - lathe([(0, 27), (11.0, 27), (12.4, 34), (0, 34)])
    f = Manifold(); rng = np.random.default_rng(4)
    for x in range(-2, 3):
        for y in range(-2, 3):
            if x * x + y * y > 6: continue
            h = 41 + rng.uniform(0, 13); ax, ay = x * 2.0 + rng.uniform(-2, 2), y * 2.0 + rng.uniform(-2, 2)
            f += Manifold.cube([3.5, 3.5, h - 27.01 + 3], True).translate([0, 0, (h - 24.01) / 2]).rotate([-ay, ax, 0]).translate([x * 3.7, y * 3.7, 26])
    f = f ^ box(-20, 20, -20, 20, 25, 80)
    return [('cornet', tige() + c), ('frites', f)]
def glace():
    c = lathe([(0, 0), (RT, 0), (11.8, 28), (12.8, 29), (12.8, 32), (0, 32)])
    g = Manifold()                                                         # gaufrette : fines rainures croisées
    for i in range(10):
        for sg in (1, -1):
            for k in range(6):
                q = [box(-.4, .4, -r - 1, -r + .45, z - .1, z + .1).rotate([0, 0, i * 36 + sg * a]) for r, z, a in [(RT + (11.8 - RT) * t, 28 * t, 75 * t) for t in (.17 + k * .13, .17 + (k + 1) * .13)]]
                g += b18.hull(*q)
    c -= g
    b = Manifold()
    for z, r in ((36, 12.2), (43, 9.6), (49, 6.6)):
        b += Manifold.sphere(1, 96).scale([r, r, 6.2]).translate([0, 0, z])
    b += cyl(4.6, 0.8, 53, 60)
    b = b ^ box(-20, 20, -20, 20, 31.8, 80)
    return [('cornet', tige() + c), ('creme', b)]
def pilon():
    """Une cuisse de poulet... tenue par un bras de poulet."""
    os_ = lathe([(0, 0), (RT, 0), (RT, 10), (0, 10)])
    def f(P):
        d = cone(P, [0, 0, 12], [0, 0, 37], 6.2, 13.5); d = smin(d, ell(P, [2.5, 0, 38], [13.5, 13.5, 14]), 5)
        q = np.sin(P[:, 0] * .8 + P[:, 2] * .3) * np.sin(P[:, 1] * .8) * np.sin(P[:, 2] * .7); return d - 0.35 * q
    return [('os', tige() + os_), ('viande', mesher(f, (-18, -18, 4), (22, 18, 58), 0.6, comble=False))]
def spatule():
    """Spatule de barbecue, imprimée à plat (dos plat)."""
    k = -3.2                                                                # tout ce qui est sous y = k est coupé
    m = lathe([(0, 0), (RT, 0), (RT + 1.5, 1.5), (RT + 1.5, 4), (RT - .3, 5.5), (0, 5.5)]) + tige()
    m += b18.hull(box(-3.6, 3.6, k, 1.8, 4, 5), box(-2.6, 2.6, k, 0, 30, 31))
    p = CS([[(-4, 0), (4, 0), (13, 9), (13, 29), (11, 31), (-11, 31), (-13, 29), (-13, 9)]]).extrude(3.2)
    for x in (-7.5, -2.5, 2.5, 7.5): p -= Manifold.batch_hull([cyl(1.2, 1.2, -1, 5, x, 11, 32), cyl(1.2, 1.2, -1, 5, x, 25, 32)])
    p = p.rotate([90, 0, 0]).translate([0, k + 3.2, 27])
    return [('spatule', (m + p) ^ box(-40, 40, k, 40, -60, 90))]
def net(f):
    """Couleurs qui ne se recouvrent pas : la 1re pièce laisse la place à la 2e."""
    def g():
        p = f(); return [(p[0][0], gros(p[0][1] - p[1][1], 5)), p[1]] if len(p) == 2 else p
    return g
TOUS = {n: net(f) for n, f in dict(micro=micro, chope=chope, frites=frites, glace=glace, pilon=pilon, spatule=spatule).items()}
COUL = {'micro.tige': '#3a3a3c', 'micro.tete': '#9a9ca0', 'chope.verre': '#e0a024', 'chope.mousse': '#f3ecdc', 'frites.cornet': '#8e2430', 'frites.frites': '#efc14a',
        'glace.cornet': '#cf9650', 'glace.creme': '#f3ecdc', 'pilon.os': '#f3ecdc', 'pilon.viande': '#b5682e', 'spatule.spatule': '#8d9094'}
if __name__ == '__main__':
    for n in TOUS:
        tot = Manifold()
        for p, m in TOUS[n](): m2tm(m).export(f'acc_{n}.{p}.stl'); tot += m
        print(n, [round(v, 1) for v in tot.bounding_box()], round(tot.volume() / 1000, 1), 'cm3', len(tot.decompose()))
