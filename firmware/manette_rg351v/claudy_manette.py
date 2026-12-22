#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Manette Claudy pour Anbernic RG351V (ArkOS) : vidéo de la caméra + boutons.

La console se met sur le Wi-Fi « Claudy robot » (claudy1234), comme l'iPhone.
Rien à changer dans les cartes de Claudy : on utilise les adresses qui existent déjà.
  cerveau  192.168.100.164  (/cmd, /humeur, /anim, /regard, /son, /etat)
  base     192.168.100.1    (/j, /stop)
  caméra   192.168.100.201  (/photo)
Compatible Python 3.7 + pygame 1.9 (ArkOS).
"""
import io, os, sys, time, json, threading, urllib.request

# Chaque carte est cherchée d'abord sur la box « Matt », puis sur le Wi-Fi de secours « Claudy robot ».
# Si une adresse change, ajoute-la en tête de liste.
ADRESSES = {
    "cerveau": os.environ.get("CLAUDY_CERVEAU", "http://192.168.100.164 http://claudy.local").split(),
    "base": os.environ.get("CLAUDY_BASE", "http://192.168.100.121 http://claudy-base.local http://192.168.100.1").split(),
    "camera": os.environ.get("CLAUDY_CAMERA", "http://192.168.100.176 http://claudy-cam.local http://192.168.100.201").split(),
}
TROUVE = {k: v[0] for k, v in ADRESSES.items()}   # adresse qui répond (mise à jour toute seule)

def url(carte, chemin):
    return TROUVE[carte] + chemin

# Numéros des boutons (SDL). Si un bouton ne fait pas ce qui est écrit,
# regarde le numéro affiché en bas à droite quand tu appuies, et change-le ici.
BOUTONS = {"A": 1, "B": 0, "X": 2, "Y": 3, "L1": 4, "R1": 5,
           "SELECT": 8, "START": 9, "L2": 10, "R2": 11}
# Le stick bouge les yeux, plus les servos listés ici : (numéro, degrés au bout du stick, axe 0=gauche/droite 1=haut/bas).
# 0 = cou, 1 = tête, 2 = bras droit, 3 = bras gauche. Cou et tête retirés tant que le servo de tête est cassé :
# pour les remettre, ajoute (0, 60, 0) et (1, 22, 1).
STICK_SERVOS = [(2, 60, 1), (3, 60, 1)]   # stick vers le haut = les deux bras se lèvent
VITESSE_BASE = 250  # mm/s avec la croix (R2 tenu = 600)

os.environ.setdefault("SDL_NOMOUSE", "1")
import pygame

# ---------------- réseau : jamais bloquant pour l'écran ----------------
def get(url, delai=0.6):
    try:
        with urllib.request.urlopen(url, timeout=delai) as r:
            return r.read()
    except Exception:
        return None

def envoyer(url):
    threading.Thread(target=get, args=(url,), daemon=True).start()

class Etat:
    image = None        # dernière photo (bytes JPEG)
    cam_ok = False
    cerveau_ok = False
    personnes = 0
    proche_mm = None
    humeur = "neutre"
    bouton = None
    fin = False
E = Etat()

def repond(carte, a):
    # 192.168.100.1 = la base sur « Claudy robot », mais la box à la maison : la vraie base donne "skr"
    d = get(a + "/etat", 1.0)
    return d is not None and (carte != "base" or b'"skr"' in d)

def chercher(carte):
    """Essaie chaque adresse de la carte ; garde la première qui répond."""
    for a in ADRESSES[carte]:
        if repond(carte, a):
            TROUVE[carte] = a
            return True
    return False

def boucle_recherche():
    while not E.fin:
        for carte in ("cerveau", "base"):
            if not repond(carte, TROUVE[carte]): chercher(carte)
        time.sleep(5)

def boucle_camera():
    while not E.fin:
        d = get(url("camera", "/photo"), 1.5)
        E.cam_ok = d is not None
        if d: E.image = d
        elif not chercher("camera"): time.sleep(1)

def boucle_etat():
    while not E.fin:
        d = get(url("cerveau", "/etat"), 1.5)
        E.cerveau_ok = d is not None
        if d:
            try:
                c = json.loads(d.decode("utf-8", "replace")).get("radar", {}).get("cibles", [])
                E.personnes = len(c)
                E.proche_mm = min(abs(int(t.get("y", 0))) for t in c) if c else None
            except Exception:
                pass
        time.sleep(1)

# ---------------- actions ----------------
def humeur(n, nom):
    envoyer(url("cerveau", "/humeur?n=%d" % n)); E.humeur = nom
def anim(n, nom):
    envoyer(url("cerveau", "/anim?n=%d" % n)); E.humeur = nom
def son(nom):
    envoyer(url("cerveau", "/son?c=" + nom))

def troll():
    """Regard fixe sur la personne, silence... puis il sursaute en criant."""
    def seq():
        E.humeur = "troll"
        get(url("cerveau", "/regard?x=0&y=0"))
        time.sleep(2.5)
        get(url("cerveau", "/anim?n=12"))          # ANIM_SURSAUT
        get(url("cerveau", "/son?c=alarme"))
        time.sleep(3)
        get(url("cerveau", "/regard?libre=1"))
        E.humeur = "content"
    threading.Thread(target=seq, daemon=True).start()

def tout_stop():
    envoyer(url("base", "/stop")); envoyer(url("cerveau", "/cmd?c=stop")); son("stop")
    E.humeur = "STOP"

ACTIONS = {
    "A": lambda: humeur(1, "content"),
    "B": lambda: (humeur(4, "surpris"), son("bip")),
    "X": lambda: anim(9, "colère"),
    "Y": lambda: anim(4, "pompette"),
    "L1": lambda: son("coucou"),
    "R1": lambda: envoyer(url("cerveau", "/cligne")),
    "L2": troll,
    "START": tout_stop,
    "SELECT": lambda: (envoyer(url("cerveau", "/regard?libre=1")), humeur(0, "neutre")),
}
NUM_ACTION = {v: k for k, v in BOUTONS.items()}

# ---------------- écran ----------------
LEGENDE = [("A", "content"), ("B", "surpris"), ("X", "colère"), ("Y", "pompette"),
           ("L1", "son coucou"), ("R1", "clin d'oeil"), ("L2", "TROLL"), ("START", "STOP"),
           ("stick", "yeux + bras"), ("croix", "rouler")]

def main():
    pygame.init()
    pygame.joystick.init()
    manettes = [pygame.joystick.Joystick(i) for i in range(pygame.joystick.get_count())]
    for m in manettes: m.init()
    try:
        ecran = pygame.display.set_mode((640, 480), pygame.FULLSCREEN)
    except pygame.error:
        ecran = pygame.display.set_mode((640, 480))
    pygame.mouse.set_visible(False)
    W, H = ecran.get_size()
    gros = pygame.font.Font(None, 34)
    petit = pygame.font.Font(None, 22)
    for f in (boucle_camera, boucle_etat, boucle_recherche):
        threading.Thread(target=f, daemon=True).start()

    horloge = pygame.time.Clock()
    surf_img, img_vue = None, None
    stick = [0.0, 0.0]; dernier_cou = [None, None, 0.0]
    croix = (0, 0); base_envoi = 0.0; r2 = False

    while not E.fin:
        for ev in pygame.event.get():
            if ev.type == pygame.QUIT:
                E.fin = True
            elif ev.type == pygame.KEYDOWN and ev.key == pygame.K_ESCAPE:
                E.fin = True
            elif ev.type == pygame.JOYBUTTONDOWN:
                E.bouton = ev.button
                nom = NUM_ACTION.get(ev.button)
                if nom == "R2": r2 = True
                elif nom in ACTIONS: ACTIONS[nom]()
                # SELECT + START ensemble = quitter
                if manettes and all(manettes[0].get_button(BOUTONS[b]) for b in ("SELECT", "START")
                                    if BOUTONS[b] < manettes[0].get_numbuttons()):
                    E.fin = True
            elif ev.type == pygame.JOYBUTTONUP and NUM_ACTION.get(ev.button) == "R2":
                r2 = False
            elif ev.type == pygame.JOYAXISMOTION and ev.axis < 2:
                v = ev.value if abs(ev.value) > 0.12 else 0.0
                stick[ev.axis] = v
            elif ev.type == pygame.JOYHATMOTION:
                croix = ev.value

        maintenant = time.time()
        # stick -> yeux + servos de STICK_SERVOS, ~8 fois par seconde
        angles = tuple(round(-stick[axe] * deg) for _, deg, axe in STICK_SERVOS)
        if maintenant - dernier_cou[2] > 0.12 and (angles, stick[:]) != (dernier_cou[0], dernier_cou[1]):
            for (i, _, _), a, avant in zip(STICK_SERVOS, angles, dernier_cou[0] or [None] * len(angles)):
                if a != avant: envoyer(url("cerveau", "/cmd?c=angle&i=%d&a=%d" % (i, a)))
            envoyer(url("cerveau", "/regard?x=%d&y=%d" % (int(stick[0] * 100), int(-stick[1] * 100))))
            dernier_cou[:] = [angles, stick[:], maintenant]
        # croix -> base roulante (on répète tant qu'on appuie, /stop au relâché)
        if croix != (0, 0):
            if maintenant - base_envoi > 0.1:
                v = 600 if r2 else VITESSE_BASE
                envoyer(url("base", "/j?x=%.2f&y=%.2f&v=%d" % (croix[0] * 0.6, croix[1], v)))
                base_envoi = maintenant
        elif base_envoi:
            envoyer(url("base", "/stop")); base_envoi = 0.0

        # --- dessin ---
        ecran.fill((18, 18, 22))
        if E.image is not None and E.image is not img_vue:
            try:
                im = pygame.image.load(io.BytesIO(E.image), "photo.jpg")
                surf_img = pygame.transform.scale(im, (W, H - 60))
            except Exception:
                pass
            img_vue = E.image
        if surf_img: ecran.blit(surf_img, (0, 0))
        else:
            t = gros.render("caméra : je la cherche (box puis Claudy robot)...", True, (200, 200, 200))
            ecran.blit(t, (20, H // 2 - 40))

        # bandeau du haut : humeur + radar
        bande = pygame.Surface((W, 40), pygame.SRCALPHA); bande.fill((0, 0, 0, 150)); ecran.blit(bande, (0, 0))
        ecran.blit(gros.render("Claudy : " + E.humeur, True, (255, 230, 120)), (10, 8))
        if not E.cerveau_ok: txt, coul = "cerveau injoignable", (255, 90, 90)
        elif E.personnes:
            d = " à %.1f m" % (E.proche_mm / 1000.0) if E.proche_mm else ""
            txt, coul = "RADAR : %d personne%s%s" % (E.personnes, "s" if E.personnes > 1 else "", d), (255, 80, 80)
        else: txt, coul = "radar : personne", (120, 230, 120)
        t = gros.render(txt, True, coul); ecran.blit(t, (W - t.get_width() - 10, 8))
        if E.personnes and int(time.time() * 2) % 2:
            pygame.draw.circle(ecran, (255, 40, 40), (W - t.get_width() - 24, 20), 7)

        # bandeau du bas : à quoi sert chaque bouton
        pygame.draw.rect(ecran, (30, 30, 36), (0, H - 60, W, 60))
        x, y = 8, H - 56
        for b, quoi in LEGENDE:
            s = petit.render("%s %s" % (b, quoi), True, (230, 230, 230))
            if x + s.get_width() > W - 8: x, y = 8, y + 26
            ecran.blit(s, (x, y)); x += s.get_width() + 16
        if E.bouton is not None:
            s = petit.render("btn %d" % E.bouton, True, (120, 120, 140)); ecran.blit(s, (W - s.get_width() - 6, H - 22))
        pygame.display.flip()
        horloge.tick(30)

    envoyer(url("base", "/stop")); time.sleep(0.3)
    pygame.quit()

if __name__ == "__main__":
    main()
