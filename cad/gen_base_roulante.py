"""Claudy — base roulante v2.0 (générateur des pièces imprimables, manifold3d 3.x).
Une « galette » Ø242 façon aspirateur robot qui se glisse sous le socle à la place du fond aimanté :
- 2 roues motrices Ø80 (jante PLA + pneu TPU) sur 2 moteurs NEMA 17 (Ender 3 / CR-10S Pro), voie 206 mm ;
- 2 patins avant/arrière (le robot ne peut basculer que de 0,8° avant de s'appuyer dessus) ;
- carte BTT SKR Mini E3 V3.0 au centre (5 trous du plan officiel), batterie LiPo 4S à l'avant, ESP32 + abaisseur 5 V à l'arrière ;
- le socle se vise sur le plateau avec les 4 vis du torse rallongées (M3×50 au lieu de M3×40).
Repère : x largeur, y profondeur (+y = AVANT), z hauteur (0 = SOL). Le dessous du socle est à z = Z_PLATEAU.
Lancer : python3 gen_base_roulante.py → ../stl/base_roulante/*.stl + assemblage_base.glb + rapport_base.json
"""
import os, math, json
HERE = os.path.dirname(os.path.abspath(__file__))
# on reprend les outils de gen_claude.py (box, cylz, revolve, hull…) sans générer le robot
_src = open(os.path.join(HERE, 'gen_claude.py'), encoding='utf-8').read()
_g = {'__file__': os.path.join(HERE, 'gen_claude.py'), '__name__': 'gen'}
exec(compile(_src[:_src.index('# =================================================================== SOCLE')], 'gen_claude', 'exec'), _g)
box, cylz, cylx, cyly, revolve, hull, U, M = (_g[k] for k in ('box', 'cylz', 'cylx', 'cyly', 'revolve', 'hull', 'U', 'M'))
T, INSERT_D = _g['T'], _g['INSERT_D']
import numpy as np, trimesh

OUT = os.path.join(HERE, '..', 'stl', 'base_roulante'); os.makedirs(OUT, exist_ok=True)

# ---------------------------------------------------------------- composants réels
ROUE_D = 80.0                      # diamètre roue avec pneu (voir docs/base_roulante.md pour le choix)
R_W = ROUE_D / 2
Z_AXE = R_W                        # axe des moteurs = rayon de la roue
ROUE_L = 16.0                      # largeur de la roue
PNEU_EP = 4.0                      # épaisseur du pneu TPU
MOT, MOT_L = 42.3, 48.0            # NEMA 17 : section, longueur (48 = le plus long des CR-10S Pro ; les 42-40 d'Ender passent aussi)
MOT_ENTRAXE, MOT_CENTRAGE = 31.0, 22.0
ARBRE_D, ARBRE_L, ARBRE_PLAT = 5.0, 24.0, 4.5   # arbre Ø5 × 24 avec méplat (épaisseur 4,5 au méplat)
SKR_L, SKR_W = 103.75, 70.25       # BTT SKR Mini E3 V3.0 (plan « SIZE_20220301 ») : coins bas-gauche = (0, 0), u le long de 103,75
SKR_TROUS = [(23.39, 67.03), (85.55, 67.23), (5.53, 32.05), (37.34, 29.41), (101.19, 2.53)]
SKR_PLOT = 6.0                     # hauteur des plots sous la carte
BAT_L, BAT_W = 113.0, 37.0         # logement LiPo 4S 2200 mAh (≈ 106-110 × 34-35 × 33-36)

# ---------------------------------------------------------------- base
R_EXT = 121.0                      # Ø242 (plateau X1C : 256)
Z_SOL, EP_SOL = 10.0, 3.0          # dessous du plancher à 10 mm du sol
Z_FOND = Z_SOL + EP_SOL            # dessus du plancher
Z_HAUT = R_W * 2 + 3.0             # haut de la coque (roue + 3 mm de jeu)
EP_PLATEAU = 3.0
Z_PLATEAU = Z_HAUT + EP_PLATEAU    # dessous du socle de Claudy (86)
XF = 85.0                          # face d'appui du moteur sur le flasque (côté droit, +x)
EP_FLASQUE, JEU_ROUE = 4.0, 4.5    # flasque ; jeu flasque → roue (têtes des vis M3 du moteur)
XR0 = XF + EP_FLASQUE + JEU_ROUE   # face intérieure de la roue
XR1 = XR0 + ROUE_L
VOIE = XR0 + XR1                   # entraxe des roues = 2 × centre de roue
PUITS_Y = R_W + 3.5                # demi-largeur du puits de roue
PATIN_Y, PATIN_JEU = 105.0, 1.5    # patins avant/arrière : position, garde au sol
R_COL = R_EXT - T - 3.5            # colonnes à insert M3 pour le plateau
COL_ANG = [65, 90, 115, 245, 270, 295]
INTER_ANG = 225                    # interrupteur à bascule KCD1 (découpe 19,2 × 12,8)
JACK_ANG = 253.4                   # embase jack du socle (PC_AZ de gen_claude.py + 90°) : passage du câble 5 V
SOCLE_VIS = [(54 * math.cos(math.radians(45 + 90 * i)), 54 * math.sin(math.radians(45 + 90 * i))) for i in range(4)]

def tear_x(r, x0, x1, y, z):        # trou horizontal (axe x) en goutte, pointe vers +z : sans support
    return hull(cylx(r, x0, x1, y, z), cylx(0.01, x0, x1, y, z + r * math.sqrt(2)))
def tear_y(r, y0, y1, x, z):
    return hull(cyly(r, y0, y1, x, z), cyly(0.01, y0, y1, x, z + r * math.sqrt(2)))
def polaire(r, ang): return r * math.cos(math.radians(ang)), r * math.sin(math.radians(ang))

parts = {}

# =================================================================== COQUE (imprimée telle quelle, plancher sur le plateau)
ext = revolve([(0, Z_SOL), (R_EXT - 3, Z_SOL), (R_EXT, Z_SOL + 3), (R_EXT, Z_HAUT), (0, Z_HAUT)])
inte = revolve([(0, Z_FOND), (R_EXT - T, Z_FOND), (R_EXT - T, Z_HAUT + 1), (0, Z_HAUT + 1)])
coque = ext - inte
cyl_int = cylz(R_EXT - T - 0.01, Z_SOL - 1, Z_HAUT + 1)

def cote_droit():
    """Puits de roue + flasque moteur + berceau, côté +x (le côté gauche est le miroir)."""
    add = [box(XF, R_EXT - 1, PUITS_Y, PUITS_Y + T, Z_SOL, Z_HAUT),             # parois du puits (ferment la roue)
           box(XF, R_EXT - 1, -PUITS_Y - T, -PUITS_Y, Z_SOL, Z_HAUT),
           box(XF, XF + EP_FLASQUE, -PUITS_Y - T, PUITS_Y + T, Z_SOL, Z_HAUT),   # flasque
           box(XF - MOT_L + 4, XF - 0.5, -10, 10, Z_FOND - 0.1, Z_AXE - MOT / 2 - 0.2)]   # berceau sous le moteur
    cut = [box(XF + EP_FLASQUE, R_EXT, -PUITS_Y, PUITS_Y, Z_SOL - 1, Z_FOND + 0.01) ^ cyl_int,   # plancher ouvert sous la roue
           tear_x(MOT_CENTRAGE / 2 + 0.4, XF - 1, XF + EP_FLASQUE + 1, 0, Z_AXE)]
    for dy in (-1, 1):
        for dz in (-1, 1):
            cut.append(tear_x(1.7, XF - 1, XF + EP_FLASQUE + 1, dy * MOT_ENTRAXE / 2, Z_AXE + dz * MOT_ENTRAXE / 2))
    xm = XF - MOT_L / 2                                                             # collier de serrage autour du moteur
    for sy in (-1, 1):
        cut.append(box(xm - 2.5, xm + 2.5, sy * (MOT / 2 + 2.5) - 1.0, sy * (MOT / 2 + 2.5) + 1.0, Z_SOL - 1, Z_FOND + 1))
    return U(*add) ^ ext, U(*cut)
a, c = cote_droit()
coque = coque + a + a.mirror([1, 0, 0])
coque = coque - c - c.mirror([1, 0, 0])

# colonnes à insert M3 (plateau) ; elles font corps avec la paroi
for ang in COL_ANG:
    x, y = polaire(R_COL, ang)
    coque += cylz(4.5, Z_FOND - 0.1, Z_HAUT, x, y) ^ ext
    coque -= cylz(INSERT_D / 2, Z_HAUT - 10, Z_HAUT + 1, x, y)                     # insert + place pour une vis M3×10

# carte SKR Mini E3 V3 : u (103,75) le long de −y (bornier d'alimentation à l'avant près de la batterie, USB à l'arrière),
# v (70,25) le long de x (prises moteur XM…EM côté +x)
def skr_xy(u, v): return v - SKR_W / 2, SKR_L / 2 - u
for u, v in SKR_TROUS:
    x, y = skr_xy(u, v)
    coque += cylz(3.5, Z_FOND - 0.1, Z_FOND + SKR_PLOT, x, y)
    coque -= cylz(INSERT_D / 2, Z_FOND + SKR_PLOT - 5, Z_FOND + SKR_PLOT + 1, x, y)
for k in range(-4, 5):                                                            # aération sous les pilotes TMC
    coque -= box(-22, 22, k * 10 - 1.5, k * 10 + 1.5, Z_SOL - 1, Z_FOND + 1) - U(*[cylz(5, Z_SOL - 2, Z_FOND + 2, *skr_xy(u, v)) for u, v in SKR_TROUS])

# logement batterie (avant) : rebords de 8 mm + 2 fentes de sangle velcro 20 mm
by0, by1 = SKR_L / 2 + 5.0, SKR_L / 2 + 5.0 + BAT_W
rail = box(-BAT_L / 2 - 2, BAT_L / 2 + 2, by0 - 2, by1 + 2, Z_FOND - 0.1, Z_FOND + 8) - box(-BAT_L / 2, BAT_L / 2, by0, by1, Z_FOND - 1, Z_FOND + 9)
rail -= box(-12, 12, by0 - 3, by1 + 3, Z_FOND, Z_FOND + 9)                         # passage des fils et de la sangle
coque += rail
for yy in (by0 + 1.5, by1 - 1.5):
    coque -= box(-11, 11, yy - 1.5, yy + 1.5, Z_SOL - 1, Z_FOND + 1)

# arrière : ESP32 et abaisseur 5 V tenus par collier (2 paires de fentes chacun) + adhésif double face
for cx in (-34, 34):
    for dx in (-16, 16):
        coque -= box(cx + dx - 1.0, cx + dx + 1.0, -88, -82, Z_SOL - 1, Z_FOND + 1)

# patins : insert M3 vissé par-dessus (vis M3×8)
for sy in (-1, 1):
    coque -= cylz(1.7, Z_SOL - 1, Z_FOND + 1, 0, sy * PATIN_Y)

# interrupteur à bascule dans la paroi arrière-gauche
coque -= box(-9.6, 9.6, R_EXT - 6, R_EXT + 1, 44 - 6.4, 44 + 6.4).rotate([0, 0, INTER_ANG - 90])
parts['base_coque_BLANC'] = (coque, 'blanc', 'aucune')

# =================================================================== PLATEAU (imprimé à plat, tenon du socle vers le haut)
plateau = revolve([(0, Z_HAUT), (R_EXT, Z_HAUT), (R_EXT, Z_PLATEAU - 1.2), (R_EXT - 1.2, Z_PLATEAU), (0, Z_PLATEAU)])
plateau += cylz(85.1, Z_PLATEAU - 0.01, Z_PLATEAU + 2.4, r2=84.65)               # tenon = même profil que le fond aimanté (jeu 0,3)
plateau -= cylz(20, Z_HAUT - 1, Z_PLATEAU + 3)                                     # passage des câbles vers la PCA9685
for x, y in SOCLE_VIS:
    plateau -= cylz(1.7, Z_HAUT - 1, Z_PLATEAU + 3, x, y)                         # 4 vis M3×50 jusqu'aux inserts du torse
for ang in COL_ANG:
    x, y = polaire(R_COL, ang)
    plateau -= cylz(1.7, Z_HAUT - 1, Z_PLATEAU + 1, x, y) + cylz(3.2, Z_PLATEAU - 1.6, Z_PLATEAU + 1, x, y)   # M3×10, tête noyée
plateau -= cylz(6.0, Z_HAUT - 1, Z_PLATEAU + 1, *polaire(98, JACK_ANG))           # câble 5 V vers l'embase jack du socle
parts['base_plateau_GRIS'] = (plateau, 'gris', 'aucune')

# =================================================================== ROUE (jante imprimée face extérieure sur le plateau)
# repère local : axe z, z = 0 face extérieure, z = ROUE_L face côté moteur ; méplat de l'arbre vers +y
R_J = R_W - PNEU_EP
jante = revolve([(0, 0), (R_J + 1.5, 0), (R_J + 1.5, 1.0), (R_J, 2.5), (R_J, ROUE_L - 2.5), (R_J + 1.5, ROUE_L - 1.0),
                 (R_J + 1.5, ROUE_L), (R_J - 2.6, ROUE_L), (R_J - 2.6, 3.5), (10, 3.5), (10, ROUE_L), (0, ROUE_L)])
for i in range(6):                                                                 # allègements dans le voile
    jante -= cylz(6.0, -1, 5, *polaire(22, 60 * i))
alesage = cylz(ARBRE_D / 2 + 0.15, -1, ROUE_L + 1) ^ box(-5, 5, -5, ARBRE_PLAT - ARBRE_D / 2 + 0.15, -2, ROUE_L + 2)
jante -= alesage
zv = ROUE_L - 6.0                                                                  # vis pointeau M3 sur le méplat
jante -= hull(cyly(1.65, 0, 11, 0, zv), cyly(0.01, 0, 11, 0, zv + 1.65 * math.sqrt(2)))
jante -= box(-2.95, 2.95, 3.9, 6.7, zv - 2.95, ROUE_L + 1)                          # écrou M3 glissé par la face moteur
def roue_pose(m, sx):   # local → assemblage
    m = m.rotate([0, -90, 0]).translate([XR1, 0, Z_AXE])                          # z local → x = XR1 − z
    return m if sx > 0 else m.mirror([1, 0, 0])
parts['roue_jante_x2_ROUGE'] = (roue_pose(jante, 1), 'rouge', 'aucune_local')
pneu = revolve([(R_J + 1.5, 1.1), (R_W - 0.8, 1.1), (R_W, 1.9), (R_W, ROUE_L - 1.9), (R_W - 0.8, ROUE_L - 1.1),
                (R_J + 1.5, ROUE_L - 1.1), (R_J - 0.4, ROUE_L - 3.0), (R_J - 0.4, 3.0)])
for i in range(36):                                                                # rainures (adhérence)
    pneu -= box(-0.8, 0.8, R_W - 0.8, R_W + 1, 3.0, ROUE_L - 3.0).rotate([0, 0, 10 * i])
parts['roue_pneu_x2_TPU'] = (roue_pose(pneu, 1), 'noir', 'aucune_local')

# =================================================================== PATIN (×2, imprimé face plate sur le plateau)
RS = 14.0
h_p = Z_SOL - PATIN_JEU
patin = M.sphere(RS, 256).translate([0, 0, PATIN_JEU + RS]) ^ box(-20, 20, -20, 20, PATIN_JEU - 1, Z_SOL)
patin -= cylz(INSERT_D / 2, Z_SOL - 6, Z_SOL + 1)
parts['patin_x2_GRIS'] = (patin.translate([0, PATIN_Y, 0]), 'gris', 'retourner')

# =================================================================== export
def to_tm(m):
    mesh = m.to_mesh()
    return trimesh.Trimesh(np.asarray(mesh.vert_properties)[:, :3], np.asarray(mesh.tri_verts), process=False)
def print_orient(tm, mode, name):
    t = tm.copy()
    if mode == 'retourner': t.apply_transform(trimesh.transformations.rotation_matrix(math.pi, [1, 0, 0]))
    if mode == 'aucune_local':                                                      # roue : on revient au repère local (axe z)
        t.apply_translation([-XR1, 0, -Z_AXE])
        t.apply_transform(trimesh.transformations.rotation_matrix(math.radians(90), [0, 1, 0]))
    t.apply_translation([-t.bounds[:, 0].mean(), -t.bounds[:, 1].mean(), -t.bounds[0, 2]])
    return t
COL = dict(gris=[142, 149, 156, 255], noir=[28, 30, 33, 255], rouge=[197, 50, 45, 255], blanc=[241, 239, 232, 255],
           moteur=[60, 63, 68, 255], carte=[30, 90, 60, 255], batterie=[40, 70, 150, 255])

# copies d'assemblage : roue et patin gauche/arrière
asm = dict(parts)
asm['roue_jante_g'] = (parts['roue_jante_x2_ROUGE'][0].mirror([1, 0, 0]), 'rouge', '')
asm['roue_pneu_g'] = (parts['roue_pneu_x2_TPU'][0].mirror([1, 0, 0]), 'noir', '')
asm['patin_arriere'] = (parts['patin_x2_GRIS'][0].mirror([0, 1, 0]), 'gris', '')

# enveloppes des composants achetés (vérif de collisions + aperçu)
env = {}
for sx in (1, -1):
    m = box(XF - MOT_L, XF, -MOT / 2, MOT / 2, Z_AXE - MOT / 2, Z_AXE + MOT / 2) + cylx(MOT_CENTRAGE / 2, XF, XF + 2, 0, Z_AXE) \
        + (cylx(ARBRE_D / 2, XF, XF + ARBRE_L, 0, Z_AXE) - box(XF, XF + ARBRE_L + 1, ARBRE_PLAT - ARBRE_D / 2, 5, 0, 99))
    env['moteur_' + ('d' if sx > 0 else 'g')] = m if sx > 0 else m.mirror([1, 0, 0])
z_c = Z_FOND + SKR_PLOT
env['carte_SKR'] = box(-SKR_W / 2, SKR_W / 2, -SKR_L / 2, SKR_L / 2, z_c, z_c + 1.6) + box(-SKR_W / 2 + 1, SKR_W / 2 - 1, -SKR_L / 2 + 1, SKR_L / 2 - 1, z_c + 1.6, z_c + 14)
env['batterie'] = box(-106 / 2, 106 / 2, by0 + 1, by0 + 1 + 35, Z_FOND, Z_FOND + 36)
_vis = U(*[cylx(2.8, XF + EP_FLASQUE, XF + EP_FLASQUE + 3.0, dy * MOT_ENTRAXE / 2, Z_AXE + dz * MOT_ENTRAXE / 2) for dy in (-1, 1) for dz in (-1, 1)])
env['vis_moteur'] = _vis + _vis.mirror([1, 0, 0])

report, scene = {}, trimesh.Scene()
for name, (m, col, mode) in parts.items():
    if m.is_empty(): raise SystemExit(f'pièce vide : {name}')
    pt = print_orient(to_tm(m), mode, name)
    pt.export(os.path.join(OUT, f'{name}.stl'))
    report[name] = dict(couleur=col, watertight=bool(pt.is_watertight), volume_cm3=round(pt.volume / 1000, 1),
                        taille_mm=[round(v, 1) for v in (pt.bounds[1] - pt.bounds[0])], genus=m.genus())
for name, (m, col, _) in asm.items():
    t = to_tm(m); t.visual.face_colors = COL[col]; scene.add_geometry(t, node_name=name)
for name, m in env.items():
    if name == 'vis_moteur': continue
    t = to_tm(m); t.visual.face_colors = COL['moteur' if 'moteur' in name else 'carte' if 'carte' in name else 'batterie']
    scene.add_geometry(t, node_name=name)
for k, v in report.items(): print(f"{k:24s} {v}")

# ---------------------------------------------------------------- collisions (mm³, ~0 attendu)
print('\nCollisions (mm³, ~0 attendu) :')
roue_d = parts['roue_jante_x2_ROUGE'][0] + parts['roue_pneu_x2_TPU'][0]
roue_vol = cylx(R_W + 1.0, XR0 - 0.5, XR1 + 0.5, 0, Z_AXE)                         # roue + 1 mm de garde
for a_, b_, A, B in [('coque', 'roue (garde 1 mm)', coque, roue_vol + roue_vol.mirror([1, 0, 0])),
                     ('plateau', 'roue (garde 1 mm)', plateau, roue_vol + roue_vol.mirror([1, 0, 0])),
                     ('coque', 'moteurs', coque, env['moteur_d'] + env['moteur_g']),
                     ('coque', 'carte SKR', coque, env['carte_SKR']), ('moteurs', 'carte SKR', env['moteur_d'] + env['moteur_g'], env['carte_SKR']),
                     ('coque', 'batterie', coque, env['batterie']), ('roue', 'têtes vis moteur', roue_d + roue_d.mirror([1, 0, 0]), env['vis_moteur']),
                     ('jante', 'pneu (serrage voulu)', parts['roue_jante_x2_ROUGE'][0], parts['roue_pneu_x2_TPU'][0])]:
    print(f'  {a_:10s} × {b_:20s} {(A ^ B).volume():8.1f}')

# ---------------------------------------------------------------- stabilité : centre de gravité et angles de basculement
# masses : PLA imprimé ≈ 0,55 g/cm³ de volume plein (3 parois + gyroïde 15 %), composants pesés sur fiches
rho = 1.24 * 0.45
mass = []   # (kg, centre xyz)
for name, (m, col, _) in asm.items():
    if 'pneu' in name: k = 1.2 * 0.8
    else: k = rho
    t = to_tm(m); mass.append((t.volume / 1e6 * k, t.center_mass))
mass += [(0.36, [(XF - MOT_L / 2), 0, Z_AXE]), (0.36, [-(XF - MOT_L / 2), 0, Z_AXE]),
         (0.24, [0, (by0 + by1) / 2, Z_FOND + 18]), (0.07, [0, 0, z_c + 5]), (0.06, [0, -85, Z_FOND + 10])]
m_base = sum(k for k, _ in mass)
# Claudy (≈ 0,45 kg de PLA + ≈ 0,33 kg d'électronique) : centre de gravité tiré de l'assemblage
claudy = trimesh.load(os.path.join(HERE, 'assemblage_claude.glb'))
claudy_meshes = []                                                                 # (nom, maillage y-up en place) ; le fond aimanté est remplacé par la base
for node in claudy.graph.nodes_geometry:
    tf, gname = claudy.graph[node]
    if 'socle_fond' in node: continue
    g_ = claudy.geometry[gname].copy(); g_.apply_transform(tf); claudy_meshes.append((node, g_))
pts = [g_.center_mass for _, g_ in claudy_meshes]; ws = [abs(g_.volume) for _, g_ in claudy_meshes]
pts = np.array(pts); ws = np.array(ws)
c_pla = (pts * ws[:, None]).sum(0) / ws.sum()                                       # y-up → z-up
c_pla = np.array([c_pla[0], -c_pla[2], c_pla[1]])
elec = [(0.45, c_pla), (0.08, [0, -40, 25]), (0.05, [0, 0, 112]), (0.03, [0, 0, 180]), (0.16, [0, 0, 265]), (0.04, [0, 0, 100])]
m_cl = sum(k for k, _ in elec)
c_cl = sum(k * np.array(p, float) for k, p in elec) / m_cl + np.array([0, 0, Z_PLATEAU])
m_tot = m_base + m_cl
cg = (sum(k * np.array(p, float) for k, p in mass) + m_cl * c_cl) / m_tot
lat = math.degrees(math.atan((VOIE / 2) / cg[2]))
lon = math.degrees(math.atan((PATIN_Y - abs(cg[1])) / cg[2]))
couple = m_tot * 9.81 * (0.5 / 9.81 + 0.02) * (R_W / 1000) / 2                      # 0,5 m/s² + roulement 2 %, par moteur
stab = dict(masse_base_kg=round(m_base, 2), masse_claudy_kg=round(m_cl, 2), masse_totale_kg=round(m_tot, 2),
            centre_gravite_mm=[round(v, 1) for v in cg], hauteur_totale_mm=round(Z_PLATEAU + 339, 0), voie_mm=VOIE,
            angle_basculement_cote_deg=round(lat, 1), angle_basculement_avant_arriere_deg=round(lon, 1),
            acceleration_max_sans_basculer_m_s2=round(9.81 * (PATIN_Y - abs(cg[1])) / cg[2], 1),
            couple_par_moteur_Nm=round(couple, 3), couple_dispo_Nm_environ=0.2,
            pas_par_mm=round(200 * 16 / (math.pi * ROUE_D), 2), vitesse_300tr_min_m_s=round(300 / 60 * math.pi * ROUE_D / 1000, 2))
print('\nStabilité :'); [print(f'  {k:40s} {v}') for k, v in stab.items()]
report['_stabilite'] = stab
json.dump(report, open(os.path.join(HERE, 'rapport_base.json'), 'w'), indent=1, ensure_ascii=False)

# ---------------------------------------------------------------- assemblage avec Claudy posé dessus (y-up pour three.js)
scene.apply_transform(trimesh.transformations.rotation_matrix(-math.pi / 2, [1, 0, 0]))
for nm, g_ in claudy_meshes:
    g_ = g_.copy(); g_.apply_translation([0, Z_PLATEAU, 0]); scene.add_geometry(g_, node_name='claudy_' + nm)
scene.export(os.path.join(HERE, 'assemblage_base.glb'))
print('\n→ stl/base_roulante/*.stl, cad/assemblage_base.glb, cad/rapport_base.json')
