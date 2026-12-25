"""STL prêts à imprimer : python3 exporter.py <dossier des bras en repère local> <dossier de sortie>"""
from commun import *
import accessoires as A, autres as B, casque as K
D, O = sys.argv[1:3]
def ecrire(m, d, n):
    os.makedirs(f'{O}/{d}', exist_ok=True); t = m2tm(m); t.export(f'{O}/{d}/{n}.stl'); assert t.is_watertight, n
    print(f'{d}/{n}', t.extents.round(1).tolist(), round(t.volume / 1000, 1), 'cm3')
for f in sorted(os.listdir(D)):
    n = f[5:-4]; t = trimesh.load(f'{D}/{f}'); t.merge_vertices(); m = tm2m(t)
    for g, c in ((False, 'droit'), (True, 'gauche')):
        ecrire(a_plat(m, g), 'bras_' + n, f'bras_{n}_{c}')
        pc = B.couleurs(n, m)
        if len(pc) > 1:                                                    # version 2 couleurs : même décalage pour les 2 pièces
            q = m.mirror([0, 1, 0]) if g else m; bb = q.rotate([0, -90, 0]).bounding_box(); T = [-(bb[0] + bb[3]) / 2, -(bb[1] + bb[4]) / 2, -bb[2]]
            for k, x in pc: ecrire((x.mirror([0, 1, 0]) if g else x).rotate([0, -90, 0]).translate(T), 'bras_' + n, f'2_couleurs_{n}_{c}_{k}')
for n, f in A.TOUS.items():
    for p, m in f():                                                       # pièces d'un accessoire : même repère, à glisser ensemble dans Bambu
        m = m.translate([0, 3.2, 0]).rotate([90, 0, 0]) if n in A.A_PLAT else m.translate([0, 0, A.LT])
        ecrire(m, 'accessoires', n if n == 'spatule' else f'{n}_{p}')
ecrire(K.arceau().translate([0, -K.YO + K.LB, -300]).rotate([90, 0, 0]).translate([0, 0, 2 * K.LB]), 'casque', 'casque_arceau')
ecrire(K.coque().translate([-106, -K.YO, -K.ZO]).rotate([0, 90, 0]), 'casque', 'casque_coque_x2')
for n, f in K.CHAP.items():
    for p, m in f(): ecrire(m.translate([0, 0, -20.3]) if p == 'pales' else m, 'chapeaux', f'{n}_{p}')
