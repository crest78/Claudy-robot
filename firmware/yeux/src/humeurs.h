// =====================================================================
//  humeurs.h — forme de l'œil pour chaque humeur de Claudy
//
//  L'œil est un grand disque lumineux (l'iris) avec une pupille sombre et
//  deux reflets. Deux paupières noires (haut et bas) le recoupent : c'est
//  leur position, leur pente et leur courbure qui donnent l'expression.
//
//  Repère : en pixels, par rapport au centre de l'écran (233, 233), y vers
//  le bas. "u" vaut -1 au bord de l'iris côté oreille, +1 au bord côté nez
//  (u = écart horizontal au centre / 150 px).
//    bord haut(u) = haut + pente * u + courbe * u²
//    bord bas(u)  = bas  - courbeBas * u²
//  pente > 0 : le coin côté nez descend (air fâché)
//  pente < 0 : le coin côté nez remonte (air triste)
//  courbeBas < 0 : la paupière du bas remonte en arc (yeux qui sourient)
// =====================================================================
#pragma once
#include "claudy_messages.h"

struct FormeOeil {
  float haut, pente, courbe;   // paupière du haut
  float bas, courbeBas;        // paupière du bas
  float rayonIris;             // taille du disque lumineux
  float rayonPupille;
  float r, v, b;               // couleur de l'iris (0..255)
};

// cote : 0 = œil gauche de Claudy, 1 = œil droit (seule CURIEUX est asymétrique)
inline FormeOeil formePour(uint8_t expr, int cote) {
  switch (expr) {
    case EXPR_CONTENT:  // yeux qui sourient : arc par en dessous
      return { -175, 0, 50,    40, -110, 150, 66,   70, 235, 170 };
    case EXPR_TRISTE:   // paupière tombante vers l'extérieur
      return { -100, -60, 25,  165, 30,  145, 64,   70, 120, 255 };
    case EXPR_FACHE:    // paupière qui plonge vers le nez, rouge
      return {  -95, 75, 0,    130, 15,  145, 46,  255,  70,  40 };
    case EXPR_SURPRIS:  // grand ouvert, petite pupille
      return { -225, 0, 40,    225, 40,  162, 38,  140, 225, 255 };
    case EXPR_ENDORMI:  // mi-clos, lumière douce
      return {   -5, 0, 35,    115, 20,  140, 70,   35,  95, 150 };
    case EXPR_CURIEUX:  // un œil grand ouvert, l'autre plissé, ambre
      if (cote == 1) return { -210, 0, 40,  205, 35,  155, 52,  255, 190, 40 };
      else           return { -105, 30, 30, 150, 30,  145, 56,  255, 190, 40 };
    case EXPR_NEUTRE:
    default:            // calme, paupière du haut qui effleure l'iris
      return { -150, 0, 55,    185, 40,  150, 58,   40, 190, 255 };
  }
}

static const char* const NOMS_HUMEURS[EXPR_NB] = {
  "neutre", "content", "triste", "fache", "surpris", "endormi", "curieux"
};
