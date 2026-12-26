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

def trex():
    """Tout petit bras de T-Rex : grosse épaule, avant-bras ridicule, 2 griffes."""
    def f(P):
        d = smin(dome(P, 31, 11), ell(P, [6, -3, -7], [14, 16, 17]), 6)
        d = smin(d, chain(P, [(8, -10, -17), (9, -20, -24)], [9.5, 6.8], 2), 4); d = smin(d, chain(P, [(9, -20, -24), (10, -33, -17)], [6.6, 5.2]), 1.5)
        d = smin(d, ell(P, [10, -37, -15], [6.5, 6.8, 6.5]), 2)
        for a, b, c in (((11, -41, -12), (12, -49, -12), (12, -53, -17)), ((11, -39, -19), (12, -46, -22), (12, -48, -27))): d = smin(d, chain(P, [a, b, c], [3.9, 3.1, 1.2], 1), 1)
        for y, z, r in ((8, 12, 4), (14, 1, 3.2), (2, 20, 3), (-6, 13, 3.4), (12, -11, 3.4), (18, 12, 2.6), (-12, 5, 2.6)):   # écailles
            h = 11 - (y * y + z * z) / 95; d = smin(d, ell(P, [h + (2.6 if z < 6 and y < 8 else 0), y, z], [1.6, r, r]), .8)
        return d
    return f, (-2, -58, -40), (28, 34, 34)
def cartoon():
    """Bras maigre et énorme gant de dessin animé, 3 doigts et un pouce."""
    pa = pol(39, 222); e = np.array([math.cos(math.radians(222)), math.sin(math.radians(222))]); n = np.array([-e[1], e[0]])
    def q(a, b): return tuple(np.array(pa) + e * a + n * b)
    def f(P):
        d = smin(dome(P, 31, 9), chain(P, [(4, 0, -2), (6, *pol(22, 228))], [9, 5.6]), 6)
        w = P[:, 1:] - np.array(pa); s = w @ e; r = np.hypot(w @ n, np.maximum(P[:, 0] - 6, 0) * .9)
        d = smin(d, np.hypot(np.maximum(r - 7.5, 0), s + 14.5) - 4.6, .8)   # bourrelet du poignet
        g = ell(P, [8, *q(0, 0)], [14, 16, 17.5])
        for b0, b1, L, R in ((-10, -20, 22, 6.8), (0, 0, 24.5, 7.2), (10, 20, 22, 6.8)):
            c = chain(P, [(8, *q(5, b0)), (9, *q(L, b1))], [R, R + .5]); g = smin(g, c, 1.2)
        g = smin(g, chain(P, [(8, *q(-4, -12)), (10, *q(-3, -25))], [6.5, 7.0]), 1.8)
        for b in (-6.5, 0, 6.5): g = smax(g, -(chain(P, [(22, *q(-7, b * .8)), (22, *q(3, b))], [1.7, 1.7])), .5)
        return smin(d, g, .8)
    return f, (-2, -82, -76), (32, 34, 34)
BOUL = (11.0, *pol(51, 236)); RB = 14.5
def spaghetti():
    """Bras en spaghetti, une boulette au bout de la fourchettée."""
    b = np.array(BOUL[1:]); e = b / np.hypot(*b); n = np.array([-e[1], e[0]]); C = []
    for k in range(9):
        ph = k * 2.4; t = np.linspace(0, 1, 26); w = (k - 4) * 2.5
        o = w * (1.2 - .5 * t) + 3.4 * np.sin(2 * np.pi * t * (1.2 + .13 * (k % 3)) + ph) * np.sin(np.pi * np.clip(t, .06, .97)); u = 5.5 + 4.5 * np.sin(2 * np.pi * t * 1.1 + ph * 1.7) + (k % 3) * 1.6
        c = e * (6 + 40 * t)[:, None] + n * o[:, None]; C.append((np.column_stack([np.maximum(u, 2.5), c]), 2.5))
    for a0, r0, L in ((250, 40, 1), (215, 44, -1), (268, 30, 1)):          # nouilles qui pendent
        t = np.linspace(0, 1, 18); y, z = pol(r0, a0); C.append((np.column_stack([4 + 2 * np.sin(5 * t), y + 5 * L * np.sin(4 * t), z - 19 * t]), 2.3))
    def f(P):
        d = dome(P, 31, 8); rho = np.hypot(P[:, 1], P[:, 2]); a = np.arctan2(P[:, 2], P[:, 1])
        q = rho / 5.2 - a / (2 * np.pi); h = (q - np.round(q)) * 5.2; R = 64.0; top = 8 - (31 ** 2 - (31 ** 2 - rho ** 2)) / (2 * R)
        d = np.minimum(d, np.maximum(np.hypot(h, P[:, 0] - top) - 2.5, rho - 30.5) * .8)                     # nid de nouilles sur l'épaule
        for c, r in C: d = smin(d, chain(P, c, [r] * len(c)), .5)
        g = ell(P, BOUL, [RB] * 3) - .7 * np.sin(P[:, 0] * .75) * np.sin(P[:, 1] * .8 + 1) * np.sin(P[:, 2] * .7)
        return np.minimum(d, g * .9)
    return f, (-2, -56, -68), (30, 34, 34)
def couleurs(n, m):
    """Découpe en 2 couleurs pour l'AMS (mêmes repères) : gant blanc, boulette brune."""
    if n == 'cartoon':
        a = math.radians(222); K = Manifold.cube([200, 200, 200], True).translate([0, 100 + 39 - 20.2, 0]).rotate([math.degrees(a), 0, 0])
        R = (31.2 ** 2 + 9.3 ** 2) / 18.6                               # sans la calotte d'épaule, qui reste noire
        K -= Manifold.sphere(R, 256).translate([9.3 - R, 0, 0]) ^ b18.cylx(31.2, -90, 90); return [('bras', gros(m - K, 1)), ('main', gros(m ^ K, 1))]
    if n == 'spaghetti':
        s = Manifold.sphere(RB + .9, 96).translate(list(BOUL)); return [('nouilles', gros(m - s, 1)), ('boulette', gros(m ^ s, 1))]
    return [(n, m)]

TOUS = dict(trex=(trex, '#5d9a4a'), cartoon=(cartoon, '#f7f3ea'), spaghetti=(spaghetti, '#eecb6a'), pince=(pince, '#c23a33'), tentacule=(tentacule, '#7d3b78'), gant=(gant, '#b3202c'), aile_diable=(aile_diable, '#8e2430'), aile_ange=(aile_ange, '#f3ecdc'))
def bras(n):
    f, lo, hi = TOUS[n][0](); return gros(fixation(mesher(f, lo, hi, 0.55)))
if __name__ == '__main__':
    n = sys.argv[1]; t = m2tm(bras(n)); t.export(f'bras_{n}.stl'); r = np.hypot(t.vertices[:, 1], t.vertices[:, 2]).max()
    print(n, t.bounds.round(1).tolist(), t.is_watertight, round(t.volume / 1000, 1), 'cm3 rayon', r.round(1), len(t.faces))
