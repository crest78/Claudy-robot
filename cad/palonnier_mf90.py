"""Palonnier imprimé costaud du cou pour servo Miuzei MF90 (19 déc., remplace la barre-adaptateur du 18 déc.).
matt : le palonnier du sachet est trop fragile et difficile à emboîter → palonnier 100 % imprimé, comme celui de l'Emax.
Barre pleine 43 × 6,4 × 5 (fente du chapeau 44 × 6,8) + moyeu Ø9,4 (creux Ø10 du chapeau ; l'axe du MF90 est au centre du col).
Axe du MF90 Ø4,60 (mesure matt) : alésage lisse serré, profondeur 3,2 ; on l'enfonce à force, les cannelures marquent
le plastique, puis vis du centre et/ou super glue. 4 exemplaires d'alésage 4,2 / 4,35 / 4,5 / 4,65 → 1 à 4 encoches.
matt garde celui qui entre DUR. Hauteur : haut ≈ axe + 1,8, fente libre jusqu'à axe + 4,8.
Imprimé à plat, alésage vers le bas (sur le plateau), sans support."""
import os, numpy as np, trimesh
from manifold3d import Manifold

def cyl(r, z0, z1, x=0, y=0, n=64):
    return Manifold.cylinder(z1 - z0, r, r, n).translate((x, y, z0))
def box(x0, x1, y0, y1, z0, z1):
    return Manifold.cube((x1 - x0, y1 - y0, z1 - z0)).translate((x0, y0, z0))

L, W, T = 43.0, 6.4, 5.0
HUB_R = 4.7
BORE_H = 3.2
BORES = (4.2, 4.35, 4.5, 4.65)

def horn(bore, marks):
    h = box(-L/2, L/2, -W/2, W/2, 0, T) + cyl(HUB_R, 0, T)
    h -= cyl(bore/2, -1, BORE_H)                      # alésage pour l'axe
    h -= cyl(bore/2 + 0.3, -1, 0.3)                   # chanfrein d'entrée (pied d'éléphant)
    h -= cyl(1.1, 0, T + 1)                           # vis du centre
    h -= cyl(2.3, T - 1.0, T + 1)                     # lamage tête de vis
    for k in range(marks):                            # encoches = repère d'alésage
        h -= box(L/2 - 1.2 - k*2.2, L/2 - 0.2 - k*2.2, W/2 - 0.8, W/2 + 1, -1, T + 1)
    return h

def tm(m):
    mm = m.to_mesh(); return trimesh.Trimesh(np.asarray(mm.vert_properties)[:, :3], np.asarray(mm.tri_verts), process=False)

if __name__ == '__main__':
    parts = [horn(b, i + 1).translate((0, i * 11.0, 0)) for i, b in enumerate(BORES)]
    m = tm(sum(parts[1:], parts[0]))
    print('watertight', m.is_watertight, 'bbox', m.extents.round(2), 'g PLA', round(m.volume * 1.24e-3, 1))
    out = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'stl', 'v1_18', 'palonniers_mf90_x4_GRIS.stl')
    m.export(out)
