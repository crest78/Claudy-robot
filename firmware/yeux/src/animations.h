// =====================================================================
//  animations.h — les animations des yeux de Claudy
//
//  Une animation modifie l'image "normale" de l'œil (humeur, regard,
//  paupières) pendant quelques secondes, et peut ajouter des particules
//  (larmes, Zzz, neige, cœurs, bulles...). Elle se mélange en douceur au
//  début et à la fin. Aucune dépendance Arduino : le même code sert à
//  fabriquer les aperçus sur PC.
//
//  Pour en ajouter une : un nom dans ClaudyAnimation (commun/claudy_messages.h),
//  une ligne dans ANIMS[] ci-dessous, et un "case" dans Animateur::appliquer().
// =====================================================================
#pragma once
#include "dessin_oeil.h"
#include "voyages.h"

struct InfoAnim { const char* nom; uint32_t dureeMs; };

static const InfoAnim ANIMS[ANIM_NB] = {
  { "aucune",        0 },
  { "clin d'oeil",   1300 },
  { "louche",        2600 },
  { "roule les yeux",1900 },
  { "pompette",      9000 },
  { "tournis",       3200 },
  { "amoureux",      5500 },
  { "ebloui",        4500 },
  { "larmes",        7000 },
  { "colere",        5500 },
  { "dodo",          9000 },
  { "regard qui suit",4500 },
  { "sursaut",       3500 },
  { "neige",         12000 },
  { "noel",          12000 },
  { "hoquet",        2800 },
  { "arc-en-ciel",   6000 },
  { "feu d'artifice",7000 },
  { "reflechit",     7000 },
  { "ecoute",        7000 },
  { "halloween",     6000 },
  { "boude",         4500 },
  { "baille",        4200 },
  { "rire",          2600 },
  { "eternue",       2600 },
  { "glitch",        1600 },
  { "balle",         7000 },
  { "luciole",       9000 },
  { "comete",        5500 },
  { "bisou volant",  6000 },
  { "question",      3500 },
  { "exclamation",   2500 },
  { "heure",         5000 },
  { "musique",       6000 },
};

class Animateur {
public:
  static const int NB_FIXES = 20;           // particules placées à la main (points qui tournent)
  static const int NB_PARTICULES = 64;
  Particule parts[NB_PARTICULES];

  Animateur() { memset(parts, 0, sizeof(parts)); }

  int heure = -1, minute = -1;               // ANIM_HEURE (mis à jour par main.cpp)

  uint8_t courante() const { return anim; }
  bool active() const { return anim != ANIM_AUCUNE; }

  // dureeMs = 0 : durée normale ; 0xFFFFFFFF : en boucle jusqu'à arreter()
  void lancer(uint8_t a, uint32_t maintenant, uint32_t dureeMs = 0) {
    if (a >= ANIM_NB) return;
    if (a == ANIM_AUCUNE) { arreter(maintenant); return; }
    anim = a;
    debut = maintenant;
    duree = dureeMs ? dureeMs : ANIMS[a].dureeMs;
    prochainSpawn = 0;
    etape = 0;
    for (int i = 0; i < NB_FIXES; i++) parts[i].actif = false;
  }

  void arreter(uint32_t maintenant) {
    if (anim == ANIM_AUCUNE) return;
    uint32_t ta = maintenant - debut;
    if (duree > ta + 350) duree = ta + 350;   // sortie en douceur
  }

  // Les clignements spontanés gêneraient ces animations
  bool bloqueClignements() const {
    return anim == ANIM_DODO || anim == ANIM_BAILLE || anim == ANIM_CLIN_OEIL ||
           anim == ANIM_ETERNUE || anim == ANIM_HOQUET || estVoyage(anim) ||
           anim == ANIM_QUESTION || anim == ANIM_EXCLAMATION || anim == ANIM_HEURE;
  }

  uint32_t dureeCourante() const { return duree; }

  // Modifie l'image de base. dt en secondes.
  void appliquer(uint32_t t, float dt, ImageOeil& im, int cote) {
    majParticules(dt);
    im.particules = parts;
    im.nbParticules = NB_PARTICULES;
    if (anim == ANIM_AUCUNE) return;

    const float C = ECRAN_TAILLE / 2.0f;
    float ta = (float)(t - debut);
    float D = (float)duree;
    if (ta >= D) { finir(); return; }
    float u = ta / D;
    float e = lisse(ta / 250.0f) * lisse((D - ta) / 300.0f);   // enveloppe d'entrée/sortie
    float nez = cote == 0 ? -1.0f : 1.0f;    // sens du nez à l'écran
    float oreille = -nez;
    FormeOeil cible = im.forme;
    bool formeChange = false;
    float gx = im.regardX, gy = im.regardY;  // regard voulu par l'animation
    bool regardChange = false;
    uint8_t mode = IRIS_ROND;
    float fermeture = 0;

    switch (anim) {
      case ANIM_CLIN_OEIL:
        cible = formePour(EXPR_CONTENT, cote); formeChange = true;
        if (cote == 1) fermeture = bosse(ta, 250, 1000);
        else cible.haut += 25;
        gx = 0; gy = 0; regardChange = true;
        break;

      case ANIM_LOUCHE:
        gx = nez * 62 + sinf(ta * 0.006f) * 4; gy = 10; regardChange = true;
        cible.rayonPupille -= 14; formeChange = true;
        break;

      case ANIM_ROULE_YEUX: {
        float a = 3.14159f + 3.14159f * lisse((u - 0.08f) / 0.7f);
        gx = cosf(a) * 70; gy = sinf(a) * 55; regardChange = true;
        if (u > 0.75f) { cible.haut += 60 * lisse((u - 0.75f) / 0.15f); gy = 5; formeChange = true; }
        break;
      }

      case ANIM_POMPETTE: {
        mode = IRIS_SPIRALE;
        cible.r = 255; cible.v = 150; cible.b = 190; formeChange = true;
        cible.haut = cote ? -95 : -70; cible.pente = 10 * nez; cible.bas = 160;
        im.couleur2[0] = 120; im.couleur2[1] = 40; im.couleur2[2] = 90;
        im.phase = ta * 0.0006f;
        gx = sinf(ta * 0.0013f) * 45; gy = sinf(ta * 0.0026f) * 20 + 10; regardChange = true;
        static const float HICS[] = { 1200, 3300, 5200, 7300 };
        for (float h : HICS) if (ta > h && ta < h + 400) gy -= 35 * expf(-(ta - h) / 110.0f);
        if (ta > prochainSpawn) {
          prochainSpawn = ta + 220;
          lacher(P_ROND, hasard(120, 346), 430, hasard(-10, 10), hasard(-110, -60),
                 hasard(4, 11), 3000, 255, 200, 60);
        }
        break;
      }

      case ANIM_TOURNIS:
        mode = IRIS_SPIRALE;
        cible.r = 170; cible.v = 120; cible.b = 255; formeChange = true;
        im.couleur2[0] = 40; im.couleur2[1] = 20; im.couleur2[2] = 90;
        im.phase = ta * 0.0035f;
        gx = cosf(ta * 0.012f) * 22; gy = sinf(ta * 0.012f) * 22; regardChange = true;
        break;

      case ANIM_AMOUREUX: {
        mode = IRIS_COEUR;
        cible.r = 255; cible.v = 60; cible.b = 120; cible.haut = -220; cible.bas = 220;
        cible.courbe = 40; cible.pente = 0; cible.courbeBas = 40; cible.rayonIris = 160;
        formeChange = true;
        float s = sinf(ta * 0.0105f); if (s < 0) s = 0;
        im.echelle = lisse(ta / 350.0f) * (1 + 0.09f * s * s * s * s * s * s);
        gx = 0; gy = 0; regardChange = true;
        if (ta > prochainSpawn) {
          prochainSpawn = ta + 350;
          lacher(P_COEUR, hasard(90, 376), 440, hasard(-15, 15), -70, hasard(12, 20), 2600, 255, 90, 150);
        }
        break;
      }

      case ANIM_EBLOUI:
        mode = IRIS_ETOILE;
        cible.r = 255; cible.v = 210; cible.b = 60; cible.haut = -220; cible.bas = 220;
        cible.courbe = 40; cible.courbeBas = 40; cible.pente = 0; cible.rayonIris = 160; formeChange = true;
        im.rotation = ta * 0.0012f;
        im.echelle = lisse(ta / 350.0f) * (1 + 0.05f * sinf(ta * 0.01f));
        gx = 0; gy = 0; regardChange = true;
        if (ta > prochainSpawn) {
          prochainSpawn = ta + 180;
          float a = hasard(0, 6.283f), r = hasard(170, 215);
          lacher(P_ETINCELLE, C + cosf(a) * r, C + sinf(a) * r, 0, 0, hasard(9, 18), 700, 255, 245, 200);
        }
        break;

      case ANIM_LARMES:
        cible = formePour(EXPR_TRISTE, cote); formeChange = true;
        gy = 15; gx = 0; regardChange = true;
        if (ta > prochainSpawn && ta < D - 1500) {
          prochainSpawn = ta + 900;
          lacher(P_GOUTTE, C + oreille * hasard(80, 105), C + 150, 0, 40, 11, 2200, 120, 190, 255);
        }
        break;

      case ANIM_COLERE:
        cible = formePour(EXPR_FACHE, cote); formeChange = true;
        gx = hasard(-4, 4) * e; gy = hasard(-4, 4) * e; regardChange = true;
        if (ta > prochainSpawn && ta < D - 800) {
          prochainSpawn = ta + 120;
          float cote_ = hasard(0, 1) < 0.5f ? -1.0f : 1.0f;
          lacher(P_ROND, C + cote_ * hasard(60, 140), hasard(60, 90), cote_ * hasard(5, 25), -50,
                 hasard(8, 14), 1500, 150, 150, 150);
        }
        break;

      case ANIM_DODO:
        cible = formePour(EXPR_ENDORMI, cote); formeChange = true;
        fermeture = lisse(ta / 1500.0f) * lisse((D - ta) / 700.0f);
        gy = 20; gx = 0; regardChange = true;
        if (ta > 1500 && ta > prochainSpawn && ta < D - 1200) {
          prochainSpawn = ta + 1100;
          lacher(P_Z, C + 40, C - 30, 35, -45, 12, 2800, 180, 200, 255);
        }
        break;

      case ANIM_REGARD_SUIT:
        if (u < 0.85f) { gx = -70 + 140 * lisse(u / 0.85f); gy = -10 - sinf(u / 0.85f * 3.14159f) * 10; }
        else { gx = 0; gy = 0; }
        regardChange = true;
        cible.haut += 15; formeChange = true;
        break;

      case ANIM_SURSAUT:
        cible = formePour(ta < 800 ? EXPR_SURPRIS : EXPR_CONTENT, cote); formeChange = true;
        if (ta < 500) { gy = im.regardY - 20 * expf(-ta / 150.0f); regardChange = true; }
        break;

      case ANIM_NEIGE:
        cible.r = 170; cible.v = 225; cible.b = 255; formeChange = true;
        gy = -25; regardChange = true;
        neige(ta, D, 90);
        break;

      case ANIM_NOEL: {
        mode = IRIS_FLOCON;
        cible.r = 255; cible.v = 200; cible.b = 60; formeChange = true;
        bool rouge = ((int)(ta / 2000)) % 2 == 0;
        im.couleur2[0] = rouge ? 220 : 30; im.couleur2[1] = rouge ? 30 : 170; im.couleur2[2] = rouge ? 40 : 70;
        im.rotation = ta * 0.0004f;
        neige(ta, D, 160);
        if (hasard(0, 1) < 0.06f) {
          float a = hasard(0, 6.283f), r = hasard(175, 215);
          lacher(P_ETINCELLE, C + cosf(a) * r, C + sinf(a) * r, 0, 0, hasard(8, 14), 600, 255, 210, 60);
        }
        break;
      }

      case ANIM_HOQUET: {
        cible = formePour(EXPR_CONTENT, cote); formeChange = true;
        static const float HICS[] = { 300, 1150, 2000 };
        float saut = 0;
        for (float h : HICS) if (ta > h && ta < h + 500) {
          saut += expf(-(ta - h) / 120.0f);
          fermeture = 0.4f * bosse(ta, h, h + 300);
        }
        gy = im.regardY - 32 * saut; regardChange = true;
        break;
      }

      case ANIM_ARC_EN_CIEL:
        im.arcEnCiel = true;
        im.phase = ta * 0.0005f;
        cible.haut = -200; cible.bas = 200; formeChange = true;
        im.respiration += sinf(ta * 0.006f) * 5;
        break;

      case ANIM_FEU_ARTIFICE:
        gy = -45; gx = sinf(ta * 0.002f) * 20; regardChange = true;
        cible.rayonPupille += 15; cible.haut = -210; formeChange = true;
        if (ta > prochainSpawn && ta < D - 1200) {
          prochainSpawn = ta + 750;
          float bx = hasard(140, 326), by = hasard(80, 190);
          float r, v, b; teinte(hasard(0, 1), r, v, b);
          for (int i = 0; i < 16; i++) {
            float a = i * 0.3927f + hasard(-0.1f, 0.1f), sp = hasard(120, 170);
            lacher(P_ROND, bx, by, cosf(a) * sp, sinf(a) * sp, 7, 1100,
                   90 + r * 165, 90 + v * 165, 90 + b * 165);
          }
        }
        break;

      case ANIM_REFLECHIT:
        gx = 45; gy = -40; regardChange = true;
        cible.haut += 15; formeChange = true;
        for (int i = 0; i < 8; i++) {
          Particule& p = parts[i];
          float a = ta * 0.004f + i * 0.785f;
          p.actif = true; p.type = P_ROND; p.x = C + cosf(a) * 205; p.y = C + sinf(a) * 205;
          p.taille = 6 + i * 0.6f; p.vie = p.vieMax = 1e9f; p.vx = p.vy = 0;
          p.r = (uint8_t)im.forme.r; p.v = (uint8_t)im.forme.v; p.b = (uint8_t)im.forme.b;
          p.eclat = e * (i + 1) / 8.0f;
        }
        break;

      case ANIM_ECOUTE:
        gx = 0; gy = 0; regardChange = true;
        im.respiration += sinf(ta * 0.012f) * 6;
        if (ta > prochainSpawn && ta < D - 1000) {
          prochainSpawn = ta + 700;
          lacher(P_ANNEAU, C + im.regardX, C + im.regardY, 0, 0, im.forme.rayonIris + 8, 1300,
                 (uint8_t)im.forme.r, (uint8_t)im.forme.v, (uint8_t)im.forme.b);
        }
        break;

      case ANIM_HALLOWEEN:
        mode = IRIS_FENTE;
        cible.r = 255; cible.v = 120; cible.b = 0; cible.haut = -110; cible.pente = 20;
        cible.rayonPupille = 60; formeChange = true;
        if (ta > prochainSpawn) {
          prochainSpawn = ta + 700;
          cibleX = hasard(-60, 60); cibleY = hasard(-30, 30);
          lacher(P_ROND, hasard(60, 406), hasard(300, 420), hasard(-10, 10), -20, hasard(5, 9), 2500, 150, 60, 255);
        }
        gx = cibleX; gy = cibleY; regardChange = true;
        break;

      case ANIM_BOUDE:
        gx = -55; gy = 40; regardChange = true;
        cible.haut = -70; cible.pente = -10; cible.courbe = 20;
        cible.r *= 0.7f; cible.v *= 0.7f; cible.b *= 0.7f; formeChange = true;
        break;

      case ANIM_BAILLE:
        if (ta < 2600) {
          fermeture = 0.88f * lisse(ta / 1600.0f);
          gx = hasard(-2, 2); gy = 10 + hasard(-2, 2); regardChange = true;
        } else {
          cible = formePour(EXPR_SURPRIS, cote); formeChange = true;
          fermeture = 0.88f * (1 - lisse((ta - 2600) / 300.0f));
        }
        break;

      case ANIM_RIRE:
        cible = formePour(EXPR_CONTENT, cote); formeChange = true;
        gy = -fabsf(sinf(ta * 0.016f)) * 20; gx = hasard(-2, 2); regardChange = true;
        break;

      case ANIM_ETERNUE:
        if (ta < 1500) {
          float k = ta / 1500.0f;
          cible = formePour(EXPR_SURPRIS, cote); formeChange = true;
          cible.rayonPupille -= 12 * k;
          gy = -20 * k; gx = 0; regardChange = true;
        } else if (ta < 1750) {
          fermeture = 1; gy = 30; gx = 0; regardChange = true;
          if (etape == 0) {
            etape = 1;
            for (int i = 0; i < 10; i++)
              lacher(P_ROND, C + hasard(-60, 60), C + 120, hasard(-120, 120), hasard(40, 140),
                     hasard(3, 6), 700, 170, 220, 255);
          }
        } else {
          fermeture = 1 - lisse((ta - 1750) / 250.0f);
          gx = hasard(-3, 3); gy = 0; regardChange = true;
        }
        break;

      // ---------------- voyages d'un écran à l'autre ----------------
      case ANIM_BALLE:
      case ANIM_LUCIOLE:
      case ANIM_COMETE:
      case ANIM_BISOU_VOLANT: {
        dessinerVoyage(ta, cote);
        float vx, vy;
        if (regardVoyage(anim, ta, vx, vy)) { regarderMm(vx, vy, cote, gx, gy); regardChange = true; }
        float ex = cote == 0 ? VOY_OEIL_X : -VOY_OEIL_X;
        if (anim == ANIM_BALLE) {
          if (cote == 1 && ta < 1000) { cible = formePour(EXPR_SURPRIS, cote); formeChange = true; }   // elle sort de cet œil !
          float rebond = cote == 0 ? 1900 : -1;
          if (rebond > 0) fermeture = 0.7f * bosse(ta, rebond - 120, rebond + 160);
          if (ta > BALLE_AVALEE - 300 && ta < BALLE_AVALEE + 900) { cible = formePour(EXPR_SURPRIS, cote); formeChange = true; }
          if (ta > BALLE_AVALEE + 900) { cible = formePour(EXPR_CONTENT, cote); formeChange = true; }
        } else if (anim == ANIM_LUCIOLE) {
          cible = formePour(ta < LUCIOLE_GOBEE ? EXPR_CURIEUX : (ta < LUCIOLE_GOBEE + 900 ? EXPR_SURPRIS : EXPR_CONTENT), cote);
          formeChange = true;
          float lx, ly; posLuciole(ta, lx, ly);
          float d = hypotf(lx - ex, ly);
          if (d < 14 && ta < LUCIOLE_GOBEE) cible.rayonPupille -= 18 * (1 - d / 14);   // ébloui de près
        } else if (anim == ANIM_COMETE) {
          float passe = cote == 0 ? 1100 : 2200;
          fermeture = 0.5f * bosse(ta, passe + 40, passe + 260);
          cible = formePour(EXPR_SURPRIS, cote); formeChange = true;
          fermeture = fmaxf(fermeture, bosse(ta, COMETE_BOUCHE + 80, COMETE_BOUCHE + 320));
          if (ta > COMETE_BOUCHE + 200) {                     // waouh : des étoiles plein les yeux
            mode = IRIS_ETOILE;
            cible.r = 255; cible.v = 215; cible.b = 90; cible.rayonIris = 160;
            im.rotation = ta * 0.0015f;
            im.echelle = lisse((ta - COMETE_BOUCHE - 200) / 300.0f);
            gx = 0; gy = 0;
            if (ta > prochainSpawn) {
              prochainSpawn = ta + 160;
              float a = hasard(0, 6.283f), r = hasard(170, 215);
              lacher(P_ETINCELLE, C + cosf(a) * r, C + sinf(a) * r, 0, 0, hasard(8, 16), 700, 255, 245, 200);
            }
          }
        } else {                                              // bisou volant
          fermeture = bosse(ta, BISOU_ARRIVEE - 120, BISOU_ARRIVEE + 120);
          if (ta > BISOU_ARRIVEE) {
            mode = IRIS_COEUR;
            cible.r = 255; cible.v = 60; cible.b = 120; cible.haut = -220; cible.bas = 220;
            cible.courbe = 40; cible.pente = 0; cible.courbeBas = 40; cible.rayonIris = 160; formeChange = true;
            float s2 = sinf((ta - BISOU_ARRIVEE) * 0.0105f); if (s2 < 0) s2 = 0;
            im.echelle = lisse((ta - BISOU_ARRIVEE) / 250.0f) * (1 + 0.1f * s2 * s2 * s2 * s2);
            gx = 0; gy = 0; regardChange = true;
            if (ta > prochainSpawn && ta < D - 900) {
              prochainSpawn = ta + 420;
              lacher(P_COEUR, hasard(90, 376), 440, hasard(-15, 15), -70, hasard(10, 16), 2400, 255, 90, 150);
            }
          } else { cible = formePour(EXPR_CONTENT, cote); formeChange = true; }
        }
        break;
      }

      // ---------------- icônes ----------------
      case ANIM_QUESTION:
        mode = IRIS_ICONE; im.icone[0] = '?';
        cible.r = 255; cible.v = 190; cible.b = 40; cible.rayonIris = 160; formeChange = true;
        im.rotation = sinf(ta * 0.004f) * 0.22f;
        im.echelle = 0.95f + 0.05f * sinf(ta * 0.006f);
        gx = 0; gy = 0; regardChange = true;
        break;

      case ANIM_EXCLAMATION: {
        mode = IRIS_ICONE; im.icone[0] = '!';
        cible.r = 255; cible.v = 70; cible.b = 50; cible.rayonIris = 160; formeChange = true;
        float pop = ta < 400 ? lisse(ta / 250.0f) * (1 + 0.25f * sinf(ta / 400.0f * 3.14159f)) : 1;
        im.echelle = pop * (1 + 0.04f * sinf(ta * 0.03f));
        gx = hasard(-2, 2); gy = hasard(-2, 2); regardChange = true;
        break;
      }

      case ANIM_HEURE: {
        mode = IRIS_ICONE;
        int v = cote == 1 ? heure : minute;            // de face : les heures à gauche, les minutes à droite
        if (v < 0) { im.icone[0] = '-'; im.icone[1] = '-'; }
        else { im.icone[0] = (char)('0' + (v / 10) % 10); im.icone[1] = (char)('0' + v % 10); }
        cible.r = 90; cible.v = 220; cible.b = 255; cible.rayonIris = 160; formeChange = true;
        im.echelle = lisse(ta / 300.0f);
        gx = 0; gy = 0; regardChange = true;
        break;
      }

      case ANIM_MUSIQUE:
        cible = formePour(EXPR_CONTENT, cote); formeChange = true;
        gx = sinf(ta * 0.0045f) * 30; gy = -10 + fabsf(sinf(ta * 0.009f)) * -12; regardChange = true;
        if (ta > prochainSpawn && ta < D - 1200) {
          prochainSpawn = ta + 520;
          float r, v, b; teinte(hasard(0, 1), r, v, b);
          lacher(P_NOTE, hasard(110, 356), 430, hasard(-20, 20), hasard(-95, -70), hasard(16, 24), 3200,
                 90 + r * 165, 90 + v * 165, 90 + b * 165);
        }
        break;

      case ANIM_GLITCH:
        if (ta > prochainSpawn) {
          prochainSpawn = ta + 80;
          glitchNiveau = hasard(0, 1) < 0.7f ? hasard(0.4f, 1.0f) : 0;
          glitchGraine = (uint32_t)(hasard(0, 1) * 4e9f);
          glitchCouleur = hasard(0, 1) < 0.3f;
        }
        im.glitch = glitchNiveau * e; im.graine = glitchGraine;
        if (glitchCouleur) { cible.r = 60; cible.v = 255; cible.b = 120; formeChange = true; }
        break;

      default: break;
    }

    // Mélange avec l'état normal selon l'enveloppe
    if (formeChange) melangerForme(im.forme, cible, e);
    if (regardChange) {
      im.regardX += (gx - im.regardX) * e;
      im.regardY += (gy - im.regardY) * e;
    }
    if (fermeture > im.fermeture) im.fermeture = fermeture;

    // Changement de forme d'iris caché par un clignement (début et fin)
    if (mode != IRIS_ROND) {
      float b = fmaxf(bosse(ta, 0, 240), bosse(ta, D - 240, D));
      if (b > im.fermeture) im.fermeture = b;
      if (ta > 120 && ta < D - 120) im.modeIris = mode;
    }
  }

private:
  uint8_t anim = ANIM_AUCUNE;
  uint32_t debut = 0, duree = 0;
  float prochainSpawn = 0;
  int etape = 0;
  float cibleX = 0, cibleY = 0;
  float glitchNiveau = 0; uint32_t glitchGraine = 1; bool glitchCouleur = false;
  uint32_t alea = 0x12345678;

  // Regarder un point du visage (mm, repère de voyages.h) depuis cet œil
  static void regarderMm(float x, float y, int cote, float& gx, float& gy) {
    float ex = cote == 0 ? VOY_OEIL_X : -VOY_OEIL_X;
    float dx = x - ex, dy = y, n = sqrtf(dx * dx + dy * dy + 12 * 12);
    gx = 75 * dx / n; gy = 60 * dy / n;
  }

  // Les objets du voyage qui tombent sur cet œil deviennent des particules fixes
  void dessinerVoyage(float ta, int cote) {
    ObjetVoyage o[NB_FIXES];
    int n = objetsVoyage(anim, ta, o, NB_FIXES);
    float ex = cote == 0 ? VOY_OEIL_X : -VOY_OEIL_X;
    const float C = ECRAN_TAILLE / 2.0f;
    for (int i = 0; i < NB_FIXES; i++) {
      Particule& p = parts[i];
      if (i >= n) { p.actif = false; continue; }
      p.actif = true;
      p.type = o[i].forme == FV_COEUR ? P_COEUR : (o[i].forme == FV_ETINCELLE ? P_ETINCELLE : P_ROND);
      p.x = C + (o[i].x - ex) * VOY_PX_MM_OEIL;
      p.y = C + o[i].y * VOY_PX_MM_OEIL;
      p.taille = o[i].taille * VOY_PX_MM_OEIL;
      p.vx = p.vy = 0; p.vie = p.vieMax = 1e9f;
      p.r = (uint8_t)o[i].r; p.v = (uint8_t)o[i].v; p.b = (uint8_t)o[i].b;
      p.eclat = o[i].eclat;
      if (p.x < -p.taille * 2 || p.x > ECRAN_TAILLE + p.taille * 2 || p.y < -p.taille * 2 || p.y > ECRAN_TAILLE + p.taille * 2)
        p.actif = false;
    }
  }

  void finir() {
    anim = ANIM_AUCUNE;
    for (int i = 0; i < NB_FIXES; i++) parts[i].actif = false;
  }

  float hasard(float a, float b) {
    alea ^= alea << 13; alea ^= alea >> 17; alea ^= alea << 5;
    return a + (b - a) * ((alea & 0xFFFFFF) / 16777216.0f);
  }

  static float lisse(float x) {               // 0..1 avec départ et arrivée en douceur
    if (x <= 0) return 0;
    if (x >= 1) return 1;
    return x * x * (3 - 2 * x);
  }

  // 0 avant a, monte à 1 au milieu, redescend à 0 en b
  static float bosse(float t, float a, float b) {
    if (t <= a || t >= b) return 0;
    float x = (t - a) / (b - a);
    return lisse(x < 0.5f ? x * 2.5f : (1 - x) * 2.5f);
  }

  static void melangerForme(FormeOeil& a, const FormeOeil& c, float k) {
    float* pa = &a.haut; const float* pc = &c.haut;
    for (int i = 0; i < (int)(sizeof(FormeOeil) / sizeof(float)); i++) pa[i] += (pc[i] - pa[i]) * k;
  }

  void lacher(uint8_t type, float x, float y, float vx, float vy, float taille, float vie,
              float r, float v, float b) {
    for (int i = NB_FIXES; i < NB_PARTICULES; i++) {
      Particule& p = parts[i];
      if (p.actif) continue;
      p.actif = true; p.type = type; p.x = x; p.y = y; p.vx = vx; p.vy = vy;
      p.taille = taille; p.vie = p.vieMax = vie;
      p.r = (uint8_t)r; p.v = (uint8_t)v; p.b = (uint8_t)b; p.eclat = 0;
      return;
    }
  }

  void neige(float ta, float D, float intervalle) {
    if (ta > prochainSpawn && ta < D - 2500) {
      prochainSpawn = ta + intervalle;
      lacher(P_ROND, hasard(0, ECRAN_TAILLE), -8, hasard(-12, 12), hasard(40, 90), hasard(3, 8), 9000, 240, 245, 255);
    }
  }

  void majParticules(float dt) {
    for (int i = NB_FIXES; i < NB_PARTICULES; i++) {
      Particule& p = parts[i];
      if (!p.actif) continue;
      p.vie -= dt * 1000;
      if (p.vie <= 0 || p.y > ECRAN_TAILLE + 40 || p.y < -60) { p.actif = false; continue; }
      switch (p.type) {
        case P_GOUTTE: p.vy += 260 * dt; break;                            // gravité
        case P_Z:      p.taille += dt * 6; break;                          // grossit en montant
        case P_ANNEAU: p.taille += dt * 90; break;                         // onde qui s'élargit
        case P_COEUR:  p.vx = sinf(p.vie * 0.004f) * 25; break;            // monte en zigzag
        case P_NOTE:   p.vx = sinf(p.vie * 0.006f) * 35; break;            // danse en montant
        case P_ROND:
          if (p.vieMax == 1100) { p.vy += 60 * dt; p.vx *= 1 - dt * 1.5f; p.vy *= 1 - dt * 1.5f; } // feu d'artifice
          else if (p.vieMax == 1500) p.taille += dt * 14;                  // fumée qui gonfle
          else if (p.vieMax >= 3000) p.vx = sinf(p.vie * 0.002f + p.taille) * 15; // neige, bulles
          break;
      }
      p.x += p.vx * dt; p.y += p.vy * dt;
      float age = p.vieMax - p.vie;
      float k = fminf(1, fminf(p.vie / 400.0f, age / 150.0f));
      p.eclat = k < 0 ? 0 : k;
    }
  }
};
