"""Claudy v1.18 — petites pièces (15 déc.).
- support_camera_GRIS : glisse dans la glissière en U déjà présente derrière le trou de la caméra (entre les yeux).
  La caméra OV3660 (8,2 × 8,2, décollée de sa carte ESP32-S3-CAM, nappe gardée) entre par l'arrière dans le fourreau
  carré, l'objectif dans le trou Ø7,2 du devant ; un point de colle. La nappe repart vers l'arrière, vers la carte.
- rondelles_verrou_x3_GRIS : 1,5 mm sous la tête des 3 vis M3×6 du verrou du cou (sinon la vis bute avant de serrer).
Lancer : python3 v1_18_petites_pieces.py
"""
import os, sys, math
import numpy as np, trimesh
from manifold3d import Manifold as M
HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, '..', 'stl', 'v1_18')

def box(x0, x1, y0, y1, z0, z1): return M.cube([x1 - x0, y1 - y0, z1 - z0]).translate([x0, y0, z0])
def cylz(r, z0, z1, x=0, y=0): return M.cylinder(z1 - z0, r, r, 96).translate([x, y, z0])

def support_camera():
    """Repère d'impression : z = épaisseur (la plaque à plat, le fourreau vers le haut). Correspond au repère tête :
    x = x, z_impr = 10,8 − y_tête, y_impr = z_tête − 90 (CAM_Z)."""
    plate = box(-10.55, 10.55, -8.6, 9.0, 0.0, 3.6)                 # glissière : rainure 21,5 × 4 (y 7..11) → jeu 0,2
    sleeve = box(-5.3, 5.3, -5.3, 5.3, 3.6, 7.8)                    # fourreau : extérieur 10,6 (passage 19,2 dans la glissière)
    s = plate + sleeve
    s -= box(-4.3, 4.3, -4.3, 4.3, -1, 7.0)                         # logement carré 8,6 (caméra 8,2 + 0,4)
    s -= cylz(3.6, 6.9, 9.0)                                        # objectif : trou Ø7,2 dans la lèvre avant (0,8 d'épaisseur)
    s -= box(-3.5, 3.5, -12, -4.0, -1, 3.0)                         # sortie de la nappe vers le bas, côté plaque
    s -= box(-3.5, 3.5, 4.0, 12, -1, 3.0)                           # v1.18g : ou vers le haut (carte ESP-CAM sous le dessus de la tête)
    return s

def rondelles():
    r = M()
    for i in range(3):
        r += (cylz(3.6, 0, 1.8) - cylz(1.7, -1, 2.8)).translate([i * 9.0, 0, 0])   # v1.18i : 1,8 (bout de la M3×6 à r 23,8, 0,3 du fond de gorge)
    return r

def tm(m):
    mm = m.to_mesh(); return trimesh.Trimesh(np.asarray(mm.vert_properties)[:, :3], np.asarray(mm.tri_verts), process=False)

if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    for n, m in (('rondelles_verrou_x3_GRIS', rondelles()),):   # v1.18h : support_camera supprimé (caméra collée sur sa carte)
        t = tm(m); t.apply_translation([-t.bounds[:, 0].mean(), -t.bounds[:, 1].mean(), -t.bounds[0, 2]])
        t.export(os.path.join(OUT, n + '.stl')); print(n, round(t.volume / 1000, 2), 'cm³', t.bounds.round(1).tolist(), t.is_watertight)
