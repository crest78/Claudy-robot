#!/usr/bin/env python3
"""Prépare Marlin pour faire rouler Claudy avec une BTT SKR Mini E3.

Le script part de la configuration officielle « Ender-3 + SKR Mini E3 » de
Marlin et ne change que ce qu'il faut pour un robot à 2 roues :

  * roue gauche = axe X, roue droite = axe Y (moteurs branchés sur XM et YM) ;
  * pas de thermistance branchée : capteurs factices (998, 25 °C fixes),
    sinon Marlin s'arrête au démarrage avec « MINTEMP » ;
  * pas de butées logicielles : les roues tournent sans fin, sans homing ;
  * vitesses et accélérations douces, courant des TMC2209 réglable ici ;
  * arrêt d'urgence immédiat (M410 / M112) par le port série.

Utilisation :
    python3 preparer_marlin.py v3            # carte V3.0 (STM32G0B1)
    python3 preparer_marlin.py v2            # carte V2.0 (STM32F103)
    python3 preparer_marlin.py v301          # carte V3.0.1 (STM32F401)
    python3 preparer_marlin.py v3 --courant-gauche 800 --courant-droite 700
    python3 preparer_marlin.py v3 --inverser-droite   # si la roue droite recule

Il télécharge Marlin 2.1.3 et ses configurations dans ./build_marlin/ (git
requis), applique les réglages, puis il suffit de lancer
    cd build_marlin/Marlin && pio run
Le firmware se trouve ensuite dans .pio/build/<env>/firmware.bin : le copier
sur la carte micro-SD de la SKR, l'insérer carte éteinte, allumer.
"""

import argparse
import math
import re
import shutil
import subprocess
import sys
from pathlib import Path

VERSION_MARLIN = "2.1.3"

CARTES = {
    # nom : (dossier d'exemple, MOTHERBOARD, env PlatformIO)
    "v2": ("BigTreeTech SKR Mini E3 2.0", "BOARD_BTT_SKR_MINI_E3_V2_0", "STM32F103RC_btt"),
    "v3": ("BigTreeTech SKR Mini E3 3.0", "BOARD_BTT_SKR_MINI_E3_V3_0", "STM32G0B1RE_btt"),
    "v301": ("BigTreeTech SKR Mini E3 3.0", "BOARD_BTT_SKR_MINI_E3_V3_0_1", "STM32F401RC_btt"),
}


def cloner(depot, dossier):
    if dossier.exists():
        print(f"  déjà là : {dossier}")
        return
    subprocess.run(["git", "clone", "--depth", "1", "-b", VERSION_MARLIN,
                    f"https://github.com/MarlinFirmware/{depot}.git", str(dossier)], check=True)


def regler(texte, nom, valeur, fichier):
    """Remplace la valeur d'un #define (active la ligne si elle était commentée)."""
    motif = re.compile(rf"^(\s*)(//\s*)?#define\s+{nom}\b[^\n]*", re.M)
    if not motif.search(texte):
        sys.exit(f"ERREUR : {nom} introuvable dans {fichier}")
    nouveau = f"#define {nom} {valeur}".rstrip() + "  // Claudy roues"
    return motif.sub(lambda m: m.group(1) + nouveau, texte, count=1)


def couper(texte, nom, fichier):
    """Commente un #define (désactive l'option)."""
    motif = re.compile(rf"^(\s*)#define\s+{nom}\b[^\n]*", re.M)
    if not motif.search(texte):
        sys.exit(f"ERREUR : {nom} introuvable dans {fichier}")
    return motif.sub(lambda m: m.group(1) + f"//#define {nom}  // Claudy roues : désactivé", texte, count=1)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("carte", choices=CARTES, help="version de la SKR Mini E3 (écrite sur la carte)")
    p.add_argument("--courant-gauche", type=int, default=700, help="mA RMS, moteur de la roue gauche (XM)")
    p.add_argument("--courant-droite", type=int, default=700, help="mA RMS, moteur de la roue droite (YM)")
    p.add_argument("--diametre-roue", type=float, default=60.0, help="mm, valeur de départ (le pilote la renvoie à chaque connexion)")
    p.add_argument("--inverser-gauche", action="store_true", help="la roue gauche tourne à l'envers")
    p.add_argument("--inverser-droite", action="store_true", help="la roue droite tourne à l'envers")
    p.add_argument("--dossier", default="build_marlin", help="où télécharger Marlin")
    a = p.parse_args()

    for c in (a.courant_gauche, a.courant_droite):
        if not 200 <= c <= 1200:
            sys.exit("Courant hors de 200..1200 mA : voir le guide (TMC2209 de la SKR sans radiateur).")

    exemple, carte_mb, env = CARTES[a.carte]
    base = Path(a.dossier).resolve()
    base.mkdir(exist_ok=True)
    print(f"1/3 Téléchargement de Marlin {VERSION_MARLIN}")
    cloner("Marlin", base / "Marlin")
    cloner("Configurations", base / "Configurations")

    print("2/3 Copie de la configuration Ender-3 + SKR Mini E3")
    src = base / "Configurations/config/examples/Creality/Ender-3" / exemple
    dst = base / "Marlin/Marlin"
    for f in src.iterdir():
        shutil.copy(f, dst / f.name)

    # 1/16 micropas, moteurs 200 pas/tour : pas par mm de sol parcouru
    pas_mm = round(200 * 16 / (math.pi * a.diametre_roue), 3)

    print("3/3 Réglages pour les roues")
    ch = dst / "Configuration.h"
    t = ch.read_text(encoding="utf-8")
    t = regler(t, "MOTHERBOARD", carte_mb, ch)
    t = regler(t, "CUSTOM_MACHINE_NAME", '"Claudy roues"', ch)
    t = regler(t, "TEMP_SENSOR_0", "998", ch)          # pas de buse : 25 °C fixes
    t = regler(t, "TEMP_SENSOR_BED", "998", ch)        # pas de lit
    t = regler(t, "DEFAULT_AXIS_STEPS_PER_UNIT", f"{{ {pas_mm}, {pas_mm}, 400, 93 }}", ch)
    t = regler(t, "DEFAULT_MAX_FEEDRATE", "{ 300, 300, 5, 25 }", ch)        # mm/s
    t = regler(t, "DEFAULT_MAX_ACCELERATION", "{ 600, 600, 100, 1000 }", ch)
    t = regler(t, "DEFAULT_ACCELERATION", "300", ch)
    t = regler(t, "DEFAULT_TRAVEL_ACCELERATION", "300", ch)
    # Roue droite montée en miroir : sens opposé par défaut
    t = regler(t, "INVERT_X_DIR", "true" if a.inverser_gauche else "false", ch)
    t = regler(t, "INVERT_Y_DIR", "false" if a.inverser_droite else "true", ch)
    t = couper(t, "MIN_SOFTWARE_ENDSTOPS", ch)
    t = couper(t, "MAX_SOFTWARE_ENDSTOPS", ch)
    ch.write_text(t, encoding="utf-8")

    ca = dst / "Configuration_adv.h"
    t = ca.read_text(encoding="utf-8")
    t = regler(t, "X_CURRENT", str(a.courant_gauche), ca)
    t = regler(t, "Y_CURRENT", str(a.courant_droite), ca)
    t = regler(t, "DEFAULT_STEPPER_TIMEOUT_SEC", "60", ca)  # roues libres après 1 min sans ordre
    t = couper(t, "ADVANCED_PAUSE_FEATURE", ca)              # changement de filament : inutile
    ca.write_text(t, encoding="utf-8")

    ini = base / "Marlin/platformio.ini"
    t = ini.read_text(encoding="utf-8")
    t = re.sub(r"^default_envs\s*=.*$", f"default_envs = {env}", t, count=1, flags=re.M)
    ini.write_text(t, encoding="utf-8")

    print(f"\nPrêt. Carte {a.carte}, env {env}, {pas_mm} pas/mm, "
          f"courants {a.courant_gauche}/{a.courant_droite} mA.")
    print(f"Compiler :  cd {base / 'Marlin'} && pio run")
    print(f"Firmware :  {base / 'Marlin/.pio/build' / env / 'firmware.bin'}  → micro-SD de la SKR")


if __name__ == "__main__":
    main()
