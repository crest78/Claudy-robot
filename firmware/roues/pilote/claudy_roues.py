#!/usr/bin/env python3
"""Pilote des roues de Claudy : envoie des déplacements à la SKR Mini E3 (Marlin).

Roue gauche = axe X, roue droite = axe Y. Chaque déplacement est UN seul G1
qui fait tourner les 2 roues ensemble : Marlin synchronise les 2 moteurs,
donc le robot va droit et tourne sur place proprement.

Exemples (Windows : COM5, Linux : /dev/ttyACM0, Mac : /dev/cu.usbmodem...) :
    python3 claudy_roues.py --port COM5 avancer 20        # 20 cm
    python3 claudy_roues.py --port COM5 tourner -90       # 90° à droite
    python3 claudy_roues.py --port COM5 carre 30          # carré de 30 cm
    python3 claudy_roues.py --port COM5 clavier           # pilotage au clavier
    python3 claudy_roues.py --simulation carre 30         # sans carte : affiche le G-code

Dépendance : pip install pyserial
"""

import argparse
import math
import sys
import time

# ---- À mesurer sur le robot ------------------------------------------------
DIAMETRE_ROUE_MM = 80.0     # diamètre extérieur du pneu (base v2.0 : Ø80)
ENTRAXE_MM = 203.0          # distance entre les milieux des 2 pneus (base v2.0 : 203)
MICROPAS = 16               # comme X_MICROSTEPS / Y_MICROSTEPS dans Marlin
PAS_PAR_TOUR = 200          # NEMA 17 à 1,8°
# ---- Réglages de conduite --------------------------------------------------
VITESSE_MM_S = 80.0         # vitesse de chaque roue en ligne droite
VITESSE_ROTATION_MM_S = 50.0
ACCEL_MM_S2 = 300.0
COURANT_GAUCHE_MA = None    # None = garder la valeur du firmware ; sinon ex. 700
COURANT_DROITE_MA = None


class Roues:
    def __init__(self, port=None, baud=115200, simulation=False, bavard=True):
        self.simulation = simulation
        self.bavard = bavard
        self.ser = None
        if not simulation:
            try:
                import serial  # pyserial
            except ImportError:
                sys.exit("Il manque pyserial : pip install pyserial")
            self.ser = serial.Serial(port, baud, timeout=0.2)
            self._attendre_demarrage()
        self._preparer()

    # -- liaison série -------------------------------------------------------
    def _attendre_demarrage(self):
        """Marlin redémarre souvent à l'ouverture du port : on lit jusqu'au calme."""
        fin = time.time() + 6
        dernier = time.time()
        while time.time() < fin and time.time() - dernier < 1.5:
            if self.ser.readline():
                dernier = time.time()
        self.ser.reset_input_buffer()

    def envoyer(self, gcode, attente_s=30.0):
        """Envoie une ligne et attend le « ok » de Marlin."""
        if self.bavard:
            print(">", gcode)
        if self.simulation:
            return []
        self.ser.write((gcode + "\n").encode("ascii"))
        reponses = []
        fin = time.time() + attente_s
        while time.time() < fin:
            ligne = self.ser.readline().decode("ascii", "replace").strip()
            if not ligne:
                continue
            if ligne.startswith("ok"):
                return reponses
            if ligne.startswith(("Error", "!!")):
                raise RuntimeError(f"Marlin : {ligne}")
            if ligne != "echo:busy: processing":
                reponses.append(ligne)
        raise TimeoutError(f"pas de « ok » pour {gcode}")

    def _preparer(self):
        pas_mm = PAS_PAR_TOUR * MICROPAS / (math.pi * DIAMETRE_ROUE_MM)
        self.envoyer(f"M92 X{pas_mm:.4f} Y{pas_mm:.4f}")   # pas par mm de sol
        self.envoyer(f"M204 T{ACCEL_MM_S2:.0f} P{ACCEL_MM_S2:.0f}")
        if COURANT_GAUCHE_MA or COURANT_DROITE_MA:
            g = f" X{COURANT_GAUCHE_MA}" if COURANT_GAUCHE_MA else ""
            d = f" Y{COURANT_DROITE_MA}" if COURANT_DROITE_MA else ""
            self.envoyer("M906" + g + d)
        self.envoyer("G92 X0 Y0")    # position de départ arbitraire, pas de homing
        self.envoyer("G91")          # déplacements relatifs
        self.envoyer("M17 X Y")      # moteurs alimentés (le robot ne roule plus tout seul)

    # -- mouvements ----------------------------------------------------------
    def roues(self, gauche_mm, droite_mm, vitesse_mm_s):
        """Fait parcourir gauche_mm et droite_mm aux 2 roues, en même temps.

        Marlin applique F à la longueur du vecteur (X, Y), pas à chaque roue :
        on corrige pour que la roue la plus rapide aille à vitesse_mm_s.
        """
        plus_grand = max(abs(gauche_mm), abs(droite_mm))
        if plus_grand < 0.01:
            return
        norme = math.hypot(gauche_mm, droite_mm)
        f = vitesse_mm_s * norme / plus_grand * 60
        self.envoyer(f"G1 X{gauche_mm:.2f} Y{droite_mm:.2f} F{f:.0f}")

    def avancer(self, cm, vitesse=VITESSE_MM_S):
        self.roues(cm * 10, cm * 10, vitesse)

    def reculer(self, cm, vitesse=VITESSE_MM_S):
        self.avancer(-cm, vitesse)

    def tourner(self, degres, vitesse=VITESSE_ROTATION_MM_S):
        """Sur place. Positif = vers la gauche (sens trigo), négatif = droite."""
        arc = math.pi * ENTRAXE_MM * degres / 360
        self.roues(-arc, arc, vitesse)

    def virage(self, rayon_cm, degres, vitesse=VITESSE_MM_S):
        """Arc de cercle de rayon rayon_cm (centre du robot), vers la gauche si degres > 0."""
        a = math.radians(abs(degres))
        r = rayon_cm * 10
        interieur, exterieur = (r - ENTRAXE_MM / 2) * a, (r + ENTRAXE_MM / 2) * a
        if degres > 0:
            self.roues(interieur, exterieur, vitesse)
        else:
            self.roues(exterieur, interieur, vitesse)

    def attendre(self):
        """Bloque jusqu'à la fin de tous les mouvements en file."""
        self.envoyer("M400", attente_s=120)

    def stop(self):
        """Arrêt immédiat : vide la file de Marlin (M410, traité sans attendre)."""
        self.envoyer("M410")
        self.envoyer("G92 X0 Y0")

    def roue_libre(self):
        """Coupe le courant des moteurs : on peut pousser le robot à la main."""
        self.envoyer("M18 X Y")

    def fermer(self):
        if self.ser:
            self.ser.close()


def carre(r, cote_cm):
    for _ in range(4):
        r.avancer(cote_cm)
        r.tourner(90)


AIDE_CLAVIER = """Commandes (puis Entrée) :
  a 20   avancer de 20 cm        r 10   reculer de 10 cm
  g 90   tourner à gauche 90°    d 45   tourner à droite 45°
  v 30 90  virage de 90° sur un rayon de 30 cm (négatif = à droite)
  s      stop immédiat           l      roue libre
  ?      cette aide              q      quitter"""


def clavier(r):
    print(AIDE_CLAVIER)
    while True:
        try:
            mots = input("claudy> ").split()
        except (EOFError, KeyboardInterrupt):
            break
        if not mots:
            continue
        cmd, args = mots[0].lower(), [float(x) for x in mots[1:]]
        try:
            if cmd == "q":
                break
            elif cmd == "a":
                r.avancer(args[0] if args else 10)
            elif cmd == "r":
                r.reculer(args[0] if args else 10)
            elif cmd == "g":
                r.tourner(args[0] if args else 90)
            elif cmd == "d":
                r.tourner(-(args[0] if args else 90))
            elif cmd == "v":
                r.virage(args[0], args[1])
            elif cmd == "s":
                r.stop()
            elif cmd == "l":
                r.roue_libre()
            else:
                print(AIDE_CLAVIER)
        except (IndexError, ValueError):
            print("Il manque un nombre. Tape ? pour l'aide.")
    r.stop()


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--port", help="port série de la SKR (COM5, /dev/ttyACM0...)")
    p.add_argument("--baud", type=int, default=115200)
    p.add_argument("--simulation", action="store_true", help="sans carte : affiche le G-code")
    p.add_argument("action", choices=["avancer", "reculer", "tourner", "virage", "carre", "clavier", "stop", "libre"])
    p.add_argument("valeurs", nargs="*", type=float, help="cm, degrés, ou rayon_cm degrés pour virage")
    a = p.parse_args()
    if not a.simulation and not a.port:
        p.error("donne --port (ou --simulation)")

    r = Roues(a.port, a.baud, a.simulation)
    v = a.valeurs
    try:
        if a.action == "avancer":
            r.avancer(v[0] if v else 10)
        elif a.action == "reculer":
            r.reculer(v[0] if v else 10)
        elif a.action == "tourner":
            r.tourner(v[0] if v else 90)
        elif a.action == "virage":
            r.virage(v[0], v[1])
        elif a.action == "carre":
            carre(r, v[0] if v else 20)
        elif a.action == "clavier":
            clavier(r)
        elif a.action == "stop":
            r.stop()
        elif a.action == "libre":
            r.roue_libre()
        if a.action not in ("clavier", "stop", "libre"):
            r.attendre()
    except KeyboardInterrupt:
        print("\nCtrl+C : arrêt")
        r.stop()
    finally:
        r.fermer()


if __name__ == "__main__":
    main()
