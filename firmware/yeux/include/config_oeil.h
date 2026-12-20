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

#define VITESSE_QSPI   80000000 // 80 MHz : image envoyée 2x plus vite (moins de trame). Si image brouillée : 40000000

// Rotation de l'image, en quarts de tour dans le sens des aiguilles d'une montre
// (0, 1, 2 ou 3). Tête v1.12 (yeux vissés par l'avant) : 1, vérifié sur la photo
// de matt (sans rotation, le haut de l'œil était à gauche).
// Se change aussi au clavier : touche O (mémorisé dans la carte).
#define ROTATION_OEIL 1

// Luminosité au démarrage (0..255). L'AMOLED n'éclaire que les pixels
// allumés : le fond noir ne consomme rien.
#define LUMINOSITE_DEPART 200

// --- Tactile FT3168 (I2C) ----------------------------------------------
#define TACTILE_ACTIF   1
#define PIN_TP_SDA     47
#define PIN_TP_SCL     48
#define ADRESSE_FT3168 0x38
// Si le regard part à l'opposé du doigt : inverser l'axe concerné
#define TACTILE_INVERSER_X 0
#define TACTILE_INVERSER_Y 0

#define PIN_BATTERIE    4       // tension de la batterie / 3 (affichée avec '?')

// --- Accéléromètre / gyroscope QMI8658 (même bus I2C que le tactile) ---
// Quand on incline l'œil, la pupille roule vers le bas comme une bille, puis
// revient doucement au centre si on garde la position. Une bonne secousse
// donne le tournis.
#define IMU_ACTIF          1
#define IMU_SENSIBILITE    140   // pixels de décalage pour 1 g d'inclinaison (30° ≈ 70 px)
#define IMU_RETOUR_S       6     // en gardant l'œil penché, la pupille revient au centre en ~6 s
#define IMU_SECOUSSE_DPS   380   // rotation (degrés/s) qui compte comme une secousse
// Si la pupille part du mauvais côté : inverser l'axe concerné (tape 'm' au
// clavier pour voir les mesures)
#define IMU_INVERSER_X     0
#define IMU_INVERSER_Y     0
#define IMU_ECHANGER_XY    0
#define IMU_INVERSER_Z     0     // si l'œil s'endort écran vers le haut au lieu de vers la table

// --- Comportement ------------------------------------------------------
#define DEMO_AU_DEMARRAGE  1    // change d'humeur tout seul tant que le cerveau ne parle pas
#define DUREE_HUMEUR_DEMO  6000 // ms par humeur en démo (la démo enchaîne humeurs et animations)

// Animations spontanées (hors démo) : une de temps en temps
#define ANIM_SPONTANEE_MIN_S  15   // secondes entre deux animations, au minimum
#define ANIM_SPONTANEE_MAX_S  45   // ... et au maximum
#define CHANCE_SURPRISE_RARE  12   // % de chances que ce soit une surprise rare (pompette, glitch...)

// Saisons : quand l'horloge est à l'heure, elles viennent toutes seules (hiver du
// 1er déc. au 15 janv., neige en février, Halloween du 20 oct. au 1er nov., feu
// d'artifice à minuit le 1er janvier). Sans heure, on prend ce réglage :
// 0 = aucune, 1 = hiver (neige, Noël), 2 = Halloween
#define ANIMS_SAISON  1

// Nuit (si l'horloge est à l'heure) : lumière réduite, il bâille et s'endort plus souvent
#define HEURE_COUCHER          23
#define HEURE_LEVER            7
#define POURCENT_LUMIERE_NUIT  35

// Anniversaire de Claudy : feu d'artifice, arc-en-ciel et cœurs plus souvent
#define ANNIVERSAIRE_MOIS  12
#define ANNIVERSAIRE_JOUR  3
