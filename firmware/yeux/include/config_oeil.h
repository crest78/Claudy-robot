// =====================================================================
//  config_oeil.h — réglages des yeux de Claudy (le seul fichier à adapter)
// =====================================================================
#pragma once

// --- Quel œil ? ------------------------------------------------------
// Réglé par PlatformIO (env oeil_gauche / oeil_droit). Gauche et droite
// sont ceux de CLAUDY : son œil gauche est à droite quand on le regarde.
#ifndef OEIL_DROIT
#define OEIL_DROIT 0
#endif

// L'œil gauche "mène la danse" quand le cerveau ne dit rien : il envoie
// son regard et ses clignements à l'œil droit pour que les deux bougent
// ensemble. Mettre 0 pour que chaque œil vive sa vie (test d'un seul œil).
#define SYNCHRO_ENTRE_YEUX 1

// --- Écran : Waveshare ESP32-S3-Touch-AMOLED-1.43 ---------------------
#define ECRAN_TAILLE   466
#define PIN_LCD_CS       9
#define PIN_LCD_SCLK    10
#define PIN_LCD_D0      11
#define PIN_LCD_D1      12
#define PIN_LCD_D2      13
#define PIN_LCD_D3      14
#define PIN_LCD_RST     21

// Selon la série, la carte a un contrôleur CO5300 (le plus courant) ou
// SH8601. Si l'image est décalée de quelques pixels vers un bord, mets 0.
#define ECRAN_CO5300   1
#if ECRAN_CO5300
#define ECRAN_DECALAGE_X 6      // le CO5300 commence 6 colonnes plus loin
#else
#define ECRAN_DECALAGE_X 0
#endif

#define VITESSE_QSPI   40000000 // 40 MHz comme Waveshare ; 80 MHz = plus fluide, à tester

// Retourner l'image de 180° si l'œil est monté USB-C vers le haut
#define ECRAN_RETOURNE 0

// Luminosité au démarrage (0..255). L'AMOLED n'éclaire que les pixels
// allumés : le fond noir ne consomme rien.
#define LUMINOSITE_DEPART 200

// --- Tactile FT3168 (I2C) ----------------------------------------------
#define TACTILE_ACTIF   1
#define PIN_TP_SDA     47
#define PIN_TP_SCL     48
#define ADRESSE_FT3168 0x38

// --- Comportement ------------------------------------------------------
#define DEMO_AU_DEMARRAGE  1    // change d'humeur tout seul tant que le cerveau ne parle pas
#define DUREE_HUMEUR_DEMO  6000 // ms par humeur en démo (la démo enchaîne humeurs et animations)

// Animations spontanées (hors démo) : une de temps en temps
#define ANIM_SPONTANEE_MIN_S  15   // secondes entre deux animations, au minimum
#define ANIM_SPONTANEE_MAX_S  45   // ... et au maximum
#define CHANCE_SURPRISE_RARE  12   // % de chances que ce soit une surprise rare (pompette, glitch...)

// Animations de saison ajoutées au tirage : 0 = aucune, 1 = hiver (neige, Noël), 2 = Halloween
// (plus tard, le cerveau connaîtra la date et les lancera lui-même)
#define ANIMS_SAISON  1
