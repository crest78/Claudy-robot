"""Claudy base roulante : adapte la config Marlin « Ender-3 + BTT SKR Mini E3 3.0 » (dépôt MarlinFirmware/Configurations,
tag release-2.1.2.5) à un robot à 2 roues : pas de chauffe (plus besoin des résistances de 100 kΩ), pas d'écran,
roues sur X (gauche) et Y (droite), port TFT à 115200 pour l'ESP32 de la base.
Lancer : python3 configurer_marlin.py <dossier de l'exemple> → Configuration.h et Configuration_adv.h dans ce dossier."""
import os, re, sys
src = sys.argv[1]
HERE = os.path.dirname(os.path.abspath(__file__))

def regle(txt, nom, valeur=None, actif=True):
    """Active (avec une valeur) ou désactive '#define nom'. Une seule occurrence attendue."""
    pat = re.compile(r'^(\s*)(//\s*)?#define\s+' + re.escape(nom) + r'\b[^\n]*$', re.M)
    occ = pat.findall(txt)
    if len(occ) != 1: raise SystemExit(f'{nom} : {len(occ)} occurrences')
    ligne = (f'#define {nom} {valeur}' if valeur is not None else f'#define {nom}') if actif else f'//#define {nom}'
    return pat.sub(lambda m: m.group(1) + ligne + '   // Claudy', txt)

c = open(os.path.join(src, 'Configuration.h'), encoding='utf-8').read()
for nom, val in [('SERIAL_PORT', '2'),                       # connecteur TFT → ESP32 de la base
                 ('SERIAL_PORT_2', '-1'),                    # USB → PC (Pronterface)
                 ('BAUDRATE', '115200'),
                 ('CUSTOM_MACHINE_NAME', '"Claudy base"'),
                 ('EXTRUDERS', '0'),
                 ('TEMP_SENSOR_0', '0'), ('TEMP_SENSOR_BED', '0'),
                 ('DEFAULT_AXIS_STEPS_PER_UNIT', '{ 12.73, 12.73, 400 }'),   # roues Ø80, 16 micropas
                 ('DEFAULT_MAX_FEEDRATE', '{ 300, 300, 5 }'),
                 ('DEFAULT_MAX_ACCELERATION', '{ 500, 500, 100 }'),
                 ('DEFAULT_ACCELERATION', '400'), ('DEFAULT_TRAVEL_ACCELERATION', '400'), ('DEFAULT_RETRACT_ACCELERATION', '400')]:
    c = regle(c, nom, val)
c = regle(c, 'EEPROM_INIT_NOW')                              # oublie les réglages de l'imprimante au 1er démarrage
for nom in ['E0_DRIVER_TYPE', 'PIDTEMP', 'PIDTEMPBED', 'PREVENT_COLD_EXTRUSION', 'THERMAL_PROTECTION_HOTENDS',
            'THERMAL_PROTECTION_BED', 'MIN_SOFTWARE_ENDSTOPS', 'MAX_SOFTWARE_ENDSTOPS', 'MESH_BED_LEVELING', 'LCD_BED_LEVELING',
            'NOZZLE_PARK_FEATURE', 'INDIVIDUAL_AXIS_HOMING_MENU', 'CR10_STOCKDISPLAY', 'SHOW_CUSTOM_BOOTSCREEN',
            'CUSTOM_STATUS_SCREEN_IMAGE']:
    c = regle(c, nom, actif=False)
open(os.path.join(HERE, 'Configuration.h'), 'w', encoding='utf-8').write(c)

a = open(os.path.join(src, 'Configuration_adv.h'), encoding='utf-8').read()
a = regle(a, 'X_CURRENT', '800'); a = regle(a, 'Y_CURRENT', '800')      # mA efficaces (moteurs 1 à 1,5 A)
a = regle(a, 'DEFAULT_STEPPER_TIMEOUT_SEC', '30')
a = regle(a, 'AXIS_RELATIVE_MODES', '{ false, false, false }')             # plus d'axe E
a = regle(a, 'MANUAL_FEEDRATE', '{ 50*60, 50*60, 4*60 }')
a = regle(a, 'BUFSIZE', '8')                                             # file série : l'ESP32 garde 4 segments d'avance
a = regle(a, 'SLOWDOWN', actif=False)                                    # ne pas ralentir quand la file est courte (conduite en continu)                        # moteurs coupés après 30 s à l'arrêt (batterie)
for nom in ['STEALTHCHOP_XY', 'STEALTHCHOP_E', 'LIN_ADVANCE', 'ADVANCED_PAUSE_FEATURE', 'BABYSTEPPING', 'AUTO_REPORT_TEMPERATURES']:
    a = regle(a, nom, actif=False)                                       # spreadCycle = plus de couple
open(os.path.join(HERE, 'Configuration_adv.h'), 'w', encoding='utf-8').write(a)
print('Configuration.h et Configuration_adv.h écrits dans', HERE)
