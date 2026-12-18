"""Barre de palonnier du cou pour servo Miuzei MF90 (18 déc.).
Le palonnier double d'origine du MF90 (mesuré par matt : 31,30 hors tout, bras 2,0 d'épaisseur (1,37 au bout), axe Ø4,60)
flotte dans la fente du chapeau de cou (44 × 6,8) et il est trop fin.
→ barre 43 × 6,4 × 4,6 qui remplit la fente, avec dessous une rainure 31,6 × 2,1 où le palonnier d'origine se colle :
on garde la vraie cannelure métal, les bouts des bras poussent sur les bouts de la rainure, la barre fait la force.
Trou Ø4,6 au centre : la vis d'origine passe et serre directement sur le palonnier (tournevis par le trou du chapeau).
Hauteur : haut de la barre ≈ axe + 3,6 mm, fente libre jusqu'à axe + 4,8 → ok.
Imprimé à plat, rainure vers le HAUT, sans support. 2 exemplaires (1 de rechange)."""
import os, numpy as np, trimesh
from manifold3d import Manifold

def cyl(r, z0, z1, x=0, y=0, n=64):
    return Manifold.cylinder(z1 - z0, r, r, n).translate((x, y, z0))
def box(x0, x1, y0, y1, z0, z1):
    return Manifold.cube((x1 - x0, y1 - y0, z1 - z0)).translate((x0, y0, z0))

L, W = 43.0, 6.4                  # fente du chapeau 44 × 6,8
COVER = 2.5                       # épaisseur au-dessus du palonnier
GROOVE_L, GROOVE_D = 31.6, 2.1    # palonnier 31,30 × 2,0 (1,37 au bout des bras) (+ jeu pour la colle)
T = COVER + GROOVE_D

def bar():
    b = box(-L/2, L/2, -W/2, W/2, 0, T)
    b -= box(-GROOVE_L/2, GROOVE_L/2, -W, W, COVER, T + 1)       # rainure ouverte sur les côtés (largeur des bras sans importance)
    b -= cyl(2.3, -1, T + 1)                                      # passage de la vis d'origine
    return b

def tm(m):
    mm = m.to_mesh(); return trimesh.Trimesh(np.asarray(mm.vert_properties)[:, :3], np.asarray(mm.tri_verts), process=False)

if __name__ == '__main__':
    plate = bar() + bar().translate((0, 10.0, 0))
    m = tm(plate)
    print('watertight', m.is_watertight, 'bbox', m.extents.round(2), 'g PLA', round(m.volume * 1.24e-3, 1))
    out = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'stl', 'v1_18', 'palonnier_cou_mf90_x2_GRIS.stl')
    m.export(out)
