"""Notice de montage de la tête (v1.11) : une scène GLB par étape (pièces actives en couleur, contexte en gris transparent,
flèches rouges). Lancer après gen_claude.py : python3 notice/scenes_tete.py → notice/glb/etape_*.glb + notice/etapes.json"""
import os, io, json, math, runpy, contextlib
import numpy as np, trimesh
HERE = os.path.dirname(os.path.abspath(__file__)); CAD = os.path.dirname(HERE); os.chdir(CAD)
with contextlib.redirect_stdout(io.StringIO()):
    g = runpy.run_path('gen_claude.py')
P, to_tm, U, box, cyly, cylx, cylz = g['parts'], g['to_tm'], g['U'], g['box'], g['cyly'], g['cylx'], g['cylz']
h2g, MG, YP, ZP, HEAD_Z = g['head_to_global'], g['MG'], g['YP'], g['ZP'], g['HEAD_Z']
OUT = os.path.join(HERE, 'glb'); os.makedirs(OUT, exist_ok=True)
C = dict(blanc=(0.95, 0.94, 0.91), gris=(0.56, 0.58, 0.61), noir=(0.13, 0.13, 0.14), rouge=(0.80, 0.20, 0.18),
         servo=(0.20, 0.35, 0.80), ecran=(0.08, 0.10, 0.14), carte=(0.10, 0.45, 0.25), laiton=(0.80, 0.65, 0.25),
         fleche=(0.90, 0.10, 0.10), fil_r=(0.85, 0.10, 0.10), fil_n=(0.05, 0.05, 0.05), ctx=(0.70, 0.72, 0.75))
def mesh(m, col, alpha=1.0, move=(0, 0, 0)):
    t = to_tm(m.translate(list(move))) if not isinstance(m, trimesh.Trimesh) else m.copy()
    mat = trimesh.visual.material.PBRMaterial(baseColorFactor=[*C[col], alpha], metallicFactor=0.0, roughnessFactor=0.75,
                                              alphaMode='BLEND' if alpha < 1 else 'OPAQUE', doubleSided=True)
    t.visual = trimesh.visual.TextureVisuals(material=mat); return t
def arrow(p0, p1, r=1.6):
    p0, p1 = np.array(p0, float), np.array(p1, float); d = p1 - p0; L = np.linalg.norm(d); u = d / L
    shaft = trimesh.creation.cylinder(radius=r, height=L - 4 * r, sections=24); shaft.apply_translation([0, 0, (L - 4 * r) / 2])
    head = trimesh.creation.cone(radius=2.6 * r, height=4 * r, sections=24); head.apply_translation([0, 0, L - 4 * r])
    a = trimesh.util.concatenate([shaft, head])
    a.apply_transform(trimesh.geometry.align_vectors([0, 0, 1], u)); a.apply_translation(p0); return a
def G(x, y, z):   # repère tête → global
    return [x, YP - y, HEAD_Z + z]
# ---- enveloppes des composants (repère tête → global)
s1_loc = g['servo_env'](0, 0, 0, 0).rotate([0, -90, 0]).rotate([90, 0, 0]).translate([g['S1_HOUSE'] - (MG['E'] - MG['C']), YP, ZP])
horn_loc = U(cylx(4.0, 3.2, 6.8, YP, ZP), box(3.4, 6.6, YP - 2.6, YP + 2.6, ZP - 16, ZP))
S1, HORN = h2g(s1_loc), h2g(horn_loc)
M2 = h2g(cylx(1.0, g['S1_TABTOP'] + 2.5, g['S1_TABTOP'] + 9, YP, ZP + MG['B'] - MG['SHAFT'] + 2.4) + cylx(2.0, g['S1_TABTOP'] + 2.5, g['S1_TABTOP'] + 4, YP, ZP + MG['B'] - MG['SHAFT'] + 2.4))
LOCK = h2g(cyly(1.5, 24, 64.5, g['LOCK_X'], g['LOCK_Z']) + cyly(2.8, 64.5, 67.5, g['LOCK_X'], g['LOCK_Z']))
EX, EZ, MZ = g['EYE_X'], g['EYE_Z'], g['MOUTH_Z']
GY, AY = g['EYE_GLASS_Y'], g['EYE_ARM_Y']
def eye_model(sx):   # vitre + module + 4 entretoises (v1.12, œil vissé)
    m = cyly(23.0, GY, GY + 1.2, sx * EX, EZ) + cyly(21.75, GY + 1.2, AY - 4, sx * EX, EZ)
    for dx, dz in g['EYE_HOLES']: m += cyly(1.9, AY - 4, AY, sx * EX + dx, EZ + dz)
    return h2g(m)
EYES = [eye_model(sx) for sx in (-1, 1)]
SCREWS = [h2g(cyly(0.95, AY - 2.5, AY + 2.5, sx * EX + dx, EZ + dz) + cyly(1.9, AY + 2.5, AY + 4, sx * EX + dx, EZ + dz)) for sx in (-1, 1) for dx, dz in g['EYE_HOLES']]
MO = g['MOUTH']; pw, ph = g['MOUTH_PCB'][0] / 2, g['MOUTH_PCB'][1] / 2
MG_, MAY = g['MOUTH_GLASS_Y'], g['MOUTH_ARM_Y']
MOUTH = h2g(U(g['slab_xz'](g['rr'](MO['w'], MO['h'], 1.0), MG_, MG_ + MO['t'], MZ), box(-pw, pw, MG_ + MO['t'], g['MOUTH_BACK'], MZ - ph, MZ + ph),
              *[cyly(1.75, g['MOUTH_BACK'], MAY, x, MZ + z) for x, z in g['MOUTH_POSTS']]))   # v1.12b : bouche vissée
SCREWS += [h2g(cyly(0.95, MAY - 2.5, MAY + 2.5, x, MZ + z) + cyly(1.9, MAY + 2.5, MAY + 4, x, MZ + z)) for x, z in g['MOUTH_POSTS']]
def wires(x, z, y0, n=2):
    return [h2g(cyly(0.6, y0, y0 + 30, x + dx, z)) for dx in (-1.2, 1.2)]
W_EYES = [w for sx in (-1, 1) for w in wires(sx * EX, EZ - 18, AY - 4)]
W_MOUTH = wires(-pw + 3, MZ - 12, g['MOUTH_BACK'])
DK = h2g(box(g['DK_X'] - 12.75, g['DK_X'] + 12.75, 24.5, 93.5, g['DK_Z'], g['DK_Z'] + 1.6) + box(g['DK_X'] - 11, g['DK_X'] + 11, 30, 90, g['DK_Z'] + 1.6, g['DK_Z'] + 4))
coque, visage, cou, torse = P['tete_coque_BLANC'][0], P['tete_visage_BLANC'][0], P['cou_GRIS'][0], P['torse_BLANC'][0]
noir, lun, dos = P['tete_visage_NOIR'][0], P['tete_lunettes_GRIS'][0], P['tete_dos_BLANC'][0]
torse_haut = torse ^ box(-100, 100, -100, 100, HEAD_Z - 40, 400)
BACK = [0, -1, 0]; UP = [0, 0, 1]
def mv(v, k): return [a * k for a in v]
STEPS = []
def step(name, items, cam, target, title, text):
    sc = trimesh.Scene()
    for i, it in enumerate(items): sc.add_geometry(it, node_name=f'{name}_{i}')
    sc.export(os.path.join(OUT, f'{name}.glb')); STEPS.append(dict(name=name, cam=cam, target=target, title=title, text=text))
cx, cy, cz = 0, YP - 50, HEAD_Z + 66                                             # centre de la tête (global)
D_S1 = 45
step('etape_1', [mesh(S1, 'servo'), mesh(HORN, 'gris')],
     [cx + 70, cy - 40 + 0, HEAD_Z + 60], [8, YP - 52, HEAD_Z + 26], '1. Prépare le servo de tête',
     ["Mets le servo S1 au centre (90°) avec ton testeur ou le programme.", "Visse le palonnier simple, bras vers le bas, avec la petite vis du servo."])
step('etape_2', [mesh(coque, 'ctx', 0.25), mesh(S1, 'servo', move=mv(BACK, D_S1)), mesh(HORN, 'blanc', move=mv(BACK, D_S1)),
                 mesh(arrow(G(22, 52 + D_S1 - 6, 30), G(22, 60, 30)), 'fleche')],
     [cx + 160, cy - 150, HEAD_Z + 120], [10, YP - 60, HEAD_Z + 30], '2. Glisse le servo dans la coque',
     ["Coque posée sur la table, avant en bas, arrière ouvert vers toi.", "Glisse S1 par l'arrière : la patte du bas passe sous la griffe jusqu'à la butée.",
      "Une seule vis M2 dans la patte du haut (tournevis le long de la tête)."])
step('etape_3', [mesh(torse_haut, 'ctx', 0.35), mesh(cou, 'gris'), mesh(coque, 'blanc', 0.55, move=[0, 0, 45]), mesh(S1, 'servo', move=[0, 0, 45]),
                 mesh(HORN, 'blanc', move=[0, 0, 45]), mesh(arrow([30, YP + 30, HEAD_Z + 175], [30, YP + 30, HEAD_Z + 140]), 'fleche')],
     [cx + 210, cy + 170, HEAD_Z + 140], [0, YP - 30, HEAD_Z + 50], '3. Pose la tête sur le cou',
     ["Cou droit, tête bien horizontale : descends-la d'aplomb.", "Le palonnier tombe dans la fente du poteau, l'axe gauche entre dans le palier en U.", "Rien à visser ici."])
step('etape_4', [mesh(torse_haut, 'ctx', 0.35), mesh(cou, 'gris'), mesh(coque, 'blanc', 0.45), mesh(S1, 'servo'), mesh(HORN, 'blanc'),
                 mesh(LOCK, 'laiton', move=mv(BACK, 30)), mesh(arrow(G(g['LOCK_X'], 112, g['LOCK_Z']), G(g['LOCK_X'], 100, g['LOCK_Z'])), 'fleche')],
     [cx - 150, cy - 170, HEAD_Z + 70], [-10, YP - 50, HEAD_Z + 20], '4. Verrouille la tête',
     ["Par l'arrière ouvert : une vis M3×40 dans le trou sous l'axe gauche.", "Serre sans forcer : elle ferme le palier, la tête ne peut plus se soulever."])
D_E = 40
FRONT = [0, 1, 0]
items = [mesh(visage, 'blanc', 0.45), mesh(lun, 'gris', 0.6)] + [mesh(e, 'ecran', move=mv(FRONT, D_E)) for e in EYES] + [mesh(MOUTH, 'ecran', move=mv(FRONT, D_E))]
items += [mesh(sc, 'laiton', move=mv(BACK, 14)) for sc in SCREWS]
items += [mesh(w, 'fil_r' if i % 2 else 'fil_n', move=mv(FRONT, D_E)) for i, w in enumerate(W_EYES)]
items += [mesh(w, 'fil_r' if i % 2 else 'fil_n', move=mv(FRONT, D_E)) for i, w in enumerate(W_MOUTH)]
items += [mesh(arrow(G(sx * EX, -45, EZ + 30), G(sx * EX, -8, EZ + 30)), 'fleche') for sx in (-1, 1)] + [mesh(arrow(G(0, -45, MZ + 22), G(0, -8, MZ + 22)), 'fleche')]
step('etape_5', items, [cx + 140, cy + 230, HEAD_Z + 130], [0, YP + 10, HEAD_Z + 60], '5. Écrans dans le visage (pièce à part)',
     ["Bouche : soude d'abord 2 fils (rouge 5 V, noir masse) sur ses broches VBUS et GND. Yeux : fil étamé enfiché dans les trous VBUS et GND du connecteur du dos, une goutte de colle (jamais BAT).",
      "Yeux : par l'AVANT, USB-C en bas. Bouche : par l'AVANT aussi, USB-C à droite vu de face. Pousse jusqu'à ce que les entretoises laiton touchent les bras.",
      "Retourne le visage : 4 vis M2×5 par écran, par l'arrière, en croix, sans forcer (12 vis en tout)."])
step('etape_6', [mesh(coque, 'blanc', 0.35), mesh(S1, 'servo'), mesh(HORN, 'blanc'), mesh(DK, 'carte', move=mv(BACK, 45)),
                 mesh(arrow(G(g['DK_X'], 150, g['DK_Z'] + 8), G(g['DK_X'], 100, g['DK_Z'] + 8)), 'fleche')],
     [cx - 170, cy - 170, HEAD_Z + 120], [-30, YP - 60, HEAD_Z + 20], '6. Le cerveau',
     ["Glisse la carte ESP32 par l'arrière dans ses 2 rails, broches vers le haut.", "Relie les fils 5 V et masse au domino, le signal du servo S1 au cerveau (voir le plan de câblage)."])
items = [mesh(coque, 'blanc'), mesh(visage, 'blanc', move=[0, 40, 0]), mesh(noir, 'noir', move=[0, 40, 0]), mesh(lun, 'gris', move=[0, 40, 0])]
items += [mesh(arrow([sx * 50, YP + 80, HEAD_Z + 66], [sx * 50, YP + 45, HEAD_Z + 66]), 'fleche') for sx in (-1, 1)]
step('etape_7', items, [cx + 200, cy + 260, HEAD_Z + 120], [0, YP - 10, HEAD_Z + 60], '7. Clipse le visage sur la tête',
     ["Passe les fils des écrans vers l'arrière, puis pousse le visage tout droit : 6 clips claquent.",
      "Pour le retirer : un tournevis plat dans l'encoche du haut ou du bas, et tire."])
items = [mesh(coque, 'blanc'), mesh(visage, 'blanc'), mesh(noir, 'noir'), mesh(lun, 'gris'), mesh(dos, 'blanc', move=mv(BACK, 40)),
         mesh(arrow(G(0, 175, 66), G(0, 135, 66)), 'fleche')]
step('etape_8', items, [cx + 170, cy - 230, HEAD_Z + 140], [0, YP - 60, HEAD_Z + 60], '8. Ferme le dos',
     ["Le dos (avec le haut-parleur et l'ampli) se pose sur ses 4 aimants.", "Les USB-C du cerveau restent accessibles par la fenêtre du dos."])
K = dict(etape_1=1.25, etape_2=2.1, etape_3=2.2, etape_4=2.0, etape_5=1.45, etape_6=2.0, etape_7=1.5, etape_8=1.6)   # recul de la caméra
for st in STEPS: st['cam'] = [t + (c - t) * K[st['name']] for c, t in zip(st['cam'], st['target'])]
json.dump(STEPS, open(os.path.join(HERE, 'etapes.json'), 'w'), ensure_ascii=False, indent=1)
print('scènes :', len(STEPS))
