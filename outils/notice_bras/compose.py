from PIL import Image, ImageDraw, ImageFont
D = '/tmp/notice/'
F = '/usr/share/fonts/truetype/dejavu/DejaVuSans'
fT, fB, fS = ImageFont.truetype(F + '-Bold.ttf', 40), ImageFont.truetype(F + '.ttf', 29), ImageFont.truetype(F + '-Bold.ttf', 29)
W = 1240

STEPS = [
    ('Le servo dans le bouchon', ['e1_servo_bouchon', 'e1b_bouchon_dehors'],
     ["L'axe du servo sort par la collerette (vers l'EXTÉRIEUR).",
      "Câble en BAS. 2 vis d'origine, côté tube.",
      "Ça, tu l'as déjà fait : vérifie juste le câble en bas."]),
    ('Repère les 3 encoches du torse', ['e2_trou'],
     ["Dans le trou rond de l'épaule : 3 encoches.",
      "L'encoche n°1 est pile EN HAUT."]),
    ('Présente le bouchon PENCHÉ et enfonce', ['e3_enfonce'],
     ["Passe d'abord le câble dans le torse.",
      "Penche le bouchon : le câble part vers le BAS-DOS.",
      "Un ergot (orange) est alors en haut, en face de l'encoche n°1.",
      "Enfonce à fond : la collerette touche le torse à plat."]),
    ('Tourne de 40° pour BLOQUER', ['e4_tourner'],
     ["Tourne le bouchon : le bas du servo part vers le VENTRE.",
      "Il s'arrête tout seul (butées) et fait « clac » (languette).",
      "Le câble pend alors tout droit vers le bas. C'est bloqué :",
      "il ne tourne plus et ne ressort plus."]),
    ('Vu de l\'intérieur : c\'est bon si…', ['e5_interieur'],
     ["Les 3 ergots orange sont DERRIÈRE l'anneau du torse,",
      "décalés des encoches. Rien n'est collé, rien à visser."]),
    ('Épaule GAUCHE : pareil, en miroir', ['e4_tourner_gauche'],
     ["Même règle : penché câble bas-DOS, enfoncer,",
      "puis le bas du servo vers le VENTRE jusqu'au « clac ».",
      "Vu de dehors : à droite on tourne dans le sens inverse",
      "des aiguilles d'une montre, à gauche dans le sens des aiguilles."]),
    ('Cale le palonnier (zéro)', ['e6_disque'],
     ["Alimente Claudy, appli : bouton « 🧍 Tout droit »",
      "(ou page de test : « Position de montage »).",
      "Ne tourne plus l'axe à la main. Pose le palonnier simple",
      "dans le creux du disque, palonnier pointé vers le BAS,",
      "enfonce sur l'axe, visse la vis centrale d'origine."]),
    ('Pose le bras', ['e7_bras'],
     ["Main en bas : les aimants le collent et le centrent tout seuls.",
      "Pas tout à fait droit ? Réglage du bras dans l'appli.",
      "Très décalé ? Ressors le disque, décale d'une dent, revisse."]),
]
EMOJI_FIX = {'🧍 ': ''}

def card(i, title, imgs, lines):
    from PIL import ImageChops
    def trim(im):
        im = im.convert('RGB'); bb = ImageChops.difference(im, Image.new('RGB', im.size, 'white')).getbbox()
        return im.crop((max(bb[0] - 20, 0), max(bb[1] - 20, 0), min(bb[2] + 20, im.width), min(bb[3] + 20, im.height)))
    ims = [trim(Image.open(D + n + '.png')) for n in imgs]
    iw = W - 60 if len(ims) == 1 else (W - 80) // 2
    MAXH = 820 if len(ims) == 1 else 600
    sc = [min(iw / im.width, MAXH / im.height) for im in ims]
    ims = [im.resize((int(im.width * k), int(im.height * k))) for im, k in zip(ims, sc)]
    ih = max(im.height for im in ims)
    h = 110 + len(lines) * 42 + 20 + ih + 30
    c = Image.new('RGB', (W, h), 'white'); d = ImageDraw.Draw(c)
    d.rounded_rectangle((8, 8, W - 8, h - 8), 22, outline='#cfcfcf', width=3)
    d.ellipse((30, 25, 100, 95), fill='#1fa83a'); d.text((65, 60), str(i), font=fT, fill='white', anchor='mm')
    d.text((120, 60), title, font=fT, fill='black', anchor='lm')
    y = 115
    for ln in lines:
        for k, v in EMOJI_FIX.items(): ln = ln.replace(k, v)
        d.text((40, y), ln, font=fB, fill='#222'); y += 42
    y += 15
    tw = sum(im.width for im in ims) + 20 * (len(ims) - 1); x = (W - tw) // 2
    for im in ims:
        c.paste(im, (x, y + (ih - im.height) // 2)); x += im.width + 20
    return c

cards = [card(i + 1, *s) for i, s in enumerate(STEPS)]
# démontage
dm = Image.new('RGB', (W, 260), 'white'); d = ImageDraw.Draw(dm)
d.rounded_rectangle((8, 8, W - 8, 252), 22, outline='#cfcfcf', width=3)
d.text((40, 30), 'Pour démonter', font=fT, fill='#b3262e')
for k, ln in enumerate(["Tire le bras (aimants). Appuie sur la languette verte avec un petit",
                        "tournevis, tourne de 40° dans l'autre sens (bas vers le DOS), tire.",
                        "Ne soulève jamais Claudy par les bras."]):
    d.text((40, 95 + k * 42), ln, font=fB, fill='#222')
cards.append(dm)

head = Image.new('RGB', (W, 170), 'white'); d = ImageDraw.Draw(head)
d.text((W // 2, 55), 'Claudy v1.18 — montage des bras', font=ImageFont.truetype(F + '-Bold.ttf', 50), fill='black', anchor='mm')
d.text((W // 2, 125), "Images : épaule DROITE de Claudy vue de dehors (ventre à droite). Orange = ergots, vert = languette.",
       font=ImageFont.truetype(F + '.ttf', 24), fill='#555', anchor='mm')

# PDF : pages A4 (1240 x 1754 à 150 dpi), on empile les cartes
PH = 1754
pages, cur, y = [], Image.new('RGB', (W, PH), 'white'), 0
cur.paste(head, (0, 0)); y = head.height
for c in cards:
    if y + c.height > PH - 20:
        pages.append(cur); cur = Image.new('RGB', (W, PH), 'white'); y = 20
    cur.paste(c, (0, y)); y += c.height + 15
pages.append(cur)
pages[0].save(D + 'notice_montage_bras_v1_18.pdf', save_all=True, append_images=pages[1:], resolution=150)
# PNG long (téléphone)
tot = head.height + sum(c.height + 15 for c in cards)
big = Image.new('RGB', (W, tot), 'white'); big.paste(head, (0, 0)); y = head.height
for c in cards: big.paste(c, (0, y)); y += c.height + 15
big.save(D + 'notice_montage_bras_v1_18.png', optimize=True)
print(len(pages), 'pages', big.size)
