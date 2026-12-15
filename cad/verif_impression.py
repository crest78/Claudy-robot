"""Vérif d'imprimabilité SANS support d'un STL déjà orienté pour l'impression (z = vers le haut).
- surplombs : faces qui regardent vers le bas plus à plat que 45° (hors plateau), regroupées en zones ;
- îlots : morceau d'une tranche (pas 0,2) qui ne touche pas la tranche du dessous (commence dans le vide).
Usage : python3 verif_impression.py fichier.stl [...]   ou   from verif_impression import verif
"""
import sys, numpy as np, trimesh
from shapely.geometry import Polygon, MultiPolygon
from shapely.ops import unary_union

def surplombs(t, lim=float(__import__("os").environ.get("LIM", 43)), z_bed=0.3, min_zone=2.0):
    n = t.face_normals; z = t.triangles_center[:, 2] - t.bounds[0, 2]
    bad = (n[:, 2] < -np.cos(np.radians(lim))) & (z > z_bed)
    idx = np.nonzero(bad)[0]
    if not len(idx): return 0.0, []
    adj = t.face_adjacency; m = np.isin(adj[:, 0], idx) & np.isin(adj[:, 1], idx)
    import networkx as nx
    G = nx.Graph(); G.add_nodes_from(idx); G.add_edges_from(adj[m])
    zones = []
    for c in nx.connected_components(G):
        c = np.fromiter(c, int); a = t.area_faces[c].sum()
        if a < min_zone: continue
        p = t.triangles_center[c]
        zones.append(dict(aire=round(float(a), 1), z=round(float(p[:, 2].mean() - t.bounds[0, 2]), 1),
                          x=(round(float(p[:, 0].min()), 1), round(float(p[:, 0].max()), 1)),
                          y=(round(float(p[:, 1].min()), 1), round(float(p[:, 1].max()), 1))))
    zones.sort(key=lambda d: -d['aire'])
    return round(float(t.area_faces[idx].sum()), 1), zones

def _poly(sec):
    if sec is None: return None
    p2, _ = sec.to_2D(to_2D=np.eye(4))
    try: return unary_union([p.buffer(0) for p in p2.polygons_full])
    except Exception: return None

def ilots(t, pas=0.2, tol=0.3):
    z0, z1 = t.bounds[:, 2]; out = []; prev = None
    for z in np.arange(z0 + pas / 2, z1, pas):
        cur = _poly(t.section(plane_origin=[0, 0, z], plane_normal=[0, 0, 1]))
        if cur is not None and prev is not None and not cur.is_empty:
            grow = prev.buffer(tol)
            for g in (cur.geoms if isinstance(cur, MultiPolygon) else [cur]):
                if g.area > 0.5 and not g.intersects(grow):
                    c = g.centroid; out.append(dict(z=round(float(z - z0), 2), aire=round(g.area, 1), x=round(c.x, 1), y=round(c.y, 1)))
        prev = cur if cur is not None else prev
    return out

def verif(t, nom='', ilot=True):
    a, zones = surplombs(t)
    il = ilots(t) if ilot else []
    print(f'{nom:34s} étanche={t.is_watertight} surplomb>47° {a:7.1f} mm² en {len(zones)} zones ; îlots {len(il)}')
    for zn in zones[:8]: print('    surplomb', zn)
    for i in il[:8]: print('    ÎLOT', i)
    return a, zones, il

if __name__ == '__main__':
    for f in sys.argv[1:]:
        verif(trimesh.load(f), f.split('/')[-1])
