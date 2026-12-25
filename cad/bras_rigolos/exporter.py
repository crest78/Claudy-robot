"""STL prêts à imprimer : python3 exporter.py <dossier des bras en repère local> <dossier de sortie>"""
from commun import *
import accessoires as A
D, O = sys.argv[1:3]
def ecrire(m, d, n):
    os.makedirs(f'{O}/{d}', exist_ok=True); t = m2tm(m); t.export(f'{O}/{d}/{n}.stl'); assert t.is_watertight, n
    print(f'{d}/{n}', t.extents.round(1).tolist(), round(t.volume / 1000, 1), 'cm3')
for f in sorted(os.listdir(D)):
    n = f[5:-4]; t = trimesh.load(f'{D}/{f}'); t.merge_vertices(); m = tm2m(t)
    ecrire(a_plat(m), 'bras_' + n, f'bras_{n}_droit'); ecrire(a_plat(m, True), 'bras_' + n, f'bras_{n}_gauche')
for n, f in A.TOUS.items():
    for p, m in f():                                                       # pièces d'un accessoire : même repère, à glisser ensemble dans Bambu
        m = m.translate([0, 3.2, 0]).rotate([90, 0, 0]) if n == 'spatule' else m.translate([0, 0, A.LT])
        ecrire(m, 'accessoires', n if n == 'spatule' else f'{n}_{p}')
