"""Assemble la notice de montage de la tête (PNG + textes) en un PDF A4 paysage."""
import json, os
from PIL import Image, ImageDraw, ImageFont
D = os.path.dirname(os.path.abspath(__file__))
F = '/usr/share/fonts/opentype/inter/Inter-%s.otf'
ft = lambda w, s: ImageFont.truetype(F % w, s)
W, H, M = 2339, 1654, 90
def wrap(d, txt, font, maxw):
    out, line = [], ''
    for w in txt.split():
        t = (line + ' ' + w).strip()
        if d.textlength(t, font=font) > maxw and line: out.append(line); line = w
        else: line = t
    return out + [line]
def page(title, img, bullets, foot):
    p = Image.new('RGB', (W, H), 'white'); d = ImageDraw.Draw(p)
    d.text((M, M), title, font=ft('Bold', 68), fill='#1a1a1a')
    im = Image.open(img).convert('RGB'); s = min(1350 / im.width, (H - 2 * M - 140) / im.height)
    im = im.resize((int(im.width * s), int(im.height * s))); p.paste(im, (M, M + 120))
    x, y, mw, f = M + 1400, M + 160, W - M - (M + 1400), ft('Regular', 40)
    for b in bullets:
        for i, l in enumerate(wrap(d, b, f, mw - 50)):
            if i == 0: d.ellipse((x, y + 16, x + 16, y + 32), fill='#d23c3c')
            d.text((x + 40, y), l, font=f, fill='#222'); y += 56
        y += 30
    d.text((M, H - M), foot, font=ft('Regular', 28), fill='#888', anchor='ls')
    return p
steps = json.load(open(f'{D}/etapes.json'))
pages = []
for i, st in enumerate(steps):
    pages.append(page(st['title'], f"{D}/png/{st['name']}.png", st['text'], f'Claudy v1.12b – montage de la tête – page {i + 1}/{len(steps) + 1}'))
pages.append(page('9. Plan de câblage de la tête', f'{D}/png/cablage_tete.png',
    ["Alimentation en étoile : tout le 5 V et toute la masse partent du même domino.",
     "Sur chaque écran : 2 fils soudés (rouge 5 V, noir masse), aucune fiche USB-C dans le visage.",
     "Les écrans se parlent sans fil (ESP-NOW).",
     "Pour reprogrammer un écran : déclipse le visage, robot débranché, et branche l'USB-C."],
    f'Claudy v1.12b – montage de la tête – page {len(steps) + 1}/{len(steps) + 1}'))
out = f'{D}/montage_tete.pdf'
pages[0].save(out, save_all=True, append_images=pages[1:], resolution=200)
print(out)
