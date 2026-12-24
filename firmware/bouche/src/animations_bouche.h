// =====================================================================
//  animations_bouche.h — ce que fait la bouche pendant chaque animation
//  des yeux (mêmes numéros, mêmes durées : tout le visage joue ensemble)
//
//  Pour ajouter une animation : un "case" dans AnimateurBouche::appliquer().
//  Les durées viennent des yeux (DUREES_ANIM) ; le cerveau peut les changer.
// =====================================================================
#pragma once
#include "dessin_bouche.h"
#include "voyages.h"
#include "scenes.h"

// Mêmes durées que firmware/yeux/src/animations.h
static const uint16_t DUREES_ANIM[ANIM_NB] = {
  0, 1300, 2600, 1900, 9000, 3200, 5500, 4500, 7000, 5500, 9000, 4500, 3500,
  12000, 12000, 2800, 6000, 7000, 7000, 7000, 6000, 4500, 4200, 2600, 2600, 1600,
  7000, 9000, 5500, 6000, 3500, 2500, 5000, 6000,
  6500, 8000, 7000, 8000, 8000, 9000, 4500, 7000, 7000, 10000,
  6500, 4500, 8000, 9000, 6500, 5000, 8000, 7000, 7000, 9000,
  7800, 8300, 8600, 7300, 8400, 8300, 7800, 8300, 9200, 6800, 6800, 8400,
  7500, 6000, 7000, 5500, 7500,
  7600, 8000, 6200, 9600, 9500, 9900, 6800, 7200, 7000
};

static const char* const NOMS_ANIMS[ANIM_NB] = {
  "aucune", "clin d'oeil", "louche", "roule les yeux", "pompette", "tournis",
  "amoureux", "ebloui", "larmes", "colere", "dodo", "regard qui suit", "sursaut",
  "neige", "noel", "hoquet", "arc-en-ciel", "feu d'artifice", "reflechit", "ecoute",
  "halloween", "boude", "baille", "rire", "eternue", "glitch",
  "balle", "luciole", "comete", "bisou volant", "question", "exclamation", "heure", "musique",
  "chargement", "hypnose", "radar", "lave", "kaleidoscope", "galaxie", "cible", "damier", "fugue", "rebond",
  "jackpot", "decompte", "etoiles filantes", "pluie", "morse", "zoom", "eclipse", "trou noir", "yin yang", "aquarium",
  "fantome", "papillon", "train", "fusee", "soucoupe", "poissons", "serpent", "abeille", "canards", "traineau", "pizza", "araignee",
  "batterie", "flammes", "hyperespace", "vieille tele", "fleur",
  "dentier", "chewing-gum", "essuie-glace", "poussin", "boule a neige", "ping-pong", "des", "qui ?", "oracle"
};

// Mêmes tirages que les yeux (firmware/yeux/src/animations.h) : même graine = même résultat
static inline void tirageJackpotB(uint32_t graine, int& g, int& d) {
  uint32_t h = graine * 2654435761u; h ^= h >> 15; h *= 0x2c1b3c6d; h ^= h >> 12;
  if ((h & 3) == 0) { g = d = 7; return; }
  g = (h >> 4) % 10; d = (h >> 9) % 10;
  if (g == d) d = (d + 3) % 10;
}

class AnimateurBouche {
public:
  static const int NB_PARTICULES = 48;
  ParticuleB parts[NB_PARTICULES];
  static const int NB_OBJETS = 20;        // objets des voyages (voyages.h) qui passent sur la bouche
  ParticuleB objets[NB_OBJETS];
  bool luciolePosee = false;              // la bouche a gobé la luciole : elle brille un moment

  AnimateurBouche() { memset(parts, 0, sizeof(parts)); memset(objets, 0, sizeof(objets)); }

  uint8_t courante() const { return anim; }
  bool active() const { return anim != ANIM_AUCUNE; }

  // dureeMs = 0 : durée normale ; 0xFFFFFFFF : en boucle jusqu'à arreter()
  // graine : le numéro d'animation de l'œil meneur (mêmes variations que les yeux)
  void lancer(uint8_t a, uint32_t maintenant, uint32_t dureeMs = 0, uint32_t graine = 0) {
    if (a >= ANIM_NB) return;
    if (a == ANIM_AUCUNE) { arreter(maintenant); return; }
    anim = a; debut = maintenant;
    duree = dureeMs ? dureeMs : DUREES_ANIM[a];
    prochain = 0; etape = 0;
    graineAnim = graine;
    alea = (graine + 1) * 2654435761u ^ (a * 0x9E3779B9u);
    if (!alea) alea = 0x12345678;
    for (int i = 0; i < 6; i++) var[i] = hasard(0, 1);
    sens = var[2] < 0.5f ? -1.0f : 1.0f;
  }

  void arreter(uint32_t maintenant) {
    if (anim == ANIM_AUCUNE) return;
    uint32_t ta = maintenant - debut;
    if (duree > ta + 350) duree = ta + 350;
  }

  // Ce que la bouche écrit pendant un jeu (score, total des dés, réponse de l'oracle)
  bool texte(uint32_t t, char* s, int n) const {
    uint32_t ta = t - debut;
    return anim != ANIM_AUCUNE && ta + 300 < duree && texteJeu(anim, graineAnim, (float)ta, s, n);
  }

  // Pendant ces animations la bouche ne parle pas (elle est occupée)
  bool bloqueParole() const {
    return anim == ANIM_BAILLE || anim == ANIM_ETERNUE || anim == ANIM_AMOUREUX || anim == ANIM_LOUCHE ||
           estVoyage(anim) || anim == ANIM_MUSIQUE || anim == ANIM_CHEWING || estJeu(anim);
  }

  // Modifie l'image (déjà remplie avec l'humeur, le regard...). dt en secondes.
  void appliquer(uint32_t t, float dt, ImageBouche& im) {
    majParticules(dt);
    im.particules = parts;
    im.nbParticules = NB_PARTICULES;
    im.objets = objets;
    im.nbObjets = 0;
    im.temps = (float)(t % 1000000);
    scene.vider();
    im.scene = &scene;
    if (anim == ANIM_AUCUNE) return;

    float ta = (float)(t - debut), D = (float)duree;
    if (ta >= D) { anim = ANIM_AUCUNE; return; }
    float u = ta / D;
    if (estVoyage(anim)) im.nbObjets = placerObjets(ta, im);
    float e = lisse(ta / 250.0f) * lisse((D - ta) / 300.0f);
    FormeBouche c = im.forme;
    float dx = 0, dy = 0, ang = 0, vag = 0, freq = im.freqVague, phV = im.phaseVague;
    float boude = 0, bisou = 0, langue = 0;
    const float X = im.x, Y = im.y;

    switch (anim) {
      case ANIM_CLIN_OEIL:         // sourire en coin complice, petit « tss »
        c = formeBouche(EXPR_CONTENT);
        c.ouvHaut = 0; c.ouvBas = 8; c.largeur = 82; c.penche = -16; c.sourire = 16; c.dents = 0; c.langue = 0;
        if (ta > 550 && etape == 0) { etape = 1; lacher(PB_ETINCELLE, X + 92, Y - 26, 30, -40, 9, 600, 255, 255, 255); }
        break;

      case ANIM_LOUCHE:            // la langue tirée : blblbl
        c.sourire = 6; c.ouvHaut = 0; c.ouvBas = 0; c.largeur = 64;
        vag = 2.5f; freq = 3; phV = ta * 0.03f;
        langue = lisse((ta - 200) / 400.0f);
        break;

      case ANIM_ROULE_YEUX:        // « pfff » : bouche tirée sur le côté
        c.sourire = -4; c.ouvHaut = 0; c.ouvBas = 0; c.largeur = 50; c.penche = 10; c.fossettes = 0.8f;
        dx = 26;
        if (ta > 900 && ta < 1500 && ta > prochain) {
          prochain = ta + 150;
          lacher(PB_ROND, X + 26 + 56, Y + 4, hasard(40, 90), hasard(-25, 10), hasard(3, 5), 600, 200, 220, 255);
        }
        break;

      case ANIM_POMPETTE: {        // un verre de trop : sourire de travers qui ondule, hic !
        c = formeBouche(EXPR_CONTENT);
        c.ouvHaut = 0; c.ouvBas = 34; c.penche = 12 * sinf(ta * 0.0011f); c.dents = 0.4f;
        vag = 5; freq = 2; phV = ta * 0.004f;
        ang = 0.12f * sinf(ta * 0.0013f);
        dx = 10 * sinf(ta * 0.0009f);
        static const float HICS[] = { 2200, 5200, 7400 };
        for (float h : HICS) if (ta > h && ta < h + 450) {
          float s = expf(-(ta - h) / 110.0f);
          dy -= 16 * s; c.ouvBas *= 1 - 0.7f * s; c.ouvHaut += 6 * s;
          if (etape < 3 && ta > h + 20) { etape++; lacher(PB_ROND, X + hasard(-30, 30), Y - 10, hasard(-20, 20), -60, hasard(5, 9), 3200, 190, 235, 255); }
        }
        if (ta > prochain && ta < D - 1500) {   // petites bulles
          prochain = ta + hasard(500, 900);
          lacher(PB_ANNEAU, X + hasard(-60, 60), Y - 20, hasard(-12, 12), hasard(-45, -25), hasard(3, 6), 3000, 190, 235, 255);
        }
        break;
      }

      case ANIM_TOURNIS:           // bouche en zigzag qui tourne
        c.ouvHaut = 0; c.ouvBas = 0; c.sourire = 0; c.largeur = 80; c.fossettes = 0;
        vag = 11; freq = 3.5f; phV = ta * 0.014f;
        ang = 0.08f * sinf(ta * 0.009f);
        break;

      case ANIM_AMOUREUX: {        // bisou ! cœurs qui s'envolent
        c.largeur = 20; c.ouvHaut = 8; c.ouvBas = 9; c.rondeur = 0.5f; c.sourire = 0; c.penche = 0;
        c.dents = 0; c.langue = 0; c.fossettes = 0;
        c.r = 255; c.v = 90; c.b = 160;
        float cyc = fmodf(ta, 1100);
        bisou = 1;
        float smack = bosse(cyc, 650, 900);
        c.largeur *= 1 - 0.3f * smack; c.ouvHaut *= 1 - 0.6f * smack; c.ouvBas *= 1 - 0.6f * smack;
        if (cyc > 760 && etape != (int)(ta / 1100) + 1 && ta < D - 1200) {
          etape = (int)(ta / 1100) + 1;
          lacher(PB_COEUR, X + 6, Y - 12, hasard(30, 70), hasard(-70, -45), hasard(10, 15), 2200, 255, 80, 150);
        }
        break;
      }

      case ANIM_EBLOUI:            // « waouh ! » grand sourire et étincelles
        c = formeBouche(EXPR_CONTENT);
        c.ouvBas = 60; c.largeur = 100; c.rondeur = 0.75f;
        if (ta > prochain && ta < D - 800) {
          prochain = ta + hasard(140, 260);
          lacher(PB_ETINCELLE, X + hasard(-150, 150), Y + hasard(-75, 75), 0, 0, hasard(6, 12), 700, 255, 245, 180);
        }
        break;

      case ANIM_LARMES:            // lèvre qui tremble et qui avance
        c = formeBouche(EXPR_TRISTE);
        vag = 2.2f; freq = 3; phV = ta * 0.05f;
        boude = 0.7f;
        dy = 10;
        break;

      case ANIM_COLERE:            // dents serrées, ça tremble, ça fume
        c = formeBouche(EXPR_FACHE);
        c.r = 255; c.v = 40; c.b = 20;
        im.modeDents = DENTS_SEPAREES;
        dx = hasard(-3, 3); dy = hasard(-2, 2);
        if (ta > 600 && ta > prochain && ta < D - 900) {
          prochain = ta + 130;
          float cote = hasard(0, 1) < 0.5f ? -1 : 1;
          lacher(PB_ROND, X + cote * 112, Y - 6, cote * hasard(20, 50), hasard(-70, -40), hasard(4, 7), 1500, 140, 140, 150);
        }
        break;

      case ANIM_DODO: {            // petit « o » qui respire, Zzz
        c = formeBouche(EXPR_ENDORMI);
        float resp = 0.5f + 0.5f * sinf(ta * 0.0024f);
        c.ouvHaut = 4 + 5 * resp; c.ouvBas = 7 + 7 * resp; c.largeur = 18 + 6 * resp;
        dx = 6;
        if (ta > 1200 && ta > prochain && ta < D - 1500) {
          prochain = ta + 1300;
          lacher(PB_Z, X + 40, Y - 16, 28, -26, 7, 2800, 200, 220, 255);
        }
        break;
      }

      case ANIM_REGARD_SUIT:       // « ooh... » (la bouche suit déjà le regard)
        c = formeBouche(EXPR_SURPRIS);
        c.largeur = 18; c.ouvHaut = 10; c.ouvBas = 13;
        break;

      case ANIM_SURSAUT:
        if (ta < 800) { c = formeBouche(EXPR_SURPRIS); c.largeur = 36; c.ouvHaut = 36; c.ouvBas = 42; dy = -10 * expf(-ta / 150.0f); }
        else c = formeBouche(EXPR_CONTENT);
        break;

      case ANIM_NEIGE:             // claque des dents, brrr
        c.ouvHaut = 14; c.ouvBas = 14; c.rondeur = 0.3f; c.largeur = 74; c.sourire = 2; c.dents = 1;
        c.ouvHaut += 4 * sinf(ta * 0.09f); c.ouvBas = c.ouvHaut;
        c.r = 170; c.v = 225; c.b = 255;
        im.modeDents = DENTS_CLAQUENT;
        dx = hasard(-1.5f, 1.5f);
        neige(ta, D, 160);
        break;

      case ANIM_NOEL: {            // grand sourire rouge et vert
        c = formeBouche(EXPR_CONTENT);
        bool rouge = ((int)(ta / 2000)) % 2 == 0;
        if (rouge) { c.r = 255; c.v = 50; c.b = 50; } else { c.r = 40; c.v = 230; c.b = 90; }
        neige(ta, D, 220);
        if (ta > prochain && ta < D - 1000 && hasard(0, 1) < 0.25f)
          lacher(PB_ETINCELLE, X + hasard(-150, 150), Y + hasard(-70, 70), 0, 0, hasard(5, 9), 600, 255, 215, 80);
        break;
      }

      case ANIM_HOQUET: {          // hic ! hic ! hic !
        c = formeBouche(EXPR_CONTENT);
        c.ouvHaut = 0; c.ouvBas = 0; c.sourire = 14; c.largeur = 60; c.dents = 0;
        static const float HICS[] = { 300, 1150, 2000 };
        for (int i = 0; i < 3; i++) {
          float h = HICS[i];
          if (ta > h && ta < h + 500) {
            float s = expf(-(ta - h) / 120.0f);
            dy -= 18 * s;
            c.largeur -= 38 * s; c.ouvHaut += 9 * s; c.ouvBas += 11 * s; c.rondeur = 1 - 0.5f * s; c.sourire *= 1 - s;
            if (etape <= i && ta > h + 30) { etape = i + 1; lacher(PB_ROND, X + hasard(-10, 10), Y - 30, hasard(-15, 15), -70, 6, 3100, 190, 235, 255); }
          }
        }
        break;
      }

      case ANIM_ARC_EN_CIEL:
        c = formeBouche(EXPR_CONTENT);
        im.arcEnCiel = true; im.phase = ta * 0.0005f;
        break;

      case ANIM_FEU_ARTIFICE:      // « ooooh ! » puis « aaaah ! »
        if (fmodf(ta, 2400) < 1200) { c = formeBouche(EXPR_SURPRIS); c.largeur = 26; }
        else { c = formeBouche(EXPR_CONTENT); c.ouvBas = 48; }
        if (ta > prochain && ta < D - 1500) {
          prochain = ta + 900;
          float bx = X + hasard(-120, 120), by = Y + hasard(-60, 0);
          float r, v, b; teinteB(hasard(0, 1), r, v, b);
          for (int i = 0; i < 9; i++) {
            float a = i * 0.698f + hasard(0, 0.3f);
            lacher(PB_ROND, bx, by, cosf(a) * 110, sinf(a) * 110, 2.6f, 1100, 80 + r * 175, 80 + v * 175, 80 + b * 175);
          }
        }
        break;

      case ANIM_REFLECHIT:         // « hmmm... » bouche pincée qui va et vient
        c.largeur = 34; c.ouvHaut = 0; c.ouvBas = 0; c.sourire = -3; c.fossettes = 0.5f;
        c.penche = 8 * sinf(ta * 0.002f);
        dx = 34 * sinf(ta * 0.0011f);
        vag = 1.2f; freq = 2; phV = ta * 0.006f;
        break;

      case ANIM_ECOUTE:            // petit sourire, hoche la tête : mm-hmm
        c = formeBouche(EXPR_NEUTRE);
        c.largeur = 60; c.sourire = 12; c.fossettes = 0.7f;
        dy = 6 * fabsf(sinf(ta * 0.0035f));
        break;

      case ANIM_HALLOWEEN:         // bouche de citrouille
        c.largeur = 110; c.sourire = 22; c.ouvHaut = 6; c.ouvBas = 40; c.rondeur = 0.7f; c.penche = 0;
        c.dents = 0.9f; c.langue = 0; c.fossettes = 0;
        c.r = 255; c.v = 130; c.b = 20;
        im.modeDents = DENTS_CITROUILLE;
        dx = hasard(-1, 1);
        break;

      case ANIM_BOUDE:             // lèvre qui avance, bouche sur le côté
        c = formeBouche(EXPR_TRISTE);
        c.largeur = 50; c.penche = -6; c.sourire = -12;
        boude = 1; dx = -24; dy = 6;
        break;

      case ANIM_BAILLE:            // grand bâillement
        if (ta < 2600) {
          float k = lisse(ta / 1600.0f);
          c.largeur = 30 + 12 * k; c.ouvHaut = 6 + 34 * k; c.ouvBas = 8 + 40 * k; c.rondeur = 0.5f;
          c.sourire = 0; c.penche = 0; c.dents = 0; c.langue = 0.4f * k; c.fossettes = 0;
          vag = 1.5f * k; freq = 1; phV = ta * 0.01f;
        } else {
          float k = lisse((ta - 2600) / 400.0f);
          FormeBouche o = c; o.largeur = 42; o.ouvHaut = 40; o.ouvBas = 48; o.rondeur = 0.5f; o.sourire = 0; o.dents = 0; o.langue = 0.4f; o.fossettes = 0;
          melangerForme(o, formeBouche(EXPR_ENDORMI), k);
          c = o;
        }
        break;

      case ANIM_RIRE: {            // ha ! ha ! ha !
        c = formeBouche(EXPR_CONTENT);
        float s = fabsf(sinf(ta * 0.016f));
        c.ouvBas = 26 + 34 * s; c.ouvHaut = 3; c.largeur = 108 + 6 * s;
        dy = -5 * s;
        if (ta > prochain && ta < D - 500) {
          prochain = ta + 196;
          lacher(PB_NOTE, X + hasard(-120, 120), Y - 30, hasard(-20, 20), -60, 9, 900, c.r, c.v, c.b);
        }
        break;
      }

      case ANIM_ETERNUE:
        if (ta < 1500) {           // a... a... a...
          float k = ta / 1500.0f;
          float marche = floorf(k * 3) / 3 + 0.33f * lisse(fmodf(k * 3, 1) * 3);
          c = formeBouche(EXPR_SURPRIS);
          c.largeur = 22 + 14 * marche; c.ouvHaut = 8 + 26 * marche; c.ouvBas = 10 + 30 * marche;
          dy = -8 * k;
        } else if (ta < 1750) {    // TCHOUM !
          c.largeur = 70; c.ouvHaut = 0; c.ouvBas = 0; c.sourire = -2; c.fossettes = 0; c.dents = 0;
          vag = 2; freq = 3; dy = 8;
          if (etape == 0) {
            etape = 1;
            for (int i = 0; i < 14; i++)
              lacher(PB_ROND, X + hasard(-40, 40), Y, hasard(-220, 220), hasard(-120, 60), hasard(2, 5), 700, 170, 220, 255);
          }
        } else {                   // pardon...
          c = formeBouche(EXPR_CURIEUX);
          c.r = im.forme.r; c.v = im.forme.v; c.b = im.forme.b;
        }
        break;

      // ---------------- voyages d'un écran à l'autre ----------------
      case ANIM_BALLE: {
        float bx, by, br;
        bool vue = posBalle(ta, bx, by, br);
        if (vue) dx = bx * 0.25f;                            // la bouche se tourne vers la balle
        if (ta > BALLE_AVALEE - 1100 && ta < BALLE_AVALEE) {  // « aaah » : grande ouverte
          float k = lisse((ta - (BALLE_AVALEE - 1100)) / 500.0f);
          c = formeBouche(EXPR_SURPRIS); c.largeur = 34 + 8 * k; c.ouvHaut = 18 + 22 * k; c.ouvBas = 22 + 26 * k;
          c.r = im.forme.r; c.v = im.forme.v; c.b = im.forme.b;
        } else if (ta >= BALLE_AVALEE && ta < BALLE_AVALEE + 1500) {   // gloups ! on mâche
          float m = fabsf(sinf((ta - BALLE_AVALEE) * 0.011f));
          c = formeBouche(EXPR_NEUTRE); c.largeur = 58; c.sourire = 4; c.ouvHaut = 3 * m; c.ouvBas = 9 * m; c.rondeur = 0.7f;
          c.r = im.forme.r; c.v = im.forme.v; c.b = im.forme.b;
          dy = -3 * m;
        } else if (ta >= BALLE_AVALEE + 1500) {
          c = formeBouche(EXPR_CONTENT);
          if (etape == 0 && ta > BALLE_AVALEE + 1900) {      // un petit rot
            etape = 1;
            lacher(PB_ANNEAU, X + 30, Y - 10, 25, -55, 9, 1500, 190, 235, 255);
            lacher(PB_ANNEAU, X + 44, Y - 22, 30, -45, 6, 1500, 190, 235, 255);
          }
        }
        break;
      }

      case ANIM_LUCIOLE: {
        float lx, ly; posLuciole(ta, lx, ly);
        dx = lx * 0.2f;
        if (ta < LUCIOLE_POSE - 1000) {
          c = formeBouche(EXPR_CURIEUX);
        } else if (ta < LUCIOLE_GOBEE) {                      // elle approche... la bouche s'ouvre doucement
          float k = lisse((ta - (LUCIOLE_POSE - 1000)) / 1000.0f);
          c = formeBouche(EXPR_SURPRIS); c.largeur = 40; c.ouvHaut = 8 + 16 * k; c.ouvBas = 12 + 20 * k;
        } else if (ta < LUCIOLE_GOBEE + 700) {                // CLAC !
          float m = fabsf(sinf((ta - LUCIOLE_GOBEE) * 0.03f));
          c = formeBouche(EXPR_FACHE); c.ouvHaut = 10 * m; c.ouvBas = 10 * m; c.largeur = 70;
          im.modeDents = DENTS_CLAQUENT;
        } else {                                               // miam : la bouche brille comme une luciole
          c = formeBouche(EXPR_CONTENT);
          float g = 0.5f + 0.5f * sinf(ta * 0.012f);
          c.r = 170 + 60 * g; c.v = 255; c.b = 40 + 60 * g;
          if (ta > prochain && ta < D - 900) {
            prochain = ta + 380;
            lacher(PB_ROND, X + hasard(-50, 50), Y - 10, hasard(-10, 10), hasard(-60, -35), hasard(3, 5), 3000, 200, 255, 90);
          }
        }
        if (ta < LUCIOLE_GOBEE + 700) { c.r = im.forme.r; c.v = im.forme.v; c.b = im.forme.b; }
        break;
      }

      case ANIM_COMETE:
        if (ta < COMETE_BOUCHE + 300) {                       // « ooooh » qui suit la comète
          c = formeBouche(EXPR_SURPRIS);
          float cx, cy; posComete(ta, cx, cy); dx = cx * 0.15f;
        } else {                                               // « waouh ! »
          c = formeBouche(EXPR_CONTENT);
          if (ta > prochain) {
            prochain = ta + 110;
            lacher(PB_ETINCELLE, X + hasard(-150, 150), Y + hasard(-75, 75), 0, 0, hasard(6, 12), 700, 255, 245, 180);
          }
        }
        c.r = im.forme.r; c.v = im.forme.v; c.b = im.forme.b;
        break;

      case ANIM_BISOU_VOLANT:
        if (ta < BISOU_DEPART + 150) {                        // smack !
          bisou = 1;
          c = formeBouche(EXPR_SURPRIS); c.largeur = 22; c.ouvHaut = 4; c.ouvBas = 6;
          c.r = 255; c.v = 70; c.b = 140;
        } else {
          c = formeBouche(EXPR_CONTENT); c.r = 255; c.v = 90; c.b = 150;
        }
        break;

      // ---------------- icônes ----------------
      case ANIM_QUESTION:                                      // « hmmm ? »
        c = formeBouche(EXPR_CURIEUX); c.penche = -24; c.largeur = 54;
        vag = 3; freq = 2.5f; phV = ta * 0.006f;
        c.r = im.forme.r; c.v = im.forme.v; c.b = im.forme.b;
        break;

      case ANIM_EXCLAMATION:                                   // « oh ! »
        c = formeBouche(EXPR_SURPRIS);
        if (ta < 300) dy = -6 * (1 - ta / 300.0f);
        break;

      case ANIM_HEURE:
        c = formeBouche(EXPR_CONTENT);
        break;

      case ANIM_MUSIQUE: {                                     // la la la
        float m = fabsf(sinf(ta * 0.0075f));
        c = formeBouche(EXPR_CONTENT); c.ouvHaut = 2 + 10 * m; c.ouvBas = 6 + 22 * m; c.largeur = 60 - 18 * m; c.rondeur = 0.6f;
        c.dents = 0.4f; c.langue = 0.4f;
        ang = sinf(ta * 0.0045f) * 0.07f;
        if (ta > prochain && ta < D - 900) {
          prochain = ta + 420;
          float r, v, b; teinteB(hasard(0, 1), r, v, b);
          lacher(PB_NOTE, X + hasard(-30, 30), Y - 20, hasard(-60, 60), -60, hasard(9, 13), 1600, 90 + r * 165, 90 + v * 165, 90 + b * 165);
        }
        break;
      }


      // ---------------- révision 9 ----------------
      case ANIM_CHARGEMENT:
        if (ta < D * 0.78f) {                                  // ligne plate qui attend... « ... »
          c = formeBouche(EXPR_NEUTRE); c.largeur = 50; c.sourire = 0;
          couleurVive(var[0], c.r, c.v, c.b);
          if (ta > prochain) { prochain = ta + 450;
            int n = ((int)(ta / 450)) % 3;
            lacher(PB_ROND, X - 30 + n * 30, Y + 30, 0, 0, 5, 440, c.r, c.v, c.b); }
        } else {                                                // ding !
          c = formeBouche(EXPR_SURPRIS);
          if (etape == 0) { etape = 1;
            for (int i = 0; i < 10; i++) lacher(PB_ETINCELLE, X + hasard(-120, 120), Y + hasard(-60, 60), 0, 0, hasard(6, 11), 700, 255, 250, 200); }
        }
        break;

      case ANIM_HYPNOSE:                                       // « ooooh... » qui ondule
        c = formeBouche(EXPR_SURPRIS); c.largeur = 30; c.ouvHaut = 14; c.ouvBas = 18;
        vag = 3; freq = 2; phV = ta * 0.004f;
        im.arcEnCiel = true; im.phase = ta * 0.0004f;
        break;

      case ANIM_RADAR:                                         // concentré, petit bip
        c = formeBouche(EXPR_NEUTRE); c.largeur = 70; c.sourire = 2;
        c.r = 90; c.v = 255; c.b = 120;
        if (ta > prochain && ta < D - 600) { prochain = ta + hasard(500, 1100);
          lacher(PB_ANNEAU, X + hasard(-80, 80), Y - 25, 0, -20, 6, 700, 140, 255, 160); }
        break;

      case ANIM_LAVE:
      case ANIM_KALEIDO:
      case ANIM_YIN_YANG:                                      // béat, couleurs qui changent
        c = formeBouche(anim == ANIM_KALEIDO ? EXPR_SURPRIS : EXPR_CONTENT);
        if (anim == ANIM_KALEIDO) { c.largeur = 34; c.ouvHaut = 10; c.ouvBas = 14; }
        im.arcEnCiel = var[3] < 0.5f || anim == ANIM_KALEIDO; im.phase = ta * 0.0005f;
        if (!im.arcEnCiel) couleurVive(var[0], c.r, c.v, c.b);
        ang = sinf(ta * 0.002f) * 0.05f;
        vag = anim == ANIM_LAVE ? 2 : 0; freq = 1.5f; phV = ta * 0.003f;
        break;

      case ANIM_GALAXIE:
      case ANIM_ECLIPSE:                                       // « waouh... »
        c = formeBouche(EXPR_SURPRIS); c.largeur = 26 + 8 * sinf(ta * 0.002f); c.ouvHaut = 16; c.ouvBas = 22;
        if (ta > prochain) { prochain = ta + 160;
          lacher(PB_ETINCELLE, X + hasard(-150, 150), Y + hasard(-75, 75), 0, 0, hasard(4, 8), 800, 255, 250, 230); }
        break;

      case ANIM_CIBLE:
        if (ta < 1700) {                                       // serre les dents...
          c = formeBouche(EXPR_FACHE); c.ouvHaut = 6; c.ouvBas = 6; dx = hasard(-1, 1);
        } else if (ta < 2600) {                                // aïe !
          c = formeBouche(EXPR_SURPRIS); dy = -6 * expf(-(ta - 1700) / 200.0f); vag = 3 * expf(-(ta - 1700) / 300.0f); freq = 4; phV = ta * 0.05f;
        } else c = formeBouche(EXPR_CONTENT);                  // dans le mille !
        break;

      case ANIM_DAMIER:                                        // zigzag
        c = formeBouche(EXPR_NEUTRE); c.largeur = 90; c.sourire = 0;
        couleurVive(var[0], c.r, c.v, c.b);
        vag = 7; freq = 5; phV = ta * 0.006f * sens;
        break;

      case ANIM_FUGUE: {
        float dir = var[2] < 0.5f ? -1.0f : 1.0f;
        if (ta < 1500) { c = formeBouche(EXPR_CURIEUX); dx = (ta < 500 ? -10 : (ta < 1000 ? 10 : -10)) * dir; }
        else if (ta < 3800) { c = formeBouche(EXPR_SURPRIS); c.largeur = 28; c.ouvHaut = 20; c.ouvBas = 26;   // « hé ! reviens ! »
                              dx = dir * 30 * lisse((ta - 1500) / 600.0f); }
        else { c = formeBouche(EXPR_CONTENT); c.largeur = 60; c.ouvBas = 10; c.penche = -10; }               // hé hé... pardon
        c.r = im.forme.r; c.v = im.forme.v; c.b = im.forme.b;
        break;
      }

      case ANIM_REBOND: {                                      // la bouche suit le petit iris
        const float L = 130, VX = 0.11f + var[1] * 0.05f, VY = 0.08f + var[4] * 0.05f;
        float px = ta * VX + var[0] * 4 * L, py = ta * VY + var[3] * 4 * L;
        float fx = fmodf(px, 2 * L), fy = fmodf(py, 2 * L);
        float gx = (fx < L ? fx : 2 * L - fx) * 2 - L;
        int rebonds = (int)floorf(px / L) + (int)floorf(py / L);
        c = formeBouche(EXPR_CONTENT); c.largeur = 70; c.ouvBas = 20;
        couleurVive(var[5] + rebonds * 0.27f, c.r, c.v, c.b);
        dx = gx * 0.35f; (void)fy;
        break;
      }

      case ANIM_JACKPOT: {
        int g, d2; tirageJackpotB(graineAnim, g, d2);
        if (ta < 3400) {                                       // « oooo... »
          c = formeBouche(EXPR_SURPRIS); c.largeur = 22 + 4 * sinf(ta * 0.02f); c.ouvHaut = 12; c.ouvBas = 16;
          vag = 1.5f; freq = 3; phV = ta * 0.02f;
        } else if (g == 7 && d2 == 7) {                        // JACKPOT ! ha ha ha
          float m = fabsf(sinf(ta * 0.016f));
          c = formeBouche(EXPR_CONTENT); c.ouvBas = 30 + 30 * m; c.largeur = 110;
          c.r = 255; c.v = 220; c.b = 60;
          if (ta > prochain && ta < D - 400) { prochain = ta + 120;
            float r, v, b; teinteB(hasard(0, 1), r, v, b);
            lacher(PB_ETINCELLE, X + hasard(-150, 150), Y + hasard(-75, 75), 0, 0, hasard(6, 12), 700, 90 + r * 165, 90 + v * 165, 90 + b * 165); }
        } else { boude = 1; c = formeBouche(EXPR_TRISTE); }   // perdu... boude
        break;
      }

      case ANIM_DECOMPTE:
        if (ta < 2850) {                                       // lèvres serrées, ça monte
          c = formeBouche(EXPR_NEUTRE); c.largeur = 60 - 12 * floorf(ta / 950); c.sourire = 0;
          dy = -3 * fmodf(ta, 950) / 950;
        } else {                                               // SURPRISE !
          c = formeBouche(EXPR_CONTENT); c.ouvBas = 60; c.largeur = 115;
          if (etape == 0) { etape = 1;
            for (int i = 0; i < 16; i++) { float a = i * 0.39f; float r, v, b; teinteB(var[1], r, v, b);
              lacher(PB_ROND, X, Y, cosf(a) * hasard(100, 180), sinf(a) * hasard(60, 110), 5, 1100, 90 + r * 165, 90 + v * 165, 90 + b * 165); } }
        }
        break;

      case ANIM_FILANTES:
        c = formeBouche(EXPR_SURPRIS); c.largeur = 26; c.ouvHaut = 12; c.ouvBas = 16;
        dx = sens * 12 * sinf(ta * 0.002f);
        break;

      case ANIM_PLUIE:
        if (ta < D * 0.6f) {                                   // brrr, triste, ça tremble
          c = formeBouche(EXPR_TRISTE); vag = 2; freq = 3; phV = ta * 0.03f;
          if (ta > prochain) { prochain = ta + 90;
            lacher(PB_GOUTTE, hasard(0, BOUCHE_L), -5, 0, hasard(150, 220), hasard(2, 4), 2000, 130, 190, 255); }
        } else { c = formeBouche(EXPR_CONTENT); im.arcEnCiel = true; im.phase = ta * 0.0005f; }
        break;

      case ANIM_MORSE:                                         // pince les lèvres, appliqué... puis fier
        c = formeBouche(EXPR_NEUTRE); c.largeur = 40; c.penche = 6;
        if (ta > D - 1500) c = formeBouche(EXPR_CONTENT);
        break;

      case ANIM_ZOOM:                                          // « o » qui fait la mise au point
        c = formeBouche(EXPR_SURPRIS);
        { float k = ta / 1000.0f; float m = expf(-k * 0.9f) * sinf(k * 9);
          c.largeur = 26 + 10 * m; c.ouvHaut = 12 + 6 * m; c.ouvBas = 16 + 8 * m; }
        if (ta > 3200) c = formeBouche(EXPR_CONTENT);         // clic : c'est dans la boîte
        break;

      case ANIM_TROU_NOIR: {                                   // la bouche est aspirée
        float k = lisse(u * 1.3f);
        c = formeBouche(EXPR_SURPRIS); c.largeur = 40 - 22 * k; c.ouvHaut = 18 - 8 * k; c.ouvBas = 22 - 10 * k;
        ang = sens * sinf(ta * 0.004f) * 0.12f * k;
        if (ta > prochain && ta < D - 700) { prochain = ta + 90;
          float a = hasard(0, 6.283f);
          lacher(PB_ROND, X + cosf(a) * 170, Y + sinf(a) * 90, -cosf(a) * 170, -sinf(a) * 90, hasard(2, 4), 950, 255, 220, 170); }
        break;
      }

      case ANIM_AQUARIUM: {                                    // poisson : blub blub
        float m = fabsf(sinf(ta * 0.006f));
        bisou = 0.6f + 0.4f * m;
        c = formeBouche(EXPR_SURPRIS); c.largeur = 20; c.ouvHaut = 6 + 10 * m; c.ouvBas = 8 + 12 * m;
        c.r = 110; c.v = 220; c.b = 255;
        if (ta > prochain && ta < D - 1200) { prochain = ta + hasard(400, 800);
          lacher(PB_ANNEAU, X + hasard(-10, 10), Y - 30, hasard(-10, 10), hasard(-60, -40), hasard(4, 8), 3000, 200, 240, 255); }
        break;
      }

      // ---------------- révision 10 : les visiteurs ----------------
      case ANIM_FANTOME:
        c = formeBouche(ta < FANTOME_BOUH ? EXPR_CURIEUX : (ta < FANTOME_PART ? EXPR_SURPRIS : EXPR_CONTENT));
        if (ta >= FANTOME_BOUH && ta < FANTOME_PART) {          // AAAH !
          c.largeur = 70; c.ouvHaut = 42; c.ouvBas = 46; vag = 3; freq = 4; phV = ta * 0.05f; dx = hasard(-3, 3);
        }
        break;

      case ANIM_PAPILLON:
        c = formeBouche(EXPR_CONTENT);
        if (ta < PAPILLON_POSE) c = formeBouche(EXPR_CURIEUX);
        else if (ta < PAPILLON_PART) { float m = fabsf(sinf(ta * 0.02f)); c.ouvBas = 14 + 20 * m; dy = -3 * m; }   // hihi, ça chatouille
        break;

      case ANIM_TRAIN:
        if (ta < TRAIN_RETOUR) {                                // tchou ! tchouuu !
          float m = fmodf(ta, 1500);
          bool tchou = m < 280 || (m > 400 && m < 1000);
          c = formeBouche(tchou ? EXPR_SURPRIS : EXPR_CONTENT);
          if (tchou) { c.largeur = 24; c.ouvHaut = 12; c.ouvBas = 14; bisou = 0.6f; dx = hasard(-1, 1); }
          else { c.ouvBas = 22; c.largeur = 80; }
        } else { c = formeBouche(EXPR_NEUTRE); c.largeur = 120; c.sourire = 0; dy = 44; vag = 1.5f; freq = 9; phV = ta * 0.02f; }   // elle devient le rail
        break;

      case ANIM_FUSEE:
        if (ta < FUSEE_DEPART) { c = formeBouche(EXPR_NEUTRE); c.sourire = 0; c.largeur = 90; dy = 40;      // la rampe tremble
          dx = hasard(-2, 2) * u * 6; dy += hasard(-2, 2) * u * 6; }
        else if (ta < FUSEE_RETOUR) { float fx, fy; posVisite(ANIM_FUSEE, ta, fx, fy); c = formeBouche(EXPR_SURPRIS); dx = fx * 0.3f; }
        else c = formeBouche(EXPR_CONTENT);
        break;

      case ANIM_SOUCOUPE:
        c = formeBouche(EXPR_SURPRIS);
        if (ta > SOUC_PREND_1 && ta < 5400) { vag = 2; freq = 3; phV = ta * 0.03f; c.largeur = 38; }          // rends-moi ça !
        if (ta > 7100) c = formeBouche(EXPR_CONTENT);
        break;

      case ANIM_POISSONS: {
        float m = fabsf(sinf(ta * 0.006f));
        if (ta < POISSONS_BOUCHE - 1500) { bisou = 0.6f; c = formeBouche(EXPR_SURPRIS); c.largeur = 20; c.ouvHaut = 6 + 9 * m; c.ouvBas = 8 + 11 * m; }
        else c = formeBouche(EXPR_CONTENT);
        c.r = 90; c.v = 210; c.b = 255;
        if (ta > prochain && ta < D - 1500) { prochain = ta + hasard(400, 700);
          lacher(PB_ANNEAU, X + hasard(-130, 130), BOUCHE_H, 0, hasard(-60, -40), hasard(4, 8), 3000, 200, 240, 255); }
        break;
      }

      case ANIM_SERPENT: {
        float dist = ta * SERPENT_VIT;
        c = formeBouche(EXPR_CURIEUX);
        for (int i = 0; i < 3; i++) if (dist > SERPENT_POMMES[i] - 2 && dist < SERPENT_POMMES[i] + 14) { c = formeBouche(EXPR_SURPRIS); c.largeur = 26; }   // glop
        if (dist > SERPENT_POMMES[2] + 14) c = formeBouche(EXPR_CONTENT);
        break;
      }

      case ANIM_ABEILLE:
        if (ta < 4300) { c = formeBouche(EXPR_NEUTRE); c.largeur = 46; c.sourire = 0; vag = 2.5f; freq = 5; phV = ta * 0.06f; }   // bzzz
        else if (ta < ABEILLE_PIQUE) { c = formeBouche(EXPR_FACHE); c.ouvHaut = 7; c.ouvBas = 7; }           // non, non, non...
        else if (ta < 5900) { c = formeBouche(EXPR_SURPRIS); c.largeur = 54; c.ouvHaut = 40; c.ouvBas = 42; dy = -8 * expf(-(ta - ABEILLE_PIQUE) / 150); dx = hasard(-3, 3); }
        else {                                                  // la lèvre gonfle, gonfle...
          float k = lisse((ta - 5900) / 700);
          c = formeBouche(EXPR_TRISTE); c.sourire = -8; c.largeur = 58; c.epaisseur = 11 + 20 * k; boude = k;
          c.r = 255; c.v = 90; c.b = 110;
        }
        break;

      case ANIM_CANARDS: {                                       // coin ! coin !
        float m = fmodf(ta, 1300); bool coin = m < 170 || (m > 260 && m < 430);
        c = formeBouche(EXPR_CONTENT); c.largeur = 74; c.ouvHaut = coin ? 4 : 0; c.ouvBas = coin ? 34 : 3; c.dents = 0;
        c.r = 255; c.v = 160; c.b = 40;
        break;
      }

      case ANIM_TRAINEAU:
        if (ta < CADEAU_BOUCHE) { float k = lisse((ta - CADEAU_LACHE) / 700); c = formeBouche(EXPR_SURPRIS); c.largeur = 32 + 14 * k; c.ouvHaut = 20 + 20 * k; c.ouvBas = 26 + 20 * k; }
        else if (ta < CADEAU_BOUCHE + 700) { c = formeBouche(EXPR_NEUTRE); c.largeur = 56; c.sourire = 4; dy = -5 * fabsf(sinf((ta - CADEAU_BOUCHE) * 0.012f)); }   // gloups
        else { c = formeBouche(EXPR_CONTENT); c.r = 255; c.v = 70; c.b = 70;
          if (etape == 0) { etape = 1; for (int i = 0; i < 14; i++) lacher(PB_ETINCELLE, X + hasard(-130, 130), Y + hasard(-65, 65), 0, 0, hasard(6, 12), 900, 255, 225, 110); } }
        neige(ta, D, 200);
        break;

      case ANIM_PIZZA: {
        float fin = PIZZA_BOUCHE + 4 * PIZZA_CROC;
        if (ta < PIZZA_BOUCHE) { float k = lisse((ta - 1100) / 700); c = formeBouche(k > 0 ? EXPR_SURPRIS : EXPR_CONTENT);   // aaah
          if (k > 0) { c.largeur = 40 + 20 * k; c.ouvHaut = 24 + 14 * k; c.ouvBas = 28 + 16 * k; } }
        else if (ta < fin) {                                     // CROC... miam miam
          float m = fmodf(ta - PIZZA_BOUCHE, PIZZA_CROC) / PIZZA_CROC, o = m < 0.25f ? 1 - m * 4 : 0.35f * fabsf(sinf(m * 14));
          c = formeBouche(EXPR_CONTENT); c.largeur = 88; c.sourire = 8; c.ouvHaut = 34 * o; c.ouvBas = 6 + 40 * o; c.langue = 0; dy = 14;
          int croc = (int)((ta - PIZZA_BOUCHE) / PIZZA_CROC) + 1;
          if (etape < croc) { etape = croc;                       // des miettes
            for (int i = 0; i < 7; i++) lacher(PB_ROND, X + hasard(-45, 45), Y + 10, hasard(-90, 90), hasard(-70, 10), hasard(2, 4.5f), 700, 245, 205, 120); }
        } else {                                                 // il se lèche les babines
          c = formeBouche(EXPR_CONTENT); langue = 0.7f * bosse(ta, fin + 200, D - 200);
        }
        break;
      }

      case ANIM_ARAIGNEE:
        c = formeBouche(ta < ARAIGNEE_3 ? EXPR_FACHE : EXPR_SURPRIS);
        if (ta < ARAIGNEE_3) { c.largeur = 60; c.ouvHaut = 8; c.ouvBas = 8; im.modeDents = DENTS_CLAQUENT; dx = hasard(-1.5f, 1.5f);
          c.r = im.forme.r; c.v = im.forme.v; c.b = im.forme.b; }
        else if (ta < 7300) { c.largeur = 92; c.ouvHaut = 50; c.ouvBas = 50; dx = hasard(-3, 3); }              // AAAH !
        else c = formeBouche(EXPR_CONTENT);
        break;

      case ANIM_BATTERIE:
        if (ta < D * 0.42f) { c = formeBouche(EXPR_ENDORMI); c.r = 255; c.v = 80; c.b = 60; dy = 12 * u; }
        else if (ta < D * 0.8f) {                                // il boit le courant
          float k = (ta - D * 0.42f) / (D * 0.38f);
          c = formeBouche(EXPR_NEUTRE); c.largeur = 40 + 50 * k; c.sourire = 24 * k; vag = 2 * (1 - k); freq = 6; phV = ta * 0.04f;
          c.r = 255 - 185 * k; c.v = 80 + 160 * k; c.b = 70 + 40 * k;
          if (ta > prochain) { prochain = ta + 170;
            lacher(PB_ETINCELLE, X + hasard(-140, 140), Y + hasard(-65, 65), 0, 0, hasard(5, 9), 450, 200, 255, 150); }
        } else { c = formeBouche(EXPR_CONTENT); c.r = 90; c.v = 240; c.b = 110; }
        break;

      case ANIM_FLAMMES:                                         // dents serrées, il souffle le feu
        c = formeBouche(EXPR_FACHE); c.r = 255; c.v = 110; c.b = 25; im.modeDents = DENTS_SEPAREES;
        dx = hasard(-1.5f, 1.5f);
        if (ta > prochain && ta < D - 900) { prochain = ta + 60;
          float q = hasard(0, 1);
          lacher(PB_ROND, X + hasard(-95, 95), Y - 12, hasard(-15, 15), hasard(-95, -55), hasard(5, 11), 800, 255, 70 + 150 * q, 20 + 40 * q); }
        break;

      case ANIM_HYPERESPACE: {                                   // les joues tirées par la vitesse
        float k = lisse(ta / (D * 0.45f));
        c = formeBouche(EXPR_SURPRIS); c.largeur = 30 + 85 * k; c.ouvHaut = 28 - 12 * k; c.ouvBas = 32 - 8 * k; c.dents = k; c.rondeur = 0.5f + 0.3f * k;
        vag = 2.5f * k; freq = 3; phV = ta * 0.06f;
        if (ta > prochain && ta < D - 500) { prochain = ta + 45;
          float a = hasard(0, 6.283f), s = 130 + 260 * k;
          lacher(PB_ROND, X + cosf(a) * 60, Y + sinf(a) * 40, cosf(a) * s, sinf(a) * s, hasard(1.5f, 3.5f), 650, 200, 220, 255); }
        break;
      }

      case ANIM_VIEILLE_TELE:
        c = formeBouche(EXPR_NEUTRE); c.r = c.v = 215; c.b = 230;
        if (ta > D * 0.4f && ta < D * 0.85f) { c.largeur = 60; c.sourire = 0; im.arcEnCiel = true; im.phase = 0; }   // biiiiip
        else { vag = 9; freq = 7; phV = floorf(ta / 45) * 2.1f; c.largeur = 110; c.sourire = 0; im.glitch = 0.5f * e; im.graine = (uint32_t)(ta / 45) * 2654435761u; }
        break;

      case ANIM_FLEUR:                                           // aaah... tchoum ? non : sourire
        c = formeBouche(EXPR_CONTENT); couleurVive(0.78f + var[0] * 0.35f, c.r, c.v, c.b);
        if (ta < D * 0.4f) { c.ouvBas = 8; c.largeur = 60 + 40 * u; }
        ang = sinf(ta * 0.002f) * 0.05f;
        if (ta > D * 0.4f && ta > prochain && ta < D - 1200) { prochain = ta + 330;                          // des pétales tombent
          float r, v, b; couleurVive(0.78f + var[0] * 0.35f, r, v, b);
          lacher(PB_GOUTTE, hasard(20, BOUCHE_L - 20), -8, hasard(-20, 20), 15, hasard(4, 7), 2500, r, v, b); }
        break;

      // ---------------- révision 11 : soirée en famille ----------------
      case ANIM_DENTIER:
        if (ta < DENTIER_SORT) { float k = lisse(ta / 500);              // tchac, il s'échappe
          c = formeBouche(EXPR_SURPRIS); c.largeur = 60; c.ouvHaut = 34 * k; c.ouvBas = 38 * k; }
        else if (ta < DENTIER_REVIENT - 250) {                          // plus de dents : la bouche rentre et mâchonne dans le vide
          c = formeBouche(EXPR_NEUTRE); c.largeur = 40; c.sourire = -5; c.epaisseur = 15; c.fossettes = 1; c.dents = 0;
          vag = 4.5f; freq = 1.5f; phV = ta * 0.011f; dy = 5 * sinf(ta * 0.011f); bisou = 0.35f; }
        else if (ta < DENTIER_REVIENT + 120) { c = formeBouche(EXPR_SURPRIS); c.largeur = 62; c.ouvHaut = 38; c.ouvBas = 40; }
        else { c = formeBouche(EXPR_CONTENT); c.dents = 1; if (ta < DENTIER_REVIENT + 700) { im.modeDents = DENTS_CLAQUENT; c.ouvBas = 34 + 14 * sinf(ta * 0.045f); }
          if (etape == 0) { etape = 1; for (int i = 0; i < 6; i++) lacher(PB_ETINCELLE, X + hasard(-100, 100), Y + hasard(-50, 50), 0, 0, hasard(7, 13), 800, 255, 255, 220); } }
        break;

      case ANIM_CHEWING:
        if (ta < CHEWING_SOUFFLE) { float m = fabsf(sinf(ta * 0.0095f));                               // il mâche
          c = formeBouche(EXPR_CONTENT); c.largeur = 62; c.sourire = 6; c.ouvHaut = 3 + 5 * m; c.ouvBas = 6 + 20 * m; c.dents = 0; dx = 12 * sinf(ta * 0.0095f); }
        else if (ta < CHEWING_POP) { bisou = 1; c = formeBouche(EXPR_SURPRIS); c.largeur = 16; c.ouvHaut = 6; c.ouvBas = 7; }
        else if (ta < CHEWING_POP + 1500) { c = formeBouche(EXPR_SURPRIS); c.largeur = 34; }
        else { c = formeBouche(EXPR_CONTENT); langue = 0.8f * bosse(ta, CHEWING_POP + 1700, D - 500); }   // il lèche ce qu'il reste
        { EcranScene ecran = { 0, VOY_BOUCHE_Y, VOY_PX_MM_BOUCHE, BOUCHE_L, BOUCHE_H };
          sceneChewing(scene, ta, D, ecran, graineAnim); }
        break;

      case ANIM_ESSUIE:
        if (ta < 1500) { c = formeBouche(EXPR_SURPRIS); c.largeur = 34; c.ouvHaut = 22; c.ouvBas = 24;       // haaa : il souffle de la buée
          if (ta > prochain) { prochain = ta + 90; lacher(PB_ROND, X + hasard(-25, 25), Y - 8, hasard(-45, 45), hasard(-70, -40), hasard(5, 9), 1500, 190, 206, 220); } }
        else if (ta < 4400) { c = formeBouche(EXPR_CURIEUX); c.ouvBas = 0; c.penche = 0; c.largeur = 46;     // squiiik, il suit le balai
          float k = lisse((ta - 2300) / 750) - lisse((ta - 3500) / 750); dx = -26 + 52 * k; vag = 2; freq = 5; phV = ta * 0.05f; }
        else c = formeBouche(EXPR_CONTENT);
        break;

      case ANIM_POUSSIN:
        if (ta < 700) c = formeBouche(EXPR_SURPRIS);
        else if (ta < POUSSIN_ECLOT) { c = formeBouche(EXPR_CURIEUX); if (ta > POUSSIN_FEND) { c = formeBouche(EXPR_SURPRIS); c.largeur = 22; } }
        else if (ta > POUSSIN_BOUCHE - 100 && ta < POUSSIN_VA) { c = formeBouche(EXPR_CONTENT); c.ouvBas = 0; c.ouvHaut = 0; c.largeur = 118; c.sourire = 34; dy = 26; }   // il lui fait une balançoire
        else c = formeBouche(EXPR_CONTENT);
        break;

      case ANIM_BOULE_NEIGE:
        c = formeBouche(ta < 900 ? EXPR_CURIEUX : (ta < 2200 ? EXPR_SURPRIS : EXPR_CONTENT));
        if (ta > 900 && ta < 2100) { dx = 22 * sinf((ta - 900) * 0.031f); vag = 4; freq = 2; phV = ta * 0.03f; }
        if (ta > 2200) neige(ta, D, 150);
        break;

      case ANIM_PINGPONG: {                                       // (le score s'affiche à la place)
        EtatPingPong q = etatPingPong(graineAnim, ta);
        c = formeBouche(EXPR_CURIEUX); dx = q.x * 0.6f;
        break;
      }
      case ANIM_DES: {
        float reste = 1 - fminf(1, ta / DES_FIN);
        c = formeBouche(EXPR_SURPRIS); c.largeur = 40; c.ouvHaut = 10; c.ouvBas = 12; im.modeDents = DENTS_CLAQUENT; c.dents = 1;
        dx = 10 * reste * sinf(ta * 0.05f); dy = 6 * reste * sinf(ta * 0.063f);
        break;
      }
      case ANIM_FLECHE:                                           // roulement de tambour... puis il éclate de rire
        c = formeBouche(ta < FLECHE_FIN ? EXPR_SURPRIS : EXPR_CONTENT);
        break;
      case ANIM_ORACLE:
        c = formeBouche(EXPR_NEUTRE); vag = 5; freq = 2; phV = ta * 0.008f;
        break;

      case ANIM_GLITCH:
        im.glitch = 0.35f + 0.6f * hasard(0, 1) * e;
        im.graine = (uint32_t)(ta / 60) * 2654435761u;
        if (((int)(ta / 180)) % 3 == 0) { c.r = 60; c.v = 255; c.b = 120; }
        dx = hasard(-4, 4);
        break;

      default: break;
    }

    melangerForme(im.forme, c, e);
    im.x += dx * e; im.y += dy * e;
    im.angle += ang * e;
    if (vag > 0) { im.vague += vag * e; im.freqVague = freq; im.phaseVague = phV; }
    im.boude = fmaxf(im.boude, boude * e);
    im.bisou = fmaxf(im.bisou, bisou * e);
    im.langueSortie = fmaxf(im.langueSortie, langue * e);
  }

private:
  uint8_t anim = ANIM_AUCUNE;
  uint32_t debut = 0, duree = 0;
  float prochain = 0;
  int etape = 0;
  uint32_t alea = 0x9E3779B9;
  uint32_t graineAnim = 0;
  float var[6] = {0, 0, 0, 0, 0, 0};
  float sens = 1;
  CoucheVec scene;                        // formes de l'animation en cours (la bulle de chewing-gum)
  static void couleurVive(float h, float& r, float& v, float& b) {
    teinteB(h, r, v, b); r = 50 + r * 205; v = 50 + v * 205; b = 50 + b * 205;
  }

  static float lisse(float x) { if (x <= 0) return 0; if (x >= 1) return 1; return x * x * (3 - 2 * x); }
  static float bosse(float t, float a, float b) {
    if (t <= a || t >= b) return 0;
    float x = (t - a) / (b - a);
    return lisse(x < 0.5f ? x * 2.5f : (1 - x) * 2.5f);
  }
  float hasard(float a, float b) {
    alea ^= alea << 13; alea ^= alea >> 17; alea ^= alea << 5;
    return a + (b - a) * ((alea & 0xFFFFFF) / 16777216.0f);
  }

  // Objets des voyages qui tombent sur la bouche (repère de voyages.h -> pixels)
  int placerObjets(float ta, const ImageBouche& im) {
    ObjetVoyage o[NB_OBJETS];
    int n = objetsVoyage(anim, ta, o, NB_OBJETS, graineAnim), k = 0;
    for (int i = 0; i < n; i++) {
      ParticuleB& p = objets[k];
      p.x = BOUCHE_L / 2.0f + o[i].x * VOY_PX_MM_BOUCHE;
      p.y = BOUCHE_H / 2.0f + (o[i].y - VOY_BOUCHE_Y) * VOY_PX_MM_BOUCHE;
      p.taille = o[i].taille * VOY_PX_MM_BOUCHE;
      if (p.x < -p.taille * 2 || p.x > BOUCHE_L + p.taille * 2 || p.y < -p.taille * 2 || p.y > BOUCHE_H + p.taille * 2) continue;
      p.actif = true; p.vx = p.vy = 0; p.vie = p.vieMax = 1e9f;
      p.type = o[i].forme == FV_PERSO ? PB_PERSO : o[i].forme == FV_COEUR ? PB_COEUR : (o[i].forme == FV_ETINCELLE ? PB_ETINCELLE : PB_ROND);
      p.r = (uint8_t)o[i].r; p.v = (uint8_t)o[i].v; p.b = (uint8_t)o[i].b; p.eclat = o[i].eclat;
      k++;
    }
    (void)im;
    return k;
  }

public:
  void lacher(uint8_t type, float x, float y, float vx, float vy, float taille, float vie, float r, float v, float b) {
    for (int i = 0; i < NB_PARTICULES; i++) {
      ParticuleB& p = parts[i];
      if (p.actif) continue;
      p.actif = true; p.type = type; p.x = x; p.y = y; p.vx = vx; p.vy = vy;
      p.taille = taille; p.vie = p.vieMax = vie;
      p.r = (uint8_t)r; p.v = (uint8_t)v; p.b = (uint8_t)b; p.eclat = 0;
      return;
    }
  }

private:
  void neige(float ta, float D, float intervalle) {
    if (ta > prochain && ta < D - 2500) {
      prochain = ta + intervalle;
      lacher(PB_ROND, hasard(0, BOUCHE_L), -6, hasard(-10, 10), hasard(30, 60), hasard(2, 5), 6000, 240, 245, 255);
    }
  }

  void majParticules(float dt) {
    for (int i = 0; i < NB_PARTICULES; i++) {
      ParticuleB& p = parts[i];
      if (!p.actif) continue;
      p.vie -= dt * 1000;
      if (p.vie <= 0 || p.y > BOUCHE_H + 30 || p.y < -40) { p.actif = false; continue; }
      switch (p.type) {
        case PB_GOUTTE: p.vy += 260 * dt; break;
        case PB_Z:      p.taille += dt * 4; break;
        case PB_COEUR:  p.vx *= 1 - dt * 0.8f; break;
        case PB_NOTE:   p.vx = sinf(p.vie * 0.01f) * 30; break;
        case PB_ROND:
          if (p.vieMax == 1100) { p.vy += 60 * dt; p.vx *= 1 - dt * 1.5f; p.vy *= 1 - dt * 1.5f; }
          else if (p.vieMax == 1500) p.taille += dt * 10;
          else if (p.vieMax == 700) { p.vy += 200 * dt; }
          else if (p.vieMax >= 3000) p.vx = sinf(p.vie * 0.002f + p.taille) * 12;
          break;
        default: break;
      }
      p.x += p.vx * dt; p.y += p.vy * dt;
      float age = p.vieMax - p.vie;
      float k = fminf(1, fminf(p.vie / 400.0f, age / 150.0f));
      p.eclat = k < 0 ? 0 : k;
    }
  }
};
