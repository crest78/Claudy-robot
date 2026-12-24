#!/usr/bin/env python3
"""Les phrases 😇 en plus (repliques_normales/variantes.json) dans la vraie voix de Claudy : Fenrir, comme ses 20 premières.

    python fabriquer_variantes.py     -> repliques_normales/v_xxx.wav, puis lancer assembler_paquet.py

Même clé (cle_gemini.txt), même consigne de voix et même nettoyage que fabriquer_phrases.py. Les prises brutes restent dans
voix_fenrir/ : on peut relancer après un « HTTP 429 », il ne refait que ce qui manque. Pour refaire une phrase : effacer sa prise.
Une prise trop aiguë est rendue plus grave (règle d'abaisser_cris.py : pip install pyworld scipy "setuptools<80") et les
longs silences sont raccourcis : il répond plus vite et ça prend moins de place.
"""
import json, os, sys, tempfile, time, wave
import numpy as np
from abaisser_cris import abaisser
from assembler_paquet import TAUX, au_taux
from fabriquer_voix import ICI, cle
from fabriquer_phrases import BRUT, SR, TONS, demander, nettoyer

DOSSIER = os.path.join(ICI, "repliques_normales")
PAUSE = .22                             # s : silence le plus long gardé au milieu d'une phrase


def ecrire(chemin, taux, pcm):
    with wave.open(chemin + ".tmp", "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(taux); w.writeframes(pcm)
    os.replace(chemin + ".tmp", chemin)


def pas_trop_aigu(brut):
    """Chemin de la prise à utiliser : elle-même, ou une copie plus grave si Google l'a dite trop aiguë."""
    with wave.open(brut) as w: taux = w.getframerate(); x = np.frombuffer(w.readframes(w.getnframes()), "<i2") / 32768
    grave = abaisser(x, taux)
    if not grave: return brut
    y, note, k = grave; copie = os.path.join(tempfile.gettempdir(), os.path.basename(brut))
    ecrire(copie, taux, (np.clip(y, -1, 1) * 32767).astype("<i2").tobytes())
    print("  trop aiguë : %.0f Hz -> %.0f Hz" % (note, note * k))
    return copie


def pauses_courtes(pcm, taux):
    z = np.frombuffer(pcm, "<i2"); bloc = taux // 100; n = len(z) // bloc
    muet = np.sqrt((z[:n * bloc].reshape(n, bloc).astype(float) ** 2).mean(1)) < 200
    garde = np.ones(len(z), bool); i = 0; marge = int(PAUSE * 100) // 2     # en blocs de 10 ms, gardés de chaque côté
    while i < n:
        j = i
        while j < n and muet[j]: j += 1
        if j - i > 2 * marge: garde[(i + marge) * bloc:(j - marge) * bloc] = False
        i = j + 1
    return z[garde].tobytes()


def main():
    os.makedirs(BRUT, exist_ok=True)
    k = None; rates = []
    for r in json.load(open(os.path.join(DOSSIER, "variantes.json"), encoding="utf-8")):
        nom, brut = r["n"], os.path.join(BRUT, r["n"] + ".wav")
        if not os.path.exists(brut):
            k = k or cle(); TONS[nom] = r["ton"]
            try: pcm, taux = demander(k, nom, r["texte"])
            except RuntimeError as e: rates.append(nom); print("%-12s raté (%s)" % (nom, e)); continue
            ecrire(brut, taux, pcm[:len(pcm) // 2 * 2]); time.sleep(3)
        son = au_taux(pauses_courtes(nettoyer(pas_trop_aigu(brut)), SR), SR, TAUX); ecrire(os.path.join(DOSSIER, nom + ".wav"), TAUX, son)
        print("%-12s %.1f s" % (nom, len(son) / 2 / TAUX))
    if rates: sys.exit("Il manque %d phrases : relance plus tard, celles déjà faites sont gardées." % len(rates))


if __name__ == "__main__":
    main()
