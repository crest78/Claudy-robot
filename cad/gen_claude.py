"""Robot de bureau « Claude » v1 — générateur des pièces imprimables (manifold3d + trimesh).
Repère global : x largeur, y profondeur (+y = AVANT), z hauteur (0 = dessous du socle). Unités : mm.
Bambu X1C, PLA 4 couleurs (gris, noir, rouge, blanc), aucune pièce ne demande de support.
Lancer : python3 gen_claude.py   → stl/*.stl (orientés pour l'impression) + assemblage.glb
"""
import os, math, json
import numpy as np
import trimesh
from manifold3d import Manifold as M, CrossSection as CS, JoinType, set_circular_segments

set_circular_segments(256)                    # haute résolution : flèche < 0,005 mm
HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, '..', 'stl'); os.makedirs(OUT, exist_ok=True)

# ---------------------------------------------------------------- composants réels
MG = dict(A=32.5, B=22.8, C=28.4, D=12.4, E=32.1, F=18.5, TAB=2.5, SHAFT=5.9)   # servo MG90S
AMOLED_D, AMOLED_T = 46.0, 11.2           # Waveshare ESP32-S3-Touch-AMOLED-1.43 (v1.7b : 11,2 mesuré par matt au bord, vitre + boîtier)
MOUTH = dict(w=55.0, h=31.4, t=6.7, gw=52.36, gh=28.8)    # Waveshare ESP32-S3-Touch-LCD-1.9 (tactile) : cadre noir w × h (plan Waveshare), t = épaisseur
# du cadre noir seul (vitre → début du PCB) mesurée par matt (6,7). v1.9e : retour au logement d'origine (55,6 × 32,0, il rentrait au test 4).
MOUTH_PCB = (52.6, 29.0, 1.6)             # PCB derrière le cadre (plan + pied à coulisse de matt) : 1,2 de rebord du cadre de chaque côté
MOUTH_HDR, MOUTH_PIN = 2.5, 6.5           # barrettes à broches soudées au dos : plastique noir standard 2,5 + broches qui dépassent
MAG_D, MAG_H = 6.2, 3.2                   # aimant néodyme 6×3 + jeu
INSERT_D = 4.0                            # insert laiton M3 à chaud
T = 2.4                                   # paroi standard
THIN = 0.6                                # paroi amincie devant les LED

# ---------------------------------------------------------------- helpers
def box(x0, x1, y0, y1, z0, z1):
    return M.cube([x1 - x0, y1 - y0, z1 - z0]).translate([x0, y0, z0])
def cylz(r, z0, z1, x=0, y=0, r2=None):
    return M.cylinder(z1 - z0, r, r if r2 is None else r2).translate([x, y, z0])
def cylx(r, x0, x1, y=0, z=0):
    return M.cylinder(x1 - x0, r).rotate([0, 90, 0]).translate([x0, y, z])
def cyly(r, y0, y1, x=0, z=0):
    return M.cylinder(y1 - y0, r).rotate([-90, 0, 0]).translate([x, y0, z])
def revolve(pts):
    return CS([pts]).revolve(512)
def rr(w, h, r):        # rectangle arrondi centré (CrossSection)
    return CS.square([w - 2 * r, h - 2 * r], True).offset(r, JoinType.Round, circular_segments=256)
def slab_xz(cs, y0, y1, zc=0.0):   # section dans le plan XZ (centrée en z=zc), extrudée de y0 à y1
    return cs.translate([0, zc]).extrude(y1 - y0).rotate([90, 0, 0]).translate([0, y1, 0])
def hull(*ms):
    return M.batch_hull(list(ms))
def U(*ms):
    return M.batch_boolean(list(ms), __import__('manifold3d').OpType.Add)

# v1.7 : berceau « bascule + clip » pour une petite carte (sans colle, sans vis).
# Repère local : u le long de la carte (u=0 = bout glissé sous les 2 becs), v en travers (centré),
# h = hauteur au-dessus de la face de montage (= vers le haut à l'impression). La carte (L × W × PT) repose
# à h = S sur des patins ; composants vers +h. Montage : incliner la carte, glisser le bout u=0 sous les becs
# d'angle, rabattre : les 2 doigts latéraux s'écartent et claquent sur le bord. Démontage : écarter un doigt.
def berceau(L, W, S, PT, lip_v0, clip_u, fence_u, pocket, pads, lip_ov=1.2, g=0.15, t=1.0, hook=0.55, fence_v0=None):
    top = S + PT; Ht = top + lip_ov + 0.4; add = []; cut = []
    B = lambda u0, u1, v0, v1, h0, h1: box(u0, u1, h0, h1, v0, v1)
    for sv in (-1, 1):
        va, vb = sorted((sv * lip_v0, sv * (W / 2 + 1.2)))
        add.append(B(-1.8, -g, va, vb, 0, Ht))                                          # butée d'angle
        add.append(hull(B(-1.8, -g, va, vb, top, Ht), B(-1.8, lip_ov, va, vb, top + lip_ov + g, Ht)))   # bec, dessous à 45°
        add.append(B(-g, 2.0, *sorted((sv * lip_v0, sv * (W / 2 - 0.3))), 0, S))          # patin sous l'angle
        fa, fb = sorted((sv * (fence_v0 or lip_v0), sv * (W / 2 + 1.2)))
        add.append(B(fence_u + g, fence_u + 1.8 + g, fa, fb, 0, top + 0.6))           # butée du bout opposé
        r0 = W / 2 + g; c0 = top - 0.1                                                  # doigt souple (dans une poche)
        f0, f1 = (r0, r0 + t) if sv > 0 else (-r0 - t, -r0)
        p0, p1 = (r0 - 0.2, r0 + t + 1.4) if sv > 0 else (-r0 - t - 1.4, -r0 + 0.2)
        cut.append(B(clip_u[0] - 0.8, clip_u[1] + 0.8, p0, p1, -pocket, 0.01))
        add.append(B(clip_u[0], clip_u[1], f0, f1, -pocket - 0.1, c0 + 1.6))
        h0, h1 = (r0 - hook, r0 + t) if sv > 0 else (-r0 - t, -r0 + hook)
        add.append(hull(B(clip_u[0], clip_u[1], h0, h1, c0 + hook, c0 + hook + 0.01), B(clip_u[0], clip_u[1], f0, f1, c0, c0 + 1.6)))
    for u0, u1, v0, v1 in pads:
        add.append(B(u0, u1, v0, v1, 0, S))
    return U(*add), U(*cut)

def pontet_mur():
    """v1.18f (matt : « je veux du clean dedans ») : passant de collier (≤ 3,6 × 1,3) collé à une paroi VERTICALE À
    L'IMPRESSION. Repère local : x = tunnel (le long de la paroi), y = normale vers l'intérieur (0 = surface), z = haut à
    l'impression. Dessous en pente 45° (sans support), tunnel 4,4 × 2,2 (pont de 2,2). Le faisceau suit z."""
    blk = hull(box(-3, 3, -0.8, 0.2, -5.0, -4.9), box(-3, 3, -0.8, 5.0, 0, 8.0))
    return blk - box(-3.5, 3.5, 0.6, 2.8, 1.8, 6.2)
parts = {}      # nom → (manifold en position d'assemblage, couleur, transformation d'impression)

# =================================================================== SOCLE (gris)
Z_SOCLE = 40.0
def r_socle(z): return 88 - 8 * z / Z_SOCLE
socle = revolve([(0, 0), (88, 0), (80.1, Z_SOCLE - 0.5), (79.6, Z_SOCLE), (0, Z_SOCLE)])   # v1.18 : chanfrein 0,5 (bord posé sur le plateau)
socle -= revolve([(0, -1), (88 - T, -1), (r_socle(Z_SOCLE - 3) - T, Z_SOCLE - 3), (0, Z_SOCLE - 3)])
socle -= cylz(25, Z_SOCLE - 4, Z_SOCLE + 1)                                    # passage des câbles
PIL = [(54 * math.cos(math.radians(45 + 90 * i)), 54 * math.sin(math.radians(45 + 90 * i))) for i in range(4)]
for x, y in PIL:                                                               # piliers : vis M3×40 par-dessous
    socle += cylz(4.8, 2.4, Z_SOCLE - 2.9, x, y)                                 # s'arrête au-dessus du fond aimanté
    socle -= cylz(1.7, -1, Z_SOCLE + 1, x, y) + cylz(3.2, -1, 6, x, y)
# bande LED avant (v1.10 : 2 arcs de 14 LED (v1.9b), coupée au milieu par le bouton « parle-moi ») : paroi amincie à 0.6 mm, chanfreins 45°
zb0, zb1 = 19, 33
band = revolve([(r_socle(zb0) - T - 0.05, zb0 - 1.9), (r_socle(zb0) - THIN, zb0), (r_socle(zb1) - THIN, zb1), (r_socle(zb1) - T - 0.05, zb1 + 1.9)])
socle -= band ^ box(-100, 100, 0, 100, 0, 50)
# arrière : USB-C (passage de câble)
# v1.18 : ancienne fente USB-C du socle SUPPRIMÉE (alim par la powerCON)
# 4 pattes à aimant pour le couvercle du dessous (biseautées à 45° → sans support à l'envers)
for i in range(4):
    a = math.radians(90 * i)
    pad = hull(box(70, 86.5, -5, 5, 2.4, 5.5), box(86, 86.5, -5, 5, 2.4, 22)).rotate([0, 0, 90 * i])
    if i == 1:                                                                 # v1.3b : sous le chanfrein de la bande LED (îlot flottant)
        # v1.18 : coupe en pente 45° (z < x − 65,5) en plus de z < 16,5 → plus de plafond plat à l'envers (le bouton cachait ça)
        pad -= (box(60, 100, -10, 10, 16.5, 50) + hull(box(60, 60.01, -10, 10, -5.5, 50), box(99.99, 100, -10, 10, 34.5, 50))).rotate([0, 0, 90])
    socle += pad ^ revolve([(0, 0), (88 - 0.5, 0), (80, Z_SOCLE), (0, Z_SOCLE)])
    socle -= cylz(MAG_D / 2, 2.3, 2.4 + MAG_H + 0.7, 76 * math.cos(a), 76 * math.sin(a))   # aimant collé au fond + 0,6 de l'aimant du couvercle
socle -= band ^ box(-100, 100, 0, 100, 0, 50)                                   # la patte avant ne doit pas boucher la bande LED
# v1.7 : PCA9685 (62,5 × 25,4) suspendue sous le plafond du socle, composants vers le bas (on la voit en ôtant le fond).
# Bout gauche (connecteur coudé GND…V+) glissé sous 2 becs d'angle, bout droit tenu par 2 doigts entre le servo 15
# et les trous d'angle. Bornier vert vers l'arrière (jack 5 V), servos vers l'avant. Passage des câbles de part et d'autre.
PCA_L, PCA_W, PCA_S, PCA_X0 = 62.5, 25.4, 3.5, -31.25
# v1.7d : le connecteur coudé est décalé vers un coin et son plastique est au ras du bord → les becs ne peuvent pas aller de
# ce côté (la carte restait posée dessus). Becs côté droit (trous vides), doigts côté connecteur (entre coin et 1er servo).
def pca_to_socle(m): return m.mirror([1, 0, 0]).translate([PCA_L, 0, 0]).rotate([-90, 0, 0]).mirror([0, 1, 0]).translate([PCA_X0, 0, Z_SOCLE - 3])
pca_add, pca_cut = berceau(PCA_L, PCA_W, PCA_S, 1.6, 8.4, (59.6, 62.0), 63.6, 2.0, lip_ov=1.4, fence_v0=11.0,
                           pads=[(59.6, 62.0, -12.4, -10.8), (59.6, 62.0, 10.8, 12.4)])   # pas de patin au milieu : trou des câbles Ø50
ESP_CORPS = True   # v1.18c (15 déc., matt) : PCA abandonnée → « ESP du corps » dans le socle, berceau PCA supprimé
if not ESP_CORPS:
    socle = socle - pca_to_socle(pca_cut) + pca_to_socle(pca_add)
# v1.18c : ESP32 DevKit 30 broches USB-C (CH340) de matt, cotes lues sur sa photo à la règle : carte 51,5 × 28,6,
# 4 trous d'angle (entraxe ≈ 47,2 × 23,7, Ø ≈ 2,8). Suspendue sous le plafond, côté composants vers le plafond
# (boutons ≤ 4 mm → entretoises de 4,5), broches vers le bas (≈ 25 mm libres pour les Dupont). Tenue par 4 tétons
# fendus à cran (clipsée par-dessous, fond ôté), à l'avant, hors du trou central. Imprimés avec le socle (à l'envers) :
# entretoise → téton → cran, sans support. Prise USB-C vers +x (accessible fond ôté, puis mises à jour par Wi-Fi).
ESP_L, ESP_W, ESP_HX, ESP_HY, ESP_HD = 53.8, 28.9, 47.2, 23.7, 2.8   # v1.18l (19 déc.) : mesuré par matt 53,40 × 28,78 (+ marge, pied à coulisse imprécis)
ESP_C, ESP_SO = (0.0, 50.0), 5.5   # v1.18f : 5,5 (fiche USB-C de 6,5 sous le plafond)
ZC = Z_SOCLE - 3                                                              # plafond intérieur
ESP_ZB = ZC - ESP_SO                                                          # dessus de la carte
esp_x0, esp_y0 = ESP_C
# v1.18i (revue : tétons fendus de 0,75 mm trop fragiles + entraxe lu sur photo) : berceau à clip comme la PCA (v1.7d,
# éprouvé) : 2 becs sous les coins côté antenne (−x, trous libres), butée aux coins côté USB (+x, la fiche passe entre),
# 2 doigts souples au milieu des grands côtés (accrochent le bord sous les barrettes). Ne dépend plus des trous.
def esp_to_socle(m): return m.rotate([-90, 0, 0]).mirror([0, 1, 0]).translate([esp_x0 - ESP_L / 2, esp_y0, ZC])
esp_add, esp_cut = berceau(ESP_L, ESP_W, ESP_SO, 1.6, 10.0, (24.0, 27.5), ESP_L, 2.0, lip_ov=1.2, fence_v0=6.0,
                           pads=[(ESP_L - 3.0, ESP_L - 0.2, -14.0, -11.5), (ESP_L - 3.0, ESP_L - 0.2, 11.5, 14.0)])
socle = socle - esp_to_socle(esp_cut) + esp_to_socle(esp_add)
pegs = esp_to_socle(esp_add)
env_esp = U(box(esp_x0 - ESP_L / 2, esp_x0 + ESP_L / 2, esp_y0 - ESP_W / 2, esp_y0 + ESP_W / 2, ESP_ZB - 1.6 - 25, ESP_ZB),       # carte + Dupont
            box(esp_x0 + ESP_L / 2, esp_x0 + ESP_L / 2 + 20, esp_y0 - 6, esp_y0 + 6, ESP_ZB - 0.5, ESP_ZB + 3.6))             # fiche USB-C
# v1.9 : ruban WS2812B 144/m. Chaque zone a une « chambre de lumière » : le ruban se colle (son propre adhésif) sur le dos
# d'un rail, calé par un rebord et une lèvre de 1,2 mm sur un bord du circuit, à ~3 mm derrière la paroi amincie de 0,6 mm
# → lueur continue, sans points. La lèvre est toujours du côté qui s'imprime sans support.
# v1.9b : recalé sur le ruban réel de matt = Tesfish WS2812B 144 LED/m IP30 (nu), PCB noir, largeur 12 mm (fiche produit).
# Épaisseur pas encore mesurée : circuit + adhésif ≤ 0,5, LED 5050 ≈ 1,8 → 2,3 ; un ruban plus épais rapproche juste les LED de la paroi.
LED_W, LED_PCB, LED_H, LED_GAP = 12.0, 0.5, 1.8, 3.0   # largeur, circuit + adhésif, hauteur des LED, recul voulu
LED_P = 1000 / 144                                      # pas entre 2 LED (6,94 mm)
LED_EP = LED_PCB + LED_H                                # dos du ruban → dessus des LED
LIP, LIP_T, LJ = 0.8, 1.2, 0.3                          # lèvre : 0,8 sur le bord (évite les composants au bord du circuit), épaisseur, jeu
def rz(r0, r1, z0, z1): return revolve([(r0, z0), (r1, z0), (r1, z1), (r0, z1)])
# socle (imprimé à l'envers) : 2 arcs avant (coupés par le bouton v1.10), rail qui descend du plafond ; lèvre en haut du ruban
zs0, zs1 = (zb0 + zb1) / 2 - LED_W / 2, (zb0 + zb1) / 2 + LED_W / 2
rb = r_socle(zb1) - THIN - LED_GAP - LED_EP; rf = rb + LED_PCB + LJ
rail_s = U(rz(rb - 1.5, rb, zs0 - 1.0, Z_SOCLE - 2.9),                                         # dos
           rz(rb - 0.1, rf + LIP_T, zs1 + LJ, zs1 + LJ + 1.2),                                  # plaque haute
           revolve([(rb - 0.1, zs1 + LJ + 1.1), (rf + LIP_T, zs1 + LJ + 1.1), (rb - 0.1, zs1 + LJ + 1.2 + rf + LIP_T - rb)]),   # gousset 45°
           rz(rf, rf + LIP_T, zs1 - LIP, zs1 + LJ + 0.1))                                       # lèvre
rail_s ^= box(-100, 100, 2.0, 100, 0, 50)
socle += rail_s
# v1.10 : bouton d'arcade lumineux « parle-moi » (rouge, à clips) au milieu de l'avant, axe perpendiculaire à la paroi
# conique (11,3° vers le haut → il regarde la personne). Cotes pied à coulisse de matt : corps Ø22,4, collerette Ø27,3-27,4,
# 30 mm sous la collerette (cosses comprises). La bande LED avant est coupée en 2 arcs de 14 LED (v1.9b) de part et d'autre.
# Dans le secteur |x| < BT_X : intérieur vidé (patte aimant avant, rail LED v1.9 éventuels) puis paroi pleine rétablie ;
# lamage plat Ø28 profond de 1,2 (la collerette s'y pose à plat malgré la courbure) + plaque intérieure → panneau BT_PANEL
# à l'endroit des clips ; trou en goutte tronquée (sans support, pointe cachée sous la collerette).
# v1.18 (15 déc., matt : « ça fait jouet ») : bouton « parle-moi » SUPPRIMÉ → la bande LED avant redevient un seul arc continu.
BT_A = math.degrees(math.atan(8 / Z_SOCLE))   # inclinaison de la paroi (11,3°), sert à l'embase powerCON
socle_out = revolve([(0, 0), (88, 0), (80.1, Z_SOCLE - 0.5), (79.6, Z_SOCLE), (0, Z_SOCLE)])
# v1.13b : embase Neutrik powerCON taille D (NAC3MPA-1, cotes Neutrik BDA 454/710 comme dalle-led- : découpe Ø24,2 ;
# 4 trous M3 à 19 × 24 ; collerette 26 × 31), posée comme le bouton : son axe suit la pente du socle (11°), donc la
# collerette est à plat sur la paroi (lamage de 1,7 pour la courbure seulement), plaque de 2,5 derrière.
# Tournée de 90° (collerette 31 de large × 26 de haut) pour tenir dans les 40 mm du socle et que le corps (Ø24 × 34,
# incliné de 11° vers le bas) passe au-dessus du fond. À gauche de la patte aimantée arrière (vu de dos).
PC_R, PC_Z, PC_X = 84.0, 22.0, -24.0
PC_AZ = 180.0 - math.degrees(math.asin(-PC_X / PC_R))
def pc_to_socle(m):   # repère embase : +z vers l'extérieur (0 = paroi), +y local = vers le bas, +x = tangent
    return m.rotate([-(90 - BT_A), 0, 0]).translate([0, r_socle(PC_Z), PC_Z]).rotate([0, 0, PC_AZ])
# v1.18b (15 déc., matt : « on passe tout en XT30 ») : powerCON REMPLACÉE par une XT30U MÂLE (Amass, 15 A, boîtier
# ≈ 10,2 × 5,2, côté charge) : même prise pour la base roulante et pour la Mean Well du bureau (cordons XT30 femelles).
# Enfoncée par l'extérieur dans un fourreau 10,6 × 5,6 (affleurante), butée en fond par un épaulement qui ne laisse
# passer que les cosses (8,4 × 3,8) ; une goutte de colle chaude derrière la tient au débranchement.
XT_W, XT_H, XT_L = 10.6, 5.6, 11.0      # posée DEBOUT (10,6 vertical) : pont d'impression de 5,6 seulement
# v1.18i (revue : « tenue par la colle seule ») : la prise entre par l'INTÉRIEUR et bute contre une lèvre avant de 1 mm
# (ouverture 9,2 × 4,2 : la fiche femelle passe, le boîtier mâle non) ; derrière elle, une FOURCHETTE imprimée
# (fourchette_xt30_GRIS) glissée de bas en haut dans une fente du bossage, tenue en place par le fond aimanté. Sans colle.
XT_LIP, XT_SLOT = 1.0, 2.3
boss_xt = pc_to_socle(box(-XT_H / 2 - 4, XT_H / 2 + 4, -XT_W / 2 - 4, XT_W / 2 + 4, -(XT_LIP + XT_L + XT_SLOT + 1.5), 0))
socle += hull(boss_xt, boss_xt.translate([0, 0, 20])) ^ socle_out     # bossage monté jusqu'au plafond : aucun surplomb
socle -= pc_to_socle(box(-2.1, 2.1, -4.6, 4.6, -XT_LIP - 0.5, 10))                                                       # ouverture de la lèvre
socle -= pc_to_socle(box(-XT_H / 2, XT_H / 2, -XT_W / 2, XT_W / 2, -40, -XT_LIP))                                       # logement (par l'intérieur)
socle -= pc_to_socle(box(-XT_H / 2 - 2.2, XT_H / 2 + 2.2, -XT_W / 2 - 2.2, 40, -XT_LIP - XT_L - XT_SLOT, -XT_LIP - XT_L))   # fente de la fourchette
def fourchette_xt30():
    """Repère embase. Plaque de 2,0 derrière la prise, fente de 4,2 pour les cosses (ouverte en bas), longue jusqu'au fond."""
    z0, z1 = -XT_LIP - XT_L - XT_SLOT + 0.15, -XT_LIP - XT_L - 0.15
    f = box(-XT_H / 2 - 2.0, XT_H / 2 + 2.0, -XT_W / 2 - 2.0, 30.0, z0, z1)
    f -= box(-2.1, 2.1, -4.6, 31, z0 - 1, z1 + 1)
    return pc_to_socle(f) ^ box(-200, 200, -200, 200, 2.45, 60)                                                     # s'arrête sur le fond (2,4)
fourche = fourchette_xt30()
envs_pc = pc_to_socle(box(-XT_H / 2, XT_H / 2, -XT_W / 2, XT_W / 2, -XT_LIP - XT_L - 16, -XT_LIP))                                  # XT30 + fils
# v1.18 (matt : « prévoir de quoi ranger le câblage ») : 8 passants pour colliers (≤ 3,6 mm) sous le plafond du socle,
# en couronne r 44 entre les piliers, les pattes à aimant, la PCA et la prise XT30. Imprimés avec le socle (à l'envers) :
# 2 poteaux + une barre (pont de 4,5) ; le collier passe dans le tunnel de 2,2 entre la barre et le plafond.
TIE_R, TIE_A = 44.0, [22.5 + 45 * i for i in range(8) if not (ESP_CORPS and i in (0, 1, 2, 3, 4, 7))]   # v1.18d : 2 à l'arrière (avant = ESP, côtés = Wago)
def tie_anchor(r, ang):
    zc = Z_SOCLE - 3                                                           # plafond intérieur
    m = box(r - 4.75, r - 2.25, -2, 2, zc - 4.0, zc + 0.5) + box(r + 2.25, r + 4.75, -2, 2, zc - 4.0, zc + 0.5) + box(r - 4.75, r + 4.75, -2, 2, zc - 4.0, zc - 2.2)
    return m.rotate([0, 0, ang])
ties = U(*[tie_anchor(TIE_R, a) for a in TIE_A])
socle += ties
# v1.18d (16 déc., matt) : 4 connecteurs à levier WAGO 221-415 (≈ 31 × 18 × 9,7) : 2 × 5 V à droite, 2 × GND à gauche.
# Logements suspendus sous le plafond (dos du Wago contre le plafond, LEVIERS VERS LE BAS = accessibles fond ôté),
# entrées de fils face au trou central, 15 mm libres devant. Poussé vers le haut, il clique derrière 2 crans de 0,5.
# Imprimés avec le socle (à l'envers) : parois qui montent du plafond, sans support.
WG_L, WG_D, WG_T = 31.6, 18.4, 10.2         # logement : longueur (5 entrées), profondeur, épaisseur (PCT 9,7 + 0,5 pour passer le cran)
def wago_pockets(side):
    x0 = 47.5; x1 = x0 + WG_D; zc = Z_SOCLE - 3; zr = zc - WG_T; z0 = zr - 1.2   # zr = face d'appui du cran
    m = box(x1, x1 + 1.6, -WG_L - 2.1, WG_L + 2.1, z0, zc + 0.5)                      # dos
    for ya, yb in ((-WG_L - 2.1, -WG_L - 0.5), (WG_L + 0.5, WG_L + 2.1), (-0.5, 0.5)):  # bouts + séparation
        m += box(x0 + 2, x1 + 0.1, ya, yb, z0, zc + 0.5)
    for yw, sg in ((-WG_L - 0.5, 1), (-0.5, -1), (0.5, 1), (WG_L + 0.5, -1)):          # crans 0,8 (v1.18f), entrée en pente par-dessous
        m += hull(box(x0 + 5, x1 - 5, *sorted((yw, yw + sg * 0.8)), zr - 0.01, zr),
                  box(x0 + 5, x1 - 5, *sorted((yw, yw + sg * 0.01)), z0, z0 + 0.01))
    return m if side > 0 else m.mirror([1, 0, 0])
wagos = wago_pockets(1) + wago_pockets(-1)
socle += wagos
env_wago = U(*[box(47.5, 47.5 + WG_D, *yy, Z_SOCLE - 3 - WG_T, Z_SOCLE - 3) for yy in ((-WG_L - 0.5, -0.5), (0.5, WG_L + 0.5))],
             *[box(32.5, 47.5, -WG_L - 0.5, WG_L + 0.5, Z_SOCLE - 3 - WG_T, Z_SOCLE - 3)])        # Wago + 15 mm devant
env_wago = env_wago + env_wago.mirror([1, 0, 0])
# v1.18d : interrupteur général à bascule KCD1 (découpe 11,7 × 18,6 : corps mesuré par matt 11,4 × 18,27), symétrique de la XT30
# (arrière droit), paroi amincie à 1,6 autour pour que ses clips accrochent. Fusible et condensateur : aux passants arrière.
SW_W, SW_H = 11.7, 18.6          # v1.18g : interrupteur de matt mesuré 11,4 × 18,27 (2 clips) + 0,3
def sw_to_socle(m): return pc_to_socle(m).mirror([1, 0, 0])
socle -= sw_to_socle(box(-SW_W / 2 - 2.5, SW_W / 2 + 2.5, -SW_H / 2 - 2.5, SW_H / 2 + 2.5, -T - 5, -1.6))         # amincissement
socle -= sw_to_socle(box(-SW_W / 2, SW_W / 2, -SW_H / 2, SW_H / 2, -10, 5))                                         # découpe
env_sw = sw_to_socle(box(-SW_W / 2 - 1, SW_W / 2 + 1, -SW_H / 2 - 1, SW_H / 2 + 1, -1.6 - 20, -1.6))                 # corps + cosses
parts['socle_GRIS'] = (socle, 'gris', 'retourner')
fourche_loc = fourche.rotate([0, 0, -PC_AZ]).translate([0, -r_socle(PC_Z), -PC_Z]).rotate([90 - BT_A, 0, 0])   # repère embase → à plat
parts['fourchette_xt30_GRIS'] = (fourche_loc, 'gris', None)

lid = cylz(85.1, 0, 2.4, r2=84.65)                                             # suit la conicité intérieure du socle, jeu 0,3
for i in range(4):
    a = math.radians(90 * i)
    lid -= cylz(MAG_D / 2, -0.1, 2.5, 76 * math.cos(a), 76 * math.sin(a))      # traversant : aimant collé affleurant dessous
    b = math.radians(90 * i + 45)
    lid -= cylz(5.2, -0.1, 1.0, 66 * math.cos(b), 66 * math.sin(b))          # patins caoutchouc Ø10
for k in range(-4, 5):                                                         # aération
    lid -= box(-30, 30, k * 7 - 1.5, k * 7 + 1.5, -1, 3)
parts['socle_fond_GRIS'] = (lid, 'gris', 'retourner')   # creux des patins vers le haut → pas de pont

# =================================================================== TORSE (blanc, imprimé debout)
Z0, ZC, ZK, ZT = 40.0, 135.0, 177.0, 187.0     # bas, début du cône 45°, collier, haut
RK = 28.0                                      # collier du cou (Ø56) : le servo passe par le trou Ø46.4
# épaule douce : arc tangent à la verticale jusqu'à 45°, puis pente 45° (jamais plus plat → sans support)
ZC = 118.0; RA = 50.0
def shoulder_curve(off):
    pts = [(66 - off - RA + RA * math.cos(math.radians(a)), ZC + RA * math.sin(math.radians(a))) for a in [i * 0.5 for i in range(91)]]
    r45, z45 = pts[-1]
    zk = z45 + (r45 - (RK - off))
    return pts, zk
_c0, ZK = shoulder_curve(0)
bulge = [(64, Z0), (66, Z0 + 6)]
torso_out = revolve([(0, Z0)] + bulge + _c0 + [(RK, ZK), (RK, ZT), (0, ZT)])
LB0, LB1 = 50.0, 64.0                          # bande LED du torse (50 LED en v1.9b)
torso_in = revolve([(0, Z0 - 1), (52, Z0 - 1), (52, Z0 + 2.4), (61.6, Z0 + 2.4), (63.6, Z0 + 4.4),
                    (63.6, LB0), (66 - THIN, LB0), (66 - THIN, LB1), (63.6, LB1 + 1.8),
                    ] + [(r - 0.0, z) for r, z in shoulder_curve(2.4)[0]] + [(RK - 3, shoulder_curve(2.4)[1] + 0.6), (RK - 3, ZT - 2.6), (RK - 4.8, ZT + 0.01), (0, ZT + 1)])
torso = torso_out - torso_in
# bossages d'assemblage au socle (inserts M3)
for x, y in PIL:
    torso += cylz(4.5, Z0, Z0 + 8, x, y) ^ torso_out
    torso -= cylz(INSERT_D / 2, Z0 - 1, Z0 + 6, x, y) + cylz(1.4, Z0, Z0 + 9, x, y)
# colonne vertébrale : tube du servo de cou (S0), posé sur le plateau, pattes vissées par le haut
SHAFT_TIP0 = ZT + 2.0
TAB0 = SHAFT_TIP0 - (MG['E'] - MG['F'])        # dessous des pattes
SX0 = MG['B'] / 2 - MG['SHAFT']                # le boîtier est décalé : l'axe est à 5.9 mm d'un bout
tube = box(SX0 - 16.6, SX0 + 16.6, -8.4, 8.4, Z0, TAB0) - box(SX0 - 11.7, SX0 + 11.7, -6.5, 6.5, Z0 - 1, TAB0 + 1)
tube -= box(SX0 - 11, SX0 + 11, -10, 10, Z0 - 1, Z0 + 30)                     # sortie des câbles en bas
for sx in (-1, 1):
    tube -= cylz(0.9, TAB0 - 8, TAB0 + 1, SX0 + sx * 13.75, 0)                 # vis M2 des pattes
# 4 ailettes à 45° qui relient le tube au cône
def fin(r0, z0=140.0):
    return CS([[(r0, z0), (r0 + 30, z0 + 30), (r0 + 30, TAB0), (r0, TAB0)]]).extrude(2.0).rotate([90, 0, 0]).translate([0, 1.0, 0])
fins = U(fin(SX0 + 16.0), fin(16.6 - SX0 - 0.6).rotate([0, 0, 180]),
         CS([[(8.0, 140.0), (42.0, 174.0), (42.0, TAB0), (8.0, TAB0)]]).extrude(2.0).rotate([90, 0, 0]).translate([0, 1.0, 0]).rotate([0, 0, 90]),
         CS([[(8.0, 140.0), (42.0, 174.0), (42.0, TAB0), (8.0, TAB0)]]).extrude(2.0).rotate([90, 0, 0]).translate([0, 1.0, 0]).rotate([0, 0, -90]))
torso += (tube + fins) ^ torso_out
# épaules : servos S2/S3 couchés, pattes glissées dans 2 colonnes rainurées (montage par le haut, avant de fermer)
ZS = 112.0
HOUSE_TOP = 61.0                               # dessus du boîtier (logé dans une poche plate de la paroi)
TAB_TOP = HOUSE_TOP - (MG['C'] - MG['F'] - MG['TAB']); TAB_BOT = TAB_TOP - MG['TAB']
for sx in (-1, 1):
    cols = U(box(46, 58, -24, -17.3, Z0, ZS - 1.5), box(46, 58, 6.3, 13, Z0, ZS - 1.5))
    braces = U(hull(box(57.9, 58, -24, -17.3, 80, ZS - 1.5), box(63.5, 64, -24, -17.3, 85.6, ZS - 1.5)),
               hull(box(57.9, 58, 6.3, 13, 80, ZS - 1.5), box(63.5, 64, 6.3, 13, 85.6, ZS - 1.5)))
    # v1.6c : rainures resserrées (matt : le servo bougeait). Jeu 0,15 en épaisseur + 2 nervures écrasables de 0,3 par rainure,
    # 0,15 par bout en longueur.
    slots = U(box(TAB_BOT - 0.1, TAB_TOP + 0.15, -21.95, -16.5, ZS - 6.4, ZS + 7), box(TAB_BOT - 0.1, TAB_TOP + 0.15, 5.7, 10.85, ZS - 6.4, ZS + 7))
    for yr in (-20.4, -18.0, 7.2, 9.6):
        slots -= hull(cylz(0.5, ZS - 6.4, ZS - 3.0, TAB_TOP + 0.45, yr), cylz(0.5, ZS - 6.4, ZS - 2.4, TAB_TOP + 0.65, yr))   # nervure (dépasse de 0,3), entrée en pente
    body = box(30, HOUSE_TOP + 0.3, -17.2, 6.2, ZS - 6.6, ZS + 30)             # dégagement du boîtier
    # v1.6 : sortie du câble du MG90S (bout du boîtier, sous la patte) : encoche en haut des 2 colonnes,
    # le câble se replie vers l'intérieur du torse. Les 2 bouts sont dégagés : le servo se pose dans un sens ou l'autre.
    slots += U(box(44.0, 50.0, -24.5, -17.0, ZS - 4.5, ZS + 1), box(44.0, 50.0, 6.0, 13.5, ZS - 4.5, ZS + 1))
    sh = (cols + braces - slots - body)
    if sx < 0: sh = sh.mirror([1, 0, 0])
    torso += sh ^ torso_out
    torso -= cylx(6.3, sx * 70 if sx < 0 else 60, sx * 60 if sx < 0 else 70, 0, ZS) if False else (cylx(6.3, 60, 70, 0, ZS) if sx > 0 else cylx(6.3, -70, -60, 0, ZS))
    torso -= cylx(12.2, 62.6, 70, 0, ZS) if sx > 0 else cylx(12.2, -70, -62.6, 0, ZS)   # creux du palonnier
    pk = U(box(HOUSE_TOP - 0.2, 63.2, -17.4, 6.4, ZS - 6.6, ZS + 6.6),          # poche plate du boîtier
           box(HOUSE_TOP - 0.2, HOUSE_TOP + 0.6, -17.4, 6.4, ZS, ZS + 11.8),   # chemin de montage (servo levé de 5 mm)
           hull(cylx(2.8, HOUSE_TOP - 0.2, 63.2, 0, ZS), cylx(2.8, HOUSE_TOP - 0.2, 63.2, 0, ZS + 5.3)))
    torso -= pk if sx > 0 else pk.mirror([1, 0, 0])
# façade : bouton d'arcade Ø24 + fenêtre radar LD2450 amincie à 1 mm
# v1.13 : ancien trou du bouton (Ø24, v1.3) refermé : le bouton « parle-moi » est sur le socle depuis la v1.10
torso -= (cylz(65.0, 100, 120) - cylz(58.0, 99, 121)) ^ box(-24, 24, 0, 70, 100, 120)   # v1.18 : paroi seule (r > 58), le tube de S0 reste entier
for sx in (-1, 1):                                                             # R6 : aimants nœud papillon / écharpe, normale au cône 45°
    zc = 165.0; r = _c0[-1][0] - (zc - _c0[-1][1]); y = math.sqrt(r * r - 144.0)
    a = math.atan2(y, sx * 12.0)
    pin = lambda d0, d1, rad: M.cylinder(d1 - d0, rad).translate([0, 0, d0]).rotate([0, 45, 0]).rotate([0, 0, math.degrees(a)]).translate([sx * 12.0, y, zc])
    L = 34.0; dv = [L * math.cos(a) / math.sqrt(2), L * math.sin(a) / math.sqrt(2), -L / math.sqrt(2)]
    torso += hull(pin(-5.6, -0.3, 5.0), pin(-5.6, -0.3, 5.0).translate(dv)) ^ torso_out   # v1.3b : nervure à 45° qui descend se fondre dans la paroi (sinon îlot flottant)
    torso -= pin(-7.0, -0.8, MAG_D / 2)
# R7 (grille + bossages du 2ᵉ HP) : SUPPRIMÉ en v1.18 (matt : Claudy reste en mono)
GZ = 88.0
# torse : anneau de 50 LED (v1.9b, ruban 12 mm) ; colonnes des épaules rognées au-delà de r 58,8 dans la zone de la bande ; lèvre en bas du ruban
zt0, zt1 = (LB0 + LB1) / 2 - LED_W / 2, (LB0 + LB1) / 2 + LED_W / 2
rb = 66 - THIN - LED_GAP - LED_EP; rf = rb + LED_PCB + LJ; rw = rb - 1.5
torso -= (cylz(63.55, LB0 - 7, LB1 + 2) - cylz(rw - 0.2, LB0 - 8, LB1 + 3))
rail_t = U(revolve([(rw, LB0 - 1.4), (63.65, LB0 - 1.4 - (63.65 - rw)), (63.65, LB0), (rw, LB0)]),   # plancher + jupe à 45°
           rz(rw, rb, LB0 - 1.4, zt1 + 1.5),                                                    # dos
           rz(rb - 0.1, rf + LIP_T, LB0 - 0.1, zt0 - LJ),                                       # rebord
           rz(rf, rf + LIP_T, zt0 - LJ - 0.1, zt0 + LIP))                                       # lèvre
rail_t -= box(-12, 12, -70, -50, zt0 - LJ - 0.3, LB1 + 3)                                           # dos du torse : départ du ruban et des fils
torso += rail_t
# v1.13 (9 déc.) : vraies fixations dans le torse (imprimé debout → tout est vertical ou à 45°, sans support).
# v1.18 : rails du 2ᵉ HP et glissières du 2ᵉ MAX98357A SUPPRIMÉS (mono : un seul HP, dans le dos de la tête)
# radar LD2450 (15 × 44) derrière la fenêtre amincie de la façade : 2 glissières ouvertes en bas, butée en haut ; la carte se
# glisse par le bas, antennes vers l'avant, et tient par serrage (fente 1,9 ; un point de colle chaude si elle a du jeu).
RD_Y0 = 56.8                                                                   # dos de la carte côté intérieur
for sx in (-1, 1):
    r_ = hull(box(20.5, 26.5, 54.5, 62.0, 100.5, 119.0), box(20.5, 26.5, 60.0, 62.0, 94.0, 119.0))   # dessous à 45°
    r_ -= box(19.0, 23.0, RD_Y0, RD_Y0 + 1.9, 80.0, 117.3)                    # fente ouverte en bas, butée à z 117,3 ; v1.14d : fond à ±23 (carte 44 → 1 mm de jeu par côté, demandé par matt)
    r_ -= box(19.0, 27.0, 50.0, RD_Y0, 103.8, 115.8)                         # v1.14d : dos de la glissière ouvert entre 2 lèvres de 1,5 mm (fiche blanche 10 mm + câble qui sort sur le côté, picots du connecteur à l'autre bout)
    if sx < 0: r_ = r_.mirror([1, 0, 0])
    torso += r_ ^ torso_out
# v1.18f : 4 passants de colliers sur la paroi arrière du torse (faisceau socle → cou, vertical), au-dessus de la bande LED
for ang in (250.0, 290.0):
    for zz in (74.0, 96.0):
        torso += pontet_mur().rotate([0, 0, ang + 90]).translate([63.6 * math.cos(math.radians(ang)), 63.6 * math.sin(math.radians(ang)), zz])
parts['torse_BLANC'] = (torso, 'blanc', 'tel_quel')

# =================================================================== COU (gris) — disque de rotation + poteau d'inclinaison
DISC_Z = ZT + 1.0
HEAD_Z = DISC_Z + 5 + 14.0                      # dessous de la tête (jeu pour ±25° d'inclinaison)
ZP = 22.0; YP = 52.0                            # pivot d'inclinaison dans le repère tête
PIV_Z = HEAD_Z + ZP
cou = cylz(23.5, DISC_Z, DISC_Z + 5)
cou -= box(-16.5, 16.5, -3.3, 3.3, DISC_Z - 1, DISC_Z + 2.0) + cylz(4.1, DISC_Z - 1, DISC_Z + 4)   # palonnier double
cou -= cylz(1.2, DISC_Z - 1, DISC_Z + 6)
cou -= cylz(4.6, DISC_Z - 1, DISC_Z + 6, 0, 13.6)                              # R8 : passage Ø9,2 (15 fils 26 AWG + fil de tirage)
cou += box(-5, 5, -8, 8, DISC_Z + 5, PIV_Z + 7)
cou -= cylz(2.6, DISC_Z + 2, PIV_Z + 8)                                        # accès tournevis à la vis du palonnier
cou -= cylx(4.0, 3.0, 6, 0, PIV_Z) + box(3.0, 6, -2.9, 2.9, PIV_Z - 20, PIV_Z)   # palonnier simple (face +x)
# v1.11 : poche ouverte vers le haut → le palonnier reste vissé sur S1 (dans la tête) et entre par le dessus quand on pose la tête
cou -= box(3.0, 6, -4.2, 4.2, PIV_Z, PIV_Z + 9) + box(1.6, 6, -2.8, 2.8, PIV_Z - 2.8, PIV_Z + 9)   # + tête de la vis du palonnier
boss = cylx(5.0, -14.5, -5, 0, PIV_Z) + hull(box(-14.5, -5, -0.01, 0.01, PIV_Z - 7.1, PIV_Z - 7.0), cylx(5.0, -14.5, -5, 0, PIV_Z))   # axe en goutte (sans support)
cou += boss
cou -= cylx(2.3, -16, 6, 0, PIV_Z)
parts['cou_GRIS'] = (cou, 'gris', 'tel_quel')

# =================================================================== TÊTE (repère tête : avant y=0 → arrière y=100, z=0 dessous)
HW, HH, HD, HR = 168.0, 132.0, 100.0, 46.0
ZCH = HH / 2
CH = 6.0                                        # biseau 45° de la face avant (imprimée face sur le plateau)
def head_solid(off):
    return hull(slab_xz(rr(HW - 2 * CH - 2 * off, HH - 2 * CH - 2 * off, HR - CH - off * 0.5), off, off + 0.01, ZCH),
                slab_xz(rr(HW - 2 * off, HH - 2 * off, HR - off), CH + off * 0.42, HD + (1 if off else 0), ZCH))
head = head_solid(0) - head_solid(2.6)
# face noire (insert) + logements écrans
VW, VH, VR, VZ = 148.0, 108.0, 34.0, 64.0
EYE_Z, EYE_X, MOUTH_Z = 80.0, 37.0, 32.0
head -= slab_xz(rr(VW, VH, VR), -1, 1.6, VZ)   # v1.18 : sans jeu (visage 3 couleurs imprimé d'un coup → plus de liseré)
# v1.12 : yeux VISSÉS comme le TamaPoke 1.43 de matt (testé sur sa carte). L'œil entre par l'AVANT dans une fenêtre Ø46,4,
# ses 4 entretoises laiton (M2, 4 mm) se posent sur 4 bras ; 4 vis M2×5 par l'arrière. Cotes lues dans TamaPoke_case_1.43in_AMOLED.3mf :
# trous à (±16,25 ; −11,5) côté USB-C et (±15,75 ; +11,6) à l'opposé, vitre → bout des entretoises 10,18 mm.
EYE_GLASS_Y = 1.2                                   # face avant de la vitre : 1,2 en retrait dans la lunette grise (marge ±1 si les entretoises varient)
EYE_ARM_Y = EYE_GLASS_Y + 10.18                     # appui des entretoises
EYE_ARM_T = 2.5                                     # épaisseur des bras (vis M2×5 : 2,5 dans le bras + 2,5 dans l'entretoise)
EYE_HOLES = ((16.25, -11.5), (-16.25, -11.5), (15.75, 11.6), (-15.75, 11.6))   # (dx, dz) ; USB-C en bas
for sx in (-1, 1):
    head += cyly(26.0, 2.0, EYE_ARM_Y + EYE_ARM_T, sx * EYE_X, EYE_Z)
    head -= cyly(AMOLED_D / 2 + 0.2, -1, 20, sx * EYE_X, EYE_Z)
head += slab_xz(rr(MOUTH['w'] + 6, MOUTH['h'] + 6, 4), 2.0, 14.6, MOUTH_Z)      # v1.9c : profondeur figée à 14,6 (porte la colonne haute du servo S1)
# v1.12b : la bouche aussi est VISSÉE comme les yeux. Elle entre par l'AVANT (logement ouvert 55,6 × 32,0), ses 4 entretoises laiton M2
# se posent sur 4 bras, 4 vis M2×5 par l'arrière. Entretoises (plan Waveshare + photo de matt) : 40,75 × 25,00 d'entraxe,
# à 8,7 du bord USB-C du PCB et 3,05 de l'autre bord → x −17,6 (côté USB-C, à −x) et +23,15 ; z ±12,5. Trous oblongs ±0,5 en x.
MOUTH_GLASS_Y = 2.0                                 # face avant du cadre noir : 0,4 derrière le visage noir
MOUTH_ARM_Y = MOUTH_GLASS_Y + 12.3                  # appui des entretoises : vitre → dos PCB 8,3 (mesure de matt 6,7 + PCB 1,6) + entretoises 4
MOUTH_ARM_T = 2.5
MOUTH_POSTS = [(x, z) for x in (-17.6, 23.15) for z in (-12.5, 12.5)]
head += slab_xz(rr(MOUTH['w'] + 6, MOUTH['h'] + 6, 4), 14.6, MOUTH_ARM_Y + MOUTH_ARM_T, MOUTH_Z)
head -= slab_xz(rr(MOUTH['w'] + 0.6, MOUTH['h'] + 0.6, 1.3), -1, 20, MOUTH_Z)
MOUTH_ARMS = M()
for x, z in MOUTH_POSTS:
    sz = 1 if z > 0 else -1
    arm = box(x - 2.2, x + 2.2, MOUTH_ARM_Y, MOUTH_ARM_Y + MOUTH_ARM_T, MOUTH_Z + min(z - sz * 2.0, z + sz * 5.0), MOUTH_Z + max(z - sz * 2.0, z + sz * 5.0))
    MOUTH_ARMS += arm - hull(cyly(1.2, MOUTH_ARM_Y - 1, MOUTH_ARM_Y + MOUTH_ARM_T + 1, x - 0.5, MOUTH_Z + z),
                             cyly(1.2, MOUTH_ARM_Y - 1, MOUTH_ARM_Y + MOUTH_ARM_T + 1, x + 0.5, MOUTH_Z + z))
head += MOUTH_ARMS                                  # bras de 4,4 enracinés dans la paroi haute/basse, à 0,3 des barrettes
# v1.5 : clips souples à la place de la colle. Chaque doigt (1,4 mm, libre sur 9 mm) plie de 0,7 mm et
# son crochet passe derrière le PCB. Démontage : écarter le doigt avec un tournevis plat.
def clip(r_in, t_half, y_catch, y_base=3.9, t=1.4, ramp=0.95):
    """Doigt + crochet en repère local (radial = +x, tangentiel = z, axe = y) ; renvoie (à retirer, à ajouter)."""
    cut = box(r_in - 0.3, r_in + 3.0, y_base, y_catch + 8, -t_half - 0.8, t_half + 0.8)
    finger = box(r_in, r_in + t, y_base - 0.1, y_catch + 0.7 + ramp, -t_half, t_half)
    # appui à 45° (v1.6 : plus de dessous plat, Bambu le voyait comme une zone flottante) ; le bord du PCB (jeu 0,3) touche à y_catch + 0,3
    # rampe d'entrée : 0,7 de saillie sur 'ramp' de hauteur (v1.7b : plus haute pour les yeux → insertion plus douce)
    hook = hull(box(r_in - 0.7, r_in + t, y_catch + 0.7, y_catch + 0.71, -t_half, t_half), box(r_in, r_in + t, y_catch, y_catch + 0.7 + ramp, -t_half, t_half))
    return cut, finger + hook
def place(m, ang, cx, cz):
    return m.rotate([0, -ang, 0]).translate([cx, 0, cz])
# bras des yeux : même tracé que les bras du TamaPoke (4,4 de large, parallèles à l'axe de l'USB-C, donc verticaux ici),
# du trou + 3 mm vers le centre jusque dans la paroi (r 23,2 → 26). Porte-à-faux au-dessus de la fenêtre, comme dans le TamaPoke
# → supports arborescents « sur le plateau uniquement » sous ces 8 bras (ils passent par la fenêtre de l'œil).
EYE_ARMS = M()
for sx in (-1, 1):
    cx = sx * EYE_X
    for dx, dz in EYE_HOLES:
        sz = 1 if dz > 0 else -1
        arm = box(cx + dx - 2.2, cx + dx + 2.2, EYE_ARM_Y, EYE_ARM_Y + EYE_ARM_T, EYE_Z + dz - sz * 3.0, EYE_Z + dz + sz * 9.0) if sz > 0 else \
              box(cx + dx - 2.2, cx + dx + 2.2, EYE_ARM_Y, EYE_ARM_Y + EYE_ARM_T, EYE_Z + dz - 9.0, EYE_Z + dz + 3.0)
        arm = (arm ^ cyly(25.9, EYE_ARM_Y - 1, EYE_ARM_Y + EYE_ARM_T + 1, cx, EYE_Z)) - cyly(1.2, EYE_ARM_Y - 1, EYE_ARM_Y + EYE_ARM_T + 1, cx + dx, EYE_Z + dz)
        EYE_ARMS += arm
head += EYE_ARMS
for sx in (-1, 1):
    head -= box(sx * EYE_X - 7, sx * EYE_X + 7, 5.5, 20, EYE_Z - 27.5, EYE_Z - 20)   # encoche : USB-C de l'œil (en bas) accessible
MOUTH_BACK = MOUTH_GLASS_Y + MOUTH['t'] + MOUTH_PCB[2]                        # dos du PCB de la bouche
# v1.9c : encoche dans le cadre de la bouche pour la fiche USB-C + câble (test de matt : l'écran ne rentrait pas à fond).
# Montage : bouche à l'horizontale, USB-C à droite vu de face. Encoche des 2 côtés (rien ne gêne) → pas de piège gauche/droite.
USB_Z = 15.0                                                                  # hauteur de l'encoche (surmoulage USB-C ≈ 12,5 + jeu)
for sx in (-1, 1):
    head -= box(min(sx * (MOUTH['w'] / 2 - 1), sx * (MOUTH['w'] / 2 + 6)), max(sx * (MOUTH['w'] / 2 - 1), sx * (MOUTH['w'] / 2 + 6)),
                MOUTH_GLASS_Y, 20, MOUTH_Z - USB_Z / 2, MOUTH_Z + USB_Z / 2)

# lumière : auréole sur le dessus (17 LED) = paroi amincie le long de la courbe du crâne
halo = (slab_xz(rr(HW - 2 * THIN, HH - 2 * THIN, HR - THIN), 63, 77, ZCH) - slab_xz(rr(HW - 5.4, HH - 5.4, HR - 2.7), 62, 78, ZCH)) ^ box(-72, 72, 60, 80, 100, 140)
head -= halo
for k in range(1, 5):
    o = THIN + 0.42 * k
    head -= (slab_xz(rr(HW - 2 * o, HH - 2 * o, HR - o), 77 + 0.4 * (k - 1), 77 + 0.4 * k, ZCH) - slab_xz(rr(HW - 5.4, HH - 5.4, HR - 2.7), 62, 80, ZCH)) ^ box(-72, 72, 60, 80, 100, 140)
# R2 : micros INMP441 (carte ronde Ø14, mesurée par matt) sur les arrondis du dessus, centre libre pour le NFC.
# v1.12b : la carte glisse par l'AVANT (visage retiré ; l'arrière est barré par le rail de l'auréole) dans 2 rainures (extrudées en y = imprimables sans support), côté SANS puce contre
# la paroi, trou du micro en face d'un trou Ø2,5 ; la barrette 6 broches dans l'axe avant-arrière (entre les rainures).
MIC_Y, MIC_TH = 40.0, 25.8                          # centre de la carte (y), angle de la normale (° depuis la verticale)
MIC_PCB_R, MIC_PCB_T = 7.0, 1.6
def mic_local():
    """Repère local : +z = vers l'extérieur, z=0 = surface intérieure au centre ; renvoie (à ajouter, à retirer)."""
    f = -0.8                                        # face de la carte (la paroi courbe redescend de 0,6 au bord de la carte)
    g0, g1 = f - MIC_PCB_T - 0.15, f              # rainure
    add = M()
    for sx in (-1, 1):
        xr = (min(sx * 6.3, sx * 9.0), max(sx * 6.3, sx * 9.0))
        add += hull(box(*xr, -8.0, 5.0, g0 - 1.2, 3.0), box(*xr, -8.0 - (1.2 - g0), -7.99 - (1.2 - g0), 1.2, 3.0))  # rail, départ en biseau 45°
    add += hull(box(-9, 9, -8.0, 5.0, f, 3.0), box(-9, 9, -9.0, -8.0, 0.2, 3.0))                          # appui plat contre la paroi
    cut = U(*[box(min(sx * 6.3, sx * 7.25), max(sx * 6.3, sx * 7.25), -(MIC_Y - 28.5), 3.05, g0, g1) for sx in (-1, 1)])   # rainures (butée arrière à y +3,05) ; rien avant y 28,5 (languette du visage)
    cut += box(-6.3, 6.3, -(MIC_Y - 28.5), 7.3, g0 - 1.3, f)                                                   # passage de la carte et de la puce
    cut += cylz(1.25, -3.0, 5.0)                                                                       # trou du micro
    return add, cut
for sx in (-1, 1):
    a, c = mic_local()
    cxz = (sx * (HW / 2 - HR), HH - HR)               # centre de l'arrondi
    r_in = HR - 2.6
    px, pz = cxz[0] + sx * r_in * math.sin(math.radians(MIC_TH)), cxz[1] + r_in * math.cos(math.radians(MIC_TH))
    T = lambda m: m.rotate([0, sx * MIC_TH, 0]).translate([px, MIC_Y, pz])
    head += T(a) ^ head_solid(0)
    head -= T(c)
# fente du cou + colonnes du servo d'inclinaison S1 (glissé par le dos, vissé en x)
head -= hull(cylz(7.5, -1, 4, 0, YP - 19.0), cylz(7.5, -1, 4, 0, YP + 19.0))   # v1.15 : fente allongée de 4,5 par bout (tige du cou renforcée, ±26°)
POST = 5.0
S1_HOUSE = POST + 2.2; S1_TABTOP = S1_HOUSE + (MG['C'] - MG['F'] - MG['TAB'])
lowc = hull(box(S1_HOUSE + 2, S1_TABTOP, 15, YP + 6.6, 2.0, 2.1), box(S1_HOUSE + 2, S1_TABTOP, 15 + 13.5, YP + 6.6, ZP - MG['SHAFT'] - 0.01, ZP - MG['SHAFT']))
upc = hull(box(S1_HOUSE + 2, S1_TABTOP, 14.5, 14.6, MOUTH_Z + 16.5, MOUTH_Z + 18.9), box(S1_HOUSE + 2, S1_TABTOP, 24.5, YP + 6.6, ZP + MG['B'] - MG['SHAFT'], MOUTH_Z + 18.9))
head += lowc + upc
IR = [(-50.0, 24.0), (50.0, 24.0)]                                            # R4 : récepteur IR + LED IR 5 mm
# v1.18 : trous IR BOUCHÉS (matt : « je ferai un trou si j'installe » → Ø5,2 à x ±50, 24 mm du bas du visage)
head -= cylx(0.9, S1_HOUSE, S1_TABTOP + 1, YP, ZP - MG['SHAFT'] - 2.4) + cylx(0.9, S1_HOUSE, S1_TABTOP + 1, YP, ZP + MG['B'] - MG['SHAFT'] + 2.4)
# palier passif côté −x (fente en U ouverte vers le bas)
brg = hull(box(-15, -5.3, 15, 75, 2.0, 2.1), box(-15, -5.3, 15 + 27.4, 75, 29.9, 30))   # v1.18 : prolongé jusqu'à y 75 (appui de la vis-verrou)   # face à 0,3 du poteau : la tête ne peut pas glisser en x
brg -= cylx(5.3, -16, -4, YP, ZP) + hull(box(-16, -4, YP - 5.3, YP + 5.3, ZP - 0.01, ZP), box(-16, -4, YP - 5.3, YP + 5.3 + ZP, 0, 0.01))   # v1.18 : dos du U à 45° sous l'axe (sans support)
brg += hull(box(-15, -5.3, YP + 5.6, 75, 2.0, 2.6), box(-15, -5.3, 74.99, 75, 2.0, 2.6 + 75 - YP - 5.6))   # v1.18 : coin à 45° posé sur le fond → la vis-verrou traverse de la matière de y 67 à 75
head += brg
# v1.13 : le fond de la tête bloquait l'axe gauche du cou (Ø10, x −14,5…−5) quand on pose la tête d'aplomb → fond ouvert sous le palier
head -= box(-16.3, -3.8, YP - 5.6, YP + 5.6, -1, 2.7)
# ---- réservations pour les évolutions (v1.3)
CAM_Z = 69.0                                                                   # R1 : objectif caméra (v1.18h : le NEZ, collée sur la carte debout)
head -= cyly(5.0, -1, 3, 0, CAM_Z)                                             # v1.18h : Ø10 (objectif à ~2 mm derrière le visage)
# v1.18h : glissière XIAO entre les yeux supprimée (carte ESP32-S3-CAM debout derrière le front, voir support_camb)
for sx in (-1, 1):                                                             # R3 : 2 aimants sous le dessus du crâne (chapeaux)
    head += hull(cylz(5.0, HH - 7.0, HH - 1.0, sx * 40, 30), box(sx * 40 - 0.05, sx * 40 + 0.05, 22.9, 23.0, HH - 7.0, HH - 1.0)) ^ head_solid(0.01)   # goutte vers l'avant (sans support)
    head -= cylz(MAG_D / 2, HH - 1.6 - MAG_H - 2.2, HH - 1.6, sx * 40, 30)   # v1.18 : peau ≥ 1,2 au-dessus de l'aimant
# R5 : bande amincie à 1,2 mm derrière l'auréole (feuille de cuivre tactile), plafond en escalier 45°
TB0, TB1 = 80.0, 91.0
head -= (slab_xz(rr(HW - 2.4, HH - 2.4, HR - 1.2), TB0, TB1, ZCH) - slab_xz(rr(HW - 5.4, HH - 5.4, HR - 2.7), TB0 - 1, TB1 + 3, ZCH)) ^ box(-55, 55, 70, 100, 100, 140)
for k in range(1, 4):
    o = 1.2 + 0.42 * k
    head -= (slab_xz(rr(HW - 2 * o, HH - 2 * o, HR - o), TB1 + 0.4 * (k - 1), TB1 + 0.4 * k, ZCH) - slab_xz(rr(HW - 5.4, HH - 5.4, HR - 2.7), TB0 - 1, TB1 + 3, ZCH)) ^ box(-55, 55, 70, 100, 100, 140)
# v1.4 : cerveau ESP32-S3-DevKitC-1 (69 × 25,5) couché au fond de la tête, à gauche, retourné (broches vers le haut).
# Glissé par l'arrière dans 2 rails à rainure ; les 2 USB-C sortent par une fenêtre du dos → tête testable seule.
DK_X, DK_Z, DK_Y0, DK_Y1 = -43.0, 12.0, 21.0, 94.0          # axe, dessous du PCB, rails (v1.18 : rails 3 mm plus loin vers l'avant, la carte entre plus profond : les USB-C ne touchent plus le dos)
for sx in (-1, 1):
    f = DK_X + sx * 13.05                                                       # face intérieure du rail (jeu 0,3)
    x0, x1 = (f, f + sx * 3.0) if sx > 0 else (f + sx * 3.0, f)
    rail = hull(box(x0, x1, DK_Y0, DK_Y1, 2.0, DK_Z + 3.4), box(x0, x1, DK_Y0 - (DK_Z + 1.4), DK_Y1, 2.0, 2.7))   # départ en biseau 45° (imprimé debout)
    gx0, gx1 = (f - 0.01, f + 1.5) if sx > 0 else (f - 1.5, f + 0.01)
    rail -= hull(box(gx0, gx1, DK_Y0 - 1, DK_Y1 + 1, DK_Z - 0.2, DK_Z + 1.8), box(min(f, f + sx * 0.01), max(f, f + sx * 0.01), DK_Y0 - 1, DK_Y1 + 1, DK_Z - 1.7, DK_Z + 3.3))
    head += rail ^ head_solid(0.01)
# v1.12f (repris en v1.15) : réservation du bouton « bisou » (Ø22,4) au centre du dessus : rainure creusée de l'INTÉRIEUR,
# peau de 0,6 dehors (invisible) ; le jour venu, découper le disque au cutter / forêt étagé.
# v1.18 : réserve du bouton « bisou » SUPPRIMÉE (matt : « ça fait jouet »).
# colonnes d'angle à aimants pour le dos (collées à la paroi dans les arrondis, imprimées dans l'axe)
EAR_Y = 50.0                                     # oreilles au milieu des flancs
MAGS = [(sx * 64, z) for sx in (-1, 1) for z in (20, HH - 20)]
for x, z in MAGS:
    if z < HH / 2:
        head += cyly(7.5, 2.0, HD, x, z) ^ head_solid(0)
    else:
        # v1.12f (repris en v1.15) : les colonnes du HAUT bloquaient le ruban de l'auréole (bouts du rail juste au-dessus,
        # y 64-76). Elles s'arrêtent derrière le rail (début en pente 45° depuis la paroi) ; le bout avant (y < 22) reste dans le visage.
        sxm, d = (1 if x > 0 else -1), 7.0 * 0.7071
        col = cyly(7.5, 2.0, 22.0, x, z) + hull(cyly(7.5, 88.0, HD, x, z), cyly(0.5, 72.0, HD, x + sxm * d, z + d))   # v1.18 : pente < 45°
        head += (col - halo) ^ head_solid(0)   # v1.18 : la colonne ne fait pas d'ombre derrière la peau de l'auréole
    head -= cyly(MAG_D / 2, HD - MAG_H, HD + 1, x, z)
# oreilles : trou de câble + 2 aimants de chaque côté
for sx in (-1, 1):
    head -= cylx(3.3, HW / 2 - 4, HW / 2 + 1, EAR_Y, ZCH) if sx > 0 else cylx(3.3, -HW / 2 - 1, -HW / 2 + 4, EAR_Y, ZCH)
HEAD_T = lambda m: m.translate([0, -YP, HEAD_Z])                                # tête → global (pivot au-dessus de l'axe)
# l'avant de la tête doit regarder +y : le repère tête a l'avant en y=0 → on retourne
def head_to_global(m): return m.mirror([0, 1, 0]).translate([0, YP, HEAD_Z])
# auréole : rail courbe sous le crâne (17 LED en v1.9b : arrêté au-dessus des colonnes à aimants), v1.16c : seul le flanc avant reste (escalier à 45°, tête face en bas),
# canal ouvert côté intérieur
ob = THIN + LED_GAP + LED_EP; of = ob - LED_PCB - LJ; ow = ob + 1.5; ya, yb = 70 - LED_W / 2, 70 + LED_W / 2
def shell_xz(o0, o1, y0, y1): return slab_xz(rr(HW - 2 * o0, HH - 2 * o0, HR - o0), y0, y1, ZCH) - slab_xz(rr(HW - 2 * o1, HH - 2 * o1, HR - o1), y0 - 1, y1 + 1, ZCH)
# v1.16c (demande de matt, photo de sa coque découpée) : PLUS de rail ni de couvercle. La plaque intérieure (dos du rail) et le flanc
# arrière fermaient le canal : imprimés en pont, ils demandaient des supports impossibles à retirer. Il ne reste que le flanc avant
# (escalier 45°, pousse depuis la paroi) : le canal est ouvert côté intérieur, le ruban (LED vers la paroi amincie) se pose dans
# le canal et tient par quelques points de colle chaude. Imprimable sans aucun support.
dd = ow - 2.5
rail_h = M()
for k in range(8):                                                                                # flanc avant en escalier à 45° (pousse depuis la paroi)
    rail_h += shell_xz(2.5, 2.5 + dd * (k + 1) / 8, ya - LJ - 1.4 - dd + dd * k / 8, ya - LJ - 1.4 - dd + dd * (k + 1) / 8 + 0.01)
rail_h += shell_xz(2.5, ow, ya - LJ - 1.4, ya - LJ)
rail_h ^= box(-72, 72, 40, 90, HH - 11.5, 140)                                                 # v1.9b : s'arrête au-dessus des colonnes à aimants du dos (z ≤ 119,5)
head += rail_h
# v1.11 : VISAGE SÉPARÉ (demande de matt : une erreur d'écran ne coûte plus que le visage). La tête est coupée à y = SPLIT.
# Le visage (yeux, bouche, caméra, IR) porte une languette de 6 mm qui entre dans la coque et s'y clipse (8 bossages de 0,5
# dans une rainure à 45°). Les écrans n'ont plus de fiche USB-C : 2 fils soudés par écran, qui partent vers l'arrière.
SPLIT, TG_J, TG_T, TG_L = 22.0, 0.25, 1.6, 8.0          # coupe, jeu languette/paroi, épaisseur, longueur (v1.12d : 6 → 8 pour des doigts souples)
def ring_xz(o0, o1, y0, y1): return slab_xz(rr(HW - 2 * o0, HH - 2 * o0, HR - o0), y0, y1, ZCH) - slab_xz(rr(HW - 2 * o1, HH - 2 * o1, HR - o1), y0 - 1, y1 + 1, ZCH)
# colonne de renfort du support haut du servo S1 (il ne tenait que par le logement de la bouche)
head += box(S1_HOUSE + 2, S1_TABTOP, SPLIT, SPLIT + 4.0, 2.0, MOUTH_Z + 18.9)
# S1 : la patte basse se glisse sous une griffe (le tournevis n'atteint pas la vis basse, le coin arrondi gêne) ;
# seule la vis haute reste (M2, tournevis le long de x, chemin libre). Butée avant pour la patte.
S1T0, S1T1 = ZP - MG['SHAFT'] - (MG['A'] - MG['B']) / 2, ZP - MG['SHAFT']           # z de la patte basse (11,25 → 16,1)
head += box(S1_TABTOP + 0.2 + MG['TAB'], S1_TABTOP + 2.4 + MG['TAB'], YP - MG['D'] / 2 - 1.5, YP + MG['D'] / 2 - 2.0, S1T0 - 1.6, S1T1 - 0.1)   # griffe
head += box(S1_HOUSE + 2, S1_TABTOP + 2.4 + MG['TAB'], YP - MG['D'] / 2 - 1.5, YP + MG['D'] / 2 - 2.0, S1T0 - 1.6, S1T0 - 0.2)   # pont sous la patte
head += box(S1_TABTOP, S1_TABTOP + 2.4 + MG['TAB'], YP - MG['D'] / 2 - 1.5, YP - MG['D'] / 2 - 0.1, S1T0 - 1.6, S1T1 - 0.1)       # butée avant
_yb, _w = YP - MG['D'] / 2 - 1.5, 2.4 + MG['TAB']                                    # v1.18 : gousset 45° sous la butée et le pont (sans support)
head += hull(box(S1_TABTOP, S1_TABTOP + _w, _yb, _yb + 0.01, S1T0 - 1.6, S1T1 - 0.1), box(S1_TABTOP - 0.01, S1_TABTOP, _yb - _w, _yb, S1T0 - 1.6, S1T1 - 0.1))
# S1 : verrou du palier gauche (1 vis M3×40 par l'arrière, sous l'axe du cou) → la tête ne peut plus se soulever
LOCK_X, LOCK_Z = -10.0, ZP - 9.0
head -= cyly(1.7, 38.0, 75.1, LOCK_X, LOCK_Z) + cyly(1.3, 24.0, 38.5, LOCK_X, LOCK_Z)   # passage Ø3,4 ; avant-trou Ø2,6 (vis autotaraudeuse) ; v1.18 : tête sur la face y 75 → vis M3×50
# v1.12d : S1 vissé aussi en bas (demande de matt : au test 14a le servo bougeait). Avant-trou Ø1,8 dans la colonne basse
# en face du trou de la patte basse + passage Ø2,4 dans la griffe → vis d'origine du MG90S (2 × 8) par la griffe. La griffe reste.
head -= cylx(0.9, S1_HOUSE, S1_TABTOP + 1, YP, ZP - MG['SHAFT'] - 2.4) + cylx(1.2, S1_TABTOP, S1_TABTOP + 2.4 + MG['TAB'] + 1, YP, ZP - MG['SHAFT'] - 2.4)
# v1.18h (16 déc., matt : « je commande plus rien ») : la caméra OV3660 a une nappe d'1 cm → elle est COLLÉE sur le capot
# métal du module ESP (montage d'origine de la carte) et la carte ESP32-S3-CAM (67,6 × 28,1) est DEBOUT juste derrière le
# visage, entre les yeux : module (et caméra) EN BAS = la caméra fait le NEZ de Claudy (z CAM_Z, trou Ø10), USB-C en haut,
# broches vers l'arrière (5 V / GND au bout USB, en haut). Tout est dans la pièce visage (y < SPLIT), imprimée face au plateau.
# Tenue sans colle : en haut, les 2 coins côté USB (libres : trous de fixation) dans 2 fentes (lèvres avant + arrière) ;
# en bas, la carte pose sur 2 appuis d'angle, une butée arrière au centre la retient, la caméra coincée contre le visage fait butée avant.
# Montage : pousser le haut dans les fentes (6 mm de course), rentrer le bas par-dessus la butée arrière, laisser descendre.
# Les bossages des yeux sont arasés à |x| < 14,85 (les vis des yeux sont à |x| ≈ 21).
# v1.18k (19 déc., carte GOOUUU ESP32-S3-CAM V1.5 mesurée par matt) : circuit 62,7 (pas 67,6), 67,7 hors tout,
# l'antenne du module dépasse de ~4,4 sous le circuit, USB-C +0,7 en haut. Sur sa photo, l'objectif est à ~12 mm du bord
# côté antenne et ~1,2 mm hors axe → carte décalée de CAMB_DX pour garder l'objectif au centre du nez.
# Le socle central de la butée arrière (devant, sous l'antenne) est supprimé : appuis d'angle prolongés vers le bas + pont
# DERRIÈRE le plan du circuit (l'antenne est devant) qui porte la butée arrière.
CAMB_L, CAMB_W, CAMB_T = 62.7, 28.1, 1.6
CAMB_ANT = 4.5                                      # antenne qui dépasse sous le circuit (mesure 4,3-4,4)
CAMB_DX = 1.2                                       # centre de la carte en x (objectif hors axe sur la carte)
CAMB_YF = 12.8                                      # face avant du PCB (yeux : 1,2..12,4 ; module 3,2 → 9,6 ; caméra collée devant)
CAMB_Z0 = CAM_Z - 12.0                              # bas du circuit (57,0) ; bout de l'antenne 52,5 (bouche ≤ 50,7)
CAMB_Z1 = CAMB_Z0 + CAMB_L                          # haut (119,7)
CAMB_YB = CAMB_YF + CAMB_T                          # dos du PCB
CAMB_LIFT = 9.0                                     # course de montage (v1.18k : 9, l'antenne doit passer par-dessus la butée)
def support_camb():
    r = M(); hx = CAMB_W / 2
    for sx in (-1, 1):
        xa, xb = sorted((sx * (hx - 2.6), sx * (hx + 2.4)))                       # fentes du haut (coins côté USB)
        col = box(xa, xb, 2.0, CAMB_YB + 1.8, CAMB_Z1 - 2.5, CAMB_Z1 + CAMB_LIFT + 1.5)
        ga, gb = sorted((sx * (hx - 2.7), sx * (hx + 0.35)))
        col -= box(ga, gb, CAMB_YF - 0.2, CAMB_YB + 0.25, CAMB_Z1 - 3.0, CAMB_Z1 + CAMB_LIFT + 0.3)
        r += col
        xa, xb = sorted((sx * (hx - 3.5), sx * (hx + 0.4)))                       # appuis du bas (coins, hors de l'antenne ±9)
        r += box(xa, xb, 2.0, CAMB_YB + 0.25, CAMB_Z0 - 5.0, CAMB_Z0)
    r += box(-hx - 0.4, hx + 0.4, CAMB_YF + 0.5, CAMB_YB + 6.0, CAMB_Z0 - 5.0, CAMB_Z0 - 1.5)   # pont derrière l'antenne
    r += hull(box(-4.0, 4.0, CAMB_YB + 0.3, CAMB_YB + 1.3, CAMB_Z0 - 5.0, CAMB_Z0 + 2.5),   # butée arrière : face avant d'aplomb, dos en pente 45°
              box(-4.0, 4.0, CAMB_YB + 0.3, CAMB_YB + 6.0, CAMB_Z0 - 5.0, CAMB_Z0 - 0.3))
    r = r.translate([CAMB_DX, 0, 0])
    # logement en U (ouvert en haut) qui centre la caméra sur le trou du nez ; v1.18k : ±0,7 de jeu en x, 1,2 en dessous
    r += (box(-6.5, 6.5, 2.0, 6.0, CAM_Z - 7.0, CAM_Z + 4.6) - box(-4.8, 4.8, 1.9, 6.1, CAM_Z - 5.3, CAM_Z + 4.7))
    return r ^ head_solid(0.01)
head = head - (box(CAMB_DX - CAMB_W / 2 - 0.8, CAMB_DX + CAMB_W / 2 + 0.8, 2.0, CAMB_YB + 3, CAMB_Z0 - 6.0, CAMB_Z1 + 2) ^ head_solid(2.6))   # arase les bossages des yeux (pas la paroi)
head += support_camb()
camb_board = box(-CAMB_W / 2, CAMB_W / 2, CAMB_YF, CAMB_YB, CAMB_Z0, CAMB_Z1)
env_camb = U(camb_board,
             box(-9.5, 8.5, CAMB_YF - 3.2, CAMB_YF, CAMB_Z0 - CAMB_ANT, CAMB_Z0 + 25.5),     # module ESP (photo : 0,5 hors axe) + antenne
             box(-11.0, 11.0, CAMB_YF - 3.3, CAMB_YF, CAMB_Z1 - 8.0, CAMB_Z1 + 0.8),         # 2 USB-C (en haut)
             box(-CAMB_W / 2 + 3.0, CAMB_W / 2 - 3.0, CAMB_YF - 2.0, CAMB_YF, CAMB_Z0 + 25.5, CAMB_Z1 - 8.0),   # composants avant
             box(11.3, CAMB_W / 2, CAMB_YB, CAMB_YB + 11.0, CAMB_Z0 + 0.5, CAMB_Z1 - 10.5),  # barrettes + broches au dos (bords ; photo : finissent à 11 du bord USB)
             box(-CAMB_W / 2, -11.3, CAMB_YB, CAMB_YB + 11.0, CAMB_Z0 + 0.5, CAMB_Z1 - 10.5)).translate([CAMB_DX, 0, 0])
env_camb = env_camb + box(-4.1, 4.1, 2.7, CAMB_YF - 3.2, CAM_Z - 4.1, CAM_Z + 4.1)       # caméra collée sur le capot
face = head ^ box(-100, 100, -5, SPLIT, -5, HH + 5)
face -= (upc - box(-100, 100, -5, 14.6, -5, HH + 5)).offset(0.05) if hasattr(upc, 'offset') else upc - box(-100, 100, -5, 14.6, -5, HH + 5)   # v1.12 : morceau de la colonne haute de S1 resté sur le visage (lame de 0,7 au-dessus de la bouche)
head = head - box(-100, 100, -5, SPLIT, -5, HH + 5)
inner = head - ring_xz(0, 2.6, SPLIT, HD + 2)                                     # tout ce qui dépasse de la paroi intérieure de la coque
keep_out = U(*[inner.translate([dx, 0, dz]) for dx in (-0.6, 0, 0.6) for dz in (-0.6, 0, 0.6)])
band = ring_xz(2.4, 2.6 + TG_J + TG_T, SPLIT - 0.6, SPLIT)                       # épaississement intérieur du bord du visage
for k in range(8):                                                                # dessous en escalier à 45° (le visage s'imprime face en bas)
    o1 = 2.6 + (TG_J + TG_T) * (k + 1) / 8
    band += ring_xz(2.4, o1, SPLIT - 0.6 - (TG_J + TG_T) * (8 - k) / 8, SPLIT - 0.6 - (TG_J + TG_T) * (7 - k) / 8 + 0.01)
tongue = ring_xz(2.6 + TG_J, 2.6 + TG_J + TG_T, SPLIT - 0.1, SPLIT + TG_L)
OT = 2.6 + TG_J                                                                   # surface extérieure de la languette (offset depuis l'extérieur)
def lbox(wall, c, u0, u1, v0, v1, t0, t1):
    """Boîte en repère de paroi : u = vers l'extérieur depuis la languette, v = y, t = le long de la paroi autour de c."""
    if wall == 'haut':   return box(c + t0, c + t1, v0, v1, HH - OT + u0, HH - OT + u1)
    if wall == 'bas':    return box(c + t0, c + t1, v0, v1, OT - u1, OT - u0)
    if wall == 'droite': return box(HW / 2 - OT + u0, HW / 2 - OT + u1, v0, v1, c + t0, c + t1)
    return box(-HW / 2 + OT - u1, -HW / 2 + OT - u0, v0, v1, c + t0, c + t1)
# v1.12d : le test 11 de matt glissait sans claquer (bossage 0,5 sur une languette rigide, jeu 0,25 + 0,15 → presque rien
# ne s'accrochait). Chaque clip est maintenant un DOIGT SOUPLE : 2 fentes de 0,8 isolent 10 mm de languette (libre sur 8 mm),
# son bossage de 0,7 au bout plie le doigt de 0,45 (≈ 2 % de déformation, PLA OK) puis claque dans une rainure de la coque.
# Entrée en pente douce (0,7 sur 1,2), retenue à 45° : ça tient, et ça se déclipse en tirant avec un tournevis dans l'encoche.
SN_H, SN_W, SN_SLIT = 0.7, 8.0, 0.8                                                # hauteur du bossage, largeur, largeur des fentes
SN_TIP = SPLIT + TG_L                                                             # bout du doigt
SN_R0 = SN_TIP - 1.2 - 0.6 - SN_H                                                 # pied du flanc de retenue
def snap(wall, c):
    return hull(lbox(wall, c, -0.4, 0.0, SN_R0, SN_TIP, -SN_W / 2, SN_W / 2),
                lbox(wall, c, SN_H - 0.01, SN_H, SN_R0 + SN_H, SN_R0 + SN_H + 0.6, -SN_W / 2, SN_W / 2))
def snap_groove(wall, c, g=0.15):
    d = SN_H + g
    return hull(lbox(wall, c, -0.4, 0.01, SN_R0 - 0.1, SN_TIP + 0.3 + d, -SN_W / 2 - 0.3, SN_W / 2 + 0.3),
                lbox(wall, c, d - 0.01, d, SN_R0 - 0.1 + d, SN_TIP + 0.3, -SN_W / 2 - 0.3, SN_W / 2 + 0.3))
def snap_slits(wall, c):
    return U(*[lbox(wall, c, -TG_T - 0.3, 0.1, SPLIT, SN_TIP + 1, sx * 5.0, sx * 5.0 + sx * SN_SLIT) if sx > 0 else
               lbox(wall, c, -TG_T - 0.3, 0.1, SPLIT, SN_TIP + 1, -5.0 - SN_SLIT, -5.0) for sx in (-1, 1)])
SNAPS = [('haut', -22.0), ('haut', 22.0), ('bas', 30.0), ('bas', -22.0), ('droite', ZCH), ('gauche', ZCH)]
tongue -= keep_out
for wall, c in SNAPS:
    tongue += snap(wall, c) - keep_out
    tongue -= snap_slits(wall, c)
    head -= snap_groove(wall, c)
face += band + tongue
for wall, c in (('haut', 0.0), ('bas', 0.0)):                                     # 2 encoches pour glisser un tournevis plat et déclipser
    face -= lbox(wall, c, -0.2, TG_J + 1.0, SPLIT - 1.0, SPLIT + 0.01, -5, 5)
face = U(*[c for c in face.decompose() if c.volume() > 50])                     # éclats de languette isolés par les colonnes → retirés
# v1.18f : 4 passants de colliers sur le fond de la tête (faisceau du cou vers l'avant : écrans, caméra), x ±22.
# Repère pontet : z local = +y tête (vertical à l'impression, coque face au plateau), y local = +z tête (vers l'intérieur).
def pontet_fond(x, y): return pontet_mur().rotate([90, 0, 0]).mirror([0, 1, 0]).translate([x, y, 2.6])   # (x, y, z) → (x, z, y)
PONTETS_TETE = [(sx * 22.0, yy) for sx in (-1, 1) for yy in (35.0, 65.0)]
# v1.18g (16 déc., matt : « esp cam ? ») : carte ESP32-S3-CAM (67,6 × 28,1) À PLAT sous le dessus de la tête, glissée par
# l'arrière (dos ouvert) dans 2 rails à rainure le long de y (verticaux à l'impression : sans support), butée à l'avant
# (y = SPLIT, au plus près de la caméra : la nappe monte de la caméra au connecteur du milieu de la carte), cran de 0,4 à
# l'arrière. Composants libres des 2 côtés (9 mm dessous, 16 dessus).
for x, y in PONTETS_TETE:
    head += pontet_fond(x, y)
head = U(*[c for c in head.decompose() if c.volume() > 50])
parts['tete_visage_BLANC'] = (head_to_global(face), 'blanc', 'tete')
parts['tete_coque_BLANC'] = (head_to_global(head), 'blanc', 'tete')

visage = slab_xz(rr(VW, VH, VR), 0, 1.6, VZ)
rings = M()
for sx in (-1, 1):
    visage -= cyly(AMOLED_D / 2 + 0.3, -1, 3, sx * EYE_X, EYE_Z)                    # v1.12 : l'œil passe par l'avant à travers la lunette
    rings += cyly(29, 0, 1.6, sx * EYE_X, EYE_Z) - cyly(AMOLED_D / 2 + 0.3, -1, 3, sx * EYE_X, EYE_Z)
visage -= slab_xz(rr(MOUTH['w'] + 0.6, MOUTH['h'] + 0.6, 1.3), -1, 3, MOUTH_Z)              # v1.12b : la bouche passe par l'avant
visage -= rings
visage -= cyly(5.0, -1, 3, 0, CAM_Z)                                           # R1 (v1.18h : Ø10, le nez)
# v1.18j (19 déc.) : plus de trous IR dans l insert CHARBON non plus (on voyait 2 points ivoire) → face noire pleine
parts['tete_visage_NOIR'] = (head_to_global(visage), 'noir', 'tete')
parts['tete_lunettes_GRIS'] = (head_to_global(rings), 'gris', 'tete')
bouchon = cylz(3.85, 0, 4.2) + cylz(3.95, 0, 0.4)                               # R1 : bouchon noir de l'objectif (à retirer en février)
parts['bouchon_camera_NOIR'] = (bouchon.rotate([90, 0, 0]).translate([0, YP, HEAD_Z + CAM_Z]), 'noir', 'tete')

dos = hull(slab_xz(rr(HW, HH, HR), HD, HD + 3.3, ZCH), slab_xz(rr(HW - 1.0, HH - 1.0, HR - 0.5), HD + 3.3, HD + 3.8, ZCH))   # v1.18 : chanfrein 0,5 (bord posé sur le plateau)
dos += slab_xz(rr(HW - 5.6, HH - 5.6, HR - 2.8), HD - 5, HD + 0.1, ZCH) - slab_xz(rr(HW - 9.6, HH - 9.6, HR - 4.8), HD - 6, HD + 1, ZCH)
for x, z in MAGS:
    dos -= slab_xz(rr(HW - 5.6, HH - 5.6, HR - 2.8), HD - 5.1, HD + 0.1, ZCH) ^ cyly(9.0, HD - 6, HD + 0.2, x, z)   # dégagement de la lèvre
    dos -= cyly(MAG_D / 2, HD - 0.1, HD + MAG_H - 0.1, x, z)
for i in range(-3, 4):                                                         # grille du haut-parleur Ø40
    for j in range(-3, 4):
        if i * i + j * j <= 10:
            dos -= cyly(1.6, HD - 1, HD + 5, i * 5.5, ZCH + j * 5.5)
# v1.18 : passe-câble USB Ø8 du dos SUPPRIMÉ (matt : mise à jour par Wi-Fi ; secours USB en ouvrant le dos aimanté)
# v1.5 : haut-parleur Ø43 (Tyenaza 4 Ω 3 W) tenu sans colle par 3 clips contre la grille.
# Le crochet a un appui à 45° : il plaque la collerette quelle que soit son épaisseur autour de HP_RIM.
HP_D, HP_RIM = 40.0, 2.5                        # HP de matt « XLY 4Ω 3W D43 » : Ø39,9 mesuré (v1.7b) ; joint noir + lèvre roulée ≈ 2,5 mm de haut ; cosse entre 2 clips
def hp_clip(ang):
    r0 = HP_D / 2 + 0.15; c0 = HP_RIM - 0.2; th = 3.5            # repère local : radial +x, y' = hauteur au-dessus de la face intérieure
    cut = box(r0 - 0.2, r0 + 2.6, -3.0, 0.01, -th - 0.8, th + 0.8)                   # poche dans la plaque : doigt plus long, donc souple
    top = c0 + 1.2 + 2.6
    finger = box(r0, r0 + 1.2, -3.1, top, -th, th)                                 # v1.7b : doigt haut (≈ 9 mm libres)
    hook = hull(box(r0 - 1.2, r0 + 1.2, c0 + 1.2, c0 + 1.21, -th, th), box(r0, r0 + 1.2, c0, top, -th, th))   # crochet 1,2 mm vers l'intérieur, appui 45° sur la lèvre, rampe d'entrée
    f = lambda m: m.rotate([0, -ang, 0]).translate([0, 0, ZCH]).mirror([0, 1, 0]).translate([0, HD, 0])
    return f(cut), f(finger + hook)
for ang in (90.0, 210.0, 330.0):
    cut, add = hp_clip(ang)
    dos = dos - cut + add
# v1.18 : fenêtre des 2 USB-C de la DevKitC SUPPRIMÉE (matt : pas besoin, on ouvre le dos aimanté pour flasher)
# v1.7 : un seul ampli MAX98357A (HW-792, 19,2 × 17,8) clipsé sur le dos, à droite du HP : 2 fils courts vers le HP.
# Bornier vers le HP (sous les becs), connecteur 7 broches vers l'extérieur (broches soudées vers le haut).
MX_L, MX_W, MX_S = 19.2, 17.8, 3.0
# v1.18e (16 déc., matt : Wago aussi dans la tête) : l'ampli descend SOUS le HP (centré, z 30) pour laisser les flancs aux Wago.
MX_X0, MX_Z = -MX_L / 2, 30.0
def max_to_dos(m): return m.mirror([0, 1, 0]).translate([MX_X0, HD, MX_Z])
mx_add, mx_cut = berceau(MX_L, MX_W, MX_S, 1.6, 5.8, (10.0, 13.5), 19.6, 2.5,
                         pads=[(10.0, 13.5, -8.6, -6.4), (10.0, 13.5, 6.4, 8.6)])
dos = dos - max_to_dos(mx_cut) + max_to_dos(mx_add)
# v1.18e : 4 WAGO 221-415 (≈ 31 × 18 × 9,7) clipsés sur le dos : 2 × 5 V à droite (+x), 2 × GND à gauche, DEBOUT (31 en z),
# dos du Wago contre le dos de la tête, leviers vers l'intérieur (on câble dos ouvert), entrées tournées vers le centre
# (15 mm libres). Un logement = 3 parois + 2 crans de 0,5 au bord libre (entrée en pente). Imprimé avec le dos (face
# intérieure en l'air) : parois qui montent, sans support. Au-dessus du cerveau (z ≥ 36), entre les colonnes à aimants.
TW_L, TW_D, TW_T = 31.6, 18.4, 10.2
TW_X0, TW_Z = 51.5, (36.0, 36.0 + TW_L + 1.0)            # face des entrées (|x|), bas de chaque logement
def tete_wago(side):
    m = M(); xa, xb = TW_X0, TW_X0 + TW_D; ytop = HD - TW_T - 1.2; yr = HD - TW_T
    zs = TW_Z[0] - 1.6; ze = TW_Z[1] + TW_L + 1.6
    m += box(xb, xb + 1.6, ytop, HD + 0.1, zs, ze)                                             # paroi extérieure
    for za, zb in ((zs, TW_Z[0]), (TW_Z[0] + TW_L, TW_Z[1]), (TW_Z[1] + TW_L, ze)):              # bas, séparation, haut
        m += box(xa + 2, xb + 0.1, ytop, HD + 0.1, za, zb)
    for zw, sg in ((TW_Z[0], 1), (TW_Z[0] + TW_L, -1), (TW_Z[1], 1), (TW_Z[1] + TW_L, -1)):      # crans
        m += hull(box(xa + 5, xb - 5, yr, yr + 0.01, *sorted((zw, zw + sg * 0.8))),
                  box(xa + 5, xb - 5, ytop, ytop + 0.01, *sorted((zw, zw + sg * 0.01))))
    return m if side > 0 else m.mirror([1, 0, 0])
tw = tete_wago(1) + tete_wago(-1)
dos += tw
env_tw = U(*[box(TW_X0, TW_X0 + TW_D, HD - TW_T, HD, z0, z0 + TW_L) for z0 in TW_Z],
           box(TW_X0 - 15, TW_X0, HD - TW_T, HD, TW_Z[0], TW_Z[1] + TW_L))                       # Wago + 15 mm devant les entrées
env_tw = env_tw + env_tw.mirror([1, 0, 0])
parts['tete_dos_BLANC'] = (head_to_global(dos), 'blanc', 'dos')

# oreilles rouges lumineuses (14 LED chacune depuis v1.9b) + noyau porte-ruban
ear = cylz(20.5, 0, 17 - 4) + cylz(20.5, 13, 17, r2=16.5)
ear -= cylz(19.5, -1, 12.6) + cylz(19.5, 12.6, 15.8, r2=16.3)   # creux qui suit le biseau : paroi continue (avant : la paroi flottait)
for yy in (-9, 9):
    ear += cylz(4.6, 13, 15.8, yy, 0)
    ear -= cylz(MAG_D / 2, 12.8, 12.8 + MAG_H, yy, 0)
# v1.9b : noyau ramené de r 17 à r 16,2 pour le ruban 12 mm réel (LED à 18,5 < paroi 19,5) → 14 LED (97 mm) par oreille,
# avec ~4 mm libres pour la jonction des fils ; rebord bas à 0,9 de hauteur pour poser le bord du ruban.
CORE_R = 19.5 - 1.0 - LED_EP
core = cylz(CORE_R, 0, 13) - cylz(CORE_R - 2.5, 1.6, 14) - cylz(3, -1, 2)
for yy in (-9, 9):
    core += cylz(4.6, 0, 13, yy, 0)
    core -= cylz(MAG_D / 2, 13 - MAG_H, 13.1, yy, 0)
core += cylz(CORE_R + LED_PCB + 0.6, 0, 0.9)                                  # rebord bas du ruban
def ear_to_head(m, sx):
    m2 = m.rotate([0, 90, 0]) if sx > 0 else m.rotate([0, -90, 0])
    return m2.translate([sx * HW / 2, EAR_Y, ZCH])
for sx, nm in ((1, 'droite'), (-1, 'gauche')):
    parts[f'oreille_{nm}_ROUGE'] = (head_to_global(ear_to_head(ear, sx)), 'rouge', 'oreille')
    parts[f'oreille_{nm}_noyau_NOIR'] = (head_to_global(ear_to_head(core, sx)), 'noir', 'noyau')

# =================================================================== BRAS (blanc) + MAINS (rouge)
AX = 67.5
def arm_shape():
    s2 = lambda w: hull(cylx(w / 2, 0, 0.01, 0, 0), cylx(w / 2, 0, 0.01, 0, -41))
    a = hull(s2(22).translate([AX, 0, ZS]), s2(22).translate([AX + 7, 0, ZS]), s2(14).translate([AX + 11, 0, ZS]))
    a += cylx(10.5, 62.9, AX + 0.1, 0, ZS)                                     # moyeu dans le creux du torse
    a -= cylx(4.1, 62.7, 67.5, 0, ZS) + box(62.7, 64.9, -3.1, 3.1, ZS - 20, ZS)    # palonnier simple
    a -= cylx(2.4, 60, 90, 0, ZS)                                              # accès à la vis centrale
    return a
hand = M.sphere(1.0, 192).scale([7.5, 12.5, 15.5]).translate([AX, 0, ZS - 54]) ^ box(AX, AX + 20, -20, 20, 0, 200)
arm = arm_shape() - (M.sphere(1.0, 192).scale([7.8, 12.8, 15.8]).translate([AX, 0, ZS - 54]))
parts['bras_droit_BLANC'] = (arm, 'blanc', 'bras')
parts['bras_gauche_BLANC'] = (arm.mirror([1, 0, 0]), 'blanc', 'bras_g')
parts['main_droite_ROUGE'] = (hand, 'rouge', 'main')
parts['main_gauche_ROUGE'] = (hand.mirror([1, 0, 0]), 'rouge', 'main_g')
cap = cylx(4.0, 0, 2.0) + cylx(2.2, -4, 0.01)
parts['rivets_x2_ROUGE'] = (cap.translate([AX + 12, 0, ZS]), 'rouge', 'rivet')

# =================================================================== export
def to_tm(m):
    mesh = m.to_mesh()
    return trimesh.Trimesh(np.asarray(mesh.vert_properties)[:, :3], np.asarray(mesh.tri_verts), process=False)
def print_orient(tm, mode):
    t = tm.copy()
    R = lambda ax, deg: trimesh.transformations.rotation_matrix(math.radians(deg), ax)
    if mode == 'retourner': t.apply_transform(R([1, 0, 0], 180))
    elif mode == 'tete': t.apply_transform(R([1, 0, 0], -90))                  # face avant (+y) vers le bas
    elif mode == 'dos': t.apply_transform(R([1, 0, 0], 90))                    # face extérieure (−y) vers le bas
    elif mode == 'oreille':
        n = 1 if t.bounds[:, 0].mean() > 0 else -1
        t.apply_transform(R([0, 1, 0], 90 * n))                                # dessus de l'oreille sur le plateau
    elif mode == 'noyau':
        n = 1 if t.bounds[:, 0].mean() > 0 else -1
        t.apply_transform(R([0, 1, 0], -90 * n))                               # base du noyau sur le plateau
    elif mode == 'main': t.apply_transform(R([0, 1, 0], -90))                  # face plate vers le bas, dôme en haut
    elif mode == 'main_g': t.apply_transform(R([0, 1, 0], 90))
    elif mode == 'bras': t.apply_transform(R([0, 1, 0], 90))                   # face intérieure plate vers le bas
    elif mode == 'bras_g': t.apply_transform(R([0, 1, 0], -90))
    elif mode == 'rivet': t.apply_transform(R([0, 1, 0], 90))
    t.apply_translation([-t.bounds[:, 0].mean(), -t.bounds[:, 1].mean(), -t.bounds[0, 2]])
    return t
COL = dict(gris=[142, 149, 156, 255], noir=[28, 30, 33, 255], rouge=[197, 50, 45, 255], blanc=[241, 239, 232, 255])
report, scene = {}, trimesh.Scene()
for name, (m, col, mode) in parts.items():
    if m.is_empty(): raise SystemExit(f'pièce vide : {name}')
    tm = to_tm(m)
    pt = print_orient(tm, mode)
    pt.export(os.path.join(OUT, f'{name}.stl'))
    asm = tm.copy(); asm.visual.face_colors = COL[col]; scene.add_geometry(asm, node_name=name)
    report[name] = dict(couleur=col, watertight=bool(pt.is_watertight), volume_cm3=round(pt.volume / 1000, 1),
                        taille_mm=[round(v, 1) for v in (pt.bounds[1] - pt.bounds[0])], genus=m.genus())
# assemblage en y-up pour le visualiseur (three.js)
scene.apply_transform(trimesh.transformations.rotation_matrix(-math.pi / 2, [1, 0, 0]))
scene.export(os.path.join(HERE, 'assemblage_claude.glb'))
json.dump(report, open(os.path.join(HERE, 'rapport_pieces.json'), 'w'), indent=1, ensure_ascii=False)
for k, v in report.items(): print(f"{k:28s} {v}")

# =================================================================== vérifs d'assemblage (collisions)
def servo_env(shaft_axis, tip, long_dir, long_sign):
    """Enveloppe simplifiée d'un MG90S (boîtier + pattes), axe de sortie 'shaft_axis' (+x,-x,+z), bout d'axe en 'tip'."""
    c, f, tab, b, d, sh = MG['C'], MG['F'], MG['TAB'], MG['B'], MG['D'], MG['SHAFT']
    e = MG['E']
    # repère local : axe de sortie = +z, axe long = +y (l'axe est à 'sh' du bout y=0)
    body = box(-d / 2, d / 2, -sh, b - sh, -e, -e + c)
    tabs = box(-d / 2, d / 2, -sh - (MG['A'] - b) / 2, b - sh + (MG['A'] - b) / 2, -e + f, -e + f + tab)
    m = body + tabs
    return m
envs = {}
# S0 cou : axe +z, long selon x
envs['S0'] = servo_env(0, 0, 0, 0).rotate([0, 0, -90]).translate([0, 0, SHAFT_TIP0])
# S2 épaule droite : axe +x
envs['S2'] = servo_env(0, 0, 0, 0).rotate([0, 0, 180]).rotate([0, 90, 0]).translate([HOUSE_TOP + (MG['E'] - MG['C']), 0, ZS])
envs['S3'] = envs['S2'].mirror([1, 0, 0])
# S1 inclinaison : axe −x, dans la tête
s1 = servo_env(0, 0, 0, 0).rotate([0, -90, 0]).rotate([90, 0, 0]).translate([S1_HOUSE - (MG['E'] - MG['C']), YP, ZP])
envs['S1'] = head_to_global(s1)
tp = PCA_S + 1.6                                                               # PCA : carte + prises servo (16 mm) + Dupont du connecteur coudé
envs['PCA'] = pca_to_socle(U(box(0, PCA_L, PCA_S, tp, -PCA_W / 2, PCA_W / 2), box(1.5, PCA_L - 1, tp, tp + 16, -PCA_W / 2 + 1, PCA_W / 2 - 1),
                             box(PCA_L, PCA_L + 22, tp, tp + 2.6, -10.2, 5.1)))   # v1.7d : connecteur coudé côté u = L, décalé
tm_ = MX_S + 1.6                                                                # MAX : carte + bornier + Dupont debout
envs['MAX'] = max_to_dos(U(box(0, MX_L, MX_S, tm_, -MX_W / 2, MX_W / 2), box(15.4, 18.8, tm_, tm_ + 17, -8.0, 8.0), box(-0.6, 6.6, tm_, tm_ + 10, -5, 5)))
envs['MAX'] = head_to_global(envs['MAX'])
mh, mw = MOUTH['h'] / 2, MOUTH['w'] / 2                                         # bouche : cadre, PCB, barrettes et broches au dos
pw, ph = MOUTH_PCB[0] / 2, MOUTH_PCB[1] / 2; yf = MOUTH_GLASS_Y + MOUTH['t']
envs['BOUCHE'] = head_to_global(U(slab_xz(rr(MOUTH['w'], MOUTH['h'], 1.0), MOUTH_GLASS_Y, yf, MOUTH_Z),
                                  box(-pw, pw, yf, MOUTH_BACK, MOUTH_Z - ph, MOUTH_Z + ph),
                                  box(-pw - 1.5, -pw + 4, yf, MOUTH_BACK + 3.5, MOUTH_Z - ph - 0.6, MOUTH_Z + ph + 0.6),   # 2 boutons latéraux côté USB-C
                                  box(-pw + 1, pw - 1, MOUTH_BACK, MOUTH_BACK + MOUTH_HDR + MOUTH_PIN, MOUTH_Z - 8.89 - 1.3, MOUTH_Z - 8.89 + 1.3),   # rangées Pico à ±8,89
                                  box(-pw + 1, pw - 1, MOUTH_BACK, MOUTH_BACK + MOUTH_HDR + MOUTH_PIN, MOUTH_Z + 8.89 - 1.3, MOUTH_Z + 8.89 + 1.3),
                                  *[cyly(1.75, MOUTH_BACK, MOUTH_ARM_Y - 0.05, x, MOUTH_Z + z) for x, z in MOUTH_POSTS]))   # entretoises laiton
print('\nCollisions (mm³, ~0 attendu) :')
pairs = [('torse_BLANC', 'S0'), ('torse_BLANC', 'S2'), ('torse_BLANC', 'S3'), ('tete_coque_BLANC', 'S1'), ('cou_GRIS', 'S1'),
         ('torse_BLANC', 'bras_droit_BLANC'), ('torse_BLANC', 'cou_GRIS'), ('tete_coque_BLANC', 'cou_GRIS'),
         ('socle_GRIS', 'torse_BLANC'), ('tete_coque_BLANC', 'torse_BLANC'), ('tete_coque_BLANC', 'oreille_droite_noyau_NOIR'),
         ('bras_droit_BLANC', 'main_droite_ROUGE'), ('socle_GRIS', 'socle_fond_GRIS'),
         ('socle_GRIS', 'PCA'), ('socle_fond_GRIS', 'PCA'), ('torse_BLANC', 'PCA'), ('tete_dos_BLANC', 'MAX'), ('tete_coque_BLANC', 'MAX'),
         ('tete_visage_BLANC', 'BOUCHE'), ('S1', 'BOUCHE'), ('tete_visage_BLANC', 'S1'), ('tete_visage_BLANC', 'tete_coque_BLANC')]
for a, b in pairs:
    A = parts[a][0] if a in parts else envs[a]; B = parts[b][0] if b in parts else envs[b]
    print(f'  {a:28s} × {b:28s} {(A ^ B).volume():8.1f}')
