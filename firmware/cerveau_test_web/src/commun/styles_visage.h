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
enum Pupille : uint8_t { PUP_RONDE = 0, PUP_FENTE, PUP_AUCUNE, PUP_CARREE, PUP_CROIX, PUP_ANNEAU,
                         PUP_EN_ETOILE, PUP_EN_COEUR, PUP_BARRE /* chèvre */, PUP_BOUTON /* 4 trous */, PUP_X };
// Comment on colorie les zones de l'œil (bord, iris, couronne, pupille)
enum Schema : uint8_t {
  SCH_NORMAL = 0,   // l'œil de Claudy : disque lumineux, pupille sombre
  SCH_CARTOON,      // blanc de l'œil, iris de couleur, pupille noire, contour
  SCH_CREUX,        // néon : seulement le bord et la pupille s'allument
  SCH_PLEIN,        // disque uni lumineux, cœur plus clair (yeux de robot)
  SCH_INVERSE,      // éclipse : centre clair, iris sombre, bord clair
  SCH_HUMAIN,       // œil humain réaliste : peau, cils, blanc de l'œil, iris strié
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
  PAL_H_BLEU,       // yeux humains : bleu
  PAL_H_VERT,       //   vert
  PAL_H_MARRON,     //   marron
  PAL_H_NOISETTE,   //   noisette (vert-brun, cercle doré autour de la pupille)
  PAL_H_GRIS,       //   gris
  PAL_CHARBON,      // morceaux de charbon (bonhomme de neige)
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
  TB_LEVRES,        // vraies lèvres sur fond de peau (styles humains)
  TB_MOUSTACHE,     // tube et grosse moustache (blanche avec PAL_GLACE)
  TB_CROCS,         // tube et deux petits crocs
  TB_COUTURE,       // bouche de doudou, cousue de fil
  TB_DENT_OR,       // tube, barbe de trois jours et une dent en or (pirate)
  TB_BAGUES,        // grand sourire à bagues
  TB_TETINE,        // une tétine qu'il suçote
  TB_ROUGE,         // rouge à lèvres brillant
  TB_BEC,           // bec de canard
  TB_LAPIN,         // museau, moustaches et deux grandes dents
  TB_CHARBON,       // petits morceaux de charbon, et le bout de la carotte
  TB_BARATIN,       // grande gueule : lèvres, sourire en coin et barbe de trois jours
};
// Ce qu'il porte devant les yeux
enum Accessoire : uint8_t {
  ACC_AUCUN = 0,
  ACC_BANDEAU,      // bandeau de pirate sur l'œil droit de Claudy
  ACC_LUNETTES,     // grosses lunettes rondes
  ACC_SOLEIL,       // lunettes de soleil (il regarde par-dessus quand il est surpris)
  ACC_CILS,         // longs cils et fard à paupières
  ACC_SOURCILS,     // énormes sourcils en bataille
  ACC_AVIATEUR,     // grosses lunettes dorées à verres fumés, et sourcils épais
};
// Teint de la peau autour des yeux et de la bouche (styles humains), ou couleur du
// pelage, des plumes, de la neige : tout l'écran est coloré autour de l'œil
enum Peau : uint8_t { PEAU_AUCUNE = 0, PEAU_CLAIRE, PEAU_MATE, PEAU_FONCEE, PEAU_DORE,
                      PEAU_CANARD, PEAU_LAPIN, PEAU_NEIGE };
inline void couleurPeau(uint8_t p, float& r, float& v, float& b) {
  switch (p) {
    case PEAU_CLAIRE: r = 236; v = 198; b = 172; break;
    case PEAU_MATE:   r = 200; v = 150; b = 110; break;
    case PEAU_FONCEE: r = 120; v = 80;  b = 58;  break;
    case PEAU_DORE:   r = 226; v = 176; b = 126; break;
    case PEAU_CANARD: r = 255; v = 208; b = 50;  break;
    case PEAU_LAPIN:  r = 206; v = 190; b = 200; break;
    case PEAU_NEIGE:  r = 215; v = 230; b = 248; break;
    default:          r = 0;   v = 0;   b = 0;   break;
  }
}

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
  uint8_t peau;           // Peau (0 = fond noir, comme avant)
  uint8_t accessoire;     // Accessoire (0 = rien)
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
  // Visages humains réalistes (originaux, personne en particulier) : peau, cils, lèvres
  { "Humain bleu",     YEUX_ROND,    PUP_RONDE,  1.0f, SCH_HUMAIN,  PAL_H_BLEU,     FIL_AUCUN, 1, TB_LEVRES, PEAU_CLAIRE },
  { "Humain vert",     YEUX_ROND,    PUP_RONDE,  1.0f, SCH_HUMAIN,  PAL_H_VERT,     FIL_AUCUN, 1, TB_LEVRES, PEAU_DORE },
  { "Humain marron",   YEUX_ROND,    PUP_RONDE,  1.0f, SCH_HUMAIN,  PAL_H_MARRON,   FIL_AUCUN, 1, TB_LEVRES, PEAU_MATE },
  { "Humain noisette", YEUX_ROND,    PUP_RONDE,  1.0f, SCH_HUMAIN,  PAL_H_NOISETTE, FIL_AUCUN, 1, TB_LEVRES, PEAU_FONCEE },
  { "Humain gris",     YEUX_ROND,    PUP_RONDE,  1.0f, SCH_HUMAIN,  PAL_H_GRIS,     FIL_AUCUN, 1, TB_LEVRES, PEAU_CLAIRE },
  { "Humain humeur",   YEUX_ROND,    PUP_RONDE,  1.0f, SCH_HUMAIN,  PAL_HUMEUR,     FIL_AUCUN, 1, TB_LEVRES, PEAU_DORE },
  // Révision 10 : nouvelles pupilles, moustache, crocs, couture
  { "Moustachu",       YEUX_ROND,    PUP_RONDE,  1.0f, SCH_CARTOON, PAL_HUMEUR, FIL_AUCUN, 1, TB_MOUSTACHE },
  { "(libre)",         YEUX_ROND,    PUP_RONDE,  1.0f, SCH_NORMAL,  PAL_HUMEUR, FIL_AUCUN, 1, TB_TUBE },      // retiré, place gardée : voir styleLibre()
  { "Vampire",         YEUX_OVALE,   PUP_FENTE,  1.1f, SCH_NORMAL,  PAL_ROUGE,  FIL_AUCUN, 1, TB_CROCS },
  { "Dragon",          YEUX_LOSANGE, PUP_FENTE,  1.2f, SCH_NORMAL,  PAL_AMBRE,  FIL_AUCUN, 1, TB_CROCS },
  { "Doudou",          YEUX_ROND,    PUP_BOUTON, 1.3f, SCH_NORMAL,  PAL_PASTEL, FIL_AUCUN, 1, TB_COUTURE },
  { "Zombie",          YEUX_ROND,    PUP_RONDE,  0.45f,SCH_CARTOON, PAL_VERT,   FIL_AUCUN, 0, TB_COUTURE },
  { "Star",            YEUX_ROND,    PUP_EN_ETOILE, 1.2f, SCH_NORMAL, PAL_OR,   FIL_AUCUN, 1, TB_EPAIS },
  { "Fee",             YEUX_OVALE,   PUP_EN_ETOILE, 0.9f, SCH_CARTOON, PAL_VIOLET, FIL_AUCUN, 1, TB_POINTILLE },
  { "Amoureux",        YEUX_ROND,    PUP_EN_COEUR, 1.2f, SCH_CARTOON, PAL_ROSE, FIL_AUCUN, 1, TB_TUBE },
  { "Chevre",          YEUX_OVALE,   PUP_BARRE,  0.9f, SCH_NORMAL,  PAL_OR,     FIL_AUCUN, 1, TB_FIN },
  { "Extraterrestre",  YEUX_OVALE,   PUP_AUCUNE, 1.0f, SCH_INVERSE, PAL_VERT,   FIL_AUCUN, 1, TB_FIN },
  { "KO",              YEUX_ROND,    PUP_X,      1.2f, SCH_CARTOON, PAL_HUMEUR, FIL_AUCUN, 0, TB_EPAIS },
  // Révision 11 : ils portent quelque chose
  { "Pirate",          YEUX_ROND,    PUP_RONDE,  1.0f, SCH_CARTOON, PAL_HUMEUR, FIL_AUCUN, 1, TB_DENT_OR,   PEAU_AUCUNE, ACC_BANDEAU },
  { "Premier de la classe", YEUX_ROND, PUP_RONDE, 1.2f, SCH_CARTOON, PAL_HUMEUR, FIL_AUCUN, 1, TB_BAGUES,   PEAU_AUCUNE, ACC_LUNETTES },
  { "Frimeur",         YEUX_ROND,    PUP_RONDE,  1.0f, SCH_NORMAL,  PAL_HUMEUR, FIL_AUCUN, 1, TB_TUBE,      PEAU_AUCUNE, ACC_SOLEIL },
  { "Bebe",            YEUX_ROND,    PUP_RONDE,  1.55f,SCH_NORMAL,  PAL_PASTEL, FIL_AUCUN, 1, TB_TETINE },
  { "Diva",            YEUX_ROND,    PUP_RONDE,  1.1f, SCH_CARTOON, PAL_VIOLET, FIL_AUCUN, 1, TB_ROUGE,     PEAU_AUCUNE, ACC_CILS },
  { "Canard",          YEUX_ROND,    PUP_RONDE,  1.1f, SCH_CARTOON, PAL_CYAN,   FIL_AUCUN, 1, TB_BEC,       PEAU_CANARD },
  { "Lapin",           YEUX_ROND,    PUP_RONDE,  1.35f,SCH_CARTOON, PAL_ROSE,   FIL_AUCUN, 1, TB_LAPIN,     PEAU_LAPIN },
  { "Bonhomme de neige", YEUX_ROND,  PUP_AUCUNE, 1.0f, SCH_PLEIN,   PAL_CHARBON, FIL_AUCUN, 1, TB_CHARBON,  PEAU_NEIGE },
  { "(libre)",         YEUX_ROND,    PUP_RONDE,  1.0f, SCH_NORMAL,  PAL_HUMEUR, FIL_AUCUN, 1, TB_TUBE },      // retiré, place gardée : voir styleLibre()
  { "Papy ronchon",    YEUX_ROND,    PUP_RONDE,  0.8f, SCH_CARTOON, PAL_GLACE,  FIL_AUCUN, 1, TB_MOUSTACHE, PEAU_AUCUNE, ACC_SOURCILS },
  // Hors choix : montré par le cerveau pendant les répliques de film seulement
  { "Baratineur",      YEUX_ROND,    PUP_RONDE,  0.8f, SCH_CARTOON, PAL_H_MARRON, FIL_AUCUN, 1, TB_BARATIN, PEAU_DORE,   ACC_AVIATEUR },
};
static const int NB_STYLES = sizeof(STYLES_VISAGE) / sizeof(STYLES_VISAGE[0]);
static const int STYLE_BARATINEUR = 52;               // toujours le dernier
static const int NB_STYLES_CHOIX = NB_STYLES - 1;     // ceux qu'on choisit (doigt, télécommande, 🎲, party)
static_assert(STYLE_BARATINEUR == NB_STYLES_CHOIX, "le Baratineur doit rester le dernier style");
// Numéros de visages retirés : la place reste (les numéros sont gardés dans chaque carte et dans l'appli), on les saute
static const int NB_STYLES_LIBRES = 2;
inline bool styleLibre(int i) { return i == 31 || i == 50; }
// Le suivant (sens = 1) ou le précédent (-1), parmi ceux qu'on choisit
inline int styleApres(int i, int sens) {
  do i = (i % NB_STYLES_CHOIX + sens + NB_STYLES_CHOIX) % NB_STYLES_CHOIX; while (styleLibre(i));
  return i;
}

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
    case PAL_H_BLEU:     r = 70;  v = 125; b = 190; break;
    case PAL_H_VERT:     r = 80;  v = 140; b = 85;  break;
    case PAL_H_MARRON:   r = 105; v = 62;  b = 30;  break;
    case PAL_H_NOISETTE: r = 125; v = 115; b = 55;  break;
    case PAL_H_GRIS:     r = 125; v = 140; b = 150; break;
    case PAL_CHARBON:    r = 62;  v = 64;  b = 78;  break;
    default: break;   // PAL_HUMEUR, PAL_ARC
  }
}
