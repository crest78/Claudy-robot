// =====================================================================
//  config_bouche.h — réglages de la bouche de Claudy
//  Carte : Waveshare ESP32-S3-Touch-LCD-1.9 (écran ST7789 170 x 320)
// =====================================================================
#pragma once

// ---- Écran (ne pas toucher) ----
#define PIN_LCD_DC    11
#define PIN_LCD_CS    12
#define PIN_LCD_SCK   10
#define PIN_LCD_MOSI  13
#define PIN_LCD_RST   9
#define PIN_LCD_BL    14      // rétroéclairage
#define VITESSE_SPI   40000000   // 40 MHz : sûr pour ce ST7789 (Waveshare utilise 20)

// Le rétroéclairage de cette carte s'allume quand la broche est à 0.
// Si l'écran reste noir alors que la carte tourne, mettre 0 ici.
#define RETRO_ACTIF_BAS 1

// ---- Sens de l'écran ----
// 1 = bouche à l'horizontale, câble USB-C à droite quand on regarde Claudy (choix retenu)
// 3 = pareil, câble USB-C à gauche (image tournée de 180°)
// (se change aussi au clavier : touche r, mémorisé)
#define ROTATION_ECRAN 1

#define LUMINOSITE_DEPART 200   // 1..255

// Taille de la bouche (1 = d'origine) et décalage vers le bas (pixels) :
// dans la tête v1.12, la zone allumée de l'écran est un peu haute dans la fenêtre
#define ECHELLE_BOUCHE  1.2f
#define DECALAGE_Y      10

// ---- Tactile CST816S (même bus I2C que les yeux : SDA 47, SCL 48) ----
#define TACTILE_ACTIF 1
#define PIN_TOUCH_SDA 47
#define PIN_TOUCH_SCL 48
#define PIN_TOUCH_RST 17
#define APPUI_LONG_MS 1500

// ---- Gyroscope QMI8658 de la carte ----
// La bouche est montée DEBOUT dans la tête, à l'horizontale, USB-C à droite
// vu de face. Le zéro = la position au démarrage (puis il suit lentement).
// Avec les yeux, c'est le gyroscope de l'œil gauche qui commande ; sans eux,
// celui de la bouche.
#define IMU_ACTIF     1
#define IMU_RETOUR_S  6      // secondes pour accepter une nouvelle position de repos
#define IMU_INVERSER  0      // 1 si la bouche penche du mauvais côté

// ---- Comportement ----
// La bouche suit l'œil gauche (humeur, animations, regard). Sans nouvelles
// des yeux pendant ce temps, elle vit sa vie toute seule (démo).
#define SANS_YEUX_MS          2500
#define DUREE_HUMEUR_DEMO     6000
// La bouche suit un peu le regard (pixels pour un regard tout au bord)
#define SUIT_REGARD_X 16
#define SUIT_REGARD_Y 6
// De temps en temps, Claudy marmonne quelque chose en démo (0 = jamais)
#define BLABLA_DEMO 1
#define BLABLA_MIN_S 12
#define BLABLA_MAX_S 35

// ---- Dalles LED WLED (pont_wled.h) ----
// Adresse par défaut des dalles ; se change au moniteur série (#wled 192.168.x.y).
// Le Wi-Fi de la box se règle au moniteur série : #wifi NomDeLaBox|motdepasse
#define WLED_IP_DEFAUT "192.168.100.124"
