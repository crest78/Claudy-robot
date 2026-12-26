"""Bras rigolos de Claudy : outils communs (formes lissées + fixation aimantée v1.18).

Repère local d'un bras DROIT : u = vers l'extérieur (0 = face d'appui, posée sur le plateau à l'impression),
y = vers l'arrière de Claudy (l'avant est -y), z = vers le haut, origine sur l'axe de l'épaule.
La fixation (3 aimants 6x3 + 3 rainures en V) est celle de v1_18_bras.py, sans aucun changement.
"""
import os, sys, math
import numpy as np, trimesh
from skimage.measure import marching_cubes
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.dirname(HERE))
import v1_18_bras as b18
from manifold3d import Manifold, Mesh

ZS, ARM0 = b18.ZS, b18.ARM0


# ---------------------------------------------------------------- champs de distance (P = tableau N x 3 : u, y, z)
def ln(v): return np.sqrt((v * v).sum(-1))
def smin(a, b, k):
    h = np.clip(0.5 + 0.5 * (b - a) / k, 0, 1); return b + (a - b) * h - k * h * (1 - h)
def smax(a, b, k): return -smin(-a, -b, k)
def cone(P, a, b, ra, rb):
    """Capsule de rayon variable ra -> rb."""
    a, b = np.array(a, float), np.array(b, float); d = b - a
    t = np.clip(((P - a) @ d) / (d @ d), 0, 1); return ln(P - a - t[:, None] * d) - (ra + (rb - ra) * t)
def ell(P, c, r):
    q = (P - np.array(c, float)) / np.array(r, float); k0 = ln(q); k1 = ln(q / np.array(r, float))
    return np.where(k1 > 1e-9, k0 * (k0 - 1) / np.maximum(k1, 1e-9), -min(r))
def chain(P, pts, rs, k=0.0):
    d = None
    for i in range(len(pts) - 1):
        c = cone(P, pts[i], pts[i + 1], rs[i], rs[i + 1]); d = c if d is None else (smin(d, c, k) if k else np.minimum(d, c))
    return d
def poly(P2, V):
    """Distance signée 2D à un polygone (négative dedans)."""
    V = np.array(V, float); d = np.full(len(P2), 1e18); s = np.ones(len(P2))
    for i in range(len(V)):
        a, b = V[i], V[i - 1]; e = b - a; w = P2 - a
        q = w - np.clip((w @ e) / (e @ e), 0, 1)[:, None] * e; d = np.minimum(d, (q * q).sum(1))
        c1 = P2[:, 1] >= a[1]; c2 = P2[:, 1] < b[1]; c3 = e[0] * w[:, 1] > e[1] * w[:, 0]
        s = np.where((c1 & c2 & c3) | (~c1 & ~c2 & ~c3), -s, s)
    return s * np.sqrt(d)
def dome(P, r=31.0, h=9.5):
    """Calotte d'épaule : couvre le disque aimanté et le trou du torse."""
    rho = np.hypot(P[:, 1], P[:, 2]); R = (r * r + h * h) / (2 * h)
    return np.maximum(np.sqrt(rho ** 2 + (P[:, 0] - (h - R)) ** 2) - R, rho - r)


def mesher(f, lo, hi, pas=0.6, eps=0.03, comble=True):
    """Champ -> solide exact (manifold), simplifié à eps mm."""
    ax = [np.arange(l, h + pas, pas) for l, h in zip(lo, hi)]; sh = [len(a) for a in ax]
    out = np.empty(sh, np.float32); Y, Z = np.meshgrid(ax[1], ax[2], indexing='ij'); yz = np.stack([Y.ravel(), Z.ravel()], 1)
    B = 24
    for i in range(0, sh[0], B):
        xs = ax[0][i:i + B]; P = np.concatenate([np.repeat(xs, len(yz))[:, None], np.tile(yz, (len(xs), 1))], 1)
        out[i:i + B] = f(P).reshape(len(xs), sh[1], sh[2])
    if comble:                                                             # dessous comblé à 45° jusqu'au plateau : aucun support
        from scipy.ndimage import distance_transform_edt as edt, gaussian_filter as gf
        for i in range(sh[0] - 2, -1, -1):
            s2 = out[i + 1] < 0
            if s2.any(): out[i] = np.minimum(out[i], gf((1.5 - np.minimum(edt(s2), 6)) * pas, .6))
    for a in range(3):
        for e in (0, -1):
            s = [slice(None)] * 3; s[a] = e; out[tuple(s)] = np.maximum(out[tuple(s)], 0.5)
    v, t, _, _ = marching_cubes(out, 0.0, spacing=(pas,) * 3); v += np.array(lo)
    m = trimesh.Trimesh(v, t)
    if m.volume < 0: m.invert()
    return tm2m(m).simplify(eps)

def tm2m(m):
    r = Manifold(Mesh(np.asarray(m.vertices, np.float32), np.asarray(m.faces, np.uint32)))
    assert r.status().name == 'NoError', r.status(); return r
def m2tm(m):
    for e in (0, .003, .01, .02, .04):                                     # évite les micro-arêtes qui ouvrent le STL en simple précision
        q = (m.simplify(e) if e else m).to_mesh(); t = trimesh.Trimesh(np.asarray(q.vert_properties)[:, :3], np.asarray(q.tri_verts))
        if t.is_watertight: break
    return t
def gros(m, v=20):
    """Garde les morceaux de plus de v mm3."""
    c = [k for k in m.decompose() if k.volume() > v]; r = c[0]
    for k in c[1:]: r += k
    return r

def fixation(m):
    """Coupe la face d'appui et creuse les rainures + logements d'aimants (identiques aux bras v1.18)."""
    m = m ^ Manifold.cube([80, 400, 400]).translate([0, -200, -200])
    T = b18.TOOTH_H
    c = Manifold()
    for t in b18.TEETH_A:
        g = b18.hull(b18.box(-0.01, 0, -T - 0.25, T + 0.25, 4.5, 18.0), b18.box(0, T + 0.25, -0.25, 0.25, 4.5, 18.0))
        c += g.rotate([t - 90, 0, 0])
    for t in b18.MAG_A:
        a = math.radians(t); c += b18.cylx(b18.MAG_D / 2, -1, b18.MAG_DEPTH, b18.MAG_R * math.cos(a), b18.MAG_R * math.sin(a))
    return m - c

def monter(m, gauche=False):
    """Repère local -> repère de Claudy (mm)."""
    m = m.translate([ARM0, 0, ZS]); return m.mirror([1, 0, 0]) if gauche else m
def a_plat(m, gauche=False):
    """Pose pour l'impression : face d'appui sur le plateau."""
    if gauche: m = m.mirror([0, 1, 0])
    m = m.rotate([0, -90, 0]); bb = m.bounding_box()
    return m.translate([-(bb[0] + bb[3]) / 2, -(bb[1] + bb[4]) / 2, -bb[2]])
