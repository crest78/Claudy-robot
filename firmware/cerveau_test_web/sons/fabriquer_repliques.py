#!/usr/bin/env python3
"""Enregistre les répliques 😈 en plus (repliques_trash/variantes.json) avec la voix choisie par matt :
Supertonic 3, voix M3, en local et gratuite.

    pip install supertonic          (télécharge ~400 Mo de modèle la première fois)
    python fabriquer_repliques.py [dossier du modèle]

Une réplique déjà enregistrée est gardée : efface son .wav pour la refaire. Ensuite : assembler_paquet.py.
"""
import json, os, sys, wave
import numpy as np
from supertonic import TTS

ICI = os.path.dirname(os.path.abspath(__file__))
# les 😇 (repliques_normales) se font en Fenrir, la voix de Claudy, jamais avec celle-ci : matt entend tout de suite le mélange
DOSSIERS = [os.path.join(ICI, "repliques_trash")]
SR = 16000                              # comme les 32 premières


def nettoyer(z, taux):
    """16 kHz, sans grave (le petit haut-parleur déforme sous 350 Hz), sans blancs, au même niveau que les autres."""
    fort = np.where(abs(z) > .02 * abs(z).max())[0]
    z = z[max(0, fort[0] - taux // 16):fort[-1] + taux // 8]
    n = 2 * len(z); x = np.fft.rfft(z, n); f = np.fft.rfftfreq(n, 1 / taux)
    x *= 1 / np.sqrt(1 + (300 / np.maximum(f, 1)) ** 16)
    m = int(round(n * SR / taux)); y = np.fft.irfft(x[:m // 2 + 1], m)[:int(len(z) * SR / taux)] * m / n
    y = y / np.sqrt((y ** 2).mean()) * .15
    haut = abs(y).max()
    if haut > .95: y = np.tanh(y / haut * 1.2) / np.tanh(1.2) * .95     # crêtes arrondies
    return np.round(y * 32767).astype("<i2")


def main():
    tts = TTS(model_dir=sys.argv[1], auto_download=False) if len(sys.argv) > 1 else TTS()
    voix = tts.get_voice_style("M3")
    for dossier, r in [(d, r) for d in DOSSIERS for r in json.load(open(os.path.join(d, "variantes.json"), encoding="utf-8"))]:
        chemin = os.path.join(dossier, r["n"] + ".wav")
        if os.path.exists(chemin): continue
        son, _ = tts.synthesize(r["texte"], voice_style=voix, lang="fr")
        y = nettoyer(np.asarray(son, float).ravel(), tts.sample_rate)
        with wave.open(chemin, "wb") as w:
            w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes(y.tobytes())
        print("%-12s %.1f s  %s" % (r["n"], len(y) / SR, r["texte"]))


if __name__ == "__main__":
    main()
