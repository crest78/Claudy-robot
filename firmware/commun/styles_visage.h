// =====================================================================
//  styles_visage.h — les « looks » du visage de Claudy (yeux + bouche)
//
//  Un style change la façon de DESSINER le visage : forme des yeux,
//  pupille, couleurs, rendu (pixels, LED, vieil écran...) et trait de la
//  bouche. Les humeurs et les animations restent les mêmes dans tous les
//  styles : Claudy reste Claudy, il change juste de tenue.
//
//  L'œil gauche mène : il envoie le style dans ClaudyYeuxSync, l'œil droit
//  et la bouche suivent. Changer de style :
//    - glisser le doigt d'un bout à l'autre de la bouche (suivant / précédent)
//    - télécommande, mode VISAGES (A : suivant, A long : précédent)
//    - moniteur série d'un œil ou de la bouche : w (suivant), W (précédent), v<n>
//    - le cerveau : claudyEnvoyerStyle(n)
//
//  Aucune dépendance Arduino (sert aussi aux aperçus sur PC).
//  Tous les styles sont des créations originales pour Claudy.
// =====================================================================
#pragma once
#include <stdint.h>

enum FormeYeux : uint8_t { YEUX_ROND = 0, YEUX_CARRE, YEUX_LOSANGE, YEUX_OVALE };
enum Pupille : uint8_t { PUP_RONDE = 0, PUP_FENTE, PUP_AUCUNE, PUP_CARREE, PUP_CROIX, PUP_ANNEAU };
// Comment on colorie les zones de l'œil (bord, iris, couronne, pupille)
enum Schema : uint8_t {
  SCH_NORMAL = 0,   // l'œil de Claudy : disque lumineux, pupille sombre
  SCH_CARTOON,      // blanc de l'œil, iris de couleur, pupille noire, contour
  SCH_CREUX,        // néon : seulement le bord et la pupille s'allument
  SCH_PLEIN,        // disque uni lumineux, cœur plus clair (yeux de robot)
  SCH_INVERSE,      // éclipse : centre clair, iris sombre, bord clair
};
enum Palette : uint8_t {
  PAL_HUMEUR = 0,   // la couleur change avec l'humeur (comme avant)
  PAL_PASTEL,       // couleur de l'humeur adoucie
  PAL_VERT,         // vieil écran vert
  PAL_AMBRE,        // terminal ambre
  PAL_BLANC,        // blanc froid
  PAL_ROSE,         // rose bonbon
  PAL_CYAN,         // cyan
  PAL_VIOLET,       // violet de minuit
  PAL_ROUGE,        // rouge alarme
  PAL_OR,           // jaune or
  PAL_ARC,          // arc-en-ciel qui tourne
  PAL_GLACE,        // bleu glacier
  PAL_NB
};
enum Filtre : uint8_t { FIL_AUCUN = 0, FIL_PIXEL, FIL_LED, FIL_CRT };
enum TraitBouche : uint8_t {
  TB_TUBE = 0,      // tube lumineux (comme avant)
  TB_FIN,           // trait fin
  TB_EPAIS,         // gros trait de dessin animé
  TB_EGALISEUR,     // barres verticales façon robot qui parle
  TB_POINTILLE,     // perles lumineuses
  TB_CREUX,         // tube néon creux
};

struct StyleVisage {
  const char* nom;
  uint8_t forme;          // FormeYeux
  uint8_t pupille;        // Pupille
  float   taillePupille;  // 1 = normale
  uint8_t schema;         // Schema
  uint8_t palette;        // Palette
  uint8_t filtre;         // Filtre (yeux et bouche)
  uint8_t reflets;        // 1 = petits reflets blancs
  uint8_t bouche;         // TraitBouche
};

static const StyleVisage STYLES_VISAGE[] = {
  //  nom                forme         pupille     taille schéma        palette      filtre    refl bouche
  { "Claudy",          YEUX_ROND,    PUP_RONDE,  1.0f, SCH_NORMAL,  PAL_HUMEUR, FIL_AUCUN, 1, TB_TUBE },
  { "Neon",            YEUX_ROND,    PUP_RONDE,  1.0f, SCH_CREUX,   PAL_HUMEUR, FIL_AUCUN, 0, TB_CREUX },
  { "Dessin anime",    YEUX_ROND,    PUP_RONDE,  1.0f, SCH_CARTOON, PAL_HUMEUR, FIL_AUCUN, 1, TB_EPAIS },
  { "Pixel 8 bits",    YEUX_CARRE,   PUP_CARREE, 1.0f, SCH_NORMAL,  PAL_HUMEUR, FIL_PIXEL, 0, TB_EPAIS },
  { "Matrice LED",     YEUX_ROND,    PUP_AUCUNE, 1.0f, SCH_PLEIN,   PAL_HUMEUR, FIL_LED,   0, TB_EGALISEUR },
  { "Ecran vert",      YEUX_ROND,    PUP_RONDE,  1.0f, SCH_NORMAL,  PAL_VERT,   FIL_CRT,   0, TB_FIN },
  { "Terminal ambre",  YEUX_CARRE,   PUP_CARREE, 0.9f, SCH_CREUX,   PAL_AMBRE,  FIL_CRT,   0, TB_CREUX },
  { "Robot",           YEUX_CARRE,   PUP_AUCUNE, 1.0f, SCH_PLEIN,   PAL_CYAN,   FIL_AUCUN, 1, TB_EGALISEUR },
  { "Losange",         YEUX_LOSANGE, PUP_RONDE,  1.0f, SCH_NORMAL,  PAL_HUMEUR, FIL_AUCUN, 1, TB_POINTILLE },
  { "Pastel",          YEUX_ROND,    PUP_RONDE,  1.0f, SCH_CARTOON, PAL_PASTEL, FIL_AUCUN, 1, TB_TUBE },
  { "Bonbon",          YEUX_ROND,    PUP_RONDE,  1.25f,SCH_NORMAL,  PAL_ROSE,   FIL_AUCUN, 1, TB_EPAIS },
  { "Glacier",         YEUX_OVALE,   PUP_RONDE,  0.8f, SCH_NORMAL,  PAL_GLACE,  FIL_AUCUN, 1, TB_FIN },
  { "Chat de nuit",    YEUX_OVALE,   PUP_FENTE,  1.2f, SCH_NORMAL,  PAL_OR,     FIL_AUCUN, 1, TB_FIN },
  { "Viseur",          YEUX_ROND,    PUP_CROIX,  1.3f, SCH_CREUX,   PAL_ROUGE,  FIL_CRT,   0, TB_EGALISEUR },
  { "Eclipse",         YEUX_ROND,    PUP_RONDE,  1.1f, SCH_INVERSE, PAL_HUMEUR, FIL_AUCUN, 0, TB_CREUX },
  { "Arc-en-ciel",     YEUX_ROND,    PUP_RONDE,  1.0f, SCH_NORMAL,  PAL_ARC,    FIL_AUCUN, 1, TB_TUBE },
  { "Minuit",          YEUX_ROND,    PUP_ANNEAU, 1.3f, SCH_NORMAL,  PAL_VIOLET, FIL_AUCUN, 1, TB_POINTILLE },
  { "Fantome",         YEUX_OVALE,   PUP_AUCUNE, 1.0f, SCH_PLEIN,   PAL_BLANC,  FIL_AUCUN, 0, TB_FIN },
  { "Mosaique",        YEUX_ROND,    PUP_RONDE,  1.0f, SCH_CARTOON, PAL_HUMEUR, FIL_PIXEL, 0, TB_TUBE },
  { "Alarme",          YEUX_CARRE,   PUP_AUCUNE, 1.0f, SCH_PLEIN,   PAL_ROUGE,  FIL_LED,   0, TB_EGALISEUR },
  { "Grands yeux",     YEUX_ROND,    PUP_RONDE,  1.9f, SCH_NORMAL,  PAL_HUMEUR, FIL_AUCUN, 1, TB_TUBE },
  { "Lumignon",        YEUX_LOSANGE, PUP_AUCUNE, 1.0f, SCH_PLEIN,   PAL_OR,     FIL_LED,   0, TB_POINTILLE },
  { "Retro TV",        YEUX_ROND,    PUP_RONDE,  1.0f, SCH_CARTOON, PAL_BLANC,  FIL_CRT,   1, TB_EPAIS },
  { "Bulle",           YEUX_OVALE,   PUP_ANNEAU, 1.0f, SCH_CREUX,   PAL_CYAN,   FIL_AUCUN, 0, TB_POINTILLE },
};
static const int NB_STYLES = sizeof(STYLES_VISAGE) / sizeof(STYLES_VISAGE[0]);

inline const StyleVisage& styleVisage(uint8_t i) { return STYLES_VISAGE[i < NB_STYLES ? i : 0]; }

// Couleur finale d'après la palette du style (r, v, b : couleur de l'humeur, 0..255)
inline void couleurStyle(uint8_t palette, float& r, float& v, float& b) {
  switch (palette) {
    case PAL_PASTEL: r += (255 - r) * 0.45f; v += (255 - v) * 0.45f; b += (255 - b) * 0.45f; break;
    case PAL_VERT:   r = 60;  v = 255; b = 90;  break;
    case PAL_AMBRE:  r = 255; v = 165; b = 20;  break;
    case PAL_BLANC:  r = 225; v = 235; b = 255; break;
    case PAL_ROSE:   r = 255; v = 105; b = 190; break;
    case PAL_CYAN:   r = 30;  v = 230; b = 255; break;
    case PAL_VIOLET: r = 165; v = 90;  b = 255; break;
    case PAL_ROUGE:  r = 255; v = 40;  b = 35;  break;
    case PAL_OR:     r = 255; v = 205; b = 40;  break;
    case PAL_GLACE:  r = 150; v = 215; b = 255; break;
    default: break;   // PAL_HUMEUR, PAL_ARC
  }
}
