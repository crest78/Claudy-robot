#!/usr/bin/env python3
"""Réunit les phrases normales (v_…) et les répliques trash (t_…) dans UN paquet .pcmpak.

Le cerveau remplace TOUT son paquet à chaque envoi : ne jamais lui envoyer les répliques seules,
sinon la voix normale (Fenrir) est effacée.

    python assembler_paquet.py                 -> refait claudy_voix_trash.pcmpak
    python assembler_paquet.py --envoyer IP    -> puis l'envoie au cerveau et le relit

Sources : claudy_voix.pcmpak (fabriquer_phrases.py), repliques_normales/*.wav (😇, pour les enfants aussi, en voix Fenrir seulement)
et repliques_trash/*.wav (😈), en 16 bits mono.
"""
import glob, json, os, struct, subprocess, sys, urllib.request, wave
import numpy as np

ICI = os.path.dirname(os.path.abspath(__file__))
NORMAL = os.path.join(ICI, "claudy_voix.pcmpak")
TRASH = os.path.join(ICI, "repliques_trash")
NORMALES = os.path.join(ICI, "repliques_normales")
SORTIE = os.path.join(ICI, "claudy_voix_trash.pcmpak")
MAX_PHRASES, PLACE = 96, 0xA00000 - 0x400000   # 4 à 10 Mo (10 à 16 Mo = bruitages, 22 déc.)


TAUX = 16000                                   # les phrases et répliques ajoutées
TAUX_BASE = 19200                              # les 20 premières : 24 kHz ne tient plus, et en 16 kHz les « s » s'entendent moins


def au_taux(pcm, taux, voulu):
    if taux == voulu: return pcm
    pas = taux // 400; z = np.frombuffer(pcm, "<i2"); n = len(z) // pas * pas; m = n * voulu // taux
    y = np.fft.irfft(np.fft.rfft(z[:n])[:m // 2 + 1], m) * m / n
    return np.clip(np.round(y), -32768, 32767).astype("<i2").tobytes()


def lire_paquet(chemin):
    d = open(chemin, "rb").read()
    assert d[:4] == b"CVX1", chemin
    for i in range(struct.unpack_from("<I", d, 4)[0]):
        nom, debut, taux, nb = struct.unpack_from("<20sIII", d, 8 + 32 * i)
        yield nom.rstrip(b"\0").decode(), taux, sans_blancs(d[debut:debut + 2 * nb], taux)


def lire_wav(chemin):
    with wave.open(chemin) as w:
        assert (w.getnchannels(), w.getsampwidth()) == (1, 2) and 8000 <= w.getframerate() <= 48000, chemin
        return os.path.splitext(os.path.basename(chemin))[0], w.getframerate(), sans_blancs(w.readframes(w.getnframes()), w.getframerate())


def sans_blancs(pcm, taux):
    """Coupe le silence avant et après (les 32 premières en avaient 1,2 s) : il répond plus vite et ça libère de la place."""
    e = memoryview(pcm).cast("h"); seuil = max(map(abs, e)) * .01
    fort = [i for i in range(len(e)) if abs(e[i]) > seuil]
    return bytes(e[max(0, fort[0] - taux // 16):fort[-1] + taux // 10])


def somme(d):                         # FNV-1a, comme GET /bruit/voix/somme du cerveau
    h = 2166136261
    for b in d: h = ((h ^ b) * 16777619) & 0xffffffff
    return "%x" % h


def main():
    base = [(n, TAUX_BASE, au_taux(p, t, TAUX_BASE)) for n, t, p in lire_paquet(NORMAL)]; normales = {p[0][2:] for p in base}
    phrases = base + [lire_wav(f) for f in sorted(glob.glob(os.path.join(NORMALES, "v_*.wav")))]
    phrases += [lire_wav(f) for f in sorted(glob.glob(os.path.join(TRASH, "t_*.wav")))]
    noms = [p[0] for p in phrases]
    trash = {n[2:] for n in noms if n.startswith("t_")}
    assert len(set(noms)) == len(noms) <= MAX_PHRASES and all(len(n) <= 19 for n in noms)
    boulot = {b["n"][2:] for b in json.load(open(os.path.join(TRASH, "boulot.json"), encoding="utf-8"))}   # seulement en 😈
    plus = {b["n"][2:] for b in json.load(open(os.path.join(TRASH, "variantes.json"), encoding="utf-8"))}   # variantes et party
    assert normales | boulot | plus == trash and not normales & (boulot | plus), "à vérifier : %s" % sorted((normales | boulot | plus) ^ trash)
    enfants = {b["n"] for b in json.load(open(os.path.join(NORMALES, "variantes.json"), encoding="utf-8"))}
    assert {n for n in noms if n.startswith("v_")} <= enfants | {"v_" + n for n in normales}, "repliques_normales : à vérifier"
    debut = 8 + 32 * len(phrases); tete = b"CVX1" + struct.pack("<I", len(phrases))
    for nom, taux, pcm in phrases:
        tete += struct.pack("<20sIII", nom.encode(), debut, taux, len(pcm) // 2); debut += len(pcm)
    d = tete + b"".join(p[2] for p in phrases)
    assert len(d) <= PLACE, "trop gros"
    with open(SORTIE, "wb") as f: f.write(d)
    print("%s : %d phrases, %d octets, somme %s" % (os.path.basename(SORTIE), len(phrases), len(d), somme(d)))
    if "--envoyer" in sys.argv:
        ip = sys.argv[sys.argv.index("--envoyer") + 1]
        subprocess.run(["curl", "-f", "-s", "-S", "-F", "paquet=@" + SORTIE, "http://%s/bruit/voix" % ip], check=True)
        with urllib.request.urlopen("http://%s/bruit/voix/somme?n=%d" % (ip, len(d)), timeout=60) as r: lu = r.read().decode()
        print("\nEnvoyé et vérifié." if lu == somme(d) else "\nATTENTION : le cerveau a lu %s, recommence l'envoi." % lu)


if __name__ == "__main__":
    main()
