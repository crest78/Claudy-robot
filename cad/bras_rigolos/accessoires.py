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
def plat(m, k=-3.2): return m ^ box(-60, 60, k, 60, -60, 120)                # accessoire imprimé à plat sur le dos y = k
def col(): return lathe([(0, 0), (RT, 0), (RT + 1.5, 1.5), (RT + 1.5, 4), (RT - .3, 5.5), (0, 5.5)]) + tige()
def disque(r0, r1, y0, y1, z, x=0, n=128): return Manifold.cylinder(y1 - y0, r0, r1, n).rotate([-90, 0, 0]).translate([x, y0, z])
def vinyle():
    """Disque de DJ, imprimé à plat."""
    k = -3.2; z = 30; d = disque(24, 24, k, k + 3.2, z)
    for r in (11.5, 13.5, 15.5, 17.5, 19.5, 21.5): d -= disque(r + .45, r + .45, k + 2.6, 5, z) - disque(r - .45, r - .45, k + 2, 6, z)
    m = plat(col() + d + b18.hull(box(-4, 4, k, 1.8, 4, 5), box(-3, 3, k, 0, 9, 10)))
    t = disque(9, 9, k + 2.4, k + 3.8, z) - disque(1.6, 1.6, -9, 9, z)
    return [('disque', m), ('etiquette', t)]
def maraca():
    b = lathe([(0, 0), (RT, 0), (5.4, 3), (4.4, 12), (5.4, 16), (0, 16)])
    def f(P): return ell(P, [0, 0, 32], [13, 13, 18])
    s = Manifold.sphere(1, 128).scale([13, 13, 18]).translate([0, 0, 31]) ^ box(-20, 20, -20, 20, 14.5, 60)
    s += lathe([(0, 14.5), (5.4, 14.5), (11.2, 21), (0, 21)])
    r = (s.scale([1.03, 1.03, 1]) - s.scale([.93, .93, 1])) ^ (box(-20, 20, -20, 20, 25, 27.5) + box(-20, 20, -20, 20, 35, 37.5))
    return [('corps', tige() + b + s), ('bandes', r)]
def pizza():
    """Part de pizza, imprimée à plat : la pointe en bas, la croûte en haut."""
    k = -3.2
    t = CS([[(-3, 3), (3, 3), (18.5, 45), (-18.5, 45)]]).extrude(4).rotate([90, 0, 0]).translate([0, k + 4, 0])
    c = Manifold.batch_hull([Manifold.sphere(4.6, 48).translate([x, k + 2.6, 46 - x * x * .012]) for x in (-17, -9, 0, 9, 17)])
    m = plat(col() + t + c, k)
    g = Manifold()
    for x, z, r in ((-4, 32, 4.6), (6.5, 37, 4.4), (2.5, 21, 4.2), (-9, 40, 3.6)): g += disque(r, r - .8, k + 3, k + 5.4, z, x, 48)
    return [('pate', m), ('garniture', g)]
def banane():
    def f(P):
        a = np.linspace(-62, 58, 13); pts = [(-24 + 24 * math.cos(math.radians(t)) + 4, 0, 27 + 27 * math.sin(math.radians(t))) for t in a]
        r = np.interp(a, [-62, -50, -20, 20, 45, 58], [4.4, 6.6, 8.6, 8.6, 5.6, 2.6]); d = chain(P, pts, r)
        return d + .5 * np.abs(np.sin(2.5 * np.arctan2(P[:, 1], P[:, 0] + 2)))
    b = mesher(f, (-22, -12, -4), (18, 12, 62), .55, comble=False) ^ box(-40, 40, -40, 40, 1.5, 80)
    q = b ^ box(-40, 40, -40, 40, 0, 90).rotate([2, 3, 0]).translate([0, 0, 49.0])
    return [('peau', tige() + lathe([(0, 0), (RT, 0), (8.2, 3.5), (8.2, 5), (0, 9)]) + b), ('bout', q)]
def sucette():
    k = -3.2; z = 38; m = plat(col() + b18.hull(box(-3.4, 3.4, k, 1.8, 4, 5), box(-2.8, 2.8, k, 0, 22, 23)), k)
    d = disque(18, 18, k, k + 5, z) + disque(18, 16.8, k + 5, k + 6.2, z)
    a = np.linspace(0, 5 * math.pi, 120); s = Manifold(); P = [(2.2 + 14 * t / a[-1], t) for t in a]
    for (r, t), (r2, t2) in zip(P, P[1:]): s += b18.hull(*[disque(1.5, 1.5, k + 4.6, k + 6.8, z + q * math.sin(u), q * math.cos(u), 16) for q, u in ((r, t), (r2, t2))])
    return [('baton', m + d), ('spirale', s)]
def ventouse():
    """Débouche-WC, tenu à l'envers comme un micro."""
    m = lathe([(0, 0), (RT, 0), (RT, 24), (0, 24)])
    v = lathe([(0, 22), (5.6, 22), (7.4, 24), (7.4, 28), (15.5, 38), (17.5, 44), (17.5, 47), (15.3, 47), (13.5, 40), (6, 32), (0, 32)])
    return [('manche', tige() + m), ('caoutchouc', v)]
def net(f):
    """Couleurs qui ne se recouvrent pas : la 1re pièce laisse la place à la 2e."""
    def g():
        p = f(); return [(p[0][0], gros(p[0][1] - p[1][1], 5)), p[1]] if len(p) == 2 else p
    return g
TOUS = {n: net(f) for n, f in dict(micro=micro, chope=chope, frites=frites, glace=glace, pilon=pilon, spatule=spatule,
                                   vinyle=vinyle, maraca=maraca, pizza=pizza, banane=banane, sucette=sucette, ventouse=ventouse).items()}
A_PLAT = ('spatule', 'vinyle', 'pizza', 'sucette')                          # imprimés couchés, dos y = -3,2 sur le plateau
COUL = {'micro.tige': '#3a3a3c', 'micro.tete': '#9a9ca0', 'chope.verre': '#e0a024', 'chope.mousse': '#f3ecdc', 'frites.cornet': '#8e2430', 'frites.frites': '#efc14a',
        'glace.cornet': '#cf9650', 'glace.creme': '#f3ecdc', 'pilon.os': '#f3ecdc', 'pilon.viande': '#b5682e', 'spatule.spatule': '#8d9094',
        'vinyle.disque': '#1f1f23', 'vinyle.etiquette': '#c23a33', 'maraca.corps': '#d9822b', 'maraca.bandes': '#2f8f83', 'pizza.pate': '#e0a24a', 'pizza.garniture': '#b3202c',
        'banane.peau': '#f0cd3a', 'banane.bout': '#5a3d25', 'sucette.baton': '#f7f3ea', 'sucette.spirale': '#d6457a', 'ventouse.manche': '#cf9650', 'ventouse.caoutchouc': '#b3202c'}
if __name__ == '__main__':
    for n in TOUS:
        tot = Manifold()
        for p, m in TOUS[n](): m2tm(m).export(f'acc_{n}.{p}.stl'); tot += m
        print(n, [round(v, 1) for v in tot.bounding_box()], round(tot.volume() / 1000, 1), 'cm3', len(tot.decompose()))
