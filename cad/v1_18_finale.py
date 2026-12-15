"""Claudy v1.18 — jeu COMPLET de STL pour la réimpression finale (fin déc. 2026), couleurs Bambu PLA Matte de matt :
IVOIRE (Blanc Ivoire 11100), GRIS (Gris Nardo 11104), CHARBON (Charbon 11101), ROUGE (Rouge foncé 11202).

Changements v1.18 (gen_claude.py, après l'audit indépendant du 15 déc.) :
- socle : bouton « parle-moi » supprimé (bande LED continue), chanfrein 0,5 au bord posé sur le plateau ;
- tête : réserve « bisou » supprimée ; dos du palier passif du cou à 45° (pendait sur 20 mm) ; gousset 45° sous la butée de S1 ;
  colonnes à aimants du haut en vraie pente 45° ; aimants R3 plus profonds (peau ≥ 1,2) ;
- visage : version À JOUR (celle de 1_ACTUEL datait d'avant la v1.12d et ne clipsait pas dans la coque v1.16c),
  insert noir sans jeu (pas de liseré en multicolore) ;
- dos de tête : chanfrein 0,5 au bord posé sur le plateau ;
- torse : l'ancienne découpe du bouton ne coupe plus le tube de S0 (pont de 22 mm en l'air supprimé).
Toutes les autres pièces sont régénérées sans changement de forme (cou v1.16d, modules v1.14e, bras v1.14, oreille v1.17).

Lancer une pièce par processus (manifold3d 3.2.1 segfaulte sur les longues séries) :
    for p in coque visage visage_noir lunettes visage_aligne dos torse cou socle socle_fond modules bras mains rivets oreille bouchon; do
        python3 v1_18_finale.py $p; done
→ ../stl/v1_18/*.stl  puis  python3 verif_impression.py ../stl/v1_18/*.stl
"""
import os, sys, math
import numpy as np, trimesh
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
OUT = os.path.join(HERE, '..', 'stl', 'v1_18')
part = sys.argv[1]
sys.argv = [sys.argv[0]]
if part == 'visage_aligne':
    ts = {n: trimesh.load(os.path.join(OUT, '_brut_' + n + '.stl')) for _, n in
          [('', 'tete_visage_v1_18_IVOIRE'), ('', 'tete_visage_v1_18_CHARBON'), ('', 'tete_lunettes_GRIS')]}
    b = ts['tete_visage_v1_18_IVOIRE'].bounds
    off = [-(b[0, 0] + b[1, 0]) / 2, -(b[0, 1] + b[1, 1]) / 2, -min(t.bounds[0, 2] for t in ts.values())]
    for n, t in ts.items():
        t.apply_translation(off); t.export(os.path.join(OUT, n + '.stl')); os.remove(os.path.join(OUT, '_brut_' + n + '.stl'))
        print(n, t.bounds.round(1).tolist())
    raise SystemExit()
if part == 'oreille':                    # inchangée (v1.17) : générée à part pour ne pas exécuter gen_claude deux fois
    import v1_17_oreilles as e17
    os.makedirs(OUT, exist_ok=True); e17.print_tm(e17.ear_v117()).export(os.path.join(OUT, 'oreille_v1_17_x2_ROUGE.stl'))
    raise SystemExit('oreille_v1_17_x2_ROUGE ok')
import v1_16d_cou_verrou as c16
t16, v14, g = c16.t16, c16.v14, c16.g

def to_tm(m):
    mm = m.to_mesh(); return trimesh.Trimesh(np.asarray(mm.vert_properties)[:, :3], np.asarray(mm.tri_verts), process=False)
def orient(m, mode):                     # = print_orient de gen_claude.py
    t = to_tm(m); R = lambda ax, deg: trimesh.transformations.rotation_matrix(math.radians(deg), ax)
    rot = {'retourner': ([1, 0, 0], 180), 'tete': ([1, 0, 0], -90), 'dos': ([1, 0, 0], 90), 'main': ([0, 1, 0], -90),
           'main_g': ([0, 1, 0], 90), 'rivet': ([0, 1, 0], 90)}.get(mode)
    if rot: t.apply_transform(R(*rot))
    t.apply_translation([-t.bounds[:, 0].mean(), -t.bounds[:, 1].mean(), -t.bounds[0, 2]])
    return t
def up(m): return to_tm(v14.place(m))
P = g['parts']
out = {}
if part == 'coque':      out['tete_coque_v1_18_IVOIRE'] = orient(t16.h2g(t16.head_v116()), 'tete')
# visage : les 3 pièces gardent leurs positions relatives (glisser les 3 STL ensemble dans Bambu Studio → « un seul objet à
# plusieurs pièces » → visage multicolore imprimé d'un coup, face sur le plateau). Une pièce par processus, puis 'visage_aligne'.
VIS = {'visage': ('tete_visage_BLANC', 'tete_visage_v1_18_IVOIRE'), 'visage_noir': ('tete_visage_NOIR', 'tete_visage_v1_18_CHARBON'),
       'lunettes': ('tete_lunettes_GRIS', 'tete_lunettes_GRIS')}
if part in VIS:
    t = to_tm(P[VIS[part][0]][0]); t.apply_transform(trimesh.transformations.rotation_matrix(math.radians(-90), [1, 0, 0]))
    os.makedirs(OUT, exist_ok=True); t.export(os.path.join(OUT, '_brut_' + VIS[part][1] + '.stl')); raise SystemExit(part + ' brut ok')
if part == 'bouchon':    out['bouchon_camera_CHARBON'] = orient(P['bouchon_camera_NOIR'][0], 'tete')
if part == 'dos':        out['tete_dos_v1_18_IVOIRE'] = orient(P['tete_dos_BLANC'][0], 'dos')
if part == 'torse':      raise SystemExit('torse : python3 v1_18_bras.py torse (épaules à baïonnette)')
if part == 'cou':        out['cou_chapeau_v1_18_GRIS'] = up(c16.cap_v116d())
if part == 'socle':      out['socle_v1_18_GRIS'] = orient(P['socle_GRIS'][0], 'retourner')
if part == 'socle_fond': out['socle_fond_GRIS'] = orient(P['socle_fond_GRIS'][0], 'retourner')
if part == 'modules':
    mod = v14.module()
    out['module_epaule_droit_v1_14e_GRIS'] = up(mod.rotate([90, 0, 0]))
    out['module_epaule_gauche_v1_14e_GRIS'] = up(mod.mirror([1, 0, 0]).rotate([90, 0, 0]))
if part == 'bras':
    arm = v14.arm_v114()
    out['bras_droit_v1_14_IVOIRE'] = up(arm.rotate([0, 90, 0]))
    out['bras_gauche_v1_14_IVOIRE'] = up(arm.mirror([1, 0, 0]).rotate([0, -90, 0]))
if part == 'mains':
    out['main_droite_ROUGE'] = orient(P['main_droite_ROUGE'][0], 'main')
    out['main_gauche_ROUGE'] = orient(P['main_gauche_ROUGE'][0], 'main_g')
if part == 'rivets':     out['rivets_x2_ROUGE'] = orient(P['rivets_x2_ROUGE'][0], 'rivet')
if not out: raise SystemExit(f'pièce inconnue : {part}')
os.makedirs(OUT, exist_ok=True)
for n, t in out.items():
    t.export(os.path.join(OUT, n + '.stl'))
    print(f'{n:36s} {t.volume / 1000:6.1f} cm³  taille {np.round(t.bounds[1] - t.bounds[0], 1)}  étanche={t.is_watertight}')
