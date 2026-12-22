#!/usr/bin/env python3
"""Réunit les phrases normales (v_…) et les répliques trash (t_…) dans UN paquet .pcmpak.

Le cerveau remplace TOUT son paquet à chaque envoi : ne jamais lui envoyer les répliques seules,
sinon la voix normale (Fenrir) est effacée.

    python assembler_paquet.py                 -> refait claudy_voix_trash.pcmpak
    python assembler_paquet.py --envoyer IP    -> puis l'envoie au cerveau et le relit

Sources : claudy_voix.pcmpak (fabriquer_phrases.py) et repliques_trash/*.wav (16 bits mono).
"""
import glob, json, os, struct, subprocess, sys, urllib.request, wave

ICI = os.path.dirname(os.path.abspath(__file__))
NORMAL = os.path.join(ICI, "claudy_voix.pcmpak")
TRASH = os.path.join(ICI, "repliques_trash")
SORTIE = os.path.join(ICI, "claudy_voix_trash.pcmpak")
MAX_PHRASES, PLACE = 64, 0xA00000 - 0x400000   # 4 à 10 Mo (10 à 16 Mo = bruitages, 22 déc.)


def lire_paquet(chemin):
    d = open(chemin, "rb").read()
    assert d[:4] == b"CVX1", chemin
    for i in range(struct.unpack_from("<I", d, 4)[0]):
        nom, debut, taux, nb = struct.unpack_from("<20sIII", d, 8 + 32 * i)
        yield nom.rstrip(b"\0").decode(), taux, d[debut:debut + 2 * nb]


def lire_wav(chemin):
    with wave.open(chemin) as w:
        assert (w.getnchannels(), w.getsampwidth()) == (1, 2) and 8000 <= w.getframerate() <= 48000, chemin
        return os.path.splitext(os.path.basename(chemin))[0], w.getframerate(), w.readframes(w.getnframes())


def somme(d):                         # FNV-1a, comme GET /bruit/voix/somme du cerveau
    h = 2166136261
    for b in d: h = ((h ^ b) * 16777619) & 0xffffffff
    return "%x" % h


def main():
    phrases = list(lire_paquet(NORMAL)) + [lire_wav(f) for f in sorted(glob.glob(os.path.join(TRASH, "t_*.wav")))]
    noms = [p[0] for p in phrases]
    normales = {n[2:] for n in noms if n.startswith("v_")}; trash = {n[2:] for n in noms if n.startswith("t_")}
    assert len(set(noms)) == len(noms) <= MAX_PHRASES and all(len(n) <= 19 for n in noms)
    boulot = {b["n"][2:] for b in json.load(open(os.path.join(TRASH, "boulot.json"), encoding="utf-8"))}   # seulement en 😈
    assert normales | boulot == trash and not normales & boulot, "à vérifier : %s" % sorted((normales | boulot) ^ trash)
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
