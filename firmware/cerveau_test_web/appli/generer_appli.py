# Fabrique ../appli.h (l'appli iPhone, servie aussi par le cerveau quand Claudy est sans sa base).
# Référence : crest78/robot-claudy-deplacement, firmware/base_roulante/page/telecommande.html
# -> recopier ce fichier ici après chaque changement de l'appli, puis : python appli/generer_appli.py
import gzip, hashlib, os
ici = os.path.dirname(os.path.abspath(__file__))
html = open(os.path.join(ici, "telecommande.html"), encoding="utf-8").read()
gz = gzip.compress(html.encode("utf-8"), 9, mtime=0)      # trois fois plus petite : dans la carte, et sur le Wi-Fi
octets = lambda b: "\n".join(",".join(str(x) for x in b[i:i + 24]) + "," for i in range(0, len(b), 24))
png = open(os.path.join(ici, "icone.png"), "rb").read()   # icône du raccourci iPhone
open(os.path.join(ici, "..", "appli.h"), "w", encoding="utf-8", newline="\n").write(
    "// FICHIER FABRIQUÉ par appli/generer_appli.py (copie de l'appli iPhone de la base roulante)\n"
    "#pragma once\n#include <pgmspace.h>\n"
    f'#define APPLI_VERSION "{hashlib.sha1(gz).hexdigest()[:10]}"\n'
    "static const uint8_t APPLI_GZ[] PROGMEM = {\n" + octets(gz) + "\n};\n\n"
    "static const uint8_t ICONE_PNG[] PROGMEM = {\n" + octets(png) + "\n};\n")
