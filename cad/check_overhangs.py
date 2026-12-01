"""Vérifie chaque STL dans son orientation d'impression : surfaces orientées vers le bas à plus de 45°
(hors plateau). Petites zones = ponts de trous / arches, acceptables. Grandes zones = support nécessaire."""
import glob, os, numpy as np, trimesh
HERE = os.path.dirname(os.path.abspath(__file__))
for f in sorted(glob.glob(os.path.join(HERE, '..', 'stl', '*.stl'))):
    m = trimesh.load(f)
    n, c, a = m.face_normals, m.triangles_center, m.area_faces
    bad = (n[:, 2] < -0.72) & (c[:, 2] > 0.25)
    # regrouper par hauteur pour repérer les zones
    zs = np.round(c[bad, 2])
    groups = {}
    for z, ar in zip(zs, a[bad]): groups[z] = groups.get(z, 0) + ar
    big = sorted(((ar, z) for z, ar in groups.items() if ar > 15), reverse=True)[:6]
    nb = len(m.split(only_watertight=False))
    print(f"{os.path.basename(f):34s} morceaux={nb}  surplomb>45° : {a[bad].sum():7.1f} mm²   étanche={m.is_watertight}   zones>15mm² : {[(round(z), round(ar)) for ar, z in big]}")
