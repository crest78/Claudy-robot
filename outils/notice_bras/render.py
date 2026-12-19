# Notice de montage des bras v1.18 : python3 dump.py plug|servo|disc|arm|hand (pièces de cad/v1_18_bras.py en STL dans /tmp/notice), puis python3 render.py 1 1b 2h 3 4 4g 5 6 7 (pyvista, libosmesa6), puis python3 compose.py
import sys, math, numpy as np, pyvista as pv
D = '/tmp/notice/'
ZS = 112.0
IVOIRE, GRIS, GRIS2, BLEU, ROUGE, ORANGE, VERT = '#e9e2cf', '#8a8f96', '#6b7078', '#2f6fd6', '#b3262e', '#ff8a00', '#1fa83a'

torso_full = pv.read('/home/user/claudy-robot/stl/v1_18/torse_v1_18_IVOIRE.stl')
L = {n: pv.read(D + n + '.stl') for n in ['plug', 'servo', 'disc', 'arm', 'hand']}
_cab = pv.Spline(np.array([[36.6, 0, 93], [36.6, 0, 85], [37, 0, 76], [40, 0, 64]]), 30).tube(radius=1.6)
L['servo'] = L['servo'].merge(_cab).extract_surface()

def rot(m, a, dx=0.0):
    m = m.copy()
    if a: m = m.rotate_vector((1, 0, 0), a, point=(0, 0, ZS))
    if dx: m = m.translate((dx, 0, 0))
    return m

def plug_colored(m):
    """Repère les ergots (orange) et la bosse de la languette (vert) sur le bouchon."""
    c = m.cell_centers().points
    r = np.hypot(c[:, 1], c[:, 2] - ZS)
    lab = np.zeros(len(c))
    lab[(c[:, 0] < 53.8) & (r > 24.6)] = 1                         # ergots
    ta = math.radians(30); by, bz = 26 * math.cos(ta), ZS + 26 * math.sin(ta)
    d = np.sqrt((c[:, 0] - 59) ** 2 + (c[:, 1] - by) ** 2 + (c[:, 2] - bz) ** 2)
    lab[d < 1.2] = 2
    m = m.copy(); m.cell_data['lab'] = lab
    return m

def arc(radius, a0, a1, x, n=60, z0=ZS, y0=0.0):
    t = np.radians(np.linspace(a0, a1, n))
    return np.c_[np.full(n, x), y0 + radius * np.cos(t), z0 + radius * np.sin(t)]

def add_arrow_arc(p, radius, a0, a1, x, color=VERT, w=2.2):
    pts = arc(radius, a0, a1, x)
    p.add_mesh(pv.Spline(pts, 80).tube(radius=w), color=color)
    d = pts[-1] - pts[-3]; d /= np.linalg.norm(d)
    p.add_mesh(pv.Cone(center=pts[-1] + d * 3, direction=d, height=9, radius=w * 2.6, resolution=30), color=color)

def add_arrow(p, start, end, color=VERT, w=2.0):
    s, e = np.array(start, float), np.array(end, float); d = e - s; L_ = np.linalg.norm(d); d /= L_
    p.add_mesh(pv.Cylinder(center=s + d * (L_ - 8) / 2, direction=d, radius=w, height=L_ - 8), color=color)
    p.add_mesh(pv.Cone(center=e - d * 4, direction=d, height=9, radius=w * 2.6, resolution=30), color=color)

def plotter():
    p = pv.Plotter(off_screen=True, window_size=(1200, 900))
    p.set_background('white'); p.enable_anti_aliasing('ssaa')
    p.add_light(pv.Light(position=(300, 200, 400), intensity=0.35, light_type='scene light'))
    return p

def add_torso(p, t=None):
    p.add_mesh(torso_full if t is None else t, color=IVOIRE, smooth_shading=True, split_sharp_edges=True, specular=0.15)

def lab(p, pts, txt, color='black', size=26):
    p.add_point_labels(np.array(pts, float).reshape(-1, 3), txt if isinstance(txt, list) else [txt], font_size=size,
                       text_color=color, shape_color='white', shape_opacity=0.85, point_size=0, show_points=False,
                       always_visible=True, margin=6, bold=True)

def sides(p, sx):
    lab(p, [(sx * 70, 48, ZS - 70)], 'AVANT (ventre)', color='#1a5fd0', size=24)
    lab(p, [(sx * 70, -48, ZS - 70)], 'DOS', color='#1a5fd0', size=24)

def put_plug(p, m, servo=None, opacity=1.0):
    p.add_mesh(plug_colored(m), scalars='lab', cmap=[GRIS, ORANGE, VERT], clim=[0, 2], show_scalar_bar=False, smooth_shading=False, opacity=opacity)
    if servo is not None: p.add_mesh(servo, color=BLEU)

def cam_side(p, sx=1, zoom=1.0, el=12, az=18, focus=(60, 0, ZS), dist=330):
    """Vue de l'extérieur de l'épaule (sx=+1 : épaule droite de Claudy, vue depuis +x)."""
    f = np.array(focus, float); f[0] *= sx
    a, e = math.radians(az), math.radians(el)
    pos = f + dist * np.array([sx * math.cos(e) * math.cos(a), math.cos(e) * math.sin(a), math.sin(e)])
    p.camera_position = [tuple(pos), tuple(f), (0, 0, 1)]
    p.camera.zoom(zoom)

def save(p, name):
    p.screenshot(D + name + '.png'); p.close(); print(name)


def tr(m, sx):
    return m if sx > 0 else m.reflect((1, 0, 0), point=(0, 0, 0))

def img1():
    p = plotter()
    put_plug(p, L['plug'], L['servo'])
    for z in (ZS - 16.9 - 4.85 + 2.4, ZS + 5.9 + 4.85 - 2.4):
        p.add_mesh(pv.Cylinder(center=(51, 0, z), direction=(1, 0, 0), radius=1.5, height=8), color='#222222')
    lab(p, [(48, 0, ZS + 13)], '2 vis d\'origine (côté tube)')
    lab(p, [(40, 0, 66)], 'câble en BAS')
    lab(p, [(52, 24, ZS + 20)], 'ergot', color='#c25e00')
    lab(p, [(61, 22, ZS + 13)], 'languette', color='#138a2c')
    lab(p, [(66, 0, ZS)], 'l\'axe sort par la collerette', color='#1a5fd0')
    p.camera_position = [(-170, -120, 200), (52, 0, ZS - 8), (0, 0, 1)]
    p.camera.zoom(1.35)
    save(p, 'e1_servo_bouchon')

def img1b():
    """Bouchon + servo vus de l'extérieur (côté collerette)."""
    p = plotter()
    put_plug(p, L['plug'], L['servo'])
    lab(p, [(64, 0, ZS + 3)], 'axe du servo', color='#1a5fd0')
    lab(p, [(61, 22, ZS + 15)], 'languette', color='#138a2c')
    lab(p, [(40, 0, 66)], 'câble en BAS')
    p.camera_position = [(260, 120, 160), (55, 0, ZS - 8), (0, 0, 1)]
    p.camera.zoom(1.5)
    save(p, 'e1b_bouchon_dehors')

def img2(sx=1):
    p = plotter(); add_torso(p); sides(p, sx)
    m, s = tr(rot(L['plug'], -40, 55), sx), tr(rot(L['servo'], -40, 55), sx)
    put_plug(p, m, s)
    add_arrow(p, (sx * 150, 0, ZS + 40), (sx * 122, 0, ZS + 40))
    lab(p, [(sx * 136, 0, ZS + 50)], 'enfoncer droit', color='#138a2c')
    lab(p, [(sx * 66, 0, ZS + 32)], 'encoche du haut', color='#c25e00')
    lab(p, [(sx * 85, -30, ZS - 52)], 'câble vers le bas-DOS', size=22)
    cam_side(p, sx, zoom=1.15, az=40, el=14, focus=(80, 0, ZS - 10))
    save(p, 'e2_presenter' + ('' if sx > 0 else '_gauche'))

def img2h(sx=1):
    p = plotter(); add_torso(p); sides(p, sx)
    for a, t in ((90, '1 encoche du haut'), (210, '2'), (330, '3')):
        aa = math.radians(a)
        lab(p, [(sx * 64, 30 * math.cos(aa), ZS + 30 * math.sin(aa))], t, color='#c25e00', size=24)
    cam_side(p, sx, zoom=1.35, az=8, el=8, focus=(60, 0, ZS - 12))
    save(p, 'e2_trou' + ('' if sx > 0 else '_gauche'))

def img3(sx=1):
    p = plotter(); add_torso(p); sides(p, sx)
    lab(p, [(sx * 64, 0, ZS + 33)], 'ergot du haut dans l\'encoche du haut', color='#c25e00', size=22)
    lab(p, [(sx * 64, -34, ZS - 30)], 'câble bas-DOS', size=22)
    put_plug(p, tr(rot(L['plug'], -40), sx), tr(rot(L['servo'], -40), sx))
    lab(p, [(sx * 70, 10, ZS - 50)], 'enfoncé à fond, collerette à plat', size=22)
    cam_side(p, sx, zoom=1.35, az=15, el=8, focus=(60, 0, ZS - 12))
    save(p, 'e3_enfonce' + ('' if sx > 0 else '_gauche'))

def img4(sx=1):
    p = plotter(); add_torso(p); sides(p, sx)
    put_plug(p, tr(L['plug'], sx), tr(L['servo'], sx))
    pts = arc(40, 225, 285, sx * 76)
    p.add_mesh(pv.Spline(pts, 80).tube(radius=2.2), color=VERT)
    d = pts[-1] - pts[-3]; d /= np.linalg.norm(d)
    p.add_mesh(pv.Cone(center=pts[-1] + d * 3, direction=d, height=9, radius=6, resolution=30), color=VERT)
    lab(p, [(sx * 76, 0, ZS - 52)], 'tourner 40° : le bas va vers le VENTRE', color='#138a2c', size=22)
    lab(p, [(sx * 64, 0, ZS + 30)], '« clac »', color='#138a2c')
    cam_side(p, sx, zoom=1.35, az=15, el=8, focus=(60, 0, ZS - 12))
    save(p, 'e4_tourner' + ('' if sx > 0 else '_gauche'))

def img5():
    p = plotter()
    t = torso_full.clip('x', origin=(44, 0, 0), invert=False)
    t = t.clip('z', origin=(0, 0, ZS - 45), invert=False).clip('z', origin=(0, 0, ZS + 45), invert=True)
    t = t.clip('y', origin=(0, -45, 0), invert=False).clip('y', origin=(0, 45, 0), invert=True)
    add_torso(p, t)
    put_plug(p, L['plug'], L['servo'])
    lab(p, [(50, 25 * math.cos(math.radians(250)), ZS + 25 * math.sin(math.radians(250)))], 'ergot derrière l\'anneau', color='#c25e00', size=22)
    lab(p, [(50, 26, ZS + 6)], 'ergot', color='#c25e00', size=22)
    lab(p, [(48, 0, ZS + 30)], 'ergot', color='#c25e00', size=22)
    p.camera_position = [(-170, -40, ZS + 40), (55, 0, ZS), (0, 0, 1)]
    p.camera.zoom(1.9)
    save(p, 'e5_interieur')

def horn(p, dx):
    hx = 61.6 + dx
    p.add_mesh(pv.Cylinder(center=(hx - 0.5, 0, ZS), direction=(1, 0, 0), radius=3.5, height=3.4), color='white')
    p.add_mesh(pv.Box((hx - 2.0, hx - 0.6, -2.6, 2.6, ZS - 16.4, ZS)), color='white')

def img6():
    p = plotter(); add_torso(p); sides(p, 1)
    put_plug(p, L['plug'], L['servo'])
    horn(p, 30)
    p.add_mesh(rot(L['disc'], 240, 30), color=GRIS2)
    lab(p, [(93, 0, ZS - 20)], 'palonnier vers le BAS', color='#1a5fd0', size=22)
    add_arrow(p, (130, 0, ZS + 30), (100, 0, ZS + 30))
    cam_side(p, 1, zoom=1.25, az=35, el=10, focus=(75, 0, ZS - 12))
    save(p, 'e6_disque')

def img7():
    p = plotter(); add_torso(p); sides(p, 1)
    put_plug(p, L['plug'], L['servo'])
    p.add_mesh(rot(L['disc'], 240), color=GRIS2)
    p.add_mesh(rot(L['arm'], 0, 30), color=IVOIRE, smooth_shading=True)
    p.add_mesh(rot(L['hand'], 0, 30), color=ROUGE, smooth_shading=True)
    lab(p, [(100, 0, 50)], 'main en BAS', color=ROUGE, size=22)
    cam_side(p, 1, zoom=1.1, az=8, el=12, focus=(75, 0, ZS - 25))
    save(p, 'e7_bras')

for k in sys.argv[1:]:
    {'1': img1, '1b': img1b, '2': img2, '2h': img2h, '2g': lambda: img2(-1), '3': img3, '4': img4, '4g': lambda: img4(-1), '5': img5, '6': img6, '7': img7}[k]()
