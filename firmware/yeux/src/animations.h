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
#include "scenes_yeux.h"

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
  { "chargement",    6500 },
  { "hypnose",       8000 },
  { "radar",         7000 },
  { "lave",          8000 },
  { "kaleidoscope",  8000 },
  { "galaxie",       9000 },
  { "cible",         4500 },
  { "damier",        7000 },
  { "fugue",         7000 },
  { "rebond",        10000 },
  { "jackpot",       6500 },
  { "decompte",      4500 },
  { "etoiles filantes", 8000 },
  { "pluie",         9000 },
  { "morse",         6500 },
  { "zoom",          5000 },
  { "eclipse",       8000 },
  { "trou noir",     7000 },
  { "yin yang",      7000 },
  { "aquarium",      9000 },
  { "fantome",       7800 },
  { "papillon",      8300 },
  { "train",         8600 },
  { "fusee",         7300 },
  { "soucoupe",      8400 },
  { "poissons",      8300 },
  { "serpent",       7800 },
  { "abeille",       8300 },
  { "canards",       9200 },
  { "traineau",      6800 },
  { "pizza",         6800 },
  { "araignee",      8400 },
  { "batterie",      7500 },
  { "flammes",       6000 },
  { "hyperespace",   7000 },
  { "vieille tele",  5500 },
  { "fleur",         7500 },
  { "dentier",       7600 },
  { "chewing-gum",   8000 },
  { "essuie-glace",  6200 },
  { "poussin",       9600 },
  { "boule a neige", 9500 },
  { "ping-pong",     9900 },
  { "des",           6800 },
  { "qui ?",         7200 },
  { "oracle",        7000 },
};

// Morse (ANIM_MORSE) : . = clignement court, - = long, espace = entre deux lettres
static const char* const MESSAGES_MORSE[4] = { ".... ..", "--- -.-", "... --- ...", ".-.. --- .-.." };  // HI OK SOS LOL

// Jackpot : un chiffre par œil, connu des deux yeux et de la bouche grâce à la même graine
static inline void tirageJackpot(uint32_t graine, int& g, int& d) {
  uint32_t h = graine * 2654435761u; h ^= h >> 15; h *= 0x2c1b3c6d; h ^= h >> 12;
  if ((h & 3) == 0) { g = d = 7; return; }               // 1 fois sur 4 : 7 7 !
  g = (h >> 4) % 10; d = (h >> 9) % 10;
  if (g == d) d = (d + 3) % 10;
}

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
  // graine : la même sur les deux yeux (et la bouche) pour que les variations soient identiques
  void lancer(uint8_t a, uint32_t maintenant, uint32_t dureeMs = 0, uint32_t graine = 0) {
    if (a >= ANIM_NB) return;
    if (a == ANIM_AUCUNE) { arreter(maintenant); return; }
    anim = a;
    debut = maintenant;
    duree = dureeMs ? dureeMs : ANIMS[a].dureeMs;
    prochainSpawn = 0;
    etape = 0;
    // Variations : couleurs, vitesses, sens... chaque fois un peu différentes
    graineAnim = graine;
    alea = (graine + 1) * 2654435761u ^ (a * 0x9E3779B9u);
    if (!alea) alea = 0x12345678;
    for (int i = 0; i < 6; i++) var[i] = hasard(0, 1);
    sens = var[2] < 0.5f ? -1.0f : 1.0f;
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
           anim == ANIM_QUESTION || anim == ANIM_EXCLAMATION || anim == ANIM_HEURE ||
           anim == ANIM_MORSE || anim == ANIM_FUGUE || anim == ANIM_JACKPOT || anim == ANIM_DECOMPTE ||
           anim == ANIM_CHARGEMENT || anim == ANIM_ZOOM || anim == ANIM_BATTERIE || anim == ANIM_VIEILLE_TELE ||
           anim == ANIM_CHEWING || anim == ANIM_ESSUIE || anim == ANIM_BOULE_NEIGE || estJeu(anim);
  }

  uint32_t dureeCourante() const { return duree; }

  // Modifie l'image de base. dt en secondes.
  void appliquer(uint32_t t, float dt, ImageOeil& im, int cote) {
    majParticules(dt);
    im.particules = parts;
    im.nbParticules = NB_PARTICULES;
    im.temps = (float)(t % 1000000);
    scene.vider();
    im.scene = &scene;
    // Bandeau et lunettes de soleil se relèvent quand il y a quelque chose à voir
    const bool garde = anim == ANIM_CLIN_OEIL && styleVisage(im.style).accessoire == ACC_AVIATEUR;     // il cligne derrière ses lunettes
    float leveCible = anim != ANIM_AUCUNE && !garde && montreQuelqueChose() && t - debut + 500 < duree ? 1 : 0;
    leve += (leveCible - leve) * (1 - expf(-dt * 9));
    im.accessoireLeve = leve;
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
        if (regardVoyage(anim, ta, vx, vy, graineAnim)) { regarderMm(vx, vy, cote, gx, gy); regardChange = true; }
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

      // ---------------- révision 9 : 20 animations « à moi » ----------------
      case ANIM_CHARGEMENT: {
        const float FIN = D * 0.78f;
        if (ta < FIN) {
          mode = IRIS_MOTIF; oeilMotif(cible, var[0], var[0] + 0.35f, im, M_PROGRES); formeChange = true;
          // une vraie barre de chargement : elle avance par à-coups et cale à 99 %
          float k = ta / FIN, p;
          float cale = 0.45f + var[1] * 0.2f;
          if (k < cale) p = 0.8f * lisse(k / cale) + 0.05f * sinT(k * 40);
          else if (k < 0.62f + var[1] * 0.2f) p = 0.8f + 0.19f * lisse((k - cale) / 0.12f);
          else if (k < 0.97f) p = 0.99f;
          else p = 1;
          im.param[0] = p < 0 ? 0 : p;
          im.phase = ta * 0.001f;
          gx = 0; gy = 0; regardChange = true;
          fermeture = bosse(ta, FIN - 160, FIN + 120);
        } else {
          cible = formePour(EXPR_SURPRIS, cote); formeChange = true;      // ding !
          fermeture = bosse(ta, FIN - 160, FIN + 120);
          if (etape == 0) { etape = 1;
            for (int i = 0; i < 14; i++) { float a = i * 0.4488f;
              lacher(P_ETINCELLE, C + cosf(a) * 190, C + sinf(a) * 190, cosf(a) * 60, sinf(a) * 60, hasard(8, 14), 800, 255, 250, 200); } }
        }
        break;
      }

      case ANIM_HYPNOSE:
        mode = IRIS_MOTIF; oeilMotif(cible, var[0], var[0] + 0.5f, im, M_HYPNOSE); formeChange = true;
        im.arcEnCiel = var[3] < 0.35f;
        im.param[0] = 3 + (int)(var[1] * 5);
        im.phase = ta * (0.0006f + var[4] * 0.0008f) * sens;
        gx = 0; gy = 0; regardChange = true;
        break;

      case ANIM_RADAR:
        mode = IRIS_MOTIF; oeilMotif(cible, var[3] < 0.6f ? 0.33f : var[0], 0, im, M_RADAR); formeChange = true;
        im.phase = ta * 0.0007f * sens;
        gx = 0; gy = 0; regardChange = true;
        if (ta > prochainSpawn && ta < D - 900) {           // bip !
          prochainSpawn = ta + hasard(500, 1100);
          float a = hasard(0, 6.283f), r = hasard(40, 140);
          lacher(P_ROND, C + cosf(a) * r, C + sinf(a) * r, 0, 0, hasard(6, 10), 1200,
                 cible.r * 0.5f + 128, cible.v * 0.5f + 128, cible.b * 0.5f + 128);
        }
        break;

      case ANIM_LAVE:
        mode = IRIS_MOTIF; oeilMotif(cible, var[0], var[0] + 0.25f + var[1] * 0.5f, im, M_LAVE); formeChange = true;
        im.arcEnCiel = var[3] < 0.3f;
        im.phase = ta * (0.0012f + var[4] * 0.001f);
        gx = sinf(ta * 0.0011f) * 8; gy = 0; regardChange = true;
        break;

      case ANIM_KALEIDO:
        mode = IRIS_MOTIF; oeilMotif(cible, var[0], var[0] + 0.4f, im, M_KALEIDO); formeChange = true;
        im.arcEnCiel = var[3] < 0.5f;
        im.param[0] = 5 + (int)(var[1] * 5);
        im.rotation = ta * 0.0004f * sens;
        im.phase = ta * 0.0015f;
        gx = 0; gy = 0; regardChange = true;
        break;

      case ANIM_GALAXIE:
        mode = IRIS_MOTIF; oeilMotif(cible, 0.55f + var[0] * 0.4f, 0, im, M_GALAXIE); formeChange = true;
        im.param[0] = 2 + (int)(var[1] * 3);
        im.phase = ta * 0.0005f * sens;
        gx = 0; gy = 0; regardChange = true;
        if (ta > prochainSpawn && ta < D - 600) {
          prochainSpawn = ta + 140;
          float a = hasard(0, 6.283f), r = hasard(30, 200);
          lacher(P_ETINCELLE, C + cosf(a) * r, C + sinf(a) * r, 0, 0, hasard(4, 9), 900, 255, 250, 230);
        }
        break;

      case ANIM_CIBLE: {
        const float IMPACT = 1700;
        mode = IRIS_MOTIF; im.motif = M_CIBLE;
        cible.r = 235; cible.v = 40; cible.b = 50; cible.haut = -215; cible.bas = 215;
        cible.courbe = 40; cible.courbeBas = 40; cible.pente = 0; cible.rayonIris = 165; formeChange = true;
        gx = 0; gy = 0;
        if (ta < IMPACT) {                                   // la fléchette arrive... (une par œil, du côté de l'oreille)
          float k = ta / IMPACT;
          Particule& p = parts[0];
          p.actif = true; p.type = P_ROND; p.taille = 9 + 6 * k; p.vie = p.vieMax = 1e9f; p.vx = p.vy = 0;
          p.x = C + oreille * 260 * (1 - k); p.y = C - 160 * (1 - k) * (1 - k); p.r = 255; p.v = 230; p.b = 90; p.eclat = 1;
        } else {
          parts[0].actif = true; parts[0].x = C; parts[0].y = C; parts[0].taille = 12; parts[0].eclat = 1;
          float choc = expf(-(ta - IMPACT) / 180.0f);
          gx = sinf(ta * 0.09f) * 14 * choc; gy = cosf(ta * 0.11f) * 10 * choc;   // ça vibre
          if (etape == 0) { etape = 1;
            for (int i = 0; i < 10; i++) { float a = hasard(0, 6.283f);
              lacher(P_ETINCELLE, C, C, cosf(a) * hasard(80, 160), sinf(a) * hasard(80, 160), hasard(6, 11), 700, 255, 240, 160); } }
        }
        regardChange = true;
        break;
      }

      case ANIM_DAMIER:
        mode = IRIS_MOTIF; oeilMotif(cible, var[0], var[0] + 0.5f, im, M_DAMIER); formeChange = true;
        im.param[0] = 2 + var[1] * 3;
        im.rotation = ta * 0.0007f * sens;
        im.echelle = 1 + 0.45f * sinf(ta * 0.0012f);
        im.phase = ta * 0.0004f;
        gx = 0; gy = 0; regardChange = true;
        break;

      case ANIM_FUGUE: {
        // regarde à droite, à gauche... file hors de l'écran ! puis revient de l'autre côté, penaud
        float dir = var[2] < 0.5f ? -1.0f : 1.0f;            // même côté pour les deux yeux
        cible.haut = -150; cible.bas = 150; formeChange = true;
        if (ta < 1500) { gx = (ta < 500 ? -50 : (ta < 1000 ? 50 : -50)) * dir; gy = 0; cible = formePour(EXPR_CURIEUX, cote); }
        else if (ta < 2100) { gx = dir * 520 * lisse((ta - 1500) / 600.0f); gy = -10; }
        else if (ta < 3800) { gx = dir * 600; gy = 0; }       // parti !
        else if (ta < 5000) { float k = lisse((ta - 3800) / 1200.0f); gx = -dir * 520 * (1 - k) + dir * 12 * sinf(k * 6.28f); gy = 0;
                              cible = formePour(EXPR_SURPRIS, cote); }
        else { gx = 0; gy = 20; cible = formePour(EXPR_CONTENT, cote); cible.haut += 30; }   // pardon...
        regardChange = true;
        break;
      }

      case ANIM_REBOND: {
        // un petit iris qui rebondit comme un vieil économiseur d'écran, et change de couleur à chaque rebond
        const float L = 130, VX = 0.11f + var[1] * 0.05f, VY = 0.08f + var[4] * 0.05f;
        float px = ta * VX + var[0] * 4 * L, py = ta * VY + var[3] * 4 * L;
        int nx = (int)floorf(px / (2 * L)), ny = (int)floorf(py / (2 * L));
        float fx = px - nx * 2 * L, fy = py - ny * 2 * L;
        gx = (fx < L ? fx : 2 * L - fx) * 2 - L; gy = (fy < L ? fy : 2 * L - fy) * 2 - L;
        int rebonds = (int)floorf(px / L) + (int)floorf(py / L);
        couleurVive(var[5] + rebonds * 0.27f, cible.r, cible.v, cible.b);
        cible.rayonIris = 72; cible.rayonPupille = 26; cible.haut = -220; cible.bas = 220;
        cible.courbe = 40; cible.courbeBas = 40; cible.pente = 0; formeChange = true;
        regardChange = true;
        break;
      }

      case ANIM_JACKPOT: {
        int fg, fd; tirageJackpot(graineAnim, fg, fd);
        int fin = cote == 0 ? fg : fd;
        float arret = cote == 0 ? 2600 : 3400;              // l'œil gauche s'arrête en premier
        mode = IRIS_ICONE; formeChange = true;
        cible.rayonIris = 160; cible.r = 255; cible.v = 200; cible.b = 60;
        if (ta < arret) {
          float vit = 0.012f * (1 - 0.7f * ta / arret);       // ralentit
          int ch = ((int)(ta * vit) + cote * 3) % 10;
          im.icone[0] = (char)('0' + ch);
          im.echelle = 1 + 0.08f * sinT(ta * 0.05f);
        } else {
          im.icone[0] = (char)('0' + fin);
          im.echelle = 1 + 0.2f * expf(-(ta - arret) / 150.0f);
          if (ta > 3500 && fg == 7 && fd == 7) {              // JACKPOT !
            cible.r = 255; cible.v = 230; cible.b = 80;
            if (ta > prochainSpawn) { prochainSpawn = ta + 90;
              float r, v, b; teinte(hasard(0, 1), r, v, b);
              lacher(P_ETINCELLE, hasard(40, 426), hasard(40, 426), 0, 0, hasard(8, 16), 700, 90 + r * 165, 90 + v * 165, 90 + b * 165); }
          } else if (ta > 3600) { cible.r = 120; cible.v = 140; cible.b = 200; }   // perdu...
        }
        gx = 0; gy = 0; regardChange = true;
        break;
      }

      case ANIM_DECOMPTE: {
        int n = (int)(ta / 950);
        if (n < 3) {
          mode = IRIS_ICONE; im.icone[0] = (char)('3' - n);
          float t0 = ta - n * 950;
          im.echelle = lisse(t0 / 160.0f) * (1 + 0.25f * expf(-t0 / 160.0f));
          couleurVive(var[0] + n * 0.12f, cible.r, cible.v, cible.b);
          cible.rayonIris = 160; formeChange = true;
          gx = 0; gy = 0; regardChange = true;
        } else {
          cible = formePour(EXPR_SURPRIS, cote); formeChange = true;
          fermeture = bosse(ta, 2850 - 140, 2850 + 140);
          if (etape == 0) { etape = 1;
            float r, v, b; teinte(var[1], r, v, b);
            for (int i = 0; i < 18; i++) { float a = i * 0.349f, sp = hasard(120, 190);
              lacher(P_ROND, C, C, cosf(a) * sp, sinf(a) * sp, 7, 1100, 90 + r * 165, 90 + v * 165, 90 + b * 165); } }
        }
        break;
      }

      case ANIM_FILANTES:
        cible = formePour(EXPR_CURIEUX, cote); cible.haut -= 30; formeChange = true;
        if (ta > prochainSpawn && ta < D - 1200) {
          prochainSpawn = ta + hasard(700, 1400);
          float sx = sens > 0 ? -20 : 486, y0 = hasard(30, 200);
          lacher(P_ETINCELLE, sx, y0, sens * hasard(320, 420), hasard(90, 160), hasard(9, 13), 1500, 255, 250, 210);
          cibleX = sens * 60; cibleY = -40 + (y0 - 115) * 0.3f;
        }
        cibleX *= 1 - dt * 0.5f;                                 // le regard suit l'étoile puis revient
        gx = cibleX; gy = cibleY; regardChange = true;
        break;

      case ANIM_PLUIE: {
        const float ARC = D * 0.6f;
        if (ta < ARC) {
          cible = formePour(EXPR_TRISTE, cote); formeChange = true;
          gx = sinf(ta * 0.002f) * 20; gy = -45; regardChange = true;
          if (ta > prochainSpawn) {
            prochainSpawn = ta + 70;
            lacher(P_GOUTTE, hasard(0, 466), -10, 0, hasard(200, 300), hasard(4, 7), 2500, 130, 190, 255);
          }
        } else {                                                 // le soleil revient : arc-en-ciel
          cible = formePour(EXPR_CONTENT, cote); formeChange = true;
          im.arcEnCiel = true; im.phase = ta * 0.0005f;
          gy = -20; gx = 0; regardChange = true;
        }
        break;
      }

      case ANIM_MORSE: {
        const char* m = MESSAGES_MORSE[(int)(var[0] * 4) & 3];
        const float POINT = 170;
        float tt = 500;                                          // petit temps avant de commencer
        bool sos = m[0] == '.' && m[1] == '.' && m[2] == '.' && m[3] == ' ';
        cible = formePour(sos ? EXPR_SURPRIS : EXPR_NEUTRE, cote); formeChange = true;
        for (const char* c = m; *c; c++) {
          float dur = *c == '-' ? POINT * 3 : POINT;
          if (*c == ' ') { tt += POINT * 2; continue; }
          if (ta >= tt && ta < tt + dur) fermeture = 1;
          tt += dur + POINT;
        }
        if (ta > tt + 300) { cible = formePour(EXPR_CONTENT, cote); formeChange = true; }   // compris ?
        gx = 0; gy = 0; regardChange = true;
        break;
      }

      case ANIM_ZOOM: {
        cible.rayonIris = 160 + 45 * bosse(ta, 0, D); formeChange = true;
        cible.haut = -215; cible.bas = 215; cible.courbe = 40; cible.courbeBas = 40;
        float k = ta / 1000.0f;                                  // mise au point qui oscille et s'amortit
        cible.rayonPupille = 40 + 35 * expf(-k * 0.9f) * sinf(k * 9) + 15 * (k > 3.2f ? 1 : 0);
        if (cible.rayonPupille < 12) cible.rayonPupille = 12;
        fermeture = bosse(ta, 3200, 3450);                       // clic !
        gx = 0; gy = 0; regardChange = true;
        break;
      }

      case ANIM_ECLIPSE: {
        mode = IRIS_MOTIF; im.motif = M_ECLIPSE; formeChange = true;
        cible.r = 255; cible.v = 170 + var[1] * 40; cible.b = 40; cible.haut = -215; cible.bas = 215;
        cible.courbe = 40; cible.courbeBas = 40; cible.pente = 0; cible.rayonIris = 165;
        float k = (u - 0.1f) / 0.8f; k = k < 0 ? 0 : (k > 1 ? 1 : k);
        im.param[0] = sens * (-2.0f + 4.0f * k);
        im.param[1] = (var[0] - 0.5f) * 0.3f;
        gx = 0; gy = 0; regardChange = true;
        if (fabsf(im.param[0]) < 0.25f && ta > prochainSpawn) {  // totalité : la couronne scintille
          prochainSpawn = ta + 60;
          float a = hasard(0, 6.283f), r = hasard(150, 175);
          lacher(P_ETINCELLE, C + cosf(a) * r, C + sinf(a) * r, 0, 0, hasard(6, 12), 500, 255, 245, 220);
        }
        break;
      }

      case ANIM_TROU_NOIR: {
        mode = IRIS_MOTIF; oeilMotif(cible, 0.05f + var[0] * 0.12f, 0.7f, im, M_TROU_NOIR); formeChange = true;
        im.param[0] = 0.18f + 0.22f * lisse(u * 1.4f);
        im.phase = ta * 0.0011f * sens;
        gx = 0; gy = 0; regardChange = true;
        if (ta > prochainSpawn && ta < D - 900) {               // tout est aspiré en spirale
          prochainSpawn = ta + 110;
          float a = hasard(0, 6.283f);
          lacher(P_ROND, C + cosf(a) * 225, C + sinf(a) * 225, -cosf(a) * 110 - sens * sinf(a) * 120,
                 -sinf(a) * 110 + sens * cosf(a) * 120, hasard(3, 6), 1700, 255, 220, 170);
        }
        break;
      }

      case ANIM_YIN_YANG:
        mode = IRIS_MOTIF; oeilMotif(cible, var[0], var[0] + 0.5f, im, M_YIN_YANG); formeChange = true;
        im.rotation = ta * 0.0009f * sens * (cote ? -1 : 1);      // les deux yeux tournent en miroir
        gx = 0; gy = 0; regardChange = true;
        break;

      case ANIM_AQUARIUM:
        mode = IRIS_MOTIF; oeilMotif(cible, 0.5f + var[0] * 0.1f, 0.42f + var[1] * 0.1f, im, M_VAGUES); formeChange = true;
        im.phase = ta * 0.001f;
        gx = 0; gy = 0; regardChange = true;
        if (ta > prochainSpawn && ta < D - 1500) {
          prochainSpawn = ta + hasard(250, 600);
          lacher(P_ANNEAU, hasard(120, 346), 400, hasard(-8, 8), hasard(-90, -60), hasard(6, 12), 3000, 200, 240, 255);
        }
        break;

      // ---------------- révision 10 : les visiteurs (voyages.h, personnages.h) ----------------
      case ANIM_FANTOME: case ANIM_PAPILLON: case ANIM_TRAIN: case ANIM_FUSEE: case ANIM_SOUCOUPE: case ANIM_POISSONS:
      case ANIM_SERPENT: case ANIM_ABEILLE: case ANIM_CANARDS: case ANIM_TRAINEAU: case ANIM_PIZZA: case ANIM_ARAIGNEE:
      case ANIM_DENTIER: case ANIM_POUSSIN: case ANIM_PINGPONG: {
        dessinerVoyage(ta, cote);
        float vx, vy;
        if (regardVoyage(anim, ta, vx, vy, graineAnim)) { regarderMm(vx, vy, cote, gx, gy); regardChange = true; }
        fermeture = visite(ta, D, cote, cible, im, gx, gy);
        formeChange = true;
        break;
      }

      case ANIM_BATTERIE: {
        const float BRANCHE = D * 0.42f, PLEINE = D * 0.8f;
        mode = IRIS_MOTIF; im.motif = M_BATTERIE; formeChange = true;
        cible.rayonIris = 165; cible.pente = 0; cible.courbe = 40; cible.courbeBas = 40; cible.bas = 215;
        float niveau, r, v, b;
        if (ta < BRANCHE) { niveau = 0.32f * (1 - ta / BRANCHE) + 0.04f; cible.haut = -215 + 150 * lisse(ta / BRANCHE); }   // il pique du nez
        else { niveau = 0.04f + 0.96f * lisse((ta - BRANCHE) / (PLEINE - BRANCHE)); cible.haut = -215; }
        teinte(0.33f * niveau, r, v, b);
        cible.r = 60 + r * 195; cible.v = 50 + v * 195; cible.b = 60 + b * 60;
        im.param[0] = niveau;
        im.param[1] = ta > BRANCHE && ta < PLEINE ? 1 : 0;                                     // l'éclair
        im.echelle = 1 + 0.12f * bosse(ta, PLEINE, PLEINE + 350);
        gx = 0; gy = ta < BRANCHE ? 20 * lisse(ta / BRANCHE) : 0; regardChange = true;
        if (ta < BRANCHE && (int)(ta / 350) % 2 && niveau < 0.2f) im.param[0] = 0;              // elle clignote
        fermeture = bosse(ta, BRANCHE - 120, BRANCHE + 160);
        if (ta > PLEINE && etape == 0) { etape = 1;
          for (int i = 0; i < 12; i++) { float a = i * 0.5236f;
            lacher(P_ETINCELLE, C + cosf(a) * 185, C + sinf(a) * 185, cosf(a) * 60, sinf(a) * 60, hasard(8, 14), 800, 180, 255, 170); } }
        break;
      }

      case ANIM_FLAMMES:
        mode = IRIS_MOTIF; oeilMotif(cible, 0, 0.13f, im, M_FLAMMES); formeChange = true;
        cible.r = 235; cible.v = 40; cible.b = 10; im.couleur2[0] = 255; im.couleur2[1] = 225; im.couleur2[2] = 70;
        if (var[3] < 0.2f) { cible.r = 30; cible.v = 60; cible.b = 235; im.couleur2[0] = 130; im.couleur2[1] = 235; im.couleur2[2] = 255; }   // feu bleu, rare
        cible.haut = -120; cible.pente = -28; cible.courbe = 20;                                  // regard décidé
        im.phase = ta * 0.001f;
        gx = 0; gy = 0; regardChange = true;
        if (ta > prochainSpawn && ta < D - 900) {
          prochainSpawn = ta + 130;
          lacher(P_ROND, hasard(130, 336), hasard(180, 300), hasard(-25, 25), hasard(-190, -120), hasard(3, 6), 1000,
                 im.couleur2[0], im.couleur2[1] * 0.8f, im.couleur2[2]);
        }
        break;

      case ANIM_HYPERESPACE:
        mode = IRIS_MOTIF; oeilMotif(cible, 0.52f + var[0] * 0.3f, 0, im, M_HYPERESPACE); formeChange = true;
        cible.r = 120 + cible.r * 0.5f; cible.v = 130 + cible.v * 0.45f; cible.b = 255;
        im.param[0] = lisse(ta / (D * 0.45f));                                                 // les étoiles s'allongent
        im.phase = ta * 0.0004f + 0.0016f * ta * ta / D;                                       // il accélère
        gx = hasard(-3, 3) * im.param[0]; gy = hasard(-3, 3) * im.param[0]; regardChange = true;
        break;

      case ANIM_VIEILLE_TELE:
        mode = IRIS_MOTIF; oeilMotif(cible, 0, 0, im, M_TELE); formeChange = true;
        cible.r = cible.v = 225; cible.b = 235;
        im.param[0] = (ta > D * 0.4f && ta < D * 0.85f) ? 1 : 0;                                // neige, puis la mire
        im.arcEnCiel = im.param[0] > 0;
        im.phase = floorf(ta / 45);
        gx = 0; gy = 0; regardChange = true;
        fermeture = 0.35f * bosse(ta, D * 0.4f - 120, D * 0.4f + 120);
        break;

      case ANIM_FLEUR:
        mode = IRIS_MOTIF; oeilMotif(cible, 0.78f + var[0] * 0.35f, 0.78f + var[0] * 0.35f + 0.08f, im, M_FLEUR); formeChange = true;
        im.param[0] = 5 + (int)(var[1] * 4);                                                    // nombre de pétales
        im.param[1] = 0.12f + 0.88f * lisse(ta / (D * 0.45f)) + 0.04f * sinf(ta * 0.004f);
        im.rotation = sens * (0.9f * lisse(ta / (D * 0.5f)) + 0.1f * sinf(ta * 0.0015f)) * (cote ? -1 : 1);
        gx = 0; gy = 0; regardChange = true;
        if (ta > D * 0.5f && ta > prochainSpawn && ta < D - 1200) {
          prochainSpawn = ta + 420;                                                              // du pollen
          lacher(P_ROND, hasard(110, 356), 380, hasard(-20, 20), hasard(-70, -40), hasard(3, 6), 3000, 255, 230, 120);
        }
        break;

      // ---------------- révision 11 : soirée en famille ----------------
      case ANIM_CHEWING:
        if (ta < CHEWING_POP) {                                  // il louche sur sa bulle, de plus en plus inquiet
          float k = rayonChewing(ta) / 48;
          cible = formePour(k > 0.6f ? EXPR_SURPRIS : EXPR_CURIEUX, cote); cible.rayonPupille -= 14 * k;
          gx = nez * (28 + 34 * k); gy = 48; regardChange = true;
          if (k > 0.75f) { gx += hasard(-3, 3); gy += hasard(-3, 3); }
        } else {
          float t2 = ta - CHEWING_POP;
          cible = formePour(t2 < 1500 ? EXPR_SURPRIS : EXPR_CONTENT, cote);
          fermeture = fmaxf(bosse(t2, -60, 420), 0.9f * (bosse(t2, 900, 1150) + bosse(t2, 1250, 1500)));   // il cligne : c'est collant
          gx = 0; gy = t2 < 1500 ? 20 : 0; regardChange = true;
        }
        formeChange = true;
        { EcranScene ecran = { cote == 0 ? VOY_OEIL_X : -VOY_OEIL_X, 0, VOY_PX_MM_OEIL, ECRAN_TAILLE, ECRAN_TAILLE };
          sceneChewing(scene, ta, D, ecran, graineAnim); }
        break;

      case ANIM_ESSUIE: {
        EtatEssuie s = etatEssuie(ta);
        cible = formePour(ta < ESSUIE_1 ? EXPR_ENDORMI : (ta < ESSUIE_3 ? EXPR_CURIEUX : EXPR_CONTENT), cote); formeChange = true;
        if (ta >= ESSUIE_1 && ta < ESSUIE_3) { cible.haut = -190; gx = 62 * sinf(s.angle); gy = -8; }   // il suit le balai des yeux
        else { gx = 0; gy = 0; }
        regardChange = true;
        im.buee = s.buee * lisse((D - ta) / 300); im.essuieX = s.x; im.essuieDX = s.pente; im.essuieCote = s.cote;
        sceneEssuie(scene, ta, s);
        if (ta > ESSUIE_BUEE && ta < ESSUIE_1 && ta > prochainSpawn) {        // des gouttes coulent dans la buée
          prochainSpawn = ta + 210;
          lacher(P_GOUTTE, hasard(110, 356), hasard(90, 250), 0, 10, hasard(6, 10), 1300, 214, 232, 246);
        }
        break;
      }

      case ANIM_BOULE_NEIGE: {
        float s = 0;                                                          // bien secouée, deux fois
        if (ta > 900 && ta < 2100) s = sinf((ta - 900) * 0.031f) * lisse((ta - 900) / 200) * lisse((2100 - ta) / 250);
        cible.rayonIris = 0; cible.haut = -230; cible.bas = 230; cible.r = 120; cible.v = 170; cible.b = 255; formeChange = true;
        sceneBouleNeige(scene, ta, D, cote, 34 * s, -10 * fabsf(s));
        bool vole = ta > 900 && ta < 6500;
        if (vole && ta > prochainSpawn) {
          prochainSpawn = ta + (ta < 2300 ? 22 : 130);
          float a = hasard(0, 6.283f), r = hasard(20, 150), v = ta < 2300 ? 190 : 20;
          lacher(P_ROND, C + cosf(a) * r, 200 + sinf(a) * r * 0.8f, hasard(-v, v), hasard(-v, v * 0.4f), hasard(2.5f, 6), 5000, 245, 250, 255);
        }
        break;
      }

      case ANIM_DES:
        cible.rayonIris = 0; cible.haut = -230; cible.bas = 230; formeChange = true;
        sceneDe(scene, ta, D, cote, graineAnim);
        if (ta > DES_FIN + 500 && etape == 0) { etape = 1;
          int g, d; tirageDes(graineAnim, g, d);
          if (g == d || g + d >= 11) for (int i = 0; i < 16; i++) { float a = i * 0.3927f;                 // double, ou presque le maximum !
            lacher(P_ETINCELLE, C + cosf(a) * 150, C + sinf(a) * 150, cosf(a) * 90, sinf(a) * 90, hasard(12, 22), 1300, 255, 226, 120); } }
        break;

      case ANIM_FLECHE:
        cible.rayonIris = 0; cible.haut = -230; cible.bas = 230; formeChange = true;
        sceneFleche(scene, ta, D, graineAnim);
        if (ta > FLECHE_FIN && etape == 0) { etape = 1; float a0 = angleFleche(graineAnim, ta);
          for (int i = 0; i < 14; i++) { float a = a0 + hasard(-0.6f, 0.6f);
            lacher(P_ETINCELLE, C + cosf(a) * 120, C + sinf(a) * 120, cosf(a) * 170, sinf(a) * 170, hasard(9, 18), 900, 255, 220, 120); } }
        break;

      case ANIM_ORACLE:
        if (ta < ORACLE_REPOND) {                                             // la boule de cristal tourbillonne
          mode = IRIS_MOTIF; oeilMotif(cible, 0.76f + var[0] * 0.1f, 0.5f + var[1] * 0.1f, im, M_LAVE); formeChange = true;
          im.phase = ta * 0.0016f;
          gx = sinf(ta * 0.0022f) * 12; gy = cosf(ta * 0.0027f) * 8; regardChange = true;
          if (ta > prochainSpawn) { prochainSpawn = ta + 150; float a = hasard(0, 6.283f), r = hasard(60, 205);
            lacher(P_ETINCELLE, C + cosf(a) * r, C + sinf(a) * r, 0, -25, hasard(7, 16), 800, 235, 215, 255); }
        } else {
          static const uint8_t H[4] = { EXPR_CONTENT, EXPR_FACHE, EXPR_ENDORMI, EXPR_SURPRIS };
          uint8_t h = reponseOracle(graineAnim).humeur;
          cible = formePour(H[h], cote); formeChange = true;
          float t2 = ta - ORACLE_REPOND;
          fermeture = bosse(t2, -130, 200);
          gx = 0; gy = 0; regardChange = true;
          if (h == ORACLE_CONTENT) gy = 26 * sinf(t2 * 0.012f) * lisse((1700 - t2) / 400);     // il dit oui de la tête
          if (h == ORACLE_NON) gx = 55 * sinf(t2 * 0.012f) * lisse((1700 - t2) / 400);         // ... ou non
          if (h == ORACLE_BOF) { gx = 45; gy = -30; }                                          // il regarde ailleurs
        }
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
  uint32_t graineAnim = 0;
  float var[6] = {0, 0, 0, 0, 0, 0};       // variations tirées au lancement (0..1)
  float sens = 1;                          // sens de rotation tiré au lancement

  CoucheVec scene;                         // formes de l'animation en cours (dés, bulle...)
  float leve = 0;                          // accessoires relevés

  // Ces animations ont besoin de tout l'œil
  bool montreQuelqueChose() const {
    return estVoyage(anim) || estJeu(anim) || (anim >= ANIM_CHARGEMENT && anim <= ANIM_AQUARIUM && anim != ANIM_FUGUE) ||
           (anim >= ANIM_BATTERIE && anim < ANIM_NB) || anim == ANIM_AMOUREUX || anim == ANIM_EBLOUI || anim == ANIM_POMPETTE ||
           anim == ANIM_TOURNIS || anim == ANIM_NOEL || anim == ANIM_HALLOWEEN || anim == ANIM_QUESTION || anim == ANIM_EXCLAMATION ||
           anim == ANIM_HEURE || anim == ANIM_ARC_EN_CIEL || anim == ANIM_CLIN_OEIL;
  }

  // Une couleur vive au hasard (teinte h en tours)
  static void couleurVive(float h, float& r, float& v, float& b) {
    teinte(h, r, v, b); r = 50 + r * 205; v = 50 + v * 205; b = 50 + b * 205;
  }
  // Iris en motif qui remplit l'œil grand ouvert
  static void oeilMotif(FormeOeil& c, float h, float h2, ImageOeil& im, uint8_t motif) {
    couleurVive(h, c.r, c.v, c.b);
    float r, v, b; couleurVive(h2, r, v, b);
    im.couleur2[0] = r; im.couleur2[1] = v; im.couleur2[2] = b;
    c.haut = -215; c.bas = 215; c.courbe = 40; c.courbeBas = 40; c.pente = 0; c.rayonIris = 165;
    im.motif = motif;
  }

  // Ce que font les yeux pendant qu'un visiteur passe. Renvoie la fermeture des paupières.
  float visite(float ta, float D, int cote, FormeOeil& c, ImageOeil& im, float& gx, float& gy) {
    auto humeur = [&](uint8_t e) { c = formePour(e, cote); };
    switch (anim) {
      case ANIM_DENTIER:                                                            // mon dentier !
        humeur(ta < 4900 ? EXPR_SURPRIS : EXPR_CONTENT);
        if (ta > DENTIER_REVIENT) return 0.5f * bosse(ta, DENTIER_REVIENT + 100, DENTIER_REVIENT + 450);
        if (cote == 0 ? ta > 1800 && ta < 2900 : ta > 4000 && ta < 5300) { c.rayonPupille -= 14; gx += hasard(-4, 4); gy += hasard(-4, 4); }
        return 0;
      case ANIM_POUSSIN:
        humeur(ta < 700 || (ta > POUSSIN_FEND && ta < POUSSIN_ECLOT) ? EXPR_SURPRIS : (ta < POUSSIN_ECLOT ? EXPR_CURIEUX : EXPR_CONTENT));
        if (cote == 0 && ta < POUSSIN_PART) c.rayonPupille -= 10;
        return cote == 0 ? 0.5f * bosse(ta, POUSSIN_ECLOT - 60, POUSSIN_ECLOT + 260) : 0;
      case ANIM_PINGPONG: {
        EtatPingPong e = etatPingPong(graineAnim, ta);
        c.rayonIris = 118; c.rayonPupille = 44; c.haut = -200; c.bas = 200;              // la place de voir la raquette
        if (ta > PP_FIN - 700) humeur((cote == 0) == (e.g > e.d) ? EXPR_CONTENT : EXPR_TRISTE);
        return 0;
      }
      case ANIM_FANTOME:
        if (ta < FANTOME_BOUH) { humeur(EXPR_CURIEUX); return 0; }
        if (ta < FANTOME_PART) { humeur(EXPR_SURPRIS); c.rayonPupille -= 16; gx += hasard(-3, 3); gy += hasard(-3, 3); return 0; }   // il a peur !
        humeur(EXPR_CONTENT); return 0;
      case ANIM_PAPILLON:
        humeur(ta < PAPILLON_POSE ? EXPR_CURIEUX : EXPR_CONTENT);
        if (ta > PAPILLON_POSE && ta < PAPILLON_PART) {
          if (cote == 1) return 0.55f + 0.25f * sinf(ta * 0.02f);                    // posé sur cet œil : ça chatouille
          c.haut -= 30; gx = -62; gy = 6;                                          // l'autre œil louche vers lui
        }
        return 0;
      case ANIM_TRAIN: humeur(ta < TRAIN_RETOUR ? EXPR_SURPRIS : EXPR_CONTENT); gy += 2 * sinf(ta * 0.03f); return 0;
      case ANIM_FUSEE:
        humeur(ta < FUSEE_DEPART ? EXPR_CURIEUX : EXPR_SURPRIS);
        if (ta > 6000) humeur(EXPR_CONTENT);
        return cote == 0 ? 0.5f * bosse(ta, 2750, 3150) : 0.5f * bosse(ta, 4450, 4850);  // elle passe tout près
      case ANIM_SOUCOUPE: {
        humeur(EXPR_SURPRIS);
        if (cote == 0) {                                                            // l'iris est aspiré, puis rendu
          float k = lisse((ta - SOUC_PREND_1) / (SOUC_PREND_2 - SOUC_PREND_1)) * (1 - lisse((ta - 6900) / 500));
          c.rayonIris = fmaxf(8, c.rayonIris * (1 - k)); c.rayonPupille *= 1 - k; gy = gy * (1 - k) - 90 * k * (1 - k);
          if (ta > 6900) { gx = 0; gy = 0; }
        } else if (ta > SOUC_REND_1 && ta < 6900) {                                  // ... et l'autre œil en a deux fois plus !
          float k = lisse((ta - SOUC_REND_1) / (SOUC_REND_2 - SOUC_REND_1)) * (1 - lisse((ta - 6400) / 500));
          c.rayonIris += 45 * k; c.rayonPupille += 22 * k;
        }
        if (ta > 7500) humeur(EXPR_CONTENT);
        return bosse(ta, 6850, 7050);
      }
      case ANIM_POISSONS:
        humeur(EXPR_CONTENT); c.r = 60; c.v = 190; c.b = 255;
        if (ta > prochainSpawn && ta < D - 2500) { prochainSpawn = ta + 600;
          lacher(P_ANNEAU, hasard(110, 356), 420, 0, hasard(-90, -60), hasard(6, 12), 3000, 190, 240, 255); }
        return 0;
      case ANIM_SERPENT: humeur(EXPR_CURIEUX); return 0;
      case ANIM_ABEILLE:
        if (ta < ABEILLE_PIQUE) { humeur(EXPR_CURIEUX); return 0; }
        if (ta < 5900) { humeur(EXPR_SURPRIS); c.rayonPupille -= 14; return 0.9f * bosse(ta, ABEILLE_PIQUE, ABEILLE_PIQUE + 500); }   // aïe !
        humeur(EXPR_TRISTE); gx = 0; gy = 45; return 0;
      case ANIM_CANARDS: humeur(EXPR_CONTENT); return 0;
      case ANIM_TRAINEAU:
        humeur(ta < CADEAU_BOUCHE ? EXPR_SURPRIS : EXPR_CONTENT);
        if (ta > prochainSpawn && ta < D - 2500) { prochainSpawn = ta + 170;           // il neige
          lacher(P_ROND, hasard(0, ECRAN_TAILLE), -8, hasard(-12, 12), hasard(60, 110), hasard(3, 7), 9000, 240, 245, 255); }
        if (ta > CADEAU_LACHE && ta < CADEAU_BOUCHE + 300) { gx = cote == 0 ? -45 : 45; gy = 45; }   // le cadeau !
        return 0;
      case ANIM_PIZZA:
        if (ta < PIZZA_BOUCHE) { humeur(EXPR_SURPRIS); c.rayonPupille += 14; return 0; }  // miam...
        humeur(EXPR_CONTENT); gx = 0; gy = 25;
        return 0.6f * lisse((ta - PIZZA_BOUCHE) / 300) * (1 - lisse((ta - PIZZA_BOUCHE - 4 * PIZZA_CROC) / 300));   // il savoure
      case ANIM_ARAIGNEE: {
        bool ici = cote == 1 ? ta > 700 && ta < 3100 : ta > ARAIGNEE_2 + 500 && ta < 5700;
        humeur(ici || ta > ARAIGNEE_3 ? EXPR_SURPRIS : EXPR_CURIEUX);
        if (ici) { c.rayonPupille -= 16; gx += hasard(-2, 2); }
        return cote == 1 ? bosse(ta, 1700, 1950) : bosse(ta, 4500, 4750);
      }
      default: (void)im; return 0;
    }
  }

  // Regarder un point du visage (mm, repère de voyages.h) depuis cet œil
  static void regarderMm(float x, float y, int cote, float& gx, float& gy) {
    float ex = cote == 0 ? VOY_OEIL_X : -VOY_OEIL_X;
    float dx = x - ex, dy = y, n = sqrtf(dx * dx + dy * dy + 12 * 12);
    gx = 75 * dx / n; gy = 60 * dy / n;
  }

  // Les objets du voyage qui tombent sur cet œil deviennent des particules fixes
  void dessinerVoyage(float ta, int cote) {
    ObjetVoyage o[NB_FIXES];
    int n = objetsVoyage(anim, ta, o, NB_FIXES, graineAnim);
    float ex = cote == 0 ? VOY_OEIL_X : -VOY_OEIL_X;
    const float C = ECRAN_TAILLE / 2.0f;
    for (int i = 0; i < NB_FIXES; i++) {
      Particule& p = parts[i];
      if (i >= n) { p.actif = false; continue; }
      p.actif = true;
      p.type = o[i].forme == FV_PERSO ? P_PERSO : o[i].forme == FV_COEUR ? P_COEUR : (o[i].forme == FV_ETINCELLE ? P_ETINCELLE : P_ROND);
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
        case P_ANNEAU:
          if (p.vieMax == 3000) p.vx = sinf(p.vie * 0.004f) * 20;            // bulle d'aquarium
          else p.taille += dt * 90;                                          // onde qui s'élargit
          break;
        case P_COEUR:  p.vx = sinf(p.vie * 0.004f) * 25; break;            // monte en zigzag
        case P_NOTE:   p.vx = sinf(p.vie * 0.006f) * 35; break;            // danse en montant
        case P_ROND:
          if (p.vieMax == 1100) { p.vy += 60 * dt; p.vx *= 1 - dt * 1.5f; p.vy *= 1 - dt * 1.5f; } // feu d'artifice
          else if (p.vieMax == 1500) p.taille += dt * 14;                  // fumée qui gonfle
          else if (p.vieMax >= 3000) p.vx = sinf(p.vie * 0.002f + p.taille) * 15; // neige, bulles
          else if (p.vieMax == 1700) {                                     // trou noir : attiré vers le centre
            float dx = p.x - ECRAN_TAILLE / 2.0f, dy = p.y - ECRAN_TAILLE / 2.0f;
            p.vx -= dx * 3 * dt; p.vy -= dy * 3 * dt;
            if (dx * dx + dy * dy < 50 * 50) p.vie = fminf(p.vie, 150);
          }
          break;
      }
      p.x += p.vx * dt; p.y += p.vy * dt;
      float age = p.vieMax - p.vie;
      float k = fminf(1, fminf(p.vie / 400.0f, age / 150.0f));
      p.eclat = k < 0 ? 0 : k;
    }
  }
};
