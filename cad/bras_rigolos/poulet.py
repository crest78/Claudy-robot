"""Bras de poulet musclé : la forme vient du STL que matt a fourni (pas dans le dépôt), refondue sur l'épaule aimantée.

Passer le chemin du STL dans POULET_STL. Le collier est retiré, la coupe du poignet est comblée et le poing est repercé.
"""
import os
from commun import *
import igl
S = 1.5                      # agrandissement
X0, Y0, Z0 = 134.6, 95.0, 13.0   # épaule dans le STL d'origine
TROU = 10.0; TILT = 8.0      # trou du poing, penché vers l'extérieur : l'accessoire s'écarte du torse et de la tête
PC = np.array([(141.85 - X0) * S, -(130.72 - Y0) * S, -(25.0 - Z0) * S])   # centre du trou, repère local

def source():
    m = trimesh.load(os.environ['POULET_STL']); m = max(m.split(only_watertight=False), key=lambda c: abs(c.volume))
    v = m.vertices.copy(); x, y, z = v.T
    w = np.clip((126 - y) / 14, 0, 1); w = w * w * (3 - 2 * w)                 # le bras est couché contre la face d'appui...
    x = x - 0.42 * np.clip(z - 11, 0, None) * w                               # ...sauf le poing : s'imprime sans support
    m.vertices = np.stack([(x - X0) * S, -(y - Y0) * S, -(z - Z0) * S], 1); return m

def percage(l=60, r=TROU / 2):
    """Trou du poing, avec un petit toit à 45° : il est horizontal à l'impression."""
    c = Manifold.cylinder(l, r, r, 96, True)
    t = b18.hull(c, Manifold.cube([0.02, 3.2, l], True).translate([r + 0.75, 0, 0]))
    return t.rotate([0, TILT, 0]).translate(PC.tolist())

def bras():
    s = source(); SV, SF = np.asarray(s.vertices, float), np.asarray(s.faces, np.int64)
    def f(P):
        d = np.full(len(P), 9.0); k = ((P > SV.min(0) - 8) & (P < SV.max(0) + 8)).all(1)
        if k.any(): d[k] = igl.signed_distance(np.ascontiguousarray(P[k], float), SV, SF, sign_type=igl.SIGNED_DISTANCE_TYPE_FAST_WINDING_NUMBER)[0]
        d = smax(d, P[:, 1] - 21.0, 10.0)                                    # collier coupé
        d = smin(d, cone(P, [14.5, -32, -34], [11, -50, -19], 14.5, 9.6), 8.0)    # poignet comblé
        d = smin(d, ell(P, [8, 1, 1], [23, 26, 27]), 8.0)                      # deltoïde arrondi
        return smin(d, dome(P), 6.0)
    m = mesher(f, (-3, -72, -62), (48, 36, 36), 0.55)
    return gros(fixation(m) - percage())
if __name__ == '__main__':
    m = bras(); t = m2tm(m); t.export('bras_poulet.stl'); print(t.bounds.round(1).tolist(), t.is_watertight, round(t.volume / 1000, 1), len(t.faces))
