# =====================================================================
#  Claudy : ajoute des PHRASES dites par une vraie voix (Gemini TTS, gratuit)
#  aux 87 bruitages, et envoie le tout au cerveau.
#
#  Rien à installer : Python 3 seul (pas de numpy).
#
#  La clé Google (la même que pour la caméra) :
#    - soit dans la variable d'environnement GEMINI_API_KEY,
#    - soit collée seule dans un fichier  cle_gemini.txt  à côté de ce script
#      (Bloc-notes → coller → Enregistrer sous… cle_gemini.txt).
#  Le script ne l'affiche jamais.
#
#  Lancer :
#    python fabriquer_voix.py                      -> fabrique claudy_sons_voix.pak
#    python fabriquer_voix.py --envoyer claudy.local   (ou 192.168.100.164)
#    python fabriquer_voix.py --deja-faites --envoyer 192.168.100.164   (quota épuisé : envoie celles qui existent)
#
#  Les phrases déjà fabriquées sont gardées dans voix/ (on ne repaye rien,
#  et le quota gratuit est petit : le script attend entre deux phrases).
# =====================================================================
import base64, json, math, os, struct, sys, time, urllib.request, urllib.error, wave

ICI = os.path.dirname(os.path.abspath(__file__))
SR = 16000
VOIX = "Leda"          # voix Google jeune et claire (choisie le 21 déc. ; Puck avait un accent)
MODELES = ["gemini-3.1-flash-tts-preview", "gemini-2.5-flash-preview-tts"]   # gratuits (offre gratuite Google)
STYLE = ("Dis cette réplique en français de France, prononcé comme par un comédien parisien natif, "
         "sans accent anglais, étranger ni régional, comme un petit robot "
         "très expressif, drôle et attachant, ton naturel et vivant ({ton}) : ")

# nom (moins de 20 caractères, commence par v_) , ton, texte — dans l'ordre de priorité
PHRASES = [
    ("v_coucou",     "joyeux",              "Coucou toi !"),
    ("v_peur",       "surpris, il sursaute", "Aaah ! Tu m'as fait peur !"),
    ("v_sourire",    "attendri",            "Oh, quel joli sourire !"),
    ("v_rire",       "mort de rire",        "Ha ha ha ! Trop drôle !"),
    ("v_chatouille", "il glousse",          "Hihi, ça chatouille !"),
    ("v_bisou",      "gêné, il rougit",     "Un bisou ? Je rougis !"),
    ("v_triste",     "inquiet, doux",       "Oh, ça va pas ?"),
    ("v_grimace",    "dégoûté pour rire",   "Beurk, quelle grimace !"),
    ("v_waouh",      "émerveillé",          "Waouh !"),
    ("v_bravo",      "fier",                "Bravo, champion !"),
    ("v_ouille",     "il a mal, il râle",   "Ouille, ça fait mal !"),
    ("v_tournis",    "étourdi",             "Oh là là, ça tourne…"),
    ("v_debout",     "soulagé",             "Ouf, je suis debout !"),
    ("v_hein",       "perplexe",            "Hein ? Quoi ?"),
    ("v_revoila",    "ravi",                "Ah, te revoilà !"),
    ("v_vu",         "malicieux",           "Je t'ai vu !"),
    ("v_aurevoir",   "un peu triste",       "Au revoir, reviens vite !"),
    ("v_langue",     "vexé pour rire",      "Pfff, la langue ? Pas sympa !"),
    ("v_super",      "enthousiaste",        "Super, j'adore !"),
    ("v_ennui",      "il s'ennuie, soupire", "Bon… on s'ennuie, là."),
]

PLACE = 0x160000       # partition des sons du cerveau (1,375 Mo)
SR_PAQUET = 8000       # les phrases sont rangées à 8 kHz (2 fois plus petites ; le cerveau les relit à 16 kHz)


def cle():
    k = os.environ.get("GEMINI_API_KEY", "").strip()
    f = os.path.join(ICI, "cle_gemini.txt")
    if not k and os.path.exists(f): k = open(f, encoding="utf-8-sig").read().strip()
    if not k: sys.exit("Pas de clé : colle ta clé Google dans cle_gemini.txt (à côté de ce script).")
    return k


def demander(k, texte, ton):
    corps = json.dumps({
        "contents": [{"parts": [{"text": STYLE.format(ton=ton) + texte}]}],
        "generationConfig": {"responseModalities": ["AUDIO"],
                             "speechConfig": {"voiceConfig": {"prebuiltVoiceConfig": {"voiceName": VOIX}}}},
    }).encode()
    derniere = ""
    for modele in MODELES:
        for essai in range(4):
            r = urllib.request.Request(
                "https://generativelanguage.googleapis.com/v1beta/models/%s:generateContent" % modele,
                data=corps, headers={"Content-Type": "application/json", "x-goog-api-key": k})
            try:
                d = json.load(urllib.request.urlopen(r, timeout=90))
                for p in d["candidates"][0]["content"]["parts"]:
                    if "inlineData" in p:
                        mime = p["inlineData"].get("mimeType", "")
                        taux = int(mime.split("rate=")[1].split(";")[0]) if "rate=" in mime else 24000
                        return base64.b64decode(p["inlineData"]["data"]), taux
                derniere = "pas d'audio dans la réponse"
            except urllib.error.HTTPError as e:
                derniere = "HTTP %d" % e.code
                if e.code == 429: time.sleep(30 * (essai + 1)); continue      # quota gratuit : on patiente
                if e.code in (400, 403, 404): break                           # modèle pas dispo : suivant
                time.sleep(5)
            except Exception as e:
                derniere = type(e).__name__; time.sleep(5)
    raise RuntimeError(derniere)


# ------------------------------------------------------------ traitement du son
def vers_16k(pcm, taux):
    x = [s / 32768 for s in struct.unpack("<%dh" % (len(pcm) // 2), pcm)]
    if taux == SR: return x
    n = int(len(x) * SR / taux); out = []
    for i in range(n):
        t = i * taux / SR; j = int(t); f = t - j
        out.append(x[j] * (1 - f) + (x[j + 1] if j + 1 < len(x) else 0) * f)
    return out

def finir(x):
    a = math.exp(-2 * math.pi * 200 / SR); y = []; px = py = 0.0      # passe-haut 200 Hz (petit HP)
    for s in x: py = a * (py + s - px); px = s; y.append(py)
    pic = max(1e-6, max(abs(s) for s in y))
    seuil = 0.02 * pic; i = 0; j = len(y)
    while i < j and abs(y[i]) < seuil: i += 1
    while j > i and abs(y[j - 1]) < seuil: j -= 1
    y = y[max(0, i - 160):min(len(y), j + 800)]                           # coupe les blancs autour
    k = math.tanh(1.4)
    return [max(-1, min(1, math.tanh(1.4 * s / pic) / k * 0.92)) for s in y]

PAS = [7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118,
       130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060,
       1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484,
       7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767]
IDX = [-1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8]

def adpcm(x16):                      # identique à fabriquer_sons.py (et au décodeur du cerveau)
    pred, idx = 0, 0; nib = []
    for s in x16:
        pas = PAS[idx]; diff = s - pred; code = 0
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

def vers_8k(x):                       # petit filtre puis 1 échantillon sur 2
    return [(x[i - 1] if i else 0) * 0.25 + x[i] * 0.5 + (x[i + 1] if i + 1 < len(x) else 0) * 0.25 for i in range(0, len(x), 2)]

def cla2(x, taux=SR):
    x16 = [int(round(s * 32767)) for s in x]
    B = 256; n = len(x16) // B * B; x16 = x16[:n]
    fort = [max(abs(v) for v in x16[k:k + B]) > 0.008 * 32767 for k in range(0, n, B)]
    out = bytearray(); i = 0
    while i < len(fort):
        j = i
        while j < len(fort) and fort[j] == fort[i] and (j - i) * B < 65000: j += 1
        m = (j - i) * B
        out += (b"\x01" + struct.pack("<H", m) + adpcm(x16[i * B:j * B])) if fort[i] else (b"\x00" + struct.pack("<H", m))
        i = j
    return b"CLA2" + struct.pack("<II", taux, n) + bytes(out), x16


# ------------------------------------------------------------ paquet
def lire_paquet(chemin):
    d = open(chemin, "rb").read(); assert d[:4] == b"CPK1", "claudy_sons.pak abîmé"
    n = struct.unpack("<H", d[4:6])[0]; sons = {}
    for i in range(n):
        e = d[8 + 28 * i:36 + 28 * i]; debut, taille = struct.unpack("<II", e[20:28])
        sons[e[:20].rstrip(b"\0").decode()] = d[debut:debut + taille]
    return sons

def ecrire_paquet(sons, chemin):
    noms = sorted(sons); debut = 8 + 28 * len(noms)
    tete = b"CPK1" + struct.pack("<HH", len(noms), 0); corps = b""
    for nm in noms:
        tete += nm.encode().ljust(20, b"\0") + struct.pack("<II", debut + len(corps), len(sons[nm])); corps += sons[nm]
    open(chemin, "wb").write(tete + corps)
    return len(tete + corps)


def main():
    envoyer = sys.argv[sys.argv.index("--envoyer") + 1] if "--envoyer" in sys.argv else None
    deja = "--deja-faites" in sys.argv          # n'ajoute que les phrases déjà fabriquées (quota épuisé)
    k = None if deja else cle()
    os.makedirs(os.path.join(ICI, "voix"), exist_ok=True)
    sons = {n: d for n, d in lire_paquet(os.path.join(ICI, "claudy_sons.pak")).items() if not n.startswith("v_")}
    taille = 8 + sum(28 + len(d) for d in sons.values())
    for nom, ton, texte in PHRASES:
        wav = os.path.join(ICI, "voix", nom + ".wav")
        if not os.path.exists(wav) and deja: continue
        if not os.path.exists(wav):
            print("%-14s « %s » …" % (nom, texte), end=" ", flush=True)
            try: pcm, taux = demander(k, texte, ton)
            except RuntimeError as e: print("raté (%s)" % e); continue
            x = finir(vers_16k(pcm, taux))
            with wave.open(wav, "wb") as w:
                w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR)
                w.writeframes(struct.pack("<%dh" % len(x), *[int(round(s * 32767)) for s in x]))
            print("%.1f s" % (len(x) / SR)); time.sleep(7)                  # quota gratuit : ~10 par minute
        with wave.open(wav) as w: x16 = struct.unpack("<%dh" % w.getnframes(), w.readframes(w.getnframes()))
        donnees, _ = cla2(vers_8k([s / 32767 for s in x16]), SR_PAQUET)
        if taille + 28 + len(donnees) > PLACE: print("%s : plus de place, pas ajoutée" % nom); continue
        sons[nom] = donnees; taille += 28 + len(donnees)
    sortie = os.path.join(ICI, "claudy_sons_voix.pak")
    t = ecrire_paquet(sons, sortie)
    nv = sum(1 for n in sons if n.startswith("v_"))
    print("\nclaudy_sons_voix.pak : %d sons dont %d phrases, %d Ko sur 1408" % (len(sons), nv, t // 1024))
    if envoyer:
        import subprocess
        print("Envoi au cerveau (%s)…" % envoyer)
        subprocess.run(["curl", "-f", "-F", "paquet=@" + sortie, "http://%s/bruit/paquet" % envoyer], check=True)
        print("\nEnvoyé ! Essai : http://%s/bruit?n=v_coucou" % envoyer)


if __name__ == "__main__":
    main()
