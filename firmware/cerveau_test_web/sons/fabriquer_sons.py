# =====================================================================
#  Claudy : fabrique TOUS ses bruitages.
#  - les cris et onomatopées (hihi, atchoum, ouille, miam…) sont dits par SA
#    voix, Fenrir (voix_cris/, faits par fabriquer_cris.py) ; s'il en manque
#    un, l'ancienne petite voix synthétique le remplace ;
#  - les autres bruits (boing, cloches, pouet…) sont calculés ici.
#  Tout est original et libre.
#
#  Sortie (22 déc.) : PCM 16 bits SANS compression, 16 kHz, mono, silences
#  sautés, nettoyé comme la voix (coupe-bas 350 Hz, coupe-haut 7,6 kHz),
#  dans claudy_sons.pak (zone de 6 Mo de la flash du cerveau) + apercu/<nom>.wav.
#
#  Les sons des animations sont CALÉS sur leur timing dans les yeux
#  (yeux/src/animations.h, commun/voyages.h) : le « atchoum » tombe quand
#  les yeux se ferment, le « gloups » quand la bouche avale la balle, etc.
#
#  Lancer :  python fabriquer_sons.py        (numpy + scipy)
# =====================================================================
import os, struct, wave
import numpy as np
from scipy.signal import butter, lfilter, sosfilt

SR = 16000
ICI = os.path.dirname(os.path.abspath(__file__))
rng = np.random.default_rng(1203)      # 3 déc. : anniversaire de Claudy (toujours les mêmes sons)


# ------------------------------------------------------------------ outils
def T(d): return np.arange(int(round(d * SR))) / SR
def vide(d): return np.zeros(int(round(d * SR)))

def phase_de(f, n=None):
    f = np.broadcast_to(np.asarray(f, float), (n,)) if n is not None else np.asarray(f, float)
    return np.cumsum(2 * np.pi * f / SR)

def glisse(a, b, d, courbe=1.0):
    x = np.linspace(0, 1, int(round(d * SR)))
    return a * (b / a) ** (x ** courbe) if a > 0 and b > 0 else a + (b - a) * x ** courbe

def env(n, att=0.005, rel=0.05, forme=1.0):
    e = np.ones(n)
    a = min(n, max(1, int(att * SR))); r = min(n - a, max(1, int(rel * SR)))
    e[:a] = np.linspace(0, 1, a)
    if r > 0: e[n - r:] = np.linspace(1, 0, r) ** forme
    return e

def decroit(n, tau):
    return np.exp(-np.arange(n) / (tau * SR))

def bruit(d): return rng.standard_normal(int(round(d * SR)))

def passe_bande(x, f1, f2, ordre=2):
    f2 = min(f2, SR / 2 * 0.95)
    return sosfilt(butter(ordre, [f1, f2], btype="band", fs=SR, output="sos"), x)

def passe_bas(x, f, ordre=2): return sosfilt(butter(ordre, min(f, SR / 2 * 0.95), fs=SR, output="sos"), x)
def passe_haut(x, f, ordre=2): return sosfilt(butter(ordre, f, btype="high", fs=SR, output="sos"), x)

def sinus(f, d): n = int(round(d * SR)); return np.sin(phase_de(f, n) if np.ndim(f) == 0 else phase_de(f))

def carre(f, d, rapport=0.5):
    n = int(round(d * SR)); p = (phase_de(f, n) if np.ndim(f) == 0 else phase_de(f)) / (2 * np.pi)
    return np.where(p % 1 < rapport, 1.0, -1.0)

def scie(f, d):
    n = int(round(d * SR)); p = (phase_de(f, n) if np.ndim(f) == 0 else phase_de(f)) / (2 * np.pi)
    return 2 * (p % 1) - 1

def poser(buf, son, t, g=1.0):
    i = max(0, int(round(t * SR)))
    if i + len(son) > len(buf): buf = np.concatenate([buf, np.zeros(i + len(son) - len(buf))])
    buf[i:i + len(son)] += g * son
    return buf

def mix(*xs):
    n = max(len(x) for x in xs); out = np.zeros(n)
    for x in xs: out[:len(x)] += x
    return out

def suite(*sons, pause=0.0):
    out = []
    for s in sons: out += [s, vide(pause)]
    return np.concatenate(out)


# ------------------------------------------------------------------ instruments
def cloche(f, d=1.2, tau=0.35, brillance=1.0):
    t = T(d); s = np.zeros_like(t)
    for k, (r, g) in enumerate([(1, 1), (2.76, .45 * brillance), (5.4, .25 * brillance), (8.93, .12 * brillance)]):
        s += g * np.sin(2 * np.pi * f * r * t) * np.exp(-t / (tau / (1 + k * .6)))
    return s * env(len(t), .002, .05)

def pince(f, d=1.0, amorti=0.996):                       # corde pincée (Karplus-Strong)
    n = int(d * SR); p = max(2, int(SR / f))
    buf = rng.uniform(-1, 1, p); out = np.zeros(n)
    for i in range(n):
        out[i] = buf[i % p]
        buf[i % p] = amorti * 0.5 * (buf[i % p] + buf[(i + 1) % p])
    return out

def boing(f0=180, d=0.7, prof=0.5, vit=14):             # ressort
    t = T(d)
    f = f0 * (1 + prof * np.exp(-t * 3) * np.sin(2 * np.pi * vit * t)) * (1 + 1.5 * np.exp(-t * 18))
    s = np.sin(phase_de(f)) + 0.35 * np.sin(2 * phase_de(f))
    return s * np.exp(-t * 3.5) * env(len(t), .002, .08)

def pop(f=900, d=0.08):
    t = T(d); f = glisse(f * 2, f * .6, d)
    return np.sin(phase_de(f)) * np.exp(-t * 60) + 0.3 * passe_bande(bruit(d), 800, 4000) * np.exp(-t * 120)

def clic(d=0.015, f1=2000, f2=7000):
    return passe_bande(bruit(d), f1, f2) * decroit(int(d * SR), d / 4)

def tok(f=700, d=0.12):                                    # bloc de bois
    t = T(d); return (np.sin(2 * np.pi * f * t) + .4 * np.sin(2 * np.pi * f * 2.3 * t)) * np.exp(-t * 45)

def whoosh(d=0.8, f1=400, f2=3000, f3=None):
    n = int(d * SR); x = bruit(d); out = np.zeros(n); B = 256
    fs = glisse(f1, f2, d) if f3 is None else np.concatenate([glisse(f1, f2, d / 2), glisse(f2, f3, d - d / 2)])[:n]
    for i in range(0, n, B):
        fc = fs[min(i, n - 1)]
        out[i:i + B] = passe_bande(x[max(0, i - 512):i + B], fc * .7, fc * 1.4)[-len(x[i:i + B]):]
    return out * np.sin(np.linspace(0, np.pi, n)) ** 1.5

def sifflet(f1, f2, d, vib=0):                           # sifflet à coulisse
    t = T(d); f = glisse(f1, f2, d, 0.8) * (1 + vib * np.sin(2 * np.pi * 6 * t))
    return (np.sin(phase_de(f)) + 0.05 * passe_bande(bruit(d), 1000, 6000)) * env(len(t), .03, .06)

def tambour_roule(d=1.6):
    t = T(d); x = passe_bande(bruit(d), 1500, 7000)
    am = 0.55 + 0.45 * np.sin(2 * np.pi * 22 * t) ** 2
    return x * am * np.linspace(.35, 1, len(t)) * env(len(t), .02, .02)

def cymbale(d=1.4):
    t = T(d); return passe_haut(bruit(d), 4000) * np.exp(-t * 3) * env(len(t), .001, .1)

def fanfare(notes, dn=0.13, f_last=0.5):                 # petite trompette (scie filtrée)
    out = []
    for i, f in enumerate(notes):
        d = f_last if i == len(notes) - 1 else dn
        t = T(d); fv = f * (1 + .006 * np.sin(2 * np.pi * 5.5 * t) * (t > .15))
        s = passe_bande(scie(fv, d), 300, 3500) * env(len(t), .015, .05)
        out.append(s)
    return np.concatenate(out)

def battement(d=0.9):                                     # boum-boum (cœur), assez aigu pour un petit HP
    t = T(.12); b = np.sin(2 * np.pi * glisse(260, 140, .12) * t * 1) * np.exp(-t * 30)
    return poser(poser(vide(d), b, 0), b * .7, .2)

def doux(f, d):                                           # « carré » adouci : 3 harmoniques seulement
    n = int(round(d * SR)); ph = phase_de(f, n) if np.ndim(f) == 0 else phase_de(f)
    return np.sin(ph) + .3 * np.sin(3 * ph) + .12 * np.sin(5 * ph)

def blip(f, d=0.06, forme="carre"):
    s = doux(f, d) * .8 if forme == "carre" else sinus(f, d)
    return s * env(int(round(d * SR)), .002, .01)


# ------------------------------------------------------------------ VOIX de Claudy
# Petite voix de robot rigolo : source « glottale » (scie adoucie) passée dans
# 3 résonateurs de formants qui suivent les voyelles. Hauteur assez aiguë
# (petit personnage), légère gigue pour que ce soit vivant. Aucune vraie voix.
VOY = {  # F1, F2, F3 (un peu remontés : petite tête)
    "a": (850, 1350, 2800), "e": (520, 1700, 2700), "é": (430, 2250, 2950), "i": (330, 2600, 3300),
    "o": (520, 900, 2600), "ou": (360, 860, 2500), "u": (330, 1900, 2500), "eu": (480, 1450, 2550),
    "m": (280, 1250, 2500), "n": (280, 1650, 2600), "in": (500, 1700, 2700), "an": (620, 1000, 2600), "on": (450, 850, 2500),
}
BW = (90, 120, 160)

def _resonateur(x, fs, bw):
    out = np.zeros_like(x); zi = np.zeros(2); B = 64
    for i in range(0, len(x), B):
        f = fs[min(i, len(fs) - 1)]
        r = np.exp(-np.pi * bw / SR); c = -r * r; b = 2 * r * np.cos(2 * np.pi * f / SR); a = 1 - b - c
        seg = x[i:i + B]
        y, zi = lfilter([a], [1, -b, -c], seg, zi=zi)
        out[i:i + B] = y
    return out

def voix(syllabes, hauteur=1.0, rauque=0.0, souffle=0.04):
    """syllabes : liste de (son, durée, f0_debut, f0_fin[, volume]).
       son : voyelle de VOY, ou consonne : 'h' 'p' 't' 'k' 'b' 'ch' 's' 'f' 'r' '-' (silence)."""
    morceaux = []
    for s in syllabes:
        son, d, f0a, f0b = s[:4]; vol = s[4] if len(s) > 4 else 1.0
        n = int(round(d * SR))
        if son == "-": morceaux.append(("-", n, None, None, 0)); continue
        morceaux.append((son, n, f0a * hauteur, f0b * hauteur, vol))
    N = sum(m[1] for m in morceaux)
    f0 = np.zeros(N); voise = np.zeros(N); bruite = np.zeros(N); F = np.zeros((3, N)); amp = np.zeros(N)
    i = 0; dernier = VOY["e"]
    for son, n, a, b, vol in morceaux:
        if son in VOY:
            f0[i:i + n] = np.geomspace(a, b, n) if a > 0 and b > 0 else a
            voise[i:i + n] = vol; dernier = VOY[son]
            if son in ("m", "n"): voise[i:i + n] *= .55
        elif son in ("h", "ch", "s", "f", "p", "t", "k"):
            bruite[i:i + n] = vol; f0[i:i + n] = a if a else 200
        elif son in ("b", "r"):
            f0[i:i + n] = a if a else 200; voise[i:i + n] = .5 * vol
            if son == "r": voise[i:i + n] *= 0.6 + 0.4 * np.sign(np.sin(2 * np.pi * 28 * np.arange(n) / SR))
        for k in range(3): F[k, i:i + n] = dernier[k]
        i += n
    # transitions douces des formants et du volume
    lis = np.ones(int(.025 * SR)) / int(.025 * SR)
    for k in range(3): F[k] = np.convolve(np.pad(F[k], (len(lis), len(lis)), mode="edge"), lis, "same")[len(lis):-len(lis)]
    lis2 = np.ones(int(.012 * SR)) / int(.012 * SR)
    voise = np.convolve(voise, lis2, "same"); f0 = np.where(f0 <= 0, 200, f0)
    f0 = f0 * (1 + .012 * passe_bas(rng.standard_normal(N), 12) * 3)             # gigue
    ph = phase_de(f0) / (2 * np.pi)
    src = (2 * (ph % 1) - 1)
    src = lfilter([1], [1, -0.85], src) * 0.25                                     # adoucit (pente spectrale)
    if rauque: src *= 1 + rauque * np.sin(2 * np.pi * 31 * np.arange(N) / SR)
    src = src * voise + souffle * rng.standard_normal(N) * voise
    out = sum(g * _resonateur(src, F[k], BW[k]) for k, g in enumerate((1.0, .7, .35)))
    # consonnes soufflées
    j = 0
    for son, n, a, b, vol in morceaux:
        if son in ("h", "ch", "s", "f", "p", "t", "k"):
            x = rng.standard_normal(n)
            if son == "h": x = passe_bande(x, 500, 3500) * .25
            elif son == "ch": x = passe_bande(x, 1800, 6500) * .6
            elif son == "s": x = passe_bande(x, 4000, 7600) * .5
            elif son == "f": x = passe_bande(x, 1200, 7000) * .25
            else: x = passe_bande(x, 1000 if son == "p" else 2500, 7000) * np.exp(-np.arange(n) / (.012 * SR)) * .9
            out[j:j + n] += x * vol * env(n, .004, .01)
        j += n
    return out * env(N, .01, .04)

# quelques mots / onomatopées réutilisés
def hihi(n=3, f=520, d=0.11, baisse=0.93):
    s = []
    for k in range(n):
        g = f * baisse ** k
        s += [("h", .045, 0, 0, .9), ("i", d, g * 1.08, g * .95)]
        s += [("-", .05, 0, 0)]
    return voix(s)

def haha(n=4, f=330):
    s = []
    for k in range(n):
        g = f * .95 ** k; s += [("h", .05, 0, 0, 1), ("a", .12, g * 1.1, g * .9), ("-", .05, 0, 0)]
    return voix(s)

def hehe(n=2, f=300):
    s = []
    for k in range(n): s += [("h", .05, 0, 0, .7), ("é", .12, f * .97 ** k, f * .9 * .97 ** k), ("-", .06, 0, 0)]
    return voix(s)

def gloups():
    g = voix([("k", .03, 0, 0, .6), ("-", .02, 0, 0), ("ou", .1, 330, 230), ("p", .04, 0, 0, .8)])
    t = T(.15); goutte = np.sin(phase_de(glisse(300, 900, .15))) * np.exp(-t * 25)
    return poser(g, goutte, .02, .5)

def miam(): return voix([("m", .12, 300, 330), ("i", .08, 380, 420), ("a", .22, 450, 330), ("m", .14, 330, 280)])
def oh(f=360, d=.3): return voix([("o", d, f, f * .8)])
def aie(): return voix([("a", .1, 620, 700, 1), ("i", .2, 760, 560, 1)])
def ouille(): return voix([("ou", .1, 520, 600), ("i", .12, 650, 600), ("eu", .18, 560, 420)])
def wouhou(): return voix([("ou", .1, 300, 420), ("ou", .08, 420, 420, .2), ("h", .04, 0, 0, .7), ("ou", .45, 450, 650)])
def youpi(): return voix([("i", .06, 350, 400), ("ou", .14, 400, 470), ("p", .03, 0, 0), ("i", .4, 560, 720)])
def ohoh(): return suite(voix([("o", .22, 420, 410)]), voix([("h", .04, 0, 0, .6), ("o", .35, 330, 300)]), pause=.06)
def hein(): return voix([("h", .05, 0, 0), ("in", .35, 300, 520)])
def hmm(f=240, d=.6, fin=None): return voix([("m", d, f, fin or f * 1.3)])
def coucou(): return voix([("k", .03, 0, 0), ("ou", .16, 460, 440), ("-", .05, 0, 0), ("k", .03, 0, 0), ("ou", .3, 380, 360)])
def bof(): return voix([("b", .04, 300, 300), ("o", .3, 300, 200), ("f", .14, 0, 0, .7)])
def oups(): return voix([("ou", .14, 520, 600), ("p", .03, 0, 0), ("s", .12, 0, 0, .6)])
def beurk(): return voix([("b", .04, 260, 260), ("eu", .25, 260, 200), ("r", .12, 200, 180), ("k", .04, 0, 0)], rauque=.4)

def charabia(nb=6, question=False, graine=0, f=360):
    r = np.random.default_rng(graine)
    voyelles = ["a", "é", "i", "o", "ou", "u", "eu", "in", "on"]; cons = ["b", "p", "t", "k", "m", "n", "ch", "-"]
    s = []
    for k in range(nb):
        g = f * (1 + .25 * np.sin(k * 1.7 + graine)) * (1.25 if question and k == nb - 1 else 1)
        c = cons[r.integers(len(cons))]
        if c in ("b",): s.append(("b", .03, g, g))
        elif c in ("m", "n"): s.append((c, .05, g, g))
        elif c != "-": s.append((c, .03, 0, 0, .6))
        d = r.uniform(.08, .16) if k < nb - 1 else .25
        fin = g * (1.35 if question and k == nb - 1 else .85 if k == nb - 1 else 1.02)
        s.append((voyelles[r.integers(len(voyelles))], d, g, fin))
    return voix(s)

def hic(f=560):
    return voix([("h", .03, 0, 0, .5), ("i", .07, f, f * 1.2), ("k", .04, 0, 0, 1)])


# ------------------------------------------------------------------ CRIS dans la voix de Claudy (Fenrir)
from scipy.signal import resample_poly
CRIS_DIR = os.path.join(ICI, "voix_cris")
_cris = {}
def C(nom, vitesse=1.0, duree=None):
    """Le cri voix_cris/<nom>.wav, nettoyé, à 16 kHz (vitesse > 1 : plus aigu et plus court). None s'il manque."""
    chemin = os.path.join(CRIS_DIR, nom + ".wav")
    if not os.path.exists(chemin): return None
    if nom not in _cris:
        with wave.open(chemin) as w:
            taux = w.getframerate(); z = np.frombuffer(w.readframes(w.getnframes()), "<i2") / 32768
        from math import gcd
        g = gcd(SR, taux); z = resample_poly(z, SR // g, taux // g)
        z = resserrer(passe_haut(z, 300, 4))
        z = z / (np.sqrt(np.mean(z ** 2)) + 1e-9) * .2                 # tous les cris au même niveau
        _cris[nom] = z
    z = _cris[nom]
    if vitesse != 1.0: z = resample_poly(z, 100, int(round(100 * vitesse)))
    if duree and len(z) > duree * SR: z = z[:int(duree * SR)] * env(int(duree * SR), .001, .08)
    return z * env(len(z), .003, .03)

def resserrer(z, trame=320, seuil=-32, blanc_max=.14):
    """Garde les morceaux où il parle, enlève les petits bruits parasites (bouche, souffle) et raccourcit
    les longs blancs entre deux morceaux (la voix de Google en laisse parfois une seconde)."""
    n = len(z) // trame
    db = 20 * np.log10(np.sqrt(np.mean(z[:n * trame].reshape(n, trame) ** 2, 1)) + 1e-9)
    db -= db.max(); actif = db > seuil
    morceaux = []; i = 0
    while i < n:
        if not actif[i]: i += 1; continue
        j = i
        while j < n and (actif[j] or (j + 2 < n and actif[j + 1:j + 3].any())): j += 1   # ne coupe pas sur un creux de 1-2 trames
        if (j - i) * trame >= .08 * SR or db[i:j].max() > -12: morceaux.append((i, j))
        i = j
    if not morceaux: return z
    out = []; fin_avant = None
    for i, j in morceaux:
        if fin_avant is not None: out.append(np.zeros(min(int(blanc_max * SR), (i - fin_avant) * trame)))
        a, b = max(0, i * trame - 160), min(len(z), j * trame + 480)
        m = z[a:b].copy(); m *= env(len(m), .008, .03); out.append(m); fin_avant = j
    return np.concatenate(out)


def ou(nom, repli, **kw):
    c = C(nom, **kw)
    return c if c is not None else repli()

def poser_pic(buf, son, t, g=1.0):
    """Pose le son pour que son moment le plus fort tombe à t (ex. le « TCHOUM » quand les yeux se ferment)."""
    e = np.convolve(son ** 2, np.ones(480), "same"); pic = np.argmax(e) / SR
    if pic > t:                                   # trop de préparation : on garde la fin, en douceur
        son = son[int((pic - t) * SR):]; son = son * env(len(son), .15, .01)
    return poser(buf, son, max(0, t - pic), g)

# les petits mots : la vraie voix si elle est là, sinon la voix synthétique d'avant
_synth = dict(hihi=hihi, haha=haha, hehe=hehe, gloups=gloups, miam=miam, oh=oh, aie=aie, ouille=ouille, wouhou=wouhou,
              youpi=youpi, ohoh=ohoh, hein=hein, hmm=hmm, coucou=coucou, bof=bof, oups=oups, beurk=beurk, charabia=charabia, hic=hic)
def hihi(n=3, f=520, d=.11, baisse=.93): return ou("c_hihi", lambda: _synth["hihi"](n, f, d, baisse), vitesse=f / 560)
def haha(n=4, f=330): return ou("c_haha", lambda: _synth["haha"](n, f), vitesse=f / 340)
def hehe(n=2, f=300): return ou("c_hehe", lambda: _synth["hehe"](n, f), vitesse=f / 320)
def gloups(): return ou("c_gloups", _synth["gloups"])
def miam(): return ou("c_miam", _synth["miam"])
def oh(f=360, d=.3): return ou("c_ooh", lambda: _synth["oh"](f, d), duree=max(.45, d + .15))
def aie(): return ou("c_aie", _synth["aie"])
def ouille(): return ou("c_ouille", _synth["ouille"])
def wouhou(): return ou("c_wouhou", _synth["wouhou"])
def youpi(): return ou("c_youpi", _synth["youpi"])
def ohoh(): return ou("c_ohoh", _synth["ohoh"])
def hein(): return ou("c_hein", _synth["hein"])
def hmm(f=240, d=.6, fin=None): return ou("c_hmm", lambda: _synth["hmm"](f, d, fin), duree=d + .4)
def coucou(): return ou("c_coucou", _synth["coucou"])
def bof(): return ou("c_bof", _synth["bof"])
def oups(): return ou("c_oups", _synth["oups"])
def beurk(): return ou("c_beurk", _synth["beurk"])
def hic(f=560): return ou("c_hic", lambda: _synth["hic"](f), vitesse=f / 560)
def charabia(nb=6, question=False, graine=0, f=360):
    return ou("c_charabia", lambda: _synth["charabia"](nb, question, graine, f), vitesse=f / 360)


# ------------------------------------------------------------------ LES SONS
SONS = {}
def son(nom):
    def deco(fn): SONS[nom] = fn; return fn
    return deco

# ---- animations des yeux (numéros de claudy_messages.h) ----
@son("clin")              # 1, 1,3 s
def _(): return poser(poser(vide(1.3), clic(.02, 1500, 5000), .28), suite(cloche(2093, .5), vide(0)), .36, .5) + poser(vide(1.3), cloche(3136, .7), .46, .4)

@son("louche")            # 2
def _(): return poser(boing(320, 1.1, .35, 9) * .8, ohoh(), .9)

@son("pfff")              # 3 roule les yeux
def _(): return poser(ou("c_pfff", lambda: voix([("p", .03, 0, 0), ("f", .7, 0, 0, .9)])), bof(), .85)

@son("pompette")          # 4, 9 s, hoquets à 1,2 / 3,3 / 5,2 / 7,3 s
def _():
    b = vide(9.0)
    chant = voix([("a", .3, 300, 330), ("-", .05, 0, 0), ("n", .06, 330, 330), ("a", .3, 360, 300), ("-", .05, 0, 0),
                  ("n", .05, 280, 280), ("a", .6, 280, 220)], rauque=.15)
    b = poser(b, ou("c_lalala", lambda: chant), .1, .7)
    for k, t0 in enumerate((1.2, 3.3, 5.2, 7.3)): b = poser(b, hic(520 + 40 * k), t0)
    b = poser(b, ou("c_ohoh", lambda: voix([("o", .25, 330, 280), ("h", .04, 0, 0), ("o", .25, 300, 230)], rauque=.2)), 1.8, .7)   # oh oh
    b = poser(b, ou("c_oulala", lambda: voix([("ou", .5, 260, 300), ("i", .6, 300, 220)], rauque=.25), vitesse=.92), 3.8, .7)
    for t0 in rng.uniform(2, 8.5, 4): b = poser(b, pop(rng.uniform(900, 1700), .07), t0, .35)                 # bulles
    b = poser(b, haha(3, 260), 5.7, .8)
    return b

@son("tournis")           # 5, 3,2 s
def _():
    t = T(2.3); f = 700 + 400 * np.sin(2 * np.pi * np.cumsum(np.linspace(1.5, 6, len(t))) / SR)
    s = np.sin(phase_de(f)) * env(len(t), .05, .3) * .5
    return poser(poser(vide(3.2), s, 0), ou("c_oulala", lambda: voix([("ou", .2, 480, 520), ("h", .04, 0, 0), ("ou", .15, 500, 460), ("a", .12, 440, 420), ("a", .35, 420, 260)])), 2.3)

@son("amoureux")          # 6
def _():
    b = vide(5.5)
    for k in range(4): b = poser(b, battement(), k * .66, .9)
    b = poser(b, ou("c_aah", lambda: voix([("a", .25, 330, 420), ("a", .9, 420, 300), ("h", .2, 0, 0, .5)], souffle=.12)), 2.7, .9)
    for k, f in enumerate((1568, 1976, 2349, 3136)): b = poser(b, cloche(f, .8, .3), 2.8 + .12 * k, .25)
    return b

@son("ebloui")            # 7
def _():
    b = vide(4.5)
    for t0 in np.sort(rng.uniform(0, 3.8, 14)): b = poser(b, cloche(rng.choice([2093, 2349, 2637, 3136, 3520, 4186]), .5, .2), t0, .22)
    return poser(b, ou("c_waouh", lambda: voix([("ou", .15, 300, 360), ("a", .7, 380, 520)])), .3)

@son("larmes")            # 8, 7 s : trombone triste à moi + sanglots
def _():
    b = vide(7.0)
    for k, (f, d) in enumerate([(311, .45), (294, .45), (277, .45), (262, 1.3)]):
        t = T(d); fv = f * (1 + .02 * np.sin(2 * np.pi * 5 * t) * (t > .3))
        s = scie(fv, d); wah = .5 - .5 * np.cos(2 * np.pi * np.minimum(t / d, 1) * (1 if d < 1 else 3))
        s = passe_bande(s, 250, 2600) * (.4 + .6 * wah) * env(len(t), .03, .1)
        b = poser(b, s, .2 + .5 * k, .6)
    if C("c_snif") is not None: b = poser(b, C("c_snif"), 3.3)
    else:
        for k, t0 in enumerate((3.3, 3.9, 4.4)): b = poser(b, voix([("h", .04, 0, 0, .6), ("in", .16, 520 - 20 * k, 440)]), t0)
    b = poser(b, passe_bande(bruit(.35), 1500, 6000) * np.linspace(.1, .5, int(.35 * SR)), 5.2)   # renifle
    return b

@son("colere")            # 9
def _():
    b = vide(5.5)
    b = poser(b, ou("c_grr", lambda: voix([("r", .9, 120, 140), ("o", .3, 140, 120)], rauque=.6, hauteur=1)), .2)
    t = T(2.2); f = glisse(1800, 3200, 2.2, 0.5)
    sif = (np.sin(phase_de(f)) * .5 + .4 * passe_bande(bruit(2.2), 3000, 7000)) * env(len(t), .4, .2)
    b = poser(b, sif, 1.6, .7)
    return poser(b, ou("c_pfff", lambda: voix([("p", .03, 0, 0), ("f", .6, 0, 0, .9)])), 4.2, .8)

@son("dodo")              # 10, 9 s : ronfle
def _():
    b = vide(9.0)
    if C("c_ronfle") is not None:
        for k, t0 in enumerate((.3, 3.6)): b = poser(b, C("c_ronfle", vitesse=1 + .03 * k), t0)
        return b[:int(7.5 * SR)]
    for k in range(2):
        t = T(1.0); insp = passe_bas(bruit(1.0), 900) * (0.5 + .5 * np.sign(np.sin(2 * np.pi * 34 * t))) * np.sin(np.pi * t / 1.0) ** 2
        expi = sifflet(1700, 900, .7) * .35
        b = poser(poser(b, insp * .9, .3 + 2.9 * k), expi, 1.7 + 2.9 * k)
    return poser(b, voix([("m", .5, 200, 230), ("ou", .2, 230, 200)]), 8.0, .5) if C("c_ronfle") is None else b

@son("regard")            # 11
def _(): return poser(hmm(230, .55), sifflet(1200, 1700, .25), .7, .4)

@son("sursaut")           # 12
def _():
    b = ou("c_cri", lambda: voix([("h", .03, 0, 0), ("i", .35, 760, 920, 1)]), vitesse=1.15, duree=.5)
    b = poser(b, boing(250, .7, .5, 16) * .7, .25)
    return poser(b, hehe(2, 320), 1.5)

@son("neige")             # 13 (5 s, ça s'efface doucement)
def _():
    b = vide(3.6)
    for t0 in np.arange(0, 3.0, .2): b = poser(b, cloche(rng.choice([2637, 3136, 3520, 3951]), .35, .12) * (1 - t0 / 3.6), t0 + rng.uniform(-.03, .03), .2)
    return b

@son("noel")              # 14 : petite ritournelle de clochettes à moi
def _():
    mel = [(784, .2), (880, .2), (988, .4), (784, .2), (1175, .4), (988, .4), (880, .2), (784, .2), (659, .4), (784, .8)]
    b = vide(4.6); t0 = 0
    for f, d in mel: b = poser(b, poser(cloche(f, 1.0, .5) * .6, cloche(f * 2, .6, .2), 0, .2), t0); t0 += d
    for t1 in np.arange(0, 3.4, .2): b = poser(b, clic(.03, 5000, 7900) * .3, t1)
    return b

@son("hoquet")            # 15 : hics à 0,3 / 1,15 / 2,0 s
def _():
    b = vide(2.8)
    for k, t0 in enumerate((.3, 1.15, 2.0)): b = poser(b, hic(560 + 50 * k), t0)
    return poser(b, oups(), 2.35, .7)

@son("arcenciel")         # 16
def _():
    b = vide(3.0)
    for k, f in enumerate([523, 587, 659, 784, 880, 1047, 1175, 1319, 1568, 1760, 2093]): b = poser(b, pince(f, .9) * .5, k * .09)
    return poser(b, youpi(), 1.4)

def fusee(t_vol=.9):
    t = T(t_vol); f = glisse(700, 2600, t_vol, .7)
    monte = (np.sin(phase_de(f)) * .35 + .25 * passe_bande(bruit(t_vol), 2000, 6000)) * np.linspace(.3, 1, len(t))
    t2 = T(1.0); boum = passe_bas(bruit(1.0), 1200) * np.exp(-t2 * 5) * 1.3
    cr = vide(1.0)
    for t0 in rng.uniform(.1, .9, 25): cr = poser(cr, clic(.01, 3000, 7500), t0, .5)
    return poser(monte, boum + cr, t_vol)

@son("feu")               # 17
def _():
    b = vide(6.0)
    for t0 in (.1, 1.7, 3.4): b = poser(b, fusee(), t0, .9)
    b = poser(b, ou("c_ooh", lambda: voix([("o", .7, 300, 360)])), 2.7, .6)
    return poser(b, ou("c_aah", lambda: voix([("a", .8, 360, 300)])), 4.5, .7)

@son("reflechit")         # 18
def _():
    b = poser(vide(4.5), hmm(220, 1.3, 260), 0)
    for k in range(10): b = poser(b, blip(rng.choice([880, 1175, 1568, 2093]), .05, "sinus"), 1.6 + .2 * k, .35)
    return poser(b, ou("c_aah", lambda: voix([("a", .25, 420, 520)]), duree=.6), 3.8)

@son("ecoute")            # 19
def _():
    b = suite(blip(988, .08, "sinus"), vide(.06), blip(1319, .12, "sinus")) * .6
    return poser(b, voix([("ou", .3, 300, 360)]), .4, .5)

@son("halloween")         # 20
def _():
    t = T(2.4); f = glisse(600, 350, 2.4) * (1 + .04 * np.sin(2 * np.pi * 6 * t))
    b = np.sin(phase_de(f)) * env(len(t), .2, .4) * .5
    rire = ou("c_mouahaha", lambda: voix([("m", .12, 200, 220), ("ou", .1, 220, 260), ("a", .2, 260, 300)] +
                sum([[("h", .05, 0, 0, .8), ("a", .12, 300 - 18 * k, 280 - 18 * k)] for k in range(5)], []), rauque=.3))
    return poser(b, rire, 2.5)

@son("boude")             # 21
def _():
    h = ou("c_hmpf", lambda: voix([("m", .12, 260, 300), ("p", .03, 0, 0), ("f", .2, 0, 0, .8)]))
    gr = voix(sum([[("m", .07, 200 + 10 * (k % 2), 190), ("n", .07, 190, 200)] for k in range(8)], []))
    return poser(h, gr, .6, .7) if C("c_hmpf") is None else poser(h, C("c_pfff") if C("c_pfff") is not None else gr, 1.0, .7)

@son("baille")            # 22, 4,2 s
def _(): return poser(vide(4.2), ou("c_baille", lambda: voix([("h", .1, 0, 0, .5), ("a", .5, 240, 380), ("a", 1.0, 380, 200), ("o", .4, 200, 170), ("ou", .3, 170, 160), ("m", .25, 170, 190)], souffle=.12)), .4)

@son("rire")              # 23 (3 variantes)
def _(): return hihi(5, 560)
@son("rire2")
def _(): return haha(5, 340)
@son("rire3")
def _(): return hehe(3, 330) if C("c_hehe") is not None else poser(hehe(3, 330), voix([("k", .05, 0, 0), ("r", .15, 150, 140)], rauque=.5), .75, .6)

@son("eternue")           # 24 : a... a... (0→1,5 s) TCHOUM ! (1,5 s)
def _():
    b = vide(2.6)
    b = poser(b, voix([("h", .08, 0, 0, .6), ("a", .35, 380, 470)], souffle=.1), .05)
    b = poser(b, voix([("h", .08, 0, 0, .7), ("a", .5, 470, 620)], souffle=.12), .75)
    tch = voix([("t", .02, 0, 0, 1), ("ch", .14, 0, 0, 1.2), ("ou", .14, 520, 360), ("m", .1, 360, 300)])
    if C("c_atchoum") is not None: return poser_pic(vide(2.6), C("c_atchoum"), 1.55)
    return poser(b, tch, 1.48, 1.1)

@son("glitch")            # 25, 1,6 s
def _():
    b = vide(1.6); x = charabia(4, graine=7)
    for k in range(9):
        t0 = k * .16; morceau = x[int(rng.uniform(0, .3) * SR):][:int(.06 * SR)]
        b = poser(b, np.round(np.tile(morceau, 2) * 4) / 4, t0, .8)
    for t0 in rng.uniform(0, 1.5, 6): b = poser(b, blip(rng.uniform(200, 3000), .05), t0, .3)
    return b

@son("balle")             # 26 : sort à 0,7 s, rebondit 1,9 / 3,1 s, avalée 4,3 s
def _():
    b = vide(5.3)
    b = poser(b, pop(700, .12), .65)
    b = poser(b, boing(300, .6, .4, 18), 1.9, .8)
    b = poser(b, boing(360, .6, .4, 18), 3.1, .8)
    b = poser(b, gloups(), 4.25)
    return poser(b, miam(), 4.65, .8)

@son("luciole")           # 27 : bzz jusqu'à 6,4 s, gobée à 6,9 s
def _():
    b = vide(7.9)
    for t0, d in ((0, 1.3), (2.4, 1.1), (4.6, 1.8)):                # elle passe près de l'oreille, s'éloigne, revient
        t = T(d); f = 230 + 40 * np.sin(2 * np.pi * .7 * (t + t0)) + 15 * np.sin(2 * np.pi * 7 * t)
        bz = passe_bande(scie(f, d), 300, 3000) * (.35 + .25 * np.sin(2 * np.pi * .9 * t) ** 2) * env(len(t), .25, .3)
        b = poser(b, bz, t0, .6)
    return poser(poser(b, gloups(), 6.85), hmm(260, .5, 330), 7.3, .7)

@son("comete")            # 28 : touche la bouche à 3,2 s
def _():
    b = poser(vide(4.0), whoosh(2.6, 300, 3500, 800) * 1.2, .6)
    for t0 in np.arange(1.0, 3.0, .12): b = poser(b, cloche(rng.choice([3136, 3520, 4186]), .3, .08), t0, .1)
    return poser(b, oh(400, .35), 3.2)

@son("bisou")             # 29 : part à 0,9 s, arrive à 2,7 s
def _():
    b = vide(3.4)
    mwa = C("c_bisou")
    if mwa is not None: b = poser_pic(b, mwa, .8)
    else: b = poser(poser(b, voix([("m", .2, 300, 320), ("b", .02, 320, 320), ("a", .14, 380, 330)]), .55), pop(1600, .05), .76, .6)
    b = poser(b, sifflet(800, 2000, 1.7) * .25, .95)
    b = poser(b, cloche(2637, .8, .3), 2.7, .5)
    return poser(b, hihi(2, 600), 2.85, .7)

@son("question")          # 30
def _(): return poser(hein(), sifflet(500, 1400, .3) * .4, .55)

@son("exclamation")       # 31
def _(): return poser(cloche(1568, 1.0, .4, 1.3) * .6, oh(420, .28), .08)

@son("heure")             # 32 : cou-cou d'horloge + tic-tac
def _():
    b = vide(4.0)
    def coucou_horloge(f): t = T(.22); return (np.sin(2 * np.pi * f * t) + .1 * passe_bande(bruit(.22), 1000, 4000)) * env(len(t), .02, .08)
    for k in range(2): b = poser(poser(b, coucou_horloge(784), .1 + .7 * k), coucou_horloge(659), .38 + .7 * k)
    for k in range(6): b = poser(b, tok(1400 if k % 2 else 1100, .05), 1.6 + .38 * k, .5)
    return b

@son("musique")           # 33 : il chantonne (air à moi)
def _():
    notes = [(392, .25, "ou"), (440, .25, "bi"), (494, .5, "dou"), (440, .25, "ba"), (392, .25, "dou"), (330, .5, "bi"),
             (392, .25, "dou"), (523, .5, "ba"), (494, .25, "dé"), (392, .75, "dou")]
    s = []
    for f, d, syl in notes:
        f2 = f * .5
        if syl.startswith("b") or syl.startswith("d"): s.append(("b", .03, f2, f2)); v = syl[1:]
        else: v = syl
        v = {"ou": "ou", "i": "i", "a": "a", "é": "é"}[v]
        s.append((v, d - .05, f2, f2 * 1.01)); s.append(("-", .02, 0, 0))
    return ou("c_doubidou", lambda: voix(s, hauteur=1.6))

@son("chargement")        # 34 : bips, cale à 99 %, ding à 5,07 s
def _():
    b = vide(5.9)
    for k, t0 in enumerate(np.arange(.1, 2.9, .22)): b = poser(b, blip(600 + 70 * k, .05, "sinus"), t0, .35)
    for t0 in (3.3, 3.8, 4.3): b = poser(b, blip(1500, .05), t0, .25)
    b = poser(b, hmm(220, .5, 200), 3.5, .6)
    b = poser(b, cloche(2093, 1.0, .4, 1.2), 5.07, .7)
    return poser(b, oh(450, .25), 5.2, .6)

@son("hypnose")           # 35
def _():
    t = T(3.0); f = 500 + 180 * np.sin(2 * np.pi * .9 * t) * np.sin(2 * np.pi * .21 * t)
    return (np.sin(phase_de(f)) + .3 * np.sin(phase_de(f * 1.5))) * env(len(t), .3, .7) * .45

@son("radar")             # 36
def _():
    b = vide(5.6)
    for k in range(4):
        t = T(.9); p = np.sin(2 * np.pi * 1300 * t) * np.exp(-t * 10)
        b = poser(b, p * .5, .2 + 1.3 * k); b = poser(b, p * .15, .5 + 1.3 * k)
    return b

@son("lave")              # 37
def _():
    b = vide(4.0)
    for t0 in np.sort(rng.uniform(0, 3.5, 10)):
        d = rng.uniform(.12, .25); t = T(d)
        b = poser(b, np.sin(phase_de(glisse(rng.uniform(180, 260), rng.uniform(450, 700), d, .5))) * np.exp(-t * 14), t0, .6)
    return b

@son("kaleido")           # 38
def _():
    b = vide(3.4); gam = [523, 659, 784, 988, 1175, 1319, 1568]
    for k in range(18): b = poser(b, cloche(gam[(k * 3) % 7] * (2 if k % 4 == 3 else 1), .5, .18), .14 * k, .3)
    return b

@son("galaxie")           # 39
def _():
    t = T(3.3); s = np.zeros_like(t)
    for f in (330, 333, 495, 660, 990): s += np.sin(2 * np.pi * f * t + rng.uniform(0, 6))
    s = s * (.6 + .4 * np.sin(2 * np.pi * .5 * t)) * env(len(t), .8, 1.2) * .18
    for t0 in np.sort(rng.uniform(.4, 2.6, 6)): s = poser(s, cloche(rng.choice([2637, 3136, 3951]), .6, .2), t0, .12)
    return s

@son("cible")             # 40 : fléchette, impact à 1,7 s, « aïe »
def _():
    b = poser(vide(3.0), whoosh(.8, 800, 4000) * .8, .9)
    b = poser(b, mix(tok(260, .2) * 1.2, boing(400, .5, .3, 30) * .3), 1.7)
    return poser(b, aie(), 1.9)

@son("damier")            # 41 : arcade
def _():
    b = vide(3.0); gam = [262, 330, 392, 523, 392, 330]
    for k in range(20): b = poser(b, blip(gam[k % 6] * (2 if k >= 12 else 1), .07) * .35, .14 * k)
    return b

@son("fugue")             # 42 : regarde, file à 1,5 s, revient 3,8→5 s, penaud
def _():
    b = vide(6.0)
    b = poser(b, hein(), .05, .6)
    b = poser(b, whoosh(.5, 600, 2500) * .7, 1.45)
    for k in range(7): b = poser(b, tok(900 + 150 * (k % 2), .06) * (1 - k / 8), 1.5 + .09 * k)
    for k in range(6): b = poser(b, tok(1300, .04) * .4, 3.9 + .2 * k)
    return poser(b, ou("c_pardon", lambda: hehe(2, 250)), 5.05, .8)

@son("rebond")            # 43
def _():
    b = vide(5.0)
    for k, t0 in enumerate(np.cumsum(rng.uniform(.4, .8, 8))):
        if t0 < 4.8: b = poser(b, blip(440 if k % 2 else 660, .05, "carre") * .3, t0)
    return b

@son("jackpot")           # 44 : rouleaux 0→2,6 s, clac 2,6 et 3,4 s (le résultat suit)
def _():
    b = vide(3.55); t0 = 0; dt = .045
    while t0 < 2.6: b = poser(b, clic(.012, 1500, 5000), t0, .6); t0 += dt; dt *= 1.012
    while t0 < 3.4: b = poser(b, clic(.012, 1500, 5000), t0, .4); t0 += dt * 1.4
    for t1 in (2.6, 3.4): b = poser(b, tok(500, .12), t1)
    return b
@son("jackpot_gagne")
def _():
    b = fanfare([523, 659, 784, 1047, 784, 1047], .1, .6)
    for t0 in np.arange(.1, 1.6, .05): b = poser(b, cloche(rng.choice([2637, 3136, 3520]), .2, .05) * .25, t0)
    return poser(b, wouhou(), 1.3)
@son("jackpot_perdu")
def _(): return suite(fanfare([392, 370], .25, .25) * .5, fanfare([349], .1, .7) * .5, ou("c_ohoh", lambda: voix([("o", .5, 300, 220)])) * .8)

@son("decompte")          # 45 : bips à 0 / 0,95 / 1,9 s, surprise à 2,85 s
def _():
    b = vide(4.2)
    for k in range(3): b = poser(b, blip(880, .15, "sinus") * .6, .05 + .95 * k)
    b = poser(b, fanfare([523, 659, 784, 1047], .1, .5) * .6, 2.8)
    b = poser(b, ou("c_tadaa", lambda: vide(.1)), 2.85)
    t = T(.6); langue = scie(glisse(500, 750, .6) * 1, .6) * env(len(t), .02, .1)   # langue de belle-mère
    return poser(b, passe_bande(langue, 400, 3000) * .5, 3.4)

@son("filantes")          # 46
def _():
    b = vide(6.0)
    for t0 in (.5, 2.6, 4.4): b = poser(b, whoosh(.8, 2500, 600) * .7, t0)
    return poser(b, ou("c_waouh", lambda: voix([("ou", .5, 320, 420)])), 1.4, .6)

@son("pluie")             # 47 : averse, tonnerre, arc-en-ciel à 5,4 s
def _():
    b = vide(7.0); t = T(2.6)
    av = passe_bande(bruit(2.6), 1500, 7000) * .12 * env(len(t), .5, 1.0)
    b = poser(b, av, 0)
    for t0 in rng.uniform(.2, 4.0, 25): b = poser(b, pop(rng.uniform(1500, 3000), .03), t0, .12)
    t2 = T(1.8); b = poser(b, passe_bas(bruit(1.8), 600) * np.exp(-t2 * 2.2) * (1 + .5 * np.sin(2 * np.pi * 7 * t2)) * .9, 2.0)
    for k, f in enumerate([523, 659, 784, 1047, 1319]): b = poser(b, pince(f, .9) * .5, 5.4 + .1 * k)
    return poser(b, oh(420, .4), 5.9)

@son("zoom")              # 49 : moteur, déclic à 3,2 s
def _():
    b = vide(4.2)
    for k, t0 in enumerate((.2, 1.2, 2.3)):
        t = T(.45); b = poser(b, passe_bande(doux(150 + 40 * k + 30 * t, .45), 300, 2500) * .25 * env(len(t), .05, .08), t0)
    b = poser(b, clic(.02, 2000, 7000) * 1.2, 3.2); b = poser(b, clic(.03, 800, 4000), 3.29)
    return poser(b, hihi(2, 560), 3.6, .6)

@son("eclipse")           # 50
def _():
    t = T(2.4); s = sum(np.sin(2 * np.pi * f * t + k) * (1 + .3 * np.sin(2 * np.pi * .7 * t + k)) for k, f in enumerate((440, 554, 659, 880)))
    s = s * env(len(t), 1.0, 1.0) * .25
    return poser(s, cloche(880, 1.2, .5), 1.9, .4)

@son("trounoir")          # 51
def _():
    t = T(3.0); f = glisse(1500, 90, 3.0, .6)
    s = (np.sin(phase_de(f)) * .5 + whoosh(3.0, 3000, 300) * .6) * env(len(t), .1, .05)
    return poser(s, pop(500, .15) * 1.2, 3.0)

@son("yinyang")           # 52 : bol tibétain
def _():
    t = T(3.0); s = np.zeros_like(t)
    for r, g in ((1, 1), (2.71, .5), (5.1, .25)): s += g * np.sin(2 * np.pi * 330 * r * t) * np.exp(-t * (.7 + r * .2)) * (1 + .3 * np.sin(2 * np.pi * 3 * t))
    return s * env(len(t), .005, .2) * .5

@son("aquarium")          # 53 : blub blub
def _():
    b = vide(4.5)
    for t0 in np.sort(rng.uniform(0, 4, 14)): b = poser(b, pop(rng.uniform(500, 1100), .1), t0, .45)
    for t0 in (1.0, 1.45): b = poser(b, sinus(glisse(250, 520, .12), .12) * np.exp(-T(.12) * 18), t0, .7)
    return b

# ---- bêtises (la planche de l'appli) ----
def battements(d, f, jitter, graine, f1=(500, 600), f2=(1100, 1000)):
    """Train d'impulsions irrégulières (lèvres, gorge) passé dans 2 résonances : plus naturel qu'une onde carrée."""
    r = np.random.default_rng(graine); n = int(d * SR); x = np.zeros(n); i = 0.0; k = 0
    fv = np.broadcast_to(np.asarray(f, float), (n,)) if np.ndim(f) == 0 else f
    while i < n:
        x[int(i)] = r.uniform(.6, 1.0); k += 1
        i += SR / fv[int(i)] * r.uniform(1 - jitter, 1 + jitter)
    x = lfilter([1], [1, -.6], x)
    y = _resonateur(x, np.linspace(*f1, n), 180) + .6 * _resonateur(x, np.linspace(*f2, n), 260)
    return y + .08 * passe_bande(r.standard_normal(n), 300, 2500) * np.abs(y).max()

def prout_(d, f, graine):
    r = np.random.default_rng(graine); t = T(d)
    fv = f * (1 + .2 * np.sin(2 * np.pi * r.uniform(3, 7) * t)) * glisse(1, r.uniform(.7, 1.3), d)
    s = battements(d, fv, .35, graine, (300, 380), (700, 650))
    s = s * (.7 + .3 * np.sin(2 * np.pi * r.uniform(9, 15) * t) ** 2)
    return s * env(len(t), .01, .08)

def rot_():
    d = .7; t = T(d)
    f = 72 * (1 + .25 * np.sin(np.pi * t / d))
    s = battements(d, f, .45, 7, (520, 720), (950, 1150))
    return s * np.sin(np.pi * np.minimum(t / d, 1)) ** .6

@son("prout")
def _(): return prout_(.7, 110, 1)
@son("prout2")
def _(): return suite(prout_(.15, 150, 2), prout_(.12, 170, 3), prout_(.5, 120, 4), pause=.05)
@son("prout3")
def _(): return prout_(1.2, 240, 5) * .9   # le petit qui siffle...

@son("rot")
def _(): return rot_()
@son("pouet")
def _():
    def k(d): t = T(d); return passe_bande(doux(400 * (1 + .02 * np.sin(2 * np.pi * 30 * t)), d), 400, 2600) * env(len(t), .01, .03)
    return suite(k(.18), k(.3), pause=.07)
@son("boing")
def _(): return boing(200, 1.0, .5, 12)
@son("sifflet")
def _(): return suite(sifflet(500, 2000, .5), sifflet(2000, 400, .7))
@son("tadaa")
def _(): return poser(fanfare([523, 523, 784], .12, .7) * .6, ou("c_tadaa", lambda: vide(.1)), .05)
@son("tambour")
def _(): return poser(tambour_roule(1.8), mix(cymbale(1.4) * .6, tok(200, .2)), 1.8)
@son("charabia")
def _(): return charabia(7, False, 1, 345)
@son("charabia2")
def _(): return charabia(5, True, 2, 400)
@son("charabia3")
def _(): return suite(charabia(4, False, 3, 330), charabia(5, True, 4, 380), pause=.25)
@son("ouille")
def _(): return ouille()
@son("wouhou")
def _(): return wouhou()
@son("youpi")
def _(): return youpi()
@son("miam")
def _(): return suite(miam(), miam() * .8, pause=.1)
@son("ohoh")
def _(): return ohoh()
@son("coucou")
def _(): return coucou()
@son("hein")
def _(): return hein()
@son("bof")
def _(): return bof()
@son("oups")
def _(): return oups()
@son("beurk")
def _(): return beurk()
@son("gloups")
def _(): return gloups()
@son("hihi")
def _(): return hihi(3, 620)
@son("cri")                # cri de dessin animé qui tombe dans le vide
def _(): return ou("c_cri", lambda: voix([("a", 1.4, 700, 300, 1)], souffle=.08) * np.linspace(1, .4, int(1.4 * SR)))
@son("sirene")             # sirène de clown
def _(): return suite(*[sifflet(f1, f2, .35) for f1, f2 in ((600, 1200), (1200, 600)) * 2])
@son("pop")
def _(): return pop(800, .12)
@son("zip")
def _():
    b = vide(.45)
    for k, t0 in enumerate(np.linspace(0, .4, 30)): b = poser(b, clic(.008, 1500 + 80 * k, 6000), t0, .6)
    return b
@son("bravo")              # applaudissements
def _():
    b = vide(2.2)
    for t0 in rng.uniform(0, 2.0, 120): b = poser(b, passe_bande(bruit(.02), 700, 4000) * decroit(int(.02 * SR), .005), t0, rng.uniform(.2, .6))
    return b * env(len(b), .2, .6)
@son("chatouille")
def _(): return suite(hihi(2, 700), haha(3, 400), pause=.05)
@son("he")
def _(): return ou("c_hehe", lambda: voix([("h", .04, 0, 0), ("é", .2, 420, 520)]), duree=.45)


# ------------------------------------------------------------------ mise en forme + ADPCM
_piece = None
def piece(x):
    """Un soupçon de pièce (réverbération très courte) : les bruits calculés sonnent moins « collés à l'oreille »."""
    global _piece
    if _piece is None:
        r = np.random.default_rng(7); n = int(.15 * SR)
        _piece = passe_bas(r.standard_normal(n) * np.exp(-np.arange(n) / (.05 * SR)), 3500); _piece /= np.sqrt((_piece ** 2).sum())
    return x + .25 * np.convolve(x, _piece)[:len(x)]

def finir(x):
    x = np.asarray(x, float)
    x = np.concatenate([x, np.zeros(int(.08 * SR))])
    x = piece(x)
    x = passe_haut(x, 350, 4)                                    # comme la voix : sous 350 Hz le petit HP déforme
    x = passe_bas(x, 7600, 4)
    pic = np.max(np.abs(x)) or 1
    x = x / pic
    x = np.tanh(1.3 * x) / np.tanh(1.3)                          # à peine de compression
    return np.clip(x * 0.9, -1, 1)

PAS = [7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118,
       130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060,
       1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484,
       7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767]
IDX = [-1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8]

def adpcm(x16):
    pred, idx = 0, 0; nib = []
    for s in x16:
        pas = PAS[idx]; diff = int(s) - pred; code = 0
        if diff < 0: code = 8; diff = -diff
        delta = pas >> 3
        if diff >= pas: code |= 4; diff -= pas; delta += pas
        pas >>= 1
        if diff >= pas: code |= 2; diff -= pas; delta += pas
        pas >>= 1
        if diff >= pas: code |= 1; delta += pas
        pred = pred - delta if code & 8 else pred + delta
        pred = max(-32768, min(32767, pred))
        idx = max(0, min(88, idx + IDX[code]))
        nib.append(code)
    if len(nib) % 2: nib.append(0)
    return bytes((nib[i] | (nib[i + 1] << 4)) for i in range(0, len(nib), 2))

SEUIL = 0.006          # en dessous (≈ −44 dB) un bloc de 256 échantillons est du silence

def coder(x16):
    """CLA2 : suite de morceaux. 0x00 + u16 n = n échantillons de silence ;
       0x02 + u16 n = n échantillons PCM 16 bits, sans compression (22 déc.)."""
    B = 256; n = len(x16) // B * B; x16 = x16[:n]
    fort = np.abs(x16.reshape(-1, B).astype(int)).max(1) > SEUIL * 32767
    out = bytearray(); i = 0
    while i < len(fort):
        j = i
        while j < len(fort) and fort[j] == fort[i] and (j - i) * B < 65000: j += 1
        m = (j - i) * B
        if fort[i]: out += b"\x02" + struct.pack("<H", m) + x16[i * B:j * B].astype("<i2").tobytes()
        else: out += b"\x00" + struct.pack("<H", m)
        i = j
    return bytes(out), n

def ecrire(nom, x):
    x16 = np.round(x * 32767).astype(np.int16)
    os.makedirs(os.path.join(ICI, "fichiers"), exist_ok=True); os.makedirs(os.path.join(ICI, "apercu"), exist_ok=True)
    with open(os.path.join(ICI, "fichiers", nom + ".cla"), "wb") as f:
        data, n = coder(x16)
        f.write(b"CLA2" + struct.pack("<II", SR, n) + data)
    with wave.open(os.path.join(ICI, "apercu", nom + ".wav"), "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes(x16.tobytes())


def faire_paquet():
    """claudy_sons.pak : TOUS les fichiers/*.ima en un seul paquet (écrit tel quel dans la partition du cerveau)."""
    noms = sorted(f[:-4] for f in os.listdir(os.path.join(ICI, "fichiers")) if f.endswith(".cla"))
    datas = [open(os.path.join(ICI, "fichiers", n + ".cla"), "rb").read() for n in noms]
    debut = 8 + 28 * len(noms); tete = b"CPK1" + struct.pack("<HH", len(noms), 0); corps = b""
    for n, d in zip(noms, datas):
        assert len(n.encode()) < 20, n
        tete += n.encode().ljust(20, b"\0") + struct.pack("<II", debut + len(corps), len(d)); corps += d
    paquet = tete + corps
    assert len(paquet) <= 0x600000, "trop gros pour la zone des bruitages (6 Mo)"
    open(os.path.join(ICI, "claudy_sons.pak"), "wb").write(paquet)
    h = 2166136261
    for b in paquet: h = ((h ^ b) * 16777619) & 0xffffffff
    print("claudy_sons.pak : %d sons, %d Ko (place : 6144 Ko), somme %x" % (len(noms), len(paquet) // 1024, h))


# sons qui ont un moment calé tard dans l'animation (les autres s'arrêtent à 2,6 s, l'animation continue en silence)
LONGUEUR_MAX = {"pompette": 8.2, "luciole": 7.9, "dodo": 7.5, "fugue": 6.0, "chargement": 5.9, "pluie": 6.6, "balle": 5.3,
                "feu": 5.4, "larmes": 4.6, "colere": 4.8, "decompte": 4.0, "zoom": 4.0, "halloween": 4.4, "comete": 3.8,
                "jackpot": 3.6, "bisou": 3.5, "musique": 3.8, "baille": 4.0, "tambour": 3.1, "noel": 3.0, "cible": 2.8,
                "hoquet": 2.8, "eternue": 2.6, "tournis": 3.2, "reflechit": 4.2}


if __name__ == "__main__":
    import sys
    choix = sys.argv[1:] or list(SONS)
    total = 0
    for nom in choix:
        x = SONS[nom]()
        lim = LONGUEUR_MAX.get(nom, 2.6)                              # la place compte : 6 Mo pour tout
        if len(x) > lim * SR: x = x[:int(lim * SR)] * env(int(lim * SR), .001, .6)
        x = finir(x)
        ecrire(nom, x)
        k = os.path.getsize(os.path.join(ICI, "fichiers", nom + ".cla")); total += k
        print("%-15s %5.2f s %4d Ko" % (nom, len(x) / SR, k // 1024))
    print("%d sons, %d Ko en tout" % (len(choix), total // 1024))
    faire_paquet()
