"""Vérifications : balayage du bras contre torse, tête et socle ; surplombs ; masse ; couple et tenue des aimants.
Usage : verif.py <dossier des STL en repère local>"""
from commun import *
from poulet import percage, PC, TILT
import accessoires as A
D = sys.argv[1] if len(sys.argv) > 1 else "."; REP = os.path.join(HERE, '..', '..')
def charge(p): m = trimesh.load(p); m.merge_vertices(); return m
def corps():
    s = trimesh.load(os.path.join(REP, 'cad/assemblage_claude.glb')); out = {}
    for n in s.graph.nodes_geometry:
        T, g = s.graph[n]
        if n.startswith(('tete_coque', 'tete_visage_B', 'oreille_d', 'oreille_droite_R', 'socle_G', 'cou')) and 'NOIR' not in n:
            m = s.geometry[g].copy().apply_transform(T); v = m.vertices; m.vertices = np.stack([v[:, 0], v[:, 2], v[:, 1]], 1); m.invert(); m.merge_vertices()
            out[n] = tm2m(m)
    out['torse'] = tm2m(charge(os.path.join(REP, 'stl/v1_18/torse_v1_18_IVOIRE.stl')))
    return out
def place_acc(m): return m.rotate([0, TILT, 0]).translate((PC + np.array([math.sin(math.radians(TILT)), 0, math.cos(math.radians(TILT))]) * HAUT).tolist())
HAUT = 16.8                                                                # dessus du poing, mesuré depuis le centre du trou
def avec_casque(C):
    import casque as K
    c = K.coque(); C['casque'] = K.arceau() + c + c.rotate([0, 0, 180]).translate([0, 2 * K.YO, 0]); return C
if __name__ == '__main__':                                                 # 2e argument : noms à vérifier, séparés par des virgules
    C = avec_casque(corps()); print({k: [round(x) for x in v.bounding_box()] for k, v in C.items()})
    noms = sorted(f[5:-4] for f in os.listdir(D) if f.startswith('bras_')); B = {n: tm2m(charge(f'{D}/bras_{n}.stl')) for n in noms}
    acc = {n: sum((p for _, p in f()), Manifold()) for n, f in A.TOUS.items()}
    p = B['poulet']
    for n, a in acc.items():
        a = place_acc(a); B['poulet+' + n] = p + a; print('  acc', n, 'recouvrement poing', round((p ^ a).volume(), 2), 'mm3')
    for n, m in B.items():
        if len(sys.argv) > 2 and n not in sys.argv[2].split(','): continue
        t = m2tm(m); seul = n
        mas = 1.24e-3 * (t.area * .84 + max(t.volume - t.area * .84, 0) * .10); cg = t.center_mass; r = math.hypot(cg[1], cg[2])
        L = m.translate([ARM0, 0, ZS]); hit = {}
        for a in range(-150, 31, 10):
            q = b18.rot(L, a)
            for k, c in C.items():
                v = (q ^ c).volume()
                if v > .5: hit.setdefault(k, []).append((a, round(v)))
        fn, ar = t.face_normals, t.area_faces; h = t.triangles_center[:, 0]
        sv = lambda ang: ar[(fn[:, 0] < -math.sin(math.radians(ang))) & (h > .3)].sum()
        print(f"{n:16s} {mas:4.0f} g  CG u={cg[0]:.1f} r={r:.0f} mm  couple={mas*9.81e-3*r:4.1f} N.mm  bascule={mas*9.81e-3*cg[0]:4.1f} N.mm  surplomb>45: {sv(45):5.0f} >60: {sv(60):5.0f} mm2  chocs {hit or 'aucun'}", flush=True)
