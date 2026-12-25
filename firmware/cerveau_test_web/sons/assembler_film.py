# Fabrique un paquet « CRP1 » de répliques de film pour ../repliques.h (ffmpeg nécessaire).
#   python assembler_film.py <dossier> <sortie.crp> [--adresse claudy.local]
# <dossier> : liste.json = {"titre": "...", "repliques": [{"nom", "texte", "grossier"}]} (0 sage, 1 😈, 2 😈 et jamais au hasard) et <nom>.mp3 (ou .wav)
# Les extraits appartiennent au film : ne mets ni les sons ni le paquet dans ce dépôt.
import json, os, struct, subprocess, sys, tempfile, urllib.request, uuid
PLACE, MP3_MAX, MAX_REP = 0x160000, 65536, 160        # partition « spiffs » de default.csv
FILTRE = ("aformat=channel_layouts=mono,highpass=f=200,silenceremove=start_periods=1:start_threshold=-50dB,areverse,"
          "silenceremove=start_periods=1:start_threshold=-50dB,areverse,loudnorm=I=-15:TP=-1.5")   # le petit haut-parleur déforme dans le grave

def somme(b):
    h = 2166136261
    for x in b: h = (h ^ x) * 16777619 & 0xFFFFFFFF
    return "%x" % h

def coupe(t, n):                                      # n octets au plus, sans couper une lettre accentuée
    return t.encode()[:n].decode(errors="ignore").encode()

def assembler(dossier, debit=29):
    d = json.load(open(os.path.join(dossier, "liste.json"), encoding="utf-8")); r = d["repliques"]
    assert 0 < len(r) <= MAX_REP and len({x["nom"] for x in r}) == len(r)
    entrees, corps, debut = b"", b"", 40 + 96 * len(r)
    with tempfile.TemporaryDirectory() as tmp:
        for x in r:
            src = next(p for p in (os.path.join(dossier, x["nom"] + e) for e in (".mp3", ".wav")) if os.path.exists(p))
            w, m = os.path.join(tmp, "a.wav"), os.path.join(tmp, "a.mp3")
            subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", src, "-af", FILTRE, "-ar", "24000", w], check=True)
            subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", w, "-c:a", "libmp3lame", "-abr", "1", "-b:a", f"{debit}k",
                            "-map_metadata", "-1", "-write_xing", "0", "-id3v2_version", "0", m], check=True)
            b = open(m, "rb").read(); assert 0 < len(b) <= MP3_MAX, x["nom"]
            nom = x["nom"].encode("ascii"); assert len(nom) < 32
            entrees += struct.pack("<32s48sIIII", nom, coupe(x["texte"], 47), debut + len(corps), len(b),
                                   (os.path.getsize(w) - 44) // 48, int(x["grossier"]))
            corps += b
    p = b"CRP1" + struct.pack("<I32s", len(r), coupe(d["titre"], 31)) + entrees + corps
    assert len(p) <= PLACE - 600, f"{len(p)} octets, {PLACE - 600} au plus : baisse le débit"      # 600 : emballage du formulaire
    return p, len(r)

if __name__ == "__main__":
    p, n = assembler(sys.argv[1]); open(sys.argv[2], "wb").write(p)
    print(n, "répliques,", len(p), "octets, somme", somme(p))
    if "--adresse" in sys.argv:
        a = "http://" + sys.argv[sys.argv.index("--adresse") + 1]; f = uuid.uuid4().hex
        corps = (f'--{f}\r\nContent-Disposition: form-data; name="paquet"; filename="film.crp"\r\n'
                 'Content-Type: application/octet-stream\r\n\r\n').encode() + p + f"\r\n--{f}--\r\n".encode()
        print(urllib.request.urlopen(urllib.request.Request(a + "/bruit/repliques", corps, {"Content-Type": "multipart/form-data; boundary=" + f}), timeout=180).read().decode())
        lu = urllib.request.urlopen(f"{a}/bruit/repliques/somme?n={len(p)}", timeout=60).read().decode()
        print("contrôle :", "bon" if lu == somme(p) else f"DIFFÉRENT ({lu})")
