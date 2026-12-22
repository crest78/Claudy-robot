# =====================================================================
#  Claudy : ses CRIS et ONOMATOPÉES (hihi, atchoum, ouille, miam...) dans
#  SA voix, Fenrir, comme ses phrases (fabriquer_phrases.py). Ils
#  remplacent la petite voix de robot synthétique des bruitages.
#
#  Python 3 seul. Clé Google dans cle_gemini.txt (à côté), jamais affichée.
#    python fabriquer_cris.py
#  Les cris déjà faits sont gardés dans voix_cris/ (on reprend où on s'est
#  arrêté : l'offre gratuite de Google est limitée par jour, « HTTP 429 » =
#  relancer plus tard). Les WAV bruts vont ensuite dans le dépôt :
#  fabriquer_sons.py les nettoie et les cale sur les animations.
# =====================================================================
import os, sys, time, wave
from fabriquer_voix import ICI, cle
import fabriquer_phrases as fp

DOSSIER = os.path.join(ICI, "voix_cris")
STYLE = ("Joue ce bruit de bouche comme un jeune mec drôle et expressif, narquois mais attachant, voix masculine "
         "naturelle, en français, sans aucun effet, sans accent, ne dis rien d'autre que le texte ({ton}) : ")

# nom (commence par c_), ton, texte — dans l'ordre de priorité (les plus utilisés d'abord)
CRIS = [
    ("c_hihi",     "il glousse, petit rire étouffé",            "Hihihi !"),
    ("c_atchoum",  "il sent venir un éternuement puis éternue très fort", "Ah… ah… aaah… ATCHOUM !"),
    ("c_haha",     "il éclate de rire",                          "Ha ha ha ha ha !"),
    ("c_hic",      "un seul hoquet, très court",                 "Hic !"),
    ("c_ouille",   "il s'est fait mal",                          "Ouille !"),
    ("c_aie",      "il reçoit une fléchette, surpris",           "Aïe !"),
    ("c_gloups",   "il avale tout rond d'un coup",               "Gloups !"),
    ("c_miam",     "gourmand, ravi",                             "Miam miam !"),
    ("c_coucou",   "joyeux, il dit bonjour",                     "Coucou !"),
    ("c_ronfle",   "il ronfle bruyamment en dormant, puis souffle", "Rrrrrron… pfffiiiiiou…"),
    ("c_baille",   "il bâille longuement, fatigué",              "Aaaaaaahouuum…"),
    ("c_hehe",     "rire malicieux, en coin",                    "Héhé…"),
    ("c_youpi",    "fou de joie",                                "Youpi !"),
    ("c_wouhou",   "il fait la fête",                            "Wouhouuuu !"),
    ("c_oups",     "il vient de faire une bêtise",               "Oups !"),
    ("c_hein",     "perplexe",                                   "Hein ?"),
    ("c_beurk",    "dégoûté",                                    "Beurk !"),
    ("c_ohoh",     "il sent venir la catastrophe",               "Oh-oh…"),
    ("c_ooh",      "émerveillé devant un feu d'artifice",        "Ooooooh !"),
    ("c_waouh",    "ébloui",                                     "Waouh !"),
    ("c_hmm",      "il réfléchit longuement",                    "Hmmmmm…"),
    ("c_hmpf",     "il boude, vexé",                             "Hmpf !"),
    ("c_pfff",     "il lève les yeux au ciel",                   "Pfff…"),
    ("c_grr",      "fâché tout rouge, il grogne",                "Grrrrr !"),
    ("c_snif",     "il pleure et renifle",                       "Snif… snif…"),
    ("c_cri",      "il tombe dans le vide en criant",            "Aaaaaaaaah !"),
    ("c_mouahaha", "rire de méchant pour rire, Halloween",       "Mouahahahaha !"),
    ("c_bisou",    "il envoie un gros bisou",                    "Mwah !"),
    ("c_tadaa",    "fier de lui",                                "Tadaaa !"),
    ("c_oulala",   "il a la tête qui tourne",                    "Oulalala…"),
    ("c_lalala",   "un peu pompette, il chantonne faux",         "La la la laaa…"),
    ("c_doubidou", "il chantonne joyeusement un petit air",      "Dou bi dou bi dou baaa !"),
    ("c_pardon",   "penaud, gêné",                               "Héhé… pardon."),
    ("c_bof",      "blasé",                                      "Bof…"),
    ("c_charabia", "il parle une langue inventée, très sérieux", "Blabli blou bla ? Bli !"),
    ("c_aah",      "soulagé, ravi",                              "Aaaah !"),
]


def main():
    os.makedirs(DOSSIER, exist_ok=True)
    fp.STYLE = STYLE                       # même voix Fenrir et mêmes modèles que les phrases
    k = None; rates = []
    for nom, ton, texte in CRIS:
        wav = os.path.join(DOSSIER, nom + ".wav")
        if os.path.exists(wav): continue
        fp.TONS[nom] = ton
        k = k or cle()
        try: pcm, taux = fp.demander(k, nom, texte)
        except RuntimeError as e: rates.append(nom); print("%-12s raté (%s)" % (nom, e)); continue
        with wave.open(wav + ".tmp", "wb") as w:
            w.setnchannels(1); w.setsampwidth(2); w.setframerate(taux); w.writeframes(pcm[:len(pcm) // 2 * 2])
        os.replace(wav + ".tmp", wav); print("%-12s %.1f s" % (nom, len(pcm) / 2 / taux)); time.sleep(3)
    faits = len([n for n, _, _ in CRIS if os.path.exists(os.path.join(DOSSIER, n + ".wav"))])
    print("%d cris sur %d dans voix_cris/" % (faits, len(CRIS)))
    if rates: sys.exit("Il en manque %d : relance plus tard, ceux déjà faits sont gardés." % len(rates))


if __name__ == "__main__":
    main()
