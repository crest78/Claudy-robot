"""3MF Bambu Studio (X1C + AMS) : un fichier par plateau, pièces orientées et placées, filament attribué,
réglages de qualité intégrés par objet. Même format que les 3MF du projet A-01.
AMS : 1 = GRIS, 2 = NOIR, 3 = ROUGE, 4 = BLANC.     Lancer : python3 make_3mf.py → 3mf/*.3mf"""
import os, io, math, zipfile, contextlib, runpy
import numpy as np, trimesh
HERE = os.path.dirname(os.path.abspath(__file__)); os.chdir(HERE)
OUT = os.path.join(HERE, '..', '3mf'); os.makedirs(OUT, exist_ok=True)
SLOT = {'GRIS': 1, 'NOIR': 2, 'ROUGE': 3, 'BLANC': 4}
BED, GAP = 256.0, 8.0
BBS_VER = '02.03.00.70'   # version Bambu Studio 2.x annoncée dans le 3MF

with contextlib.redirect_stdout(io.StringIO()):
    g = runpy.run_path('gen_claude.py')
to_tm, print_orient, P = g['to_tm'], g['print_orient'], g['parts']

def slot_of(name): return [s for k, s in SLOT.items() if k in name][0]
def load(name):
    return trimesh.load(os.path.join('..', 'stl', name + '.stl') if not name.startswith('test') else os.path.join('..', 'stl', 'tests', name + '.stl'), process=True)

def head_group():
    """Coque + visage + lunettes, avec leurs positions relatives (une seule transformation pour les 3)."""
    R = trimesh.transformations.rotation_matrix(math.radians(-90), [1, 0, 0])
    ms = []
    for n in ('tete_coque_BLANC', 'tete_visage_NOIR', 'tete_lunettes_GRIS'):
        t = to_tm(P[n][0]); t.apply_transform(R); ms.append((n, t))
    lo = ms[0][1].bounds[0]; hi = ms[0][1].bounds[1]
    off = [-(lo[0] + hi[0]) / 2, -(lo[1] + hi[1]) / 2, -min(t.bounds[0, 2] for _, t in ms)]
    for _, t in ms: t.apply_translation(off)
    return ms

def quality(lh, infill='15%', walls=3, brim='auto_brim'):
    return {'layer_height': lh, 'wall_loops': str(walls), 'sparse_infill_density': infill, 'sparse_infill_pattern': 'gyroid',
            'seam_position': 'back', 'outer_wall_speed': '60', 'enable_support': '0', 'brim_type': brim}

def pack(objs):
    """Rangement en lignes sur le plateau 256×256 (objets triés du plus grand au plus petit)."""
    objs = sorted(objs, key=lambda o: -(o['size'][0] * o['size'][1]))
    x = y = GAP; row_h = 0; place = []
    for o in objs:
        w, d = o['size'][0], o['size'][1]
        if x + w > BED - GAP + 0.01: x, y, row_h = GAP, y + row_h + GAP, 0
        place.append((o, x + w / 2, y + d / 2)); x += w + GAP; row_h = max(row_h, d)
    used_w = max(px + o['size'][0] / 2 for o, px, py in place) + GAP
    used_d = max(py + o['size'][1] / 2 for o, px, py in place) + GAP
    if used_d > BED + 0.01: raise SystemExit('trop de pièces pour un plateau')
    dx, dy = (BED - used_w) / 2, (BED - used_d) / 2                           # centrer le lot
    return [(o, px + dx, py + dy) for o, px, py in place]

def build(fn, title, objects):
    """objects : liste de dict(name, parts=[(nom, trimesh centré xy, z0=0)], settings)"""
    for o in objects:
        allv = np.vstack([t.vertices for _, t in o['parts']]); o['size'] = allv.max(0) - allv.min(0)
        o['ctr'] = (allv.max(0) + allv.min(0)) / 2
    placed = pack(objects)
    res, build_items, cfg_objs, oid = [], [], [], 1
    for o, px, py in placed:
        comp_ids, part_cfg = [], []
        for pname, t in o['parts']:
            v = t.vertices + np.array([px - o['ctr'][0], py - o['ctr'][1], 0.0])
            vs = ''.join(f'<vertex x="{a:.6f}" y="{b:.6f}" z="{c:.6f}"/>' for a, b, c in v)
            ts = ''.join(f'<triangle v1="{a}" v2="{b}" v3="{c}"/>' for a, b, c in t.faces)
            res.append(f'<object id="{oid}" type="model"><mesh><vertices>{vs}</vertices><triangles>{ts}</triangles></mesh></object>')
            comp_ids.append(oid)
            part_cfg.append(f'<part id="{oid}" subtype="normal_part"><metadata key="name" value="{pname}"/><metadata key="extruder" value="{slot_of(pname)}"/></part>')
            oid += 1
        res.append(f'<object id="{oid}" type="model"><components>{"".join(f"<component objectid={chr(34)}{c}{chr(34)}/>" for c in comp_ids)}</components></object>')
        build_items.append(f'<item objectid="{oid}" printable="1"/>')
        sets = ''.join(f'<metadata key="{k}" value="{v}"/>' for k, v in o['settings'].items())
        cfg_objs.append(f'<object id="{oid}"><metadata key="name" value="{o["name"]}"/><metadata key="extruder" value="{slot_of(o["parts"][0][0])}"/>{sets}{"".join(part_cfg)}</object>')
        oid += 1
    model = ('<?xml version="1.0" encoding="UTF-8"?>\n<model unit="millimeter" xml:lang="en-US" xmlns="http://schemas.microsoft.com/3dmanufacturing/core/2015/02" xmlns:BambuStudio="http://schemas.bambulab.com/package/2021">'
             f'<metadata name="Application">BambuStudio-{BBS_VER}</metadata><metadata name="BambuStudio:3mfVersion">1</metadata><metadata name="Title">{title}</metadata><resources>' + ''.join(res) +
             '</resources><build>' + ''.join(build_items) + '</build></model>')
    cfg = '<?xml version="1.0" encoding="UTF-8"?>\n<config>' + ''.join(cfg_objs) + '</config>'
    ct = ('<?xml version="1.0" encoding="UTF-8"?>\n<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">'
          '<Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>'
          '<Default Extension="model" ContentType="application/vnd.ms-package.3dmanufacturing-3dmodel+xml"/>'
          '<Default Extension="config" ContentType="text/xml"/></Types>')
    rels = ('<?xml version="1.0" encoding="UTF-8"?>\n<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">'
            '<Relationship Target="/3D/3dmodel.model" Id="rel0" Type="http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel"/></Relationships>')
    with zipfile.ZipFile(os.path.join(OUT, fn), 'w', zipfile.ZIP_DEFLATED) as z:
        z.writestr('[Content_Types].xml', ct); z.writestr('_rels/.rels', rels)
        z.writestr('3D/3dmodel.model', model); z.writestr('Metadata/model_settings.config', cfg)
        z.writestr('Metadata/slice_info.config', '<?xml version="1.0" encoding="UTF-8"?>\n<config><header>'
                   f'<header_item key="X-BBL-Client-Type" value="slicer"/><header_item key="X-BBL-Client-Version" value="{BBS_VER}"/></header></config>')
    print(f'{fn:34s}', len(objects), 'objets', ' | '.join(f'{o["name"]} @({px:.0f},{py:.0f})' for o, px, py in placed))

def single(name, settings, label=None):
    t = load(name); c = (t.bounds[0] + t.bounds[1]) / 2; t.apply_translation([-c[0], -c[1], -t.bounds[0, 2]])
    return dict(name=label or name, parts=[(name, t)], settings=settings)

Q12, Q16 = quality('0.12'), quality('0.16')
build('Claude_01_tests.3mf', 'Claude - pieces de test', [
    single('test3_aimants_inserts_GRIS', Q16), single('test1_epaule_BLANC', Q16), single('test2_oeil_bouche_BLANC', Q16),
    single('cou_GRIS', quality('0.16', infill='25%'))])
build('Claude_02_rouge.3mf', 'Claude - pieces rouges', [
    single('oreille_droite_ROUGE', Q12), single('oreille_gauche_ROUGE', Q12), single('main_droite_ROUGE', Q12),
    single('main_gauche_ROUGE', Q12), single('rivets_x2_ROUGE', Q12)])
hg = head_group()
build('Claude_03_tete_3couleurs.3mf', 'Claude - tete 3 couleurs', [dict(name='tete (coque + visage + lunettes)', parts=hg, settings=Q12)])
build('Claude_04_dos_et_bras.3mf', 'Claude - dos de tete et bras', [
    single('tete_dos_BLANC', Q12), single('bras_droit_BLANC', quality('0.12', infill='25%')), single('bras_gauche_BLANC', quality('0.12', infill='25%'))])
build('Claude_05_torse.3mf', 'Claude - torse', [single('torse_BLANC', quality('0.16', brim='outer_only'))])
build('Claude_06_socle.3mf', 'Claude - socle', [single('socle_GRIS', Q16)])
build('Claude_07_fond_et_noyaux.3mf', 'Claude - fond et noyaux d oreille', [
    single('socle_fond_GRIS', Q16), single('oreille_droite_noyau_NOIR', Q16), single('oreille_gauche_noyau_NOIR', Q16), single('bouchon_camera_NOIR', Q16)])
