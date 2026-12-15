"""Bras fixe (15 déc.) : en attendant de nouveaux servos, bras v1.14 SANS servo, en une pièce.
Le tourillon tourne toujours dans le trou Ø24,4 du torse ; derrière, une clé (bloc 12 × 18) prend la place du
boîtier du MG90S dans le module d'épaule collé : elle bute sur le poteau du haut du module → le bras ne tourne plus.
Pose : retirer le servo HS du module (2 vis), enfoncer le bras par le trou de l'épaule, point de colle chaude si jeu.
Imprimé face extérieure du bras sur le plateau (comme le bras v1.14), sans support. Même pièce à gauche et à droite."""
import sys, numpy as np, trimesh
sys.argv = ['x']
import v1_14_servos as v
from v1_14_servos import box, cylx, hull, M, ZS, MG

AX = 67.5
KX0 = v.TT + 0.6                                  # fond de la clé : 0,6 devant les pattes du module (x 53,1)
ZK1 = v.ZH1 + 0.3 - 0.4                           # dessus de la clé : 0,4 sous le poteau du haut (ZS + 5,8)
KY = 6.0                                          # demi-largeur (poteau ±6,25)
ZK0 = ZS - np.sqrt(11.9**2 - KY**2) + 0.3          # bas de la clé : reste dans Ø23,8 → passe par le trou Ø24,4

def bras_fixe():
    s2 = lambda w: hull(cylx(w / 2, 0, 0.01, 0, 0), cylx(w / 2, 0, 0.01, 0, -41))
    a = hull(s2(22).translate([AX, 0, ZS]), s2(22).translate([AX + 7, 0, ZS]), s2(14).translate([AX + 11, 0, ZS]))
    a += cylx(11.95, 61.2, AX + 0.1, 0, ZS)                          # tourillon (comme v1.14)
    key = box(KX0, 61.3, -KY, KY, ZK0, ZK1) ^ cylx(11.9, KX0, 61.3, 0, ZS)   # clé dans Ø23,8
    a += key
    a -= M.sphere(1.0, 192).scale([7.8, 12.8, 15.8]).translate([AX, 0, ZS - 54])
    return a

if __name__ == '__main__':
    b = bras_fixe()
    mod, tor = v.module(), v.torso_v114()
    rot = lambda m, d: m.translate([0, 0, -ZS]).rotate([d, 0, 0]).translate([0, 0, ZS])
    print('repos  module', round((b ^ mod).volume(), 3), 'torse', round((b ^ tor).volume(), 3))
    for d in (2, 4, 6, -2, -4, -6):
        print('rot', d, 'module', round((rot(b, d) ^ mod).volume(), 2))
    worst = max((round(((b.translate([dx, 0, 0])) ^ (mod + tor)).volume(), 3), dx) for dx in np.arange(0.5, 15, 0.5))
    print('pose par le trou (max coll, dx)', worst)
    m = v.tm(b); print('watertight', m.is_watertight, 'g', round(m.volume * 1.24e-3, 1))
    # impression : face extérieure (x max) sur le plateau
    m.apply_transform(trimesh.transformations.rotation_matrix(np.pi / 2, [0, 1, 0]))
    m.apply_translation(-m.bounds[0])
    m.export('../stl/v1_16/bras_fixe_GRIS.stl')
