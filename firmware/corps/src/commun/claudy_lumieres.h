// =====================================================================
//  claudy_lumieres.h — les rubans LED de Claudy suivent le visage (20 déc.)
//
//  L'auréole (cerveau, GPIO 18), le torse et le socle (ESP du corps, GPIO 23)
//  écoutent la synchro de l'œil gauche (ClaudyYeuxSync, ESP-NOW) : humeur,
//  animation en cours, clignements, regard. Chaque carte dessine ses zones
//  avec le même code, donc tout le corps joue la même chose en même temps.
//
//  Effet de zone LED_VIVANT (6) : ce mode-là. Les autres effets (fixe,
//  respire...) restent comme avant.
//
//  Utilisé par : firmware/cerveau_test_web (copie dans src/commun/) et
//  firmware/corps (copie dans src/commun/). Il faut FastLED.
// =====================================================================
#pragma once
#include <FastLED.h>
#include <initializer_list>
#include "claudy_messages.h"
#include "jeux.h"

#define LED_VIVANT 6

namespace lumieres {

enum Zone : uint8_t { Z_AUREOLE = 0, Z_TORSE, Z_SOCLE_AVANT, Z_SOCLE_RESTE };

// Durées normales des animations (ms), mêmes valeurs que firmware/yeux/src/animations.h
static const uint16_t DUREES[ANIM_NB] = {
  0, 1300, 2600, 1900, 9000, 3200, 5500, 4500, 7000, 5500, 9000, 4500, 3500,
  12000, 12000, 2800, 6000, 7000, 7000, 7000, 6000, 4500, 4200, 2600, 2600, 1600,
  7000, 9000, 5500, 6000, 3500, 2500, 5000, 6000,
  6500, 8000, 7000, 8000, 8000, 9000, 4500, 7000, 7000, 10000,
  6500, 4500, 8000, 9000, 6500, 5000, 8000, 7000, 7000, 9000,
  7800, 8300, 8600, 7300, 8400, 8300, 7800, 8300, 9200, 6800, 6800, 8400,
  7500, 6000, 7000, 5500, 7500,
  7600, 8000, 6200, 9600, 9500, 9900, 6800, 7200, 7000
};

// Couleur de chaque humeur (la même que l'iris des yeux)
static inline CRGB couleurHumeur(uint8_t e) {
  switch (e) {
    case EXPR_CONTENT: return CRGB(70, 235, 170);
    case EXPR_TRISTE:  return CRGB(70, 120, 255);
    case EXPR_FACHE:   return CRGB(255, 70, 40);
    case EXPR_SURPRIS: return CRGB(140, 225, 255);
    case EXPR_ENDORMI: return CRGB(35, 95, 150);
    case EXPR_CURIEUX: return CRGB(255, 190, 40);
    default:           return CRGB(40, 190, 255);
  }
}

// Ce que le corps sait du visage
struct Visage {
  uint8_t expr = EXPR_NEUTRE, anim = ANIM_AUCUNE, seq = 0, clign = 0, tapot = 0;
  int8_t regardX = 0;
  uint32_t debut = 0, duree = 0, clignMs = 0, tapotMs = 0, vuMs = 0;
  bool premier = true;
};

// À appeler à chaque ClaudyYeuxSync reçue (on ne garde que l'œil gauche, le meneur)
static inline void recuSync(Visage& v, const ClaudyYeuxSync& s, uint32_t maintenant) {
  if (s.magic != CLAUDY_SYNC_MAGIC || s.source != 0) return;
  v.vuMs = maintenant;
  if (s.expression < EXPR_NB) v.expr = s.expression;
  v.regardX = s.regardX;
  if (!v.premier) {
    if (s.animSeq != v.seq) {
      v.anim = s.animation < ANIM_NB ? s.animation : ANIM_AUCUNE;
      v.debut = maintenant;
      v.duree = s.animDureeDs == CLAUDY_ANIM_EN_BOUCLE ? 0xFFFFFFFFu
              : (s.animDureeDs ? (uint32_t)s.animDureeDs * 100 : DUREES[v.anim]);
    }
    if (s.clignements != v.clign) v.clignMs = maintenant;
    if (s.tapotements != v.tapot) v.tapotMs = maintenant;
  }
  v.seq = s.animSeq; v.clign = s.clignements; v.tapot = s.tapotements;
  v.premier = false;
}

// ------------------------------------------------------------------ outils
static inline uint32_t melange(uint32_t a, uint32_t b) {
  uint32_t h = a * 2654435761u ^ (b + 0x9E3779B9u + (a << 6) + (a >> 2));
  h ^= h >> 15; h *= 0x2c1b3c6d; h ^= h >> 12; return h;
}
static inline float hasard01(uint32_t a, uint32_t b) { return (melange(a, b) & 0xFFFF) / 65535.0f; }
static inline float lisse(float x) { return x <= 0 ? 0 : (x >= 1 ? 1 : x * x * (3 - 2 * x)); }
static inline CRGB fois(CRGB c, float k) { k = k < 0 ? 0 : (k > 1 ? 1 : k); return c.nscale8((uint8_t)(k * 255)); }
static inline CRGB vive(float h) { return CHSV((uint8_t)(h * 255), 230, 255); }
// Un point lumineux doux en position x (0..1 le long de la zone), largeur l
static inline float bosse(float u, float x, float l) { float d = (u - x) / l; return d * d < 1 ? (1 - d * d) * (1 - d * d) : 0; }

// Même tirage que les yeux pour le jackpot (graine = numéro d'animation)
static inline bool jackpotGagne(uint8_t graine) {
  uint32_t h = (uint32_t)graine * 2654435761u; h ^= h >> 15; h *= 0x2c1b3c6d; h ^= h >> 12;
  return (h & 3) == 0;
}

// ------------------------------------------------------------------ ambiances
// Entre deux animations, une ambiance (elle change après chaque animation)
static void ambiance(CRGB* p, int n, uint8_t z, const Visage& v, uint32_t t) {
  CRGB c = couleurHumeur(v.expr);
  uint8_t choix = v.expr == EXPR_ENDORMI ? 255 : (v.expr == EXPR_FACHE ? 3 : (uint8_t)(melange(v.seq, 77) % 9));
  float ts = t / 1000.0f;
  for (int i = 0; i < n; i++) {
    float u = n > 1 ? (float)i / (n - 1) : 0.5f;
    CRGB q;
    switch (choix) {
      case 255: q = fois(CRGB(25, 60, 140), 0.15f + 0.15f * sinf(ts * 0.8f)); break;                 // dodo : très doux
      case 1: q = blend(c, CRGB(c).nscale8(60) + CRGB(60, 0, 90), sin8((uint8_t)(t / 20 + i * 12))); break;   // vague
      case 2: { uint8_t a = inoise8(i * 40, t / 8); q = blend(CRGB(0, 200, 90), CRGB(140, 0, 255), a);       // aurore
                q.nscale8(80 + scale8(inoise8(i * 25 + 999, t / 5), 175)); break; }
      case 3: { uint8_t a = inoise8(i * 60, t / 3); q = CRGB(255, 60 + a / 3, 0).nscale8(60 + a / 2 + random8(30)); break; }   // braises
      case 4: { float w = 0.5f + 0.5f * sinf(u * 9 - ts * 2.2f + z); q = blend(CRGB(0, 40, 160), CRGB(40, 220, 255), (uint8_t)(w * 255)); break; }   // océan
      case 5: q = CHSV((uint8_t)(t / 40 + i * 255 / (n > 0 ? n : 1)), 200, 200); break;           // arc-en-ciel lent
      case 6: { float pos = fmodf(ts * 0.35f + z * 0.25f, 1.0f);                                    // néon qui file
                q = fois(c, 0.12f + bosse(u, pos, 0.18f) + bosse(u, pos - 1, 0.18f)); break; }
      case 7: q = random8() < 6 ? CRGB(255, 255, 220) : fois(c, 0.12f); break;                        // étoiles
      default: q = fois(c, 0.35f + 0.25f * sinf(ts * 1.6f - u * 2.5f)); break;                       // respiration vivante
    }
    p[i] = q;
  }
}

// ------------------------------------------------------------------ animations
// Retourne false si rien de spécial (on garde l'ambiance)
static bool animation(CRGB* p, int n, uint8_t z, const Visage& v, uint32_t t) {
  float ta = (float)(t - v.debut), D = (float)v.duree;
  if (v.anim == ANIM_AUCUNE || ta >= D) return false;
  float u0 = D > 0 ? ta / D : 0, ts = ta / 1000.0f;
  float env = lisse(ta / 250.0f) * lisse((D - ta) / 300.0f);
  CRGB c = couleurHumeur(v.expr);
  float h0 = hasard01(v.seq, v.anim);                 // teinte tirée pour cette fois (pareil sur chaque carte)
  float sens = hasard01(v.seq, v.anim + 100) < 0.5f ? -1.0f : 1.0f;
  uint32_t g = v.seq;
  for (int i = 0; i < n; i++) {
    float u = n > 1 ? (float)i / (n - 1) : 0.5f;
    CRGB q = CRGB::Black;
    switch (v.anim) {
      case ANIM_CLIN_OEIL: case ANIM_SURSAUT: case ANIM_EXCLAMATION:          // éclair blanc qui retombe
        q = blend(fois(c, 0.3f), CRGB::White, (uint8_t)(255 * expf(-ta / 220.0f))); break;
      case ANIM_LOUCHE: case ANIM_ROULE_YEUX: case ANIM_REGARD_SUIT: {         // un point qui traverse
        float pos = v.anim == ANIM_ROULE_YEUX ? 0.5f + 0.5f * sinf(ts * 4.5f) : u0;
        q = fois(c, 0.1f + bosse(u, pos, 0.2f)); break; }
      case ANIM_POMPETTE: case ANIM_TOURNIS: case ANIM_HYPNOSE:              // tourbillon de couleurs
        q = CHSV((uint8_t)(sens * ta * (v.anim == ANIM_TOURNIS ? 0.5f : 0.15f) + i * 30), 220, 230); break;
      case ANIM_AMOUREUX: case ANIM_BISOU_VOLANT: {                          // cœur qui bat : boum-boum
        float b = fmodf(ts, 0.9f); float k = expf(-b * 12) + 0.7f * expf(-fmaxf(0, b - 0.22f) * 12) * (b > 0.22f);
        q = fois(CRGB(255, 30, 90), 0.15f + 0.85f * k); break; }
      case ANIM_EBLOUI: case ANIM_COMETE: case ANIM_GALAXIE: case ANIM_FILANTES: {   // étincelles + étoile filante
        float pos = fmodf(ts * 0.8f + z * 0.3f, 1.4f) - 0.2f; if (sens < 0) pos = 1 - pos;
        q = fois(CRGB(255, 200, 80), 0.06f) + fois(CRGB(255, 240, 200), bosse(u, pos, 0.12f));
        if (random8() < 14) q = CRGB(255, 250, 230); break; }
      case ANIM_LARMES: case ANIM_PLUIE: {
        if (v.anim == ANIM_PLUIE && u0 > 0.6f) { q = CHSV((uint8_t)(i * 255 / (n ? n : 1) + ta * 0.1f), 255, 230); break; }   // arc-en-ciel après la pluie
        q = fois(CRGB(30, 70, 200), 0.15f);
        float goutte = hasard01(i, (uint32_t)(ta / 300) + g);                  // gouttes qui tombent par-ci par-là
        if (goutte < 0.12f) q += fois(CRGB(140, 200, 255), 1 - fmodf(ta, 300) / 300); break; }
      case ANIM_COLERE: q = CRGB(255, 20, 0).nscale8(random8(90, 255)); break;
      case ANIM_DODO: case ANIM_BAILLE: q = fois(CRGB(20, 50, 140), 0.1f + 0.1f * sinf(ts * 1.2f)); break;
      case ANIM_NEIGE: q = random8() < 10 ? CRGB(255, 255, 255) : CRGB(20, 40, 70); break;
      case ANIM_NOEL: q = ((i + (int)(ta / 400)) & 1) ? CRGB(220, 20, 20) : CRGB(20, 180, 40); if (random8() < 6) q = CRGB(255, 220, 120); break;
      case ANIM_HOQUET: { float k = 0; for (float h : {300.f, 1150.f, 2000.f}) if (ta > h) k = fmaxf(k, expf(-(ta - h) / 150.0f)); q = fois(c, 0.15f + 0.85f * k); break; }
      case ANIM_ARC_EN_CIEL: q = CHSV((uint8_t)(i * 255 / (n ? n : 1) - ta * 0.12f), 255, 255); break;
      case ANIM_FEU_ARTIFICE: case ANIM_DECOMPTE: {                          // bouquets
        if (v.anim == ANIM_DECOMPTE && ta < 2850) { float k = expf(-fmodf(ta, 950) / 200.0f); q = fois(vive(h0 + (int)(ta / 950) * 0.12f), 0.1f + 0.9f * k * (u < 0.34f * (1 + (int)(ta / 950)))); break; }
        int bouquet = (int)(ta / 750); float tb = fmodf(ta, 750) / 750;
        float centre = hasard01(bouquet, g + z), rayon = tb * 0.5f;
        float a = bosse(fabsf(u - centre), rayon, 0.1f) * (1 - tb);
        q = fois(vive(hasard01(bouquet, g + 9)), a); break; }
      case ANIM_REFLECHIT: case ANIM_CHARGEMENT: {                            // barre qui se remplit
        float p0;
        if (v.anim == ANIM_REFLECHIT) p0 = fmodf(ts * 0.4f, 1.0f);
        else { float k = ta / (D * 0.78f); p0 = k < 0.6f ? k / 0.6f * 0.99f : (k < 1 ? 0.99f : 1); }
        if (v.anim == ANIM_CHARGEMENT && ta > D * 0.78f) q = blend(CRGB::White, vive(h0), (uint8_t)fminf(255, (ta - D * 0.78f) / 3));
        else q = u <= p0 ? fois(vive(h0), 0.8f) : fois(vive(h0), 0.06f);
        break; }
      case ANIM_ECOUTE: { float r = fmodf(ts * 0.9f, 1.0f); q = fois(c, 0.1f + bosse(fabsf(u - 0.5f) * 2, r, 0.25f)); break; }   // ondes du centre
      case ANIM_HALLOWEEN: q = (inoise8(i * 50, ta / 3) > 140) ? CRGB(255, 90, 0).nscale8(random8(150, 255)) : CRGB(80, 0, 120); break;
      case ANIM_BOUDE: q = fois(CRGB(70, 70, 110), 0.12f); break;
      case ANIM_RIRE: case ANIM_MUSIQUE: {                                   // vumètre qui sautille
        float niveau = 0.3f + 0.7f * fabsf(sinf(ts * 7.3f + z)) * fabsf(sinf(ts * 2.1f));
        float d = fabsf(u - 0.5f) * 2;
        q = d < niveau ? CRGB(CHSV((uint8_t)(96 - d * 96 + ta * 0.05f), 255, 255)) : CRGB(CRGB::Black); break; }
      case ANIM_ETERNUE: q = ta < 1500 ? fois(c, ta / 1500.0f) : (ta < 1750 ? CRGB::White : fois(c, 0.3f)); break;
      case ANIM_GLITCH: q = (hasard01(i / 3, (uint32_t)(ta / 70)) < 0.4f) ? vive(hasard01(i, (uint32_t)(ta / 70))) : CRGB::Black; break;
      case ANIM_BALLE: case ANIM_REBOND: {                                    // une balle qui rebondit et change de couleur
        float x = ts * (0.9f + h0), f = fmodf(x, 2.0f); float pos = f < 1 ? f : 2 - f;
        q = fois(vive(h0 + (int)x * 0.27f), bosse(u, pos, 0.12f)); break; }
      case ANIM_LUCIOLE: { float pos = 0.5f + 0.4f * sinf(ts * 1.3f) * cosf(ts * 0.7f);
        q = fois(CRGB(190, 255, 40), bosse(u, pos, 0.1f) * (0.6f + 0.4f * sinf(ts * 9))); break; }
      case ANIM_QUESTION: q = fois(CRGB(255, 190, 40), 0.25f + 0.25f * sinf(ts * 4)); break;
      case ANIM_HEURE: q = fois(CRGB(90, 220, 255), 0.4f); break;
      case ANIM_RADAR: {                                                     // un point qui tourne avec une traîne
        float pos = fmodf(ts * 0.7f * sens + 10, 1.0f), d = fmodf(pos - u + 1, 1.0f);
        q = fois(CRGB(60, 255, 90), d < 0.3f ? (1 - d / 0.3f) : 0.03f); break; }
      case ANIM_LAVE: { uint8_t a = inoise8(i * 45, ta / 4); q = blend(vive(h0), vive(h0 + 0.3f), a); break; }
      case ANIM_KALEIDO: q = CHSV((uint8_t)(h0 * 255 + sin8((uint8_t)(i * 40 + ta / 6)) / 2), 255, 255); break;
      case ANIM_CIBLE: q = ta < 1700 ? fois(CRGB(255, 30, 30), 0.2f + 0.3f * ((int)(ta / 150) & 1)) : blend(CRGB::White, CRGB(255, 30, 30), (uint8_t)fminf(255, (ta - 1700) / 2)); break;
      case ANIM_DAMIER: q = (((i / 3) + (int)(ta / 350)) & 1) ? vive(h0) : vive(h0 + 0.5f); break;
      case ANIM_FUGUE: {                                                     // le point s'enfuit... et revient
        float pos = ta < 1500 ? 0.5f + 0.15f * ((int)(ta / 500) % 2 ? 1 : -1) : (ta < 2100 ? 0.5f + 0.8f * (ta - 1500) / 600 : (ta < 3800 ? 2 : (ta < 5000 ? -0.3f + 0.8f * (ta - 3800) / 1200 : 0.5f)));
        q = fois(c, 0.05f + bosse(u, pos, 0.15f)); break; }
      case ANIM_JACKPOT: {
        if (ta < 3400) q = CHSV((uint8_t)(i * 37 + (int)(ta / (40 + ta / 40)) * 61), 255, 220);   // ça défile et ralentit
        else if (jackpotGagne(v.seq)) q = ((int)(ta / 90) + i) & 1 ? CRGB(255, 210, 40) : CRGB(255, 255, 255);
        else q = fois(CRGB(80, 80, 110), 0.15f);
        break; }
      case ANIM_MORSE: {                                                     // la même phrase que les yeux
        static const char* const M[4] = { ".... ..", "--- -.-", "... --- ...", ".-.. --- .-.." };
        uint32_t a = ((uint32_t)v.seq + 1) * 2654435761u ^ (v.anim * 0x9E3779B9u); if (!a) a = 0x12345678;
        a ^= a << 13; a ^= a >> 17; a ^= a << 5;                             // 1er tirage des yeux (var[0])
        const char* m = M[(int)(((a & 0xFFFFFF) / 16777216.0f) * 4) & 3];
        float tt = 500; bool allume = false;
        for (const char* k = m; *k; k++) { if (*k == ' ') { tt += 340; continue; } float d = *k == '-' ? 510 : 170; if (ta >= tt && ta < tt + d) allume = true; tt += d + 170; }
        q = allume ? CRGB(255, 255, 255) : fois(c, 0.05f); break; }
      case ANIM_ZOOM: q = (ta > 3200 && ta < 3450) ? CRGB::White : fois(c, 0.15f); break;   // flash photo !
      case ANIM_ECLIPSE: { float k = fabsf(u0 - 0.5f) * 2; q = fois(CRGB(255, 180, 40), k * k); if (k < 0.15f && random8() < 30) q = CRGB(255, 240, 220); break; }
      case ANIM_TROU_NOIR: { float pos = fmodf(ts * 0.6f + hasard01(i, g) , 1.0f);          // tout file vers le centre
        float x = u < 0.5f ? u * 2 : (1 - u) * 2; q = fois(CRGB(255, 200, 150), (1 - u0) * bosse(x, pos, 0.2f)); break; }
      case ANIM_YIN_YANG: { float pos = fmodf(ts * 0.3f * sens + 10, 1.0f); float d = fmodf(u - pos + 1, 1.0f);
        q = d < 0.5f ? vive(h0) : vive(h0 + 0.5f); q.nscale8(200); break; }
      case ANIM_AQUARIUM: { float w = 0.5f + 0.5f * sinf(u * 8 - ts * 2);
        q = blend(CRGB(0, 60, 140), CRGB(40, 230, 255), (uint8_t)(w * 255));
        if (hasard01(i, (uint32_t)(ta / 500)) < 0.06f) q = CRGB(220, 250, 255); break; }
      // --- révision 10 ---
      case ANIM_BATTERIE: { float k = ta < v.duree * 0.42f ? 0.3f * (1 - ta / (v.duree * 0.42f)) : fminf(1, (ta - v.duree * 0.42f) / (v.duree * 0.38f));
        q = u < k ? (k < 0.35f ? CRGB(255, 50, 30) : CRGB(70, 255, 90)) : CRGB(4, 4, 6); break; }                 // la jauge se remplit
      case ANIM_FLAMMES: { float w = hasard01(i, (uint32_t)(ta / 70)); q = blend(CRGB(230, 30, 0), CRGB(255, 190, 40), (uint8_t)(w * w * 255)); break; }
      case ANIM_HYPERESPACE: { float pos = fmodf(ts * (0.4f + ts * 0.25f) + hasard01(i, g) * 0.1f, 1.0f);
        float x = fabsf(u - 0.5f) * 2; q = fois(CRGB(170, 200, 255), bosse(x, pos, 0.25f)); break; }              // ça file du centre vers les bords
      // --- révision 11 ---
      case ANIM_DENTIER: q = ((int)(ta / 180) + i) & 1 ? CRGB(255, 255, 255) : CRGB(255, 70, 130); q.nscale8(150); break;     // clac clac clac
      case ANIM_CHEWING: {                                                   // la bulle gonfle du centre, puis POP !
        float x = fabsf(u - 0.5f) * 2, k = fminf(1, fmaxf(0, ta - 1000) / 3600);
        q = ta < 4600 ? fois(CRGB(255, 60, 140), x < k ? 0.35f + 0.4f * k : 0.03f) : blend(fois(CRGB(255, 60, 140), 0.4f), CRGB::White, (uint8_t)(255 * expf(-(ta - 4600) / 250))); break; }
      case ANIM_ESSUIE: q = fois(CRGB(90, 170, 255), 0.06f + bosse(u, 0.5f + 0.5f * sinf(ts * 4), 0.22f)); break;             // le balai va et vient
      case ANIM_POUSSIN: q = ta < 3800 ? fois(CRGB(255, 220, 160), 0.15f + 0.25f * hasard01(1, (uint32_t)(ta / 160))) : fois(CRGB(255, 200, 20), 0.35f + 0.3f * sinf(ts * 9 + u * 6)); break;
      case ANIM_BOULE_NEIGE: q = random8() < 16 ? CRGB(255, 255, 255) : CRGB(12, 30, 80); break;
      case ANIM_PINGPONG: { EtatPingPong e = etatPingPong(v.seq, ta);        // la balle traverse le ruban
        q = e.balle ? fois(CRGB(255, 240, 200), bosse(u, 0.5f - e.x / 100, 0.12f)) : CRGB(0, 0, 0);
        if (u < 0.08f) q += fois(CRGB(255, 50, 40), 0.5f); if (u > 0.92f) q += fois(CRGB(50, 110, 255), 0.5f); break; }
      case ANIM_DES: { int a, b; tirageDes(v.seq, a, b);
        if (ta < DES_FIN) q = hasard01(i, (uint32_t)(ta / 90)) < 0.5f ? CRGB(255, 50, 40) : CRGB(50, 110, 255);
        else if (a == b) q = CHSV((uint8_t)(i * 20 + ta / 4), 230, 255);      // un double : la fête
        else q = u < 0.5f ? CRGB(255, 50, 40) : CRGB(50, 110, 255);
        q.nscale8(170); break; }
      case ANIM_FLECHE: { float x = 0.5f + 0.5f * cosf(angleFleche(v.seq, ta));      // du côté où pointe la flèche
        q = ta < FLECHE_FIN ? fois(CRGB(255, 150, 40), 0.05f + bosse(u, x, 0.2f)) : fois(CRGB(255, 60, 50), 0.1f + bosse(u, x, 0.35f) * (0.6f + 0.4f * sinf(ts * 12))); break; }
      case ANIM_ORACLE: { static const CRGB REP[4] = { CRGB(40, 255, 100), CRGB(255, 40, 30), CRGB(60, 110, 255), CRGB(255, 180, 30) };
        q = ta < ORACLE_REPOND ? CHSV((uint8_t)(190 + 40 * sinf(u * 6 + ts * 3)), 255, 200) : fois(REP[reponseOracle(v.seq).humeur & 3], 0.5f + 0.3f * sinf(ts * 5)); break; }
      case ANIM_VIEILLE_TELE: q = fois(CRGB(220, 225, 255), 0.5f * hasard01(i, (uint32_t)(ta / 45))); break;
      default:
        if (v.anim < ANIM_FANTOME) return false;                 // les visiteurs : une lueur qui passe, à leur couleur
        { static const uint32_t COUL[12] = { 0xC8D2FF, 0xC85AFF, 0xFF3C3C, 0xFF9628, 0x78FF78, 0x28B4FF, 0x46DC46, 0xFFC814, 0xFFDC50, 0xFF3246, 0xFFA03C, 0xA050FF };
          if (v.anim > ANIM_ARAIGNEE) { q = fois(vive(h0), 0.5f + 0.3f * sinf(ts * 2 + u * 6)); break; }          // fleur
          float pos = fmodf(ts * 0.25f, 1.0f), d = fabsf(u - pos); if (d > 0.5f) d = 1 - d;
          q = fois(CRGB(COUL[v.anim - ANIM_FANTOME]), 0.12f + (d < 0.2f ? 0.88f * (1 - d / 0.2f) : 0)); }
        break;
    }
    p[i] = blend(p[i], q, (uint8_t)(env * 255));
  }
  return true;
}

// Dessine une zone (n LED) : ambiance, animation, clignement, tapotement, regard
static void dessiner(CRGB* p, int n, uint8_t z, const Visage& v, uint32_t t) {
  if (n <= 0) return;
  if (!v.vuMs || t - v.vuMs > 5000) {                       // pas de visage : douce respiration bleue
    for (int i = 0; i < n; i++) p[i] = fois(CRGB(40, 190, 255), 0.2f + 0.15f * sinf(t / 900.0f));
    return;
  }
  ambiance(p, n, z, v, t);
  animation(p, n, z, v, t);
  // Le regard : un peu plus de lumière du côté où Claudy regarde (auréole et torse)
  if (z <= Z_TORSE && v.regardX) {
    float x = 0.5f + v.regardX / 220.0f;
    for (int i = 0; i < n; i++) { float u = n > 1 ? (float)i / (n - 1) : 0.5f; p[i] += fois(couleurHumeur(v.expr), 0.35f * bosse(u, x, 0.3f)); }
  }
  // Clignement : l'auréole cligne avec les yeux
  if (z == Z_AUREOLE && t - v.clignMs < 220) for (int i = 0; i < n; i++) p[i].nscale8(40);
  // Tapotement sur un œil : petite onde blanche
  if (t - v.tapotMs < 400) { float k = 1 - (t - v.tapotMs) / 400.0f; for (int i = 0; i < n; i++) p[i] += fois(CRGB::White, 0.5f * k); }
}

}  // namespace lumieres
