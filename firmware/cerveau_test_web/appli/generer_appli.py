# Fabrique ../appli.h (l'appli iPhone, servie aussi par le cerveau quand Claudy est sans sa base).
# Référence : crest78/robot-claudy-deplacement, firmware/base_roulante/page/telecommande.html
# -> recopier ce fichier ici après chaque changement de l'appli, puis : python appli/generer_appli.py
import os
ici = os.path.dirname(os.path.abspath(__file__))
html = open(os.path.join(ici, "telecommande.html"), encoding="utf-8").read()
assert ")appli\"" not in html
open(os.path.join(ici, "..", "appli.h"), "w", encoding="utf-8", newline="\n").write(
    "// FICHIER FABRIQUÉ par appli/generer_appli.py (copie de l'appli iPhone de la base roulante)\n"
    "#pragma once\n#include <pgmspace.h>\n"
    'static const char APPLI[] PROGMEM = R"appli(' + html + ')appli";\n')
