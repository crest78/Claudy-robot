# =====================================================================
#  Claudy : ses 20 phrases dans SA voix (Fenrir, un garçon narquois),
#  sans compression (PCM 16 bits, 48 kHz), rangées dans la flash du
#  cerveau au-delà de 4 Mo. Le cerveau les joue avant les anciennes
#  phrases compressées de claudy_sons_voix.pak.
#
#  Il faut Python 3 + numpy, et la clé Google dans cle_gemini.txt (à côté).
#
#    python fabriquer_phrases.py                            -> claudy_voix.pcmpak
#    python fabriquer_phrases.py --envoyer 192.168.100.164  -> et l'envoie
#
#  Les phrases déjà dites sont gardées dans voix_fenrir/ : le script reprend
#  où il s'est arrêté. L'offre gratuite de Google est limitée par jour et par
#  modèle (repart vers 9 h) : en cas de « HTTP 429 », relancer plus tard.
#  Sans les 20 phrases, rien n'est fabriqué ni envoyé.
# =====================================================================
import base64, json, os, re, struct, subprocess, sys, time, urllib.error, urllib.request, wave
import numpy as np
from fabriquer_voix import ICI, MODELES, PHRASES, cle

BRUT = os.path.join(ICI, "voix_fenrir")
SORTIE = os.path.join(ICI, "claudy_voix.pcmpak")
VOIX, SR = "Fenrir", 48000
COUPE_BAS, COUPE_HAUT = 350, 7600     # Hz : sous 350 Hz le petit haut-parleur déforme (mesuré le 22 déc.)
STYLE = ("Dis cette réplique en français de France, comme un jeune mec sûr de lui, narquois et taquin, un peu bad boy "
         "mais attachant, sourire en coin, l'air de celui à qui on ne la fait pas, voix masculine naturelle, décontractée "
         "et fluide, sans aucun effet, sans accent étranger ni régional ({ton}) : ")
TONS = {
    "v_coucou": "charmeur, sûr de son effet", "v_peur": "il sursaute puis fait semblant de rien",
    "v_sourire": "charmeur, narquois", "v_rire": "il éclate de rire, moqueur",
    "v_chatouille": "il glousse malgré lui", "v_bisou": "faussement gêné, fier de lui",
    "v_triste": "sincère et doux, sans moquerie", "v_grimace": "dégoûté, moqueur",
    "v_waouh": "impressionné malgré lui", "v_bravo": "beau joueur, un brin moqueur",
    "v_ouille": "il a mal, il râle", "v_tournis": "étourdi", "v_debout": "soulagé, il frime",
    "v_hein": "perplexe, un sourcil levé", "v_revoila": "narquois, content quand même",
    "v_vu": "malicieux, il t'a pris sur le fait", "v_aurevoir": "décontracté, un peu tendre",
    "v_langue": "vexé pour rire, provocateur", "v_super": "enthousiaste, cool", "v_ennui": "blasé, il soupire",
}


def demander(k, nom, texte):
    corps = json.dumps({
        "contents": [{"parts": [{"text": STYLE.format(ton=TONS[nom]) + texte}]}],
        "generationConfig": {"responseModalities": ["AUDIO"],
                             "speechConfig": {"voiceConfig": {"prebuiltVoiceConfig": {"voiceName": VOIX}}}},
    }).encode()
    erreur = ""
    for essai in range(2):
        for modele in reversed(MODELES):
            r = urllib.request.Request(
                "https://generativelanguage.googleapis.com/v1beta/models/%s:generateContent" % modele,
                data=corps, headers={"Content-Type": "application/json", "x-goog-api-key": k})
            try:
                p = json.load(urllib.request.urlopen(r, timeout=60))["candidates"][0]["content"]["parts"][0]["inlineData"]
                g = re.search(r"rate=(\d+)", p["mimeType"])
                return base64.b64decode(p["data"]), int(g.group(1)) if g else 24000
            except urllib.error.HTTPError as e: erreur = "HTTP %d" % e.code
            except Exception as e: erreur = type(e).__name__
        if not essai: time.sleep(20)
    raise RuntimeError(erreur)


def nettoyer(chemin):
    """Coupe les blancs, passe à 48 kHz, filtre 350 Hz - 7,6 kHz, met toutes les phrases au même niveau."""
    with wave.open(chemin) as w:
        taux = w.getframerate(); z = np.frombuffer(w.readframes(w.getnframes()), "<i2") / 32768
    fort = np.where(abs(z) > .02 * abs(z).max())[0]
    z = z[max(0, fort[0] - 600):fort[-1] + taux // 10]
    r = SR // taux; n = 2 * len(z)
    spectre = np.zeros(r * n // 2 + 1, complex); x = np.fft.rfft(z, n); spectre[:len(x) - 1] = x[:-1]
    f = np.fft.rfftfreq(r * n, 1 / SR)
    spectre *= 1 / np.sqrt(1 + (COUPE_BAS / np.maximum(f, 1)) ** 8) / np.sqrt(1 + (f / COUPE_HAUT) ** 16)
    y = np.fft.irfft(spectre, r * n)[:r * len(z)] * r
    x = np.fft.rfft(y); f = np.fft.rfftfreq(len(y), 1 / SR)          # niveau perçu : au-dessus de 400 Hz
    y = y / (np.sqrt(2 * (abs(x[f > 400]) ** 2).sum()) / len(y)) * .12
    return np.round(y * min(1, .95 / abs(y).max()) * 32767).astype("<i2").tobytes()


def somme(d):                         # FNV-1a, comme GET /bruit/voix/somme du cerveau
    h = 2166136261
    for b in d: h = ((h ^ b) * 16777619) & 0xffffffff
    return "%x" % h


def main():
    envoyer = sys.argv[sys.argv.index("--envoyer") + 1] if "--envoyer" in sys.argv else None
    os.makedirs(BRUT, exist_ok=True)
    k = None; rates = []
    for nom, _, texte in PHRASES:
        wav = os.path.join(BRUT, nom + ".wav")
        if os.path.exists(wav): continue
        k = k or cle()
        try: pcm, taux = demander(k, nom, texte)
        except RuntimeError as e: rates.append(nom); print("%-14s raté (%s)" % (nom, e)); continue
        with wave.open(wav + ".tmp", "wb") as w:
            w.setnchannels(1); w.setsampwidth(2); w.setframerate(taux); w.writeframes(pcm[:len(pcm) // 2 * 2])
        os.replace(wav + ".tmp", wav); print("%-14s %.1f s" % (nom, len(pcm) / 2 / taux)); time.sleep(3)
    if rates: sys.exit("Il manque %d phrases : relance plus tard, celles déjà faites sont gardées." % len(rates))

    # paquet CVX1 : nb u32, puis {nom 20, début, taux, nb échantillons} par phrase, puis le PCM
    noms = sorted(n for n, _, _ in PHRASES); sons = [nettoyer(os.path.join(BRUT, n + ".wav")) for n in noms]
    debut = 8 + 32 * len(noms); tete = b"CVX1" + struct.pack("<I", len(noms))
    for n, s in zip(noms, sons): tete += n.encode().ljust(20, b"\0") + struct.pack("<III", debut, SR, len(s) // 2); debut += len(s)
    d = tete + b"".join(sons)
    with open(SORTIE, "wb") as f: f.write(d)
    print("claudy_voix.pcmpak : %d phrases, %d Ko, somme %s" % (len(noms), len(d) // 1024, somme(d)))
    if envoyer:
        subprocess.run(["curl", "-f", "-s", "-S", "-F", "paquet=@" + SORTIE, "http://%s/bruit/voix" % envoyer], check=True)
        with urllib.request.urlopen("http://%s/bruit/voix/somme?n=%d" % (envoyer, len(d)), timeout=60) as r: lu = r.read().decode()
        print("\nEnvoyé et vérifié." if lu == somme(d) else "\nATTENTION : le cerveau a lu %s, recommence l'envoi." % lu)


if __name__ == "__main__":
    main()
