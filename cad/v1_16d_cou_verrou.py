"""Claudy v1.16d : cou VERROUILLÉ sur le torse (on peut prendre Claudy par la tête).

Avant : le chapeau du cou était juste posé sur le siège conique du col. Il tournait bien, mais il se soulevait dès qu'on
prenait Claudy par la tête.
v1.16d :
- Chapeau du cou : une gorge (rainure) fait tout le tour de la jupe, juste sous le cône. Le plancher est plat et le plafond
  à 45°, donc elle s'imprime sans support.
- Col du torse : 3 trous Ø2,5 radiaux (côtés gauche et droit + dos) pour 3 vis M3 × 6. Le bout des vis entre dans la gorge.
  Le chapeau tourne librement (à 360°), mais il ne peut plus se soulever, avec 0,2 mm de jeu. Jupe prolongée de 2 mm vers le
  bas : la lèvre qui retient le chapeau sous les vis fait 4 mm de haut.
- Torse déjà imprimé : percer les 3 trous Ø2,5 avec le gabarit (gabarit_percage_col_GRIS, à enfiler sur le col).
Lancer : python3 v1_16d_cou_verrou.py   (manifold3d 3.2.1) → ../stl/v1_16/, ../renders/v1_16/
"""
import os, sys, math
import numpy as np, trimesh
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
_argv, sys.argv = sys.argv, [sys.argv[0]]
import v1_16_tete_servo as t16
sys.argv = _argv
from manifold3d import Manifold as M, CrossSection as CS
v14, g = t16.v14, t16.g
box, cylx, cylz, hull = g['box'], g['cylx'], g['cylz'], g['hull']
ZT = g['ZT']                       # haut du col (187)
OUT, REN = t16.OUT, t16.REN

R_BORE = 25.0                      # alésage du col
R_JUPE = 24.7                      # jupe du chapeau
R_COL = 28.0                       # extérieur du col
Z_VIS = 182.2                      # axe des vis (col : alésage r 25 de z ≈ 174 à 184,4 ; paroi 3 mm)
R_TIP = 23.7                       # bout des vis (1,3 dans l'alésage, 1,0 sur le plancher de la gorge)
R_ROOT = 23.5                      # fond de la gorge (passage des câbles et fente du palonnier de S0 : paroi ≈ 1)
JEU = 0.2
Z_FLOOR = Z_VIS - 1.5 - JEU        # plancher : le chapeau ne peut monter que de 0,2
Z_ROOF = Z_VIS + 1.5 + JEU         # plafond au fond de la gorge, puis 45° vers l'extérieur
ANGLES = (0.0, 180.0, 270.0)       # +x (droite de Claudy), −x, dos (−y)

def revolve(pts):
    return M.revolve(CS([pts]), 96)

def groove():
    zt = ZT - v14.SEAT             # haut de la jupe (185)
    return revolve([(R_ROOT, Z_FLOOR), (R_JUPE + 1.0, Z_FLOOR), (R_JUPE + 1.0, zt - 0.05),
                    (R_ROOT + (zt - 0.05 - Z_ROOF), zt - 0.05), (R_ROOT, Z_ROOF)])

def screws():
    """3 vis M3 × 6 (tige Ø3 jusqu'au bout r 23,5, tête Ø5,5 × 2 contre le col)."""
    s = cylx(1.5, R_TIP, R_COL, 0, Z_VIS) + cylx(2.75, R_COL, R_COL + 2.0, 0, Z_VIS)
    return _u([s.rotate([0, 0, a]) for a in ANGLES])

def _u(ms):
    r = ms[0]
    for m in ms[1:]: r = r + m
    return r

def holes(r0=R_BORE - 1.0, r1=R_COL + 1.0, d=2.5):
    return _u([cylx(d / 2, r0, r1, 0, Z_VIS).rotate([0, 0, a]) for a in ANGLES])

Z_JUPE = 176.5                     # jupe prolongée de 2 mm vers le bas (pattes de S0 : z ≤ 175,4) : lèvre sous la gorge de 4 mm

def cap_v116d():
    z0 = ZT - 8.5                                                   # bas de la jupe v1.15 (178,5)
    ring = revolve([(22.95, Z_JUPE), (R_JUPE - 0.45, Z_JUPE), (R_JUPE + 0.05, Z_JUPE + 0.5), (R_JUPE + 0.05, z0 + 0.6), (22.95, z0 + 0.6)])   # v1.18i : 22,95 (22,85 = surface confondue → faces dégénérées)
    c = t16.neck_cap_v116() + ring - groove()
    # v1.18 (matt) : passage des câbles déplacé DEVANT → DERRIÈRE (17 × 10, 2 fiches USB passent) ; l'ancien est rebouché dans le plateau
    av = hull(cylz(5.5, ZT - 10, ZT + 7, -7, 15.5), cylz(5.5, ZT - 10, ZT + 7, 7, 15.5))
    plat = cylz(28.0, 186.5, ZT + 1.5) + cylz(28.0, ZT + 1.5, ZT + 5.98, r2=t16.PLAT_R + 0.02 * (28.0 - t16.PLAT_R) / 4.5 - 0.03)   # v1.18i : 0,02 sous la surface (plans confondus sinon)
    c += av ^ plat ^ box(-40, 40, -40, 40, 186.5, ZT + 6.0)
    # (v1.18i : dessous plat = pont de 11 mm, imprimable ; un toit à 45° toucherait le servo du cou)
    # passage en haricot derrière la tige : r 12,8 → 22,8 sur ±38° autour de l'arrière (≈ 230 mm² : 4 câbles USB-C + les fils ;
    # r ≤ 22,8 : la gorge et la vis du dos restent intactes)
    H = lambda th: box(-60, 60, 0, 60, 185.2, ZT + 14).rotate([0, 0, th])          # demi-espace à gauche du rayon d'angle th
    wedge = H(270 - 38) ^ H(270 + 38 - 180)                                         # angles 232° → 308°
    kid = (cylz(22.8, 185.2, ZT + 14) - cylz(12.8, 185, ZT + 15)) ^ wedge
    c -= kid - box(-5, 5, -12.5, 0, ZT, ZT + 20)
    return t16.frozen(c)

def torso_v116d():
    return t16.frozen(v14.torso_v115() - holes())

def gabarit():
    """Gabarit de perçage : enfilé sur le col d'un torse déjà imprimé, posé sur son dessus. Repère AVANT = encoche (+y)."""
    c = revolve([(R_COL + 0.25, Z_VIS - 4.5), (R_COL + 3.0, Z_VIS - 4.5), (R_COL + 3.0, ZT + 2.0), (24.0, ZT + 2.0),
                 (24.0, ZT), (R_COL + 0.25, ZT)])
    c -= holes(R_COL - 1, R_COL + 4, 2.6)
    c -= box(-1.5, 1.5, R_COL - 1, R_COL + 4, ZT - 1, ZT + 3)          # encoche AVANT
    return c

if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True); os.makedirs(REN, exist_ok=True)
    cap = cap_v116d()
    S = screws()
    s0 = v14.neck_servo() ^ box(-40, 40, -40, 40, 0, 185)   # boîtier fixe (le palonnier tourne avec le chapeau)
    print('--- chapeau v1.16d tourné de −180 à +180° : vis × chapeau, S0 × chapeau (mm³, 0 attendu)')
    worst = 0.0
    for a in range(-180, 181, 15):
        c = cap.rotate([0, 0, a])
        v1, v2 = (c ^ S).volume(), (c ^ s0).volume()
        worst = max(worst, v1, v2)
        if a % 45 == 0: print(f'  {a:+5d}°  vis {v1:.3f}  S0 {v2:.3f}')
    print(f'  pire : {worst:.3f}')
    up = (cap.translate([0, 0, JEU + 0.05]) ^ S).volume()
    print(f'--- chapeau soulevé de {JEU + 0.05:.2f} : bloqué par les vis → {up:.2f} mm³ (> 0 attendu)')
    # paroi mini derrière le fond de la gorge
    d, p = t16.min_gap(groove() ^ box(-40, 40, -40, 40, 0, 400) ^ (cylz(R_ROOT + 0.01, 0, 400) - cylz(R_ROOT - 0.01, 0, 400)),
                       M.revolve(CS([[(0.5, Z_FLOOR - 1), (R_ROOT - 0.05, Z_FLOOR - 1), (R_ROOT - 0.05, Z_ROOF + 1), (0.5, Z_ROOF + 1)]]), 96) - cap, n=30000)
    print(f'--- paroi mini derrière la gorge : {d:.2f} mm en {p}')
    tor = torso_v116d()
    print('--- chapeau × torse (tourné, mm³, 0 attendu) :', max((cap.rotate([0, 0, a]) ^ tor).volume() for a in range(0, 360, 30)))
    print(f'--- vis × torse (trous Ø2,5 : la vis taraude 0,5) : {(S ^ tor).volume():.2f} mm³ ; vis × autre chose dans le col :',
          f'{(S ^ s0).volume():.3f}')
    out = {'cou_chapeau_v1_16d_GRIS': v14.tm(v14.place(cap)), 'torse_v1_16d_BLANC': v14.tm(v14.place(tor)),
           'gabarit_percage_col_GRIS': v14.tm(v14.place(gabarit().rotate([180, 0, 0])))}
    for n, t in out.items():
        t.export(os.path.join(OUT, n + '.stl'))
        ov, zones = t16.overhangs(t)
        print(f'{n:28s} étanche={t.is_watertight}  morceaux={len(t.split(only_watertight=False))}  {t.volume / 1000:6.1f} cm³'
              f' ≈ {t.volume / 1000 * 1.24:5.1f} g  taille {np.round(t.bounds[1] - t.bounds[0], 1)}  surplomb>45° {ov:6.1f} mm² {zones}')
    # rendu en coupe par la vis du dos (plan x = 0)
    import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
    fig, ax = plt.subplots(figsize=(7, 6))
    for m, col, lab in ((tor, '#e8e6df', 'torse (col)'), (cap, '#8c949c', 'chapeau du cou'), (S, '#c0392b', 'vis M3'), (s0, '#203060', 'servo S0')):
        t = v14.tm(m); s = t.section(plane_origin=[0, 0, 0], plane_normal=[1, 0, 0])
        if s is None: continue
        for e in s.discrete:
            ax.fill(-e[:, 1], e[:, 2], color=col, alpha=0.9, lw=0.3, ec='k')
        ax.plot([], [], color=col, lw=6, label=lab)
    ax.set_xlim(10, 34); ax.set_ylim(170, 198); ax.set_aspect('equal'); ax.legend(loc='upper left', fontsize=8)
    ax.set_title('Coupe du cou (dos) : la vis entre dans la gorge du chapeau'); ax.set_xlabel('vers le dos (mm)'); ax.set_ylabel('z (mm)')
    fig.savefig(os.path.join(REN, 'v1_16d_cou_verrou_coupe.png'), dpi=140, bbox_inches='tight')
    print('rendu ok')
