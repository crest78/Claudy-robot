#!/usr/bin/env python3
"""Rend plus graves les cris trop aigus (Gemini les fait parfois sonner comme une voix de femme).

Garde l'original dans voix_cris/originaux/ et réécrit voix_cris/<nom>.wav avec la hauteur
baissée par WORLD (pyworld) : le timbre et la durée restent, seule la note descend.
Règle : si la note médiane dépasse 200 Hz, on la ramène vers 170 Hz (et le haut vers 280 Hz),
jamais plus de 10 demi-tons. Usage : python3 abaisser_cris.py   (pip install pyworld)
"""
import glob, os, shutil
import numpy as np, pyworld as pw
from scipy.io import wavfile

ICI = os.path.dirname(os.path.abspath(__file__))
CRIS, ORIG = os.path.join(ICI, "voix_cris"), os.path.join(ICI, "voix_cris", "originaux")


def abaisser(x, r):
    """x : son entre -1 et 1. Renvoie (son plus grave, note avant, facteur), ou None s'il n'y a rien à baisser."""
    f0, t = pw.harvest(x, r, f0_floor=60, f0_ceil=700)
    v = f0[f0 > 0]
    if len(v) < 60: return None                    # trop court ou pas de voix (hic, souffle)
    p50, p90 = np.percentile(v, [50, 90])
    if p50 <= 200: return None
    k = max(0.56, min(1.0, 170 / p50, 280 / p90))  # 0,56 = 10 demi-tons
    sp = pw.cheaptrick(x, f0, t, r); ap = pw.d4c(x, f0, t, r)
    y = pw.synthesize(f0 * k, sp, ap, r)[:len(x)]
    return y * np.abs(x).max() / (np.abs(y).max() + 1e-9), p50, k


def main():
    os.makedirs(ORIG, exist_ok=True)
    for f in sorted(glob.glob(os.path.join(CRIS, "c_*.wav"))):
        nom = os.path.basename(f)
        src = os.path.join(ORIG, nom) if os.path.exists(os.path.join(ORIG, nom)) else f
        r, x = wavfile.read(src)
        x = x.astype(np.float64); x = x if x.ndim == 1 else x.mean(1); x /= 32768
        grave = abaisser(x, r)
        if not grave: continue
        y, p50, k = grave
        if src == f: shutil.copy(f, os.path.join(ORIG, nom))
        wavfile.write(f, r, (np.clip(y, -1, 1) * 32767).astype(np.int16))
        print(f"{nom}: {p50:.0f} Hz -> {p50 * k:.0f} Hz ({12 * np.log2(k):+.1f} demi-tons)")


if __name__ == "__main__":
    main()
