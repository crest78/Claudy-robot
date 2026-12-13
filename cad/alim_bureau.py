# Capot de bornier pour l'alim de bureau de Claudy : Mean Well S-100F-5 (5 V 20 A).
# Cotes : mesures de matt 200 x 100 x 38 (Mean Well : 199 x 98 x 38, case 902), bornier sur un petit côté.
# Le capot s'enfile sur le bout bornier (manchon de 15 mm, collé) et ferme tout le 230 V.
# - entrée secteur : câble fixe 3G1,5 (trou Ø10 + passage de collier de serrage = serre-câble), côté L/N.
# - sortie 5 V : embase powerCON taille D (découpe Ø24,2, 4 x M3 à 19 x 24, collerette 26 x 31) côté +V.
# Repère : x = longueur de l'alim (x<0 = alim, x>0 = chambre de câblage), y = largeur
# (vu de face, L à gauche = -y, +V à droite = +y), z = hauteur (0 = bureau). Imprimé debout, face avant au plateau.
import math, os
import numpy as np, trimesh
from manifold3d import Manifold as M, CrossSection as CS
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'stl', 'alim_bureau')

def box(x0, x1, y0, y1, z0, z1):
    return M.cube([x1 - x0, y1 - y0, z1 - z0]).translate([x0, y0, z0])
def cyl(r, h):
    return M.cylinder(h, r, r, 96)

W, H = 100.0 + 0.6, 38.0 + 0.5      # intérieur du manchon (jeu pour la colle)
T = 2.5                              # parois
SLEEVE, D = 15.0, 45.0               # recouvrement sur l'alim, profondeur de la chambre
TE = 3.0                             # paroi powerCON / face avant

outer = box(-SLEEVE, D + TE, -W / 2 - T, W / 2 + T, 0, H + T)
cap = outer - box(-SLEEVE - 1, 0, -W / 2, W / 2, -1, H)            # manchon ouvert dessous (l'alim reste posée à plat)
cap -= box(-1, D, -W / 2, W / 2 - 0.5, T, H)                       # chambre (fond 2,5 ; paroi powerCON 3 mm)

# --- entrée secteur : trou Ø10 dans la face avant, côté L (-y), avec collier de serrage dessous
MY, MZ = -30.0, 14.0
cap -= cyl(5.0, 20).rotate([0, 90, 0]).translate([D - 5, MY, MZ])
blk = box(D - 18, D, MY - 5, MY + 5, T - 0.1, 7.5)
blk -= box(D - 15, D - 11, MY - 6, MY + 6, 3.6, 5.6)              # tunnel 4 x 2 pour collier
cap += blk

# --- sortie 5 V : powerCON taille D dans la paroi +y
PX, PZ = 27.0, (H + T) / 2
wall_y = W / 2 + T                                                  # face extérieure
rh, tip = 24.2 / 2, 26.0 / 2 - 1.0                                  # goutte vers -x (= haut à l'impression), cachée par la collerette
s2 = math.sqrt(.5); c = rh * math.sqrt(2) - tip
prof = CS.circle(rh, 192) + CS([[(-rh * s2, -rh * s2), (-rh * s2, rh * s2), (-tip, c), (-tip, -c)]])
hole = prof.extrude(20).rotate([90, 0, 0]).translate([PX, wall_y + 5, PZ])   # X->x, Y->z, Z->-y
cap -= hole
for dx in (-9.5, 9.5):
    for dz in (-12.0, 12.0):
        cap -= cyl(1.7, 20).rotate([90, 0, 0]).translate([PX + dx, wall_y + 5, PZ + dz])

os.makedirs(OUT, exist_ok=True)
# impression : face avant (x max) sur le plateau
pr = cap.rotate([0, 90, 0])
mn = pr.bounding_box()
pr = pr.translate([-mn[0], -mn[1], -mn[2]])
m = pr.to_mesh()
t = trimesh.Trimesh(m.vert_properties[:, :3], m.tri_verts)
p = os.path.join(OUT, 'capot_alim_bureau_GRIS.stl')
t.export(p)
print(p, t.is_watertight, np.round(t.bounds, 1), round(t.volume / 1000 * 1.27, 1), 'g PETG approx')

# contrôle d'encombrement : powerCON (corps Ø24 x 34 + écrous) dans la chambre, sans toucher l'alim ni le collier
body = cyl(12.0, 34).rotate([90, 0, 0]).translate([PX, W / 2 - 0.5, PZ])     # va de y=W/2-0.5 vers -y
print('corps powerCON ∩ capot (mm3):', round((body ^ cap).volume(), 2), ' y min corps:', round(W / 2 - 0.5 - 34, 1))
print('corps powerCON ∩ alim  (mm3):', round((body ^ box(-200, 0, -W / 2, W / 2, 0, H)).volume(), 2))
print('corps powerCON ∩ zone collier (mm3):', round((body ^ box(D - 18, D - 8, MY - 10, MY + 10, 0, H)).volume(), 2))
