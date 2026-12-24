#!/usr/bin/env python3
"""Les phrases 😇 en plus (repliques_normales/variantes.json) dans la vraie voix de Claudy : Fenrir, comme ses 20 premières.

    python fabriquer_variantes.py     -> repliques_normales/v_xxx.wav, puis lancer assembler_paquet.py

Même clé (cle_gemini.txt), même consigne de voix et même nettoyage que fabriquer_phrases.py. Les prises brutes restent dans
voix_fenrir/ : on peut relancer après un « HTTP 429 », il ne refait que ce qui manque. Pour refaire une phrase : effacer sa prise.
Rangées en 16 kHz et non 24 : le son est de toute façon coupé à 7,6 kHz, et la place manque dans le cerveau.
"""
import json, os, sys, time, wave
import numpy as np
from fabriquer_voix import ICI, cle
from fabriquer_phrases import BRUT, SR, TONS, demander, nettoyer

DOSSIER, TAUX = os.path.join(ICI, "repliques_normales"), 16000


def ecrire(chemin, taux, pcm):
    with wave.open(chemin + ".tmp", "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(taux); w.writeframes(pcm)
    os.replace(chemin + ".tmp", chemin)


def en_16k(pcm):
    z = np.frombuffer(pcm, "<i2"); n = len(z) // 3 * 3; m = n * TAUX // SR
    y = np.fft.irfft(np.fft.rfft(z[:n])[:m // 2 + 1], m) * m / n
    return np.clip(np.round(y), -32768, 32767).astype("<i2").tobytes()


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
        son = en_16k(nettoyer(brut)); ecrire(os.path.join(DOSSIER, nom + ".wav"), TAUX, son)
        print("%-12s %.1f s" % (nom, len(son) / 2 / TAUX))
    if rates: sys.exit("Il manque %d phrases : relance plus tard, celles déjà faites sont gardées." % len(rates))


if __name__ == "__main__":
    main()
