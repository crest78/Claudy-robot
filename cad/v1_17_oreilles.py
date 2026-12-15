"""Claudy v1.17 : oreilles SANS LED, en une seule pièce, clipsée dans le trou de la tête.

Avant (v1.9b) : noyau noir collé sur le flanc + anneau de 14 LED + bouchon rouge tenu par 2 aimants 6x3.
Les oreilles ne reçoivent plus de LED (demande de matt, 15 déc.) : on simplifie.

v1.17 :
- UNE pièce rouge par oreille (plus de noyau noir, plus d'aimants, plus de colle). Même aspect que l'ancien bouchon
  (Ø41 x 17, biseau 45° vers le dessus).
- Attache simple : une goupille fendue Ø6,2 au centre s'enfonce dans le trou de câble Ø6,6 qui existe déjà sur le flanc
  de la coque imprimée (v1.16c) et se clipse derrière la paroi de 2,6 mm. Crochets de 0,35 mm, retenue à 45° :
  on peut la retirer en tirant fort. Les 2 demi-goupilles plient sur ~15 mm (fente 2,2 mm, méplats sur les crochets), donc peu de contrainte.
- Imprimée dessus de l'oreille sur le plateau (comme avant), goupille vers le haut, sans support ni pont.
- Les 2 oreilles sont identiques : imprimer oreille_v1_17_ROUGE.stl 2 fois.

Coque de tête : AUCUNE modification (le trou Ø6,6 du câble sert de logement au clip).
Ruban LED : chaîne auréole → cou directement (28 LED en moins).
Lancer : python3 v1_17_oreilles.py   → ../stl/v1_17/, ../renders/v1_17/
"""
import os, sys, math
import numpy as np, trimesh
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
_src = open(os.path.join(HERE, 'gen_claude.py'), encoding='utf-8').read()
g = {'__file__': os.path.join(HERE, 'gen_claude.py'), '__name__': 'gen'}
exec(compile(_src[:_src.index('# =================================================================== export')], 'gen_claude', 'exec'), g)
from manifold3d import Manifold as M, CrossSection as CS
cylz, box, U = g['cylz'], g['box'], g['U']
HW, EAR_Y, ZCH = g['HW'], g['EAR_Y'], g['ZCH']
OUT = os.path.join(HERE, '..', 'stl', 'v1_17'); os.makedirs(OUT, exist_ok=True)
REN = os.path.join(HERE, '..', 'renders', 'v1_17'); os.makedirs(REN, exist_ok=True)

WALL = 2.6            # paroi du flanc de la coque (head_solid(0) - head_solid(2.6))
HOLE_R = 3.3          # trou de câble existant (Ø6,6)
PIN_R = 3.1           # goupille (jeu 0,2 au rayon)
HOOK_R = 3.65         # crochets : 0,35 d'accroche derrière la paroi
SLOT_W = 2.2          # fente de la goupille
FLAT_Y = 2.2          # méplats des crochets (|y| <= 2,2) : les coins passent le trou quand la fente se referme
FLEX_Z = 13.0         # goupille fine jusqu'à 13 mm dans l'oreille → flexion sur ~15 mm (déformation < 1 %)
POST_R = 5.0          # colonne centrale (au-dessus de FLEX_Z) qui relie la goupille au dessus de l'oreille

def revolve(pts): return CS([pts[::-1]]).revolve(256)   # sens trigo

def ear_v117():
    # repère : z = 0 contre le flanc de la tête, +z vers l'extérieur
    e = cylz(20.5, 0, 13) + cylz(20.5, 13, 17, r2=16.5)
    e -= cylz(19.5, -1, 12.6) + cylz(19.5, 12.6, 15.8, r2=16.3)        # coquille 1 mm, dessus 1,2 mm (comme l'ancien bouchon)
    e += cylz(POST_R, FLEX_Z, 16.0) + cylz(POST_R, 14.0, 16.0, r2=POST_R + 2.0)  # colonne + congé à 45° sous le dessus
    # goupille : profil de révolution (r, z)
    z1 = -(WALL - 0.1)                                     # la retenue 45° touche le bord du trou ~0,1 derrière la paroi
    pin = revolve([(0, FLEX_Z + 0.01), (PIN_R, FLEX_Z + 0.01), (PIN_R, z1),
                   (HOOK_R, z1 - (HOOK_R - PIN_R)),        # retenue 45°
                   (HOOK_R, z1 - (HOOK_R - PIN_R) - 0.4),
                   (2.4, -(WALL + 2.6)), (0, -(WALL + 2.6))])   # entrée conique
    pin -= box(-SLOT_W / 2, SLOT_W / 2, -10, 10, -(WALL + 3), FLEX_Z - SLOT_W / 2)
    pin -= g['cyly'](SLOT_W / 2, -10, 10, 0, FLEX_Z - SLOT_W / 2)        # fond de fente arrondi
    flats = box(-10, 10, -10, -FLAT_Y, -(WALL + 3), z1 + 0.01) + box(-10, 10, FLAT_Y, 10, -(WALL + 3), z1 + 0.01)
    pin -= flats                                                         # méplats sur crochets + entrée (le corps r 3,1 reste rond)
    return e + pin

def ear_to_head(m, sx):
    m2 = m.rotate([0, 90, 0]) if sx > 0 else m.rotate([0, -90, 0])
    return m2.translate([sx * HW / 2, EAR_Y, ZCH])

def to_tm(m):
    mesh = m.to_mesh()
    return trimesh.Trimesh(np.asarray(mesh.vert_properties)[:, :3], np.asarray(mesh.tri_verts), process=False)

def print_tm(ear):
    t = to_tm(ear.mirror([0, 0, 1]))                       # dessus de l'oreille sur le plateau, goupille vers le haut
    t.apply_translation([0, 0, -t.bounds[0, 2]])
    return t

def overhangs(t, lim=45.5):
    n = t.face_normals; a = t.area_faces
    down = n[:, 2] < -math.cos(math.radians(90 - lim))
    zc = t.triangles_center[:, 2]
    bad = down & (zc > 0.05)
    return a[bad].sum()

def verif(ear):
    head, dos = g['head'], g['dos']
    print('--- vérifs')
    for sx, nm in ((1, 'droite'), (-1, 'gauche')):
        E = ear_to_head(ear, sx)
        # goupille au repos (crochets écartés) : seule interférence attendue = rien, les crochets sont DERRIÈRE la paroi
        print(f'  oreille {nm} x coque v1.16c : {(E ^ head).volume():.3f} mm3   x dos : {(E ^ dos).volume():.3f} mm3')
        # crochets comprimés (pendant l'enfoncement) : la goupille doit passer dans le trou Ø6,6
        # espace libre derrière la paroi : rien dans un cylindre r 6, 4 mm derrière le trou
        free = ear_to_head(cylz(6.0, -(WALL + 4.0), -WALL - 0.01), sx)
        hit = (free ^ head).volume()
        print(f'  zone du clip (Ø12 x 4 derrière la paroi) x coque : {hit:.3f} mm3')
    # anneau de contact sur le flanc plat : le flanc est plat pour z dans [HR, HH-HR]
    HR, HH = g['HR'], g['HH']
    print(f'  flanc plat z {HR:.0f}..{HH-HR:.0f}, oreille z {ZCH-20.5:.1f}..{ZCH+20.5:.1f}')
    t = print_tm(ear)
    print(f'  surplombs > 45° (hors plateau) : {overhangs(t):.2f} mm2 ; volume {ear.volume()/1000:.1f} cm3 ; watertight {t.is_watertight}')
    # contrainte de flexion d'une demi-goupille (poutre encastrée) : eps = 1,5 t d / L^2
    tt = PIN_R - SLOT_W / 2; L = FLEX_Z + WALL + 0.6; d = HOOK_R - HOLE_R
    print(f'  flexion : t {tt:.1f} mm, L {L:.1f} mm, débattement {d:.2f} mm → déformation {1.5*tt*d/L**2*100:.2f} % (PLA ok < 2 %)')
    # passage réel : chaque moitié se referme de d en x ; on vérifie le rayon max de la section des crochets
    d = HOOK_R - HOLE_R + 0.18
    half = ear_v117() ^ box(0, 10, -10, 10, -(WALL + 3), -(WALL - 0.1))
    v = to_tm(half).vertices; r = np.hypot(v[:, 0] - d, v[:, 1]).max()
    print(f'  passage : moitié refermée de {d:.2f} (fente {SLOT_W/2:.1f} dispo) → rayon max {r:.2f} < trou {HOLE_R} : {r < HOLE_R}')
    tt = PIN_R - SLOT_W / 2; L = FLEX_Z - SLOT_W / 2 + WALL
    print(f'  flexion à ce débattement : {1.5*tt*d/L**2*100:.2f} %')

def rendu(ear):
    import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
    head = g['head']
    sl = ear_to_head(ear, 1)
    fig, ax = plt.subplots(1, 2, figsize=(11, 5.5))
    # coupe dans le plan y = EAR_Y : projette les sections
    def section(m):
        mm = m.rotate([-90, 0, 0])                                   # y → z
        return mm.slice(-EAR_Y)
    for m, c in ((head ^ box(55, 110, EAR_Y - 30, EAR_Y + 30, 20, 112), '#bbb9b2'), (sl, '#c5322d')):
        for poly in section(m).to_polygons():
            p = np.asarray(poly); ax[0].fill(p[:, 0], p[:, 1], color=c, ec='k', lw=0.4)
    ax[0].set_aspect('equal'); ax[0].set_xlim(62, 108); ax[0].set_ylim(40, 92)
    ax[0].set_title("coupe : oreille v1.17 clipsee dans le trou de la coque")
    t = print_tm(ear)
    ax[1].remove(); ax3 = fig.add_subplot(1, 2, 2, projection='3d')
    ax3.plot_trisurf(t.vertices[:, 0], t.vertices[:, 1], t.faces, t.vertices[:, 2], color='#c5322d', lw=0, alpha=1, shade=True)
    ax3.set_box_aspect((1, 1, 0.55)); ax3.set_title('a imprimer (x2) : dessus sur le plateau'); ax3.view_init(28, 35)
    fig.tight_layout(); fig.savefig(os.path.join(REN, 'v1_17_oreille.png'), dpi=110); plt.close(fig)

if __name__ == '__main__':
    ear = ear_v117()
    print_tm(ear).export(os.path.join(OUT, 'oreille_v1_17_ROUGE.stl'))
    verif(ear)
    rendu(ear)
    print('STL :', os.path.join(OUT, 'oreille_v1_17_ROUGE.stl'))
