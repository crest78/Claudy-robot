"""Palonnier imprimé pour EMAX ES08MA II sur le cou (15 déc.).
L'axe de l'Emax (cannelure 15T, ≈Ø4) ne prend pas les palonniers MG90S.
Barre double 43 × 6,4 (fente du chapeau de cou 44 × 6,8, moyeu Ø9,4 dans le creux Ø10),
alésage lisse serré : on l'enfonce à force, les cannelures marquent le plastique, puis vis du centre.
4 exemplaires d'alésage 3,7 / 3,9 / 4,1 / 4,3 → 1 à 4 encoches au bout d'un bras. matt garde celui qui entre dur.
Imprimé à plat, moyeu vers le haut, sans support."""
import numpy as np, trimesh
from manifold3d import Manifold, CrossSection

def cyl(r, z0, z1, x=0, y=0, n=64):
    return Manifold.cylinder(z1 - z0, r, r, n).translate((x, y, z0))
def box(x0, x1, y0, y1, z0, z1):
    return Manifold.cube((x1 - x0, y1 - y0, z1 - z0)).translate((x0, y0, z0))

# v2 (15 déc.) : l'axe de l'Emax est décalé de ≈0,7 mm du centre du col (mesure matt 25,53 / 24,06)
# → plus de moyeu dans le trou central du chapeau : barre seule, plus courte et plus étroite, qui coulisse dans la fente
L, W, T = 40.0, 5.0, 5.0       # bras : fente 44 × 6,8 → 2 mm de jeu en long, 0,9 de chaque côté en large
HUB_R, HUB_H = 0.0, 5.0        # pas de moyeu (barre de 5 : alésage 3,2 + voile 0,8 + lamage 1,0)
BORE_H = 3.2                   # profondeur de l'alésage (cannelure)
def horn(bore, marks):
    h = box(-L/2, L/2, -W/2, W/2, 0, T)
    h -= cyl(bore/2, -1, BORE_H)                                  # alésage pour la cannelure
    h -= cyl(bore/2 + 0.3, -1, 0.3)                               # chanfrein d'entrée (pied d'éléphant)
    h -= cyl(1.1, 0, HUB_H + 1)                                   # vis M2 du centre
    h -= cyl(2.3, HUB_H - 1.0, HUB_H + 1)                         # lamage tête de vis
    for k in range(marks):                                        # encoches = repère d'alésage
        h -= box(L/2 - 1.2 - k*2.2, L/2 - 0.2 - k*2.2, W/2 - 0.8, W/2 + 1, -1, T + 1)
    return h

def tm(m):
    mm = m.to_mesh(); return trimesh.Trimesh(np.asarray(mm.vert_properties)[:, :3], np.asarray(mm.tri_verts), process=False)

parts = []
for i, b in enumerate((3.7, 3.9, 4.1, 4.3)):
    parts.append(horn(b, i + 1).translate((0, i * 10.0, 0)))
plate = sum(parts[1:], parts[0])
m = tm(plate)
print('watertight', m.is_watertight, 'vol', round(m.volume, 1), 'g PLA', round(m.volume * 1.24e-3, 1))
m.export('../stl/v1_16/palonniers_emax_v2_x4_GRIS.stl')
