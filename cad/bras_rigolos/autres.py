"""Cinq autres bras rigolos (dessins originaux), sur la même épaule aimantée : pince de crabe, tentacule, gant de boxe
sur ressort, aile de petit diable, aile d'ange. Tous à dos plat : ils s'impriment à plat, sans support."""
from commun import *
def pol(r, a): return (r * math.cos(math.radians(a)), r * math.sin(math.radians(a)))     # (y, z) ; 180 = devant, 270 = bas

def pince():
    def f(P):
        d = smin(dome(P, 31, 11), chain(P, [(5, 1, -10), (7, 5, -38)], [16, 10]), 7)
        d = smin(d, chain(P, [(7, 5, -38), (8, -16, -46)], [11.5, 9.0]), 2.0)
        c = ell(P, [5, -50, -40], [17, 31, 22]); c = smin(c, ell(P, [5, -36, -42], [18, 17, 19]), 5)
        c = smin(c, chain(P, [(5, -62, -24), (5, -76, -29), (5, -83, -38)], [8.5, 5.5, 1.8], 3), 5)       # doigt du haut, crochu
        g = chain(P, [(8, -95, -42.5), (8, -70, -41.5), (8, -45, -38)], [10, 6.0, 2.0]); g = np.minimum(g, 9e9)
        q = P * np.array([.25, 1, 1]); G = chain(q, [(2, -95, -44), (2, -72, -42), (2, -46, -38)], [11, 6.6, 2.2])
        c = smax(c, -G, 1.6)
        for y, z in ((-57, -34.6), (-65, -33.6), (-58, -44.5), (-66, -48.3)):                              # dents
            t = np.maximum(ell(P * np.array([.3, 1, 1]), [1.5, y, z], [4.5, 2.9, 3.4]), P[:, 0] - 13); c = smin(c, t, 1.2)
        d = smin(d, c, 2.0)
        for y, z, r in ((-34, -33, 3.6), (-43, -29.5, 2.8), (-27, -42, 2.6)): d = smin(d, ell(P, [21.4 if r > 3 else 20, y, z], [r, r, r]), 1.6)
        return d
    return f, (-2, -88, -68), (28, 34, 34)

SG = 1
def tentacule():
    c = []
    for i in range(41):                                                    # descend, part vers l'avant, puis s'enroule
        t = i / 40
        if t < .45: q = t / .45; y, z = 6 * math.sin(q * 3.0), -6 - 38 * q
        else:
            q = (t - .45) / .55; a = math.radians(-25 - 400 * q); r = 21 * (1 - q) ** .75 + 5.5; y, z = -21 + r * math.cos(a), -36 + r * math.sin(a) * .95
        c.append((y, z))
    c = np.array(c); R = np.interp(np.linspace(0, 1, 41), [0, .45, 1], [15.5, 11.5, 3.2])
    from scipy.interpolate import CubicSpline
    fin = np.linspace(0, 40, 121); cf = CubicSpline(np.arange(41), c)(fin); RF = np.interp(fin, np.arange(41), R)
    pts = [(RF[i] * .55, *cf[i]) for i in range(121)]
    vent = []                                                              # deux ventouses de front, sur la face visible, vers le creux
    for i in np.linspace(9, 37, 15):
        k = int(round(i)); T = c[min(k + 1, 40)] - c[k - 1]; T /= np.hypot(*T); N = np.array([T[1], -T[0]]) * SG
        s = R[k]; al = math.radians(48); vent.append((np.array([s * .55 + s * math.sin(al), *(c[k] + N * s * math.cos(al))]), np.array([math.sin(al), *(N * math.cos(al))]), s * .40))
    def f(P):
        d = smin(dome(P, 31, 11), chain(P, pts, RF), 6)
        for p, n, r in vent:
            q = P - p; h = q @ n; rho = np.sqrt(np.maximum((q * q).sum(1) - h * h, 0))
            d = smax(d, -(ln(q - n * r * .75) - r * 1.0), .5); d = smin(d, np.hypot(rho - r * .85, h) - r * .34, .6)
        return d
    return f, (-2, -52, -72), (30, 34, 34)

def gant():
    u = np.array([-math.cos(math.radians(36)), -math.sin(math.radians(36))]); v = np.array([-u[1], u[0]])
    def L(a, b=0): return u * a + v * b                                     # a = le long du bras depuis l'épaule, b = en travers
    def f(P):
        d = smin(dome(P, 31, 11), cone(P, [3, *L(4)], [5, *L(27)], 17, 13.5), 6)
        w = P[:, 1:]; s = w @ u; n = np.hypot(w @ v, np.maximum(P[:, 0] - 4, 0)); ph = (s - 27) / 5.6
        sp = np.maximum((n - (10.2 + 2.6 * np.cos(2 * np.pi * ph))) * .5, np.maximum(24 - s, s - 53)); d = smin(d, sp, .6)
        m = smax(n - 14.2, np.maximum(51.5 - s, s - 58.5), 1.6)              # manchette
        g = smin(ell(P, [7, *L(73, -1)], [18, 16.5, 16.5]), cone(P, [5, *L(60)], [7, *L(70)], 11.5, 14.5), 6)
        p = chain(P, [(12, *L(61, 9)), (19, *L(68, 8.5)), (21, *L(76, 5))], [5.5, 6.0, 5.0], 2)
        g = np.minimum(smax(g, -(p - 1.1), .8), p)                           # pouce détaché par un sillon
        return smin(d, smin(m, g, .6), .4)
    return f, (-2, -84, -66), (32, 34, 34)

def aile_diable():
    K = 0.775                                                              # rayon <= 71 mm : l'aile passe au-dessus du socle quand le bras se lève
    poignet = np.array([33.0, 55.0]); D = [(80, 40), (82, 5), (66, -28), (36, -46)]
    V = [(-8, 20)]; V += [(2, 34), (20, 52), tuple(poignet + [0, 3])]
    def arc(a, b, c, n=9):
        t = np.linspace(0, 1, n)[1:, None]; a, b, c = map(np.array, (a, b, c)); return [tuple(x) for x in (1 - t) ** 2 * a + 2 * t * (1 - t) * c + t * t * b]
    V += arc(V[-1], D[0], (64, 58)); V += arc(D[0], D[1], (64, 24)); V += arc(D[1], D[2], (58, -2)); V += arc(D[2], D[3], (42, -16)); V += arc(D[3], (-8, -20), (14, -16))
    V = np.array(V)
    def f(P0):
        P = P0 / np.array([1, K, K])
        m = np.maximum(poly(P[:, 1:], V), P[:, 0] - 3.0) * K                # membrane de 3 mm
        d = smin(m, dome(P0, 31, 11), 5)
        d = smin(d, chain(P, [(4, 0, 6), (4, 14, 38), (4, *poignet)], [9, 6, 5.5], 3), 1.5)
        for e in D[:3]:
            mid = (poignet + np.array(e)) / 2 + np.array([4, 3])
            d = smin(d, chain(P, [(2.5, *poignet), (3, *mid), (1.6, *e)], [4.6, 3.6, 1.9], 2), 1.2)
        d = smin(d, chain(P, [(2.5, 4, 0), (2.5, 18, -18), (1.6, *D[3])], [5, 3.6, 1.9], 2), 1.5)
        return smin(d, chain(P, [(4, *poignet), (4, 31, 63), (3, 25, 68)], [5, 3.6, 1.3], 1), 1)   # petite griffe
    return f, (-2, -34, -42), (18, 86, 72)

def aile_ange():
    pl = []                                                                # plumes : 3 rangs qui se recouvrent
    for i in range(7): a = 60 - i * 17.5; pl.append((pol(22, a), pol(62 - i * 2.2, a), 10.6 - i * .2, 3.6 - .22 * (i % 2)))
    for i in range(6): a = 64 - i * 20; pl.append((pol(16, a), pol(47 - i * 1.6, a), 9.8 - i * .3, 6.6 - .3 * (i % 2)))
    for i in range(5): a = 68 - i * 24; pl.append((pol(8, a), pol(33 - i * .8, a), 9.0, 9.6 - .35 * (i % 2)))
    def f(P):
        d = dome(P, 27, 12.5); d = np.minimum(d, dome(P, 31, 6)); g = None; q = P[:, 1:]
        for (a, b, r, h) in pl:
            a, b = np.array(a), np.array(b); e = b - a; L = np.hypot(*e); e = e / L; s = (q - a) @ e; n = np.abs((q - a) @ np.array([-e[1], e[0]]))
            w = r * np.sqrt(np.clip(1 - (np.maximum(s - L * .62, 0) / (L * .38 + r)) ** 2, 1e-4, 1))        # bout en ogive
            bord = np.maximum(n - w, np.maximum(-s, s - L - r)) * .75
            top = h - 1.5 * np.clip(n / r, 0, 1) ** 2 - .8 * np.exp(-(n / .8) ** 2) * (s < L + r * .35)      # bombée, nervure creuse
            p = np.maximum(bord, (P[:, 0] - top) * .75); g = p if g is None else np.minimum(g, p)
        return smin(g, d, 1.0)
    return f, (-2, -34, -66), (18, 92, 88)

TOUS = dict(pince=(pince, '#c23a33'), tentacule=(tentacule, '#7d3b78'), gant=(gant, '#b3202c'), aile_diable=(aile_diable, '#8e2430'), aile_ange=(aile_ange, '#f3ecdc'))
def bras(n):
    f, lo, hi = TOUS[n][0](); return gros(fixation(mesher(f, lo, hi, 0.55)))
if __name__ == '__main__':
    n = sys.argv[1]; t = m2tm(bras(n)); t.export(f'bras_{n}.stl'); r = np.hypot(t.vertices[:, 1], t.vertices[:, 2]).max()
    print(n, t.bounds.round(1).tolist(), t.is_watertight, round(t.volume / 1000, 1), 'cm3 rayon', r.round(1), len(t.faces))
