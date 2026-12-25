// =====================================================================
//  claudy_lumieres.h — les rubans LED de Claudy suivent le visage (20 déc.)
//
//  L'auréole (cerveau, GPIO 18), le torse et le socle (ESP du corps, GPIO 23)
//  écoutent la synchro de l'œil gauche (ClaudyYeuxSync, ESP-NOW) : humeur,
//  animation en cours, clignements, regard. Chaque carte dessine ses zones
//  avec le même code, donc tout le corps joue la même chose en même temps.
//
//  Effet de zone LED_VIVANT (6) : ce mode-là. Les autres effets (fixe,
//  respire...) restent comme avant ; 7 à 12 = une seule ambiance, choisie à la main.
//
//  24 déc., « full upgrade » : le cerveau dit aussi ce qui se passe (ClaudyAmbianceMsg) :
//    - la VOIX part du milieu du torse et coule jusqu'au socle ; les bruitages font vibrer ;
//    - quelqu'un arrive : une vague de lumière monte du socle à l'auréole, puis plus il est
//      près, plus c'est lumineux ; tout près, le cœur bat ;
//    - 16 ambiances fondues l'une dans l'autre, aux couleurs du visage choisi ;
//    - jeux (bonne réponse, raté, record...), party en rythme, allumage de bas en haut.
//  Pas d'éclairs rapides et répétés plein ruban : des enfants jouent devant.
//
//  Utilisé par : firmware/cerveau_test_web (copie dans src/commun/) et
//  firmware/corps (copie dans src/commun/). Il faut FastLED.
// =====================================================================
#pragma once
#include <FastLED.h>
#include <initializer_list>
#include "claudy_messages.h"
#include "jeux.h"
#include "claudy_corps.h"
#include "claudy_jeu.h"
#include "styles_visage.h"

#define LED_VIVANT 6      // au-delà : LED_VIVANT + 1 .. LED_DERNIER, une ambiance fixe (effetChoisi)
#define LED_DERNIER 12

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
  uint8_t style = 0;
  uint32_t debut = 0, duree = 0, clignMs = 0, tapotMs = 0, vuMs = 0;
  bool premier = true;
};

// À appeler à chaque ClaudyYeuxSync reçue (on ne garde que l'œil gauche, le meneur)
static inline void recuSync(Visage& v, const ClaudyYeuxSync& s, uint32_t maintenant) {
  if (s.magic != CLAUDY_SYNC_MAGIC || s.source != 0) return;
  v.vuMs = maintenant;
  if (s.expression < EXPR_NB) v.expr = s.expression;
  v.regardX = s.regardX;
  v.style = s.style;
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

// Petite étoile qui s'allume et s'éteint en douceur (0..1), chaque LED à son rythme
static inline float scintille(int i, float ts, float densite, float vitesse = 1) {
  float x = ts * vitesse * (0.5f + 0.7f * hasard01(i, 5)) + 7 * hasard01(i, 6), k = floorf(x);
  if (hasard01(i + 31, (uint32_t)k) > densite) return 0;
  float s = sinf((x - k) * 3.14159f); return s * s;
}
static inline float bruit01(float x, float y) { return inoise8((uint16_t)(int32_t)(x * 256), (uint16_t)(int32_t)(y * 256)) / 255.0f; }
static inline CRGB melangeCoul(CRGB a, CRGB b, float k) { return blend(a, b, (uint8_t)(255 * (k < 0 ? 0 : (k > 1 ? 1 : k)))); }
static inline float fract(float x) { return x - floorf(x); }
// Hauteur de la zone dans le corps (0 = socle, 1 = auréole) : les vagues montent et descendent dans le bon ordre
static inline float hauteur(uint8_t z) { return z == Z_AUREOLE ? 1.0f : (z == Z_TORSE ? 0.5f : 0.0f); }

// ------------------------------------------------------------------ ce qui se passe autour (dit par le cerveau)
static const int VOIX_PAS = 20, VOIX_NB = 48;            // mémoire de la voix : une mesure toutes les 20 ms, presque 1 s
static const uint32_t MONTEE_MS = 2200, ACCUEIL_MS = 1700;

struct Monde {
  bool la = false, avantPers = false, premier = true;
  uint32_t vuMs = 0, naissance = 0, accueilMs = 0, partiMs = 0, evtMs = 0, choixMs = 0, coulMs = 0, histMs = 0, majMs = 0;
  uint32_t decal = 0;                                    // horloge du cerveau - la nôtre : tout le corps en rythme
  uint8_t drap = 0, voixVue = 0, evt = 0, evtSeq = 0, choix = 0, choixAvant = 0, phrase = 0;
  float dist = 4000, presence = 0, parle = 0, bruit = 0, voix = 0, fete = 0;   // tout est lissé
  float hist[VOIX_NB] = {};
  CRGB coul = CRGB(40, 190, 255), coulAvant = CRGB(40, 190, 255);
  bool est(uint8_t d) const { return la && (drap & d); }
};

// Message du cerveau (le cerveau lui-même l'appelle aussi avec ce qu'il envoie)
static inline void recuAmbiance(Monde& m, const ClaudyAmbianceMsg& a, uint32_t t) {
  if (a.magic != CLAUDY_AMBIANCE_MAGIC || a.version != CLAUDY_CORPS_VERSION) return;
  uint32_t d = a.horloge - t;
  int32_t e = (int32_t)(d - m.decal);
  if (!m.la || e > 150 || e < -150) m.decal = d; else m.decal += e / 8;      // recalage en douceur
  if (!m.premier && a.evtSeq != m.evtSeq) { m.evt = a.evt; m.evtMs = t; }
  if ((a.drap & AMB_PARLE) && !(m.drap & AMB_PARLE)) m.phrase++;
  m.evtSeq = a.evtSeq; m.premier = false;
  m.drap = a.drap; m.voixVue = a.voix; m.vuMs = t; m.la = true;
  if (a.drap & AMB_PERSONNE) m.dist += (a.distDm * 100.0f - m.dist) * 0.3f;
}

// Couleur du visage : l'humeur, passée par la palette du style (rouge en vampire, rose en bonbon...), bien vive
static CRGB couleurVisage(const Visage& v, uint32_t t) {
  CRGB h = couleurHumeur(v.expr);
  uint8_t pal = styleVisage(v.style).palette;
  if (pal == PAL_ARC) return CHSV((uint8_t)(t / 60), 220, 255);
  float r = h.r, g = h.g, b = h.b;
  couleurStyle(pal, r, g, b);
  float mx = fmaxf(r, fmaxf(g, b)), k = mx > 1 ? 255 / mx : 1;               // pleine puissance : la luminosité se règle à part
  return CRGB((uint8_t)(r * k), (uint8_t)(g * k), (uint8_t)(b * k));
}

static uint8_t choisirAmbiance(const Monde& m, const Visage& v, uint32_t tc) {
  if (v.expr == EXPR_ENDORMI) return 255;
  uint32_t h = melange(v.seq, 77 + tc / 45000);                              // après chaque animation, ou toutes les 45 s
  if (v.expr == EXPR_FACHE) return 3;
  if (m.est(AMB_TRASH)) { static const uint8_t T[4] = {3, 9, 11, 12}; return T[h & 3]; }    // 😈 : braises, plasma, comètes, cœur
  return h % 16;
}

// Une fois par image, avant de dessiner les zones
static void avancer(Monde& m, const Visage& v, uint32_t t) {
  if (!m.naissance) { m.naissance = t | 1; m.majMs = m.histMs = t; m.coul = m.coulAvant = couleurVisage(v, t); }
  if (m.la && t - m.vuMs > 1500) m.la = false;                               // cerveau muet : on vit sans lui
  float dt = fminf(0.1f, (t - m.majMs) / 1000.0f); m.majMs = t;
  auto vers = [dt](float& x, float but, float tau) { x += (but - x) * (1 - expf(-dt / tau)); };
  bool frais = m.la && t - m.vuMs < 250;
  float n = frais ? m.voixVue / 255.0f : 0;
  vers(m.voix, n, n > m.voix ? 0.015f : 0.09f);                              // monte d'un coup, retombe en douceur
  vers(m.parle, frais && m.est(AMB_PARLE) ? 1 : 0, 0.12f);
  vers(m.bruit, frais && m.est(AMB_SON) && !m.est(AMB_PARLE) ? 1 : 0, 0.10f);
  vers(m.fete, m.est(AMB_PARTY) ? 1 : 0, 0.4f);
  if (t - m.histMs > 1000) m.histMs = t;
  while (t - m.histMs >= (uint32_t)VOIX_PAS) { m.histMs += VOIX_PAS; for (int i = VOIX_NB - 1; i; i--) m.hist[i] = m.hist[i - 1]; m.hist[0] = m.voix; }
  bool pers = m.est(AMB_PERSONNE);
  if (pers && !m.avantPers && (!m.partiMs || t - m.partiMs > 15000)) m.accueilMs = t | 1;      // il n'y avait personne depuis 15 s
  if (!pers && m.avantPers) m.partiMs = t | 1;
  m.avantPers = pers;
  vers(m.presence, pers ? 1 : 0, 0.8f);
  uint8_t c = choisirAmbiance(m, v, t + m.decal);
  if (c != m.choix) { m.choixAvant = m.choix; m.choix = c; m.choixMs = t; }
  CRGB cv = couleurVisage(v, t);
  if (styleVisage(v.style).palette == PAL_ARC) m.coul = cv;
  else if (cv != m.coul) { m.coulAvant = m.coul; m.coul = cv; m.coulMs = t; }                    // nouvelle humeur : elle s'ouvre depuis le milieu
}
// De combien pousser la luminosité réglée (1 = normal, 1,6 au plus) : voix, accueil, jeux
static inline float elan(const Monde& m, uint32_t t) {
  float k = m.voix * fmaxf(m.parle, m.bruit);
  if (m.accueilMs && t - m.accueilMs < ACCUEIL_MS) k = fmaxf(k, 1 - (t - m.accueilMs) / (float)ACCUEIL_MS);
  if (m.evt && t - m.evtMs < 700) k = fmaxf(k, 1 - (t - m.evtMs) / 700.0f);
  return 1 + 0.6f * fminf(1, k);
}

// ------------------------------------------------------------------ ambiances
// Une LED d'une ambiance. ts : secondes, horloge commune ; c : couleur du visage. Coupées en deux
// fonctions : le compilateur de l'ESP32 plante quand il y a trop de calculs à virgule dans une seule.
static CRGB __attribute__((noinline)) ambianceA(uint8_t choix, int i, float u, uint8_t z, float ts, CRGB c) {
  float x = fabsf(u - 0.5f) * 2, H = hauteur(z);
  switch (choix) {
    case 255: return fois(CRGB(25, 60, 140), 0.16f + 0.12f * sinf(ts * 0.8f - H * 1.5f));                        // dodo : très doux
    case 0: { float k = 0.5f + 0.5f * sinf(ts * 1.5f - x * 1.8f - H * 1.2f);                                      // il respire, du ventre vers le haut
      return melangeCoul(fois(c, 0.16f), c, k * k * 0.85f); }
    case 1: { CHSV h = rgb2hsv_approximate(c); CRGB d = CHSV(h.hue + 45, 235, 255);                              // vague de deux couleurs voisines
      float k = 0.5f + 0.5f * sinf(ts * 1.7f - u * 7 + H * 3); return fois(melangeCoul(c, d, k), 0.35f + 0.5f * k); }
    case 2: { float a = bruit01(u * 3 + H * 5, ts * 0.28f), l = bruit01(u * 5 + 40, ts * 0.45f + H);              // aurore boréale
      return fois(melangeCoul(CRGB(0, 255, 110), CRGB(150, 0, 255), (a - 0.25f) * 2), 0.12f + 1.1f * l * l); }
    case 3: { float a = bruit01(i * 0.55f, ts * 1.6f + H * 7), b = bruit01(i * 0.9f + 90, ts * 3.1f);             // braises
      float k = 0.15f + 0.9f * a * (0.6f + 0.6f * b); return fois(melangeCoul(CRGB(255, 25, 0), CRGB(255, 150, 20), (k - 0.4f) * 2), k); }
    case 4: { float w = 0.5f + 0.5f * sinf(u * 9 - ts * 2.0f + z), w2 = 0.5f + 0.5f * sinf(u * 4 + ts * 1.1f + H * 2);   // océan et écume
      CRGB q = fois(melangeCoul(CRGB(0, 30, 170), CRGB(20, 210, 255), w * w2 * 1.3f), 0.3f + 0.6f * w);
      return melangeCoul(q, CRGB(230, 250, 255), powf(w * w2, 6)); }
    case 5: return CHSV((uint8_t)(fract(ts * 0.07f + u * 0.7f + H * 0.35f) * 255), 225, 215);                     // arc-en-ciel sur tout le corps
    case 6: { float y = fract(ts * 0.4f), o = (H * 2 + x) / 3.2f, d = y * 1.3f - o;                               // néon qui monte du socle à l'auréole
      return fois(c, 0.1f + (d > 0 && d < 0.35f ? (1 - d / 0.35f) * (1 - d / 0.35f) : 0)); }
    default: { float s = scintille(i + z * 50, ts, 0.38f);                                                       // ciel étoilé
      return melangeCoul(CRGB(4, 10, 46), hasard01(i, 3) < 0.3f ? CRGB(255, 205, 130) : CRGB(215, 228, 255), s); }
  }
}
static CRGB __attribute__((noinline)) ambianceB(uint8_t choix, int i, float u, uint8_t z, float ts, CRGB c) {
  float x = fabsf(u - 0.5f) * 2, H = hauteur(z);
  switch (choix) {
    case 8: { CRGB q(2, 12, 4);                                                                                  // trois lucioles qui se promènent
      for (int k = 0; k < 3; k++) { float p = 0.5f + 0.48f * sinf(ts * (0.5f + 0.17f * k) + k * 2 + z) * cosf(ts * 0.23f * (k + 1) + k);
        float l = 0.35f + 0.65f * fmaxf(0, sinf(ts * (1.3f + 0.4f * k) + k)); q += fois(CRGB(200, 255, 40), bosse(u, p, 0.09f) * l); }
      return q; }
    case 9: { float a = sinf(u * 8 + ts * 1.3f) + sinf(u * 5 - ts * 1.9f + H * 3) + sinf((u + H) * 3 + ts * 0.7f);       // plasma autour de sa couleur
      CHSV h = rgb2hsv_approximate(c); return CHSV((uint8_t)(h.hue + (int)(a * 22)), 240, (uint8_t)(150 + 35 * a)); }
    case 10: { float g = fminf(1, fmaxf(0, u + 0.25f * sinf(ts * 0.5f + H)));                                     // coucher de soleil
      CRGB q = g < 0.5f ? melangeCoul(CRGB(110, 0, 160), CRGB(255, 40, 70), g * 2) : melangeCoul(CRGB(255, 40, 70), CRGB(255, 165, 20), g * 2 - 1);
      return fois(q, 0.55f + 0.25f * sinf(ts * 0.9f + u * 3)); }
    case 11: { float p = fract(ts * 0.23f + H * 0.15f) * 1.3f - 0.15f, q = 0;                                     // deux comètes qui se croisent
      float d1 = p - u, d2 = u - (1 - p);
      if (d1 > 0 && d1 < 0.4f) q += (1 - d1 / 0.4f) * (1 - d1 / 0.4f); if (d2 > 0 && d2 < 0.4f) q += (1 - d2 / 0.4f) * (1 - d2 / 0.4f);
      return melangeCoul(fois(c, 0.16f + q), CRGB(255, 250, 235), (q - 0.75f) * 3); }
    case 12: { float b = fract(ts * 0.95f) / 0.95f - x * 0.08f - fabsf(H - 0.5f) * 0.12f;                         // cœur : boum-boum, du torse vers le reste
      float k = (b > 0) * expf(-fmaxf(0, b) * 9) + 0.65f * (b > 0.24f) * expf(-fmaxf(0, b - 0.24f) * 9);
      return fois(melangeCoul(c, CRGB(255, 20, 70), 0.55f), 0.12f + 0.88f * fminf(1, k)); }
    case 13: { CRGB q = fois(CRGB(20, 60, 190), 0.18f);                                                          // gouttes et leurs ronds dans l'eau
      for (int k = 0; k < 3; k++) { float a = ts * 0.55f + k * 0.33f + H * 0.2f, f = fract(a), o = hasard01((uint32_t)a * 7 + k, z);
        q += fois(CRGB(110, 210, 255), bosse(fabsf(u - o), f * 0.45f, 0.07f) * (1 - f)); }
      return q; }
    case 14: { float a = fract(u + ts * 0.12f), k = 0.5f + 0.5f * cosf(a * 6.283f);                               // deux couleurs opposées qui tournent
      CHSV h = rgb2hsv_approximate(c); return fois(melangeCoul(c, CHSV(h.hue + 128, 235, 255), lisse(k)), 0.4f + 0.4f * fabsf(2 * k - 1)); }
    default: { float f = bruit01(ts * 1.9f, H * 9), l = 0.35f + 0.65f * f;                                        // bougies
      return fois(melangeCoul(CRGB(255, 70, 5), CRGB(255, 170, 60), l * (1 - x * 0.7f)), l * (1 - 0.55f * x)); }
  }
}
static inline CRGB ambianceLed(uint8_t choix, int i, float u, uint8_t z, float ts, CRGB c) {
  return choix < 8 || choix == 255 ? ambianceA(choix, i, u, z, ts, c) : ambianceB(choix, i, u, z, ts, c);
}
static inline float placeLed(int i, int n) { return n > 1 ? (float)i / (n - 1) : 0.5f; }
// Secondes de l'horloge commune, ramenées sur une heure (au-delà, un float n'est plus assez précis : ça saccaderait)
static inline float secondes(const Monde& m, uint32_t t) { return ((t + m.decal) % 3600000UL) / 1000.0f; }

static void ambiance(CRGB* p, int n, uint8_t z, const Monde& m, uint32_t t) {
  float ts = secondes(m, t), fondu = (t - m.choixMs) / 1500.0f, age = (float)(t - m.coulMs);
  for (int i = 0; i < n; i++) {
    float u = placeLed(i, n), x = fabsf(u - 0.5f) * 2;
    CRGB c = age > 1500 ? m.coul : melangeCoul(m.coulAvant, m.coul, lisse((age - x * 600 - fabsf(hauteur(z) - 0.5f) * 500) / 300));
    p[i] = ambianceLed(m.choix, i, u, z, ts, c);
    if (fondu < 1) p[i] = melangeCoul(ambianceLed(m.choixAvant, i, u, z, ts, c), p[i], lisse(fondu));
  }
}

// Effets 7 à 12 de l'appli : une ambiance fixe, à la couleur de la zone
static void effetChoisi(CRGB* p, int n, uint8_t z, uint8_t effet, CRGB c, const Monde& m, uint32_t t) {
  static const uint8_t AMB[LED_DERNIER - LED_VIVANT] = {3, 4, 2, 11, 7, 12};   // flammes, océan, aurore, comètes, étoiles, cœur
  if (effet <= LED_VIVANT || effet > LED_DERNIER) return;
  for (int i = 0; i < n; i++) p[i] = ambianceLed(AMB[effet - LED_VIVANT - 1], i, placeLed(i, n), z, secondes(m, t), c);
}

// ------------------------------------------------------------------ animations
// Retourne false si rien de spécial (on garde l'ambiance)
static bool animation(CRGB* p, int n, uint8_t z, const Visage& v, uint32_t t, CRGB c) {
  float ta = (float)(t - v.debut), D = (float)v.duree;
  if (v.anim == ANIM_AUCUNE || ta >= D) return false;
  float u0 = D > 0 ? ta / D : 0, ts = ta / 1000.0f;
  float env = lisse(ta / 250.0f) * lisse((D - ta) / 300.0f);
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
        q = melangeCoul(q, CRGB(255, 250, 230), scintille(i, ts, 0.3f, 3)); break; }
      case ANIM_LARMES: case ANIM_PLUIE: {
        if (v.anim == ANIM_PLUIE && u0 > 0.6f) { q = CHSV((uint8_t)(i * 255 / (n ? n : 1) + ta * 0.1f), 255, 230); break; }   // arc-en-ciel après la pluie
        q = fois(CRGB(30, 70, 200), 0.15f);
        float goutte = hasard01(i, (uint32_t)(ta / 300) + g);                  // gouttes qui tombent par-ci par-là
        if (goutte < 0.12f) q += fois(CRGB(140, 200, 255), 1 - fmodf(ta, 300) / 300); break; }
      case ANIM_COLERE: q = melangeCoul(CRGB(110, 0, 0), CRGB(255, 45, 0), 1.3f * bruit01(i * 0.7f, ts * 5)); break;
      case ANIM_DODO: case ANIM_BAILLE: q = fois(CRGB(20, 50, 140), 0.1f + 0.1f * sinf(ts * 1.2f)); break;
      case ANIM_NEIGE: q = melangeCoul(CRGB(14, 30, 70), CRGB(255, 255, 255), scintille(i, ts, 0.4f, 1.6f)); break;
      case ANIM_NOEL: q = ((i + (int)(ta / 400)) & 1) ? CRGB(220, 20, 20) : CRGB(20, 180, 40); q = melangeCoul(q, CRGB(255, 220, 120), scintille(i, ts, 0.2f, 2)); break;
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
      case ANIM_HALLOWEEN: q = (inoise8(i * 50, ta / 3) > 140) ? fois(CRGB(255, 90, 0), 0.6f + 0.4f * bruit01(i * 0.8f, ts * 6)) : CRGB(80, 0, 120); break;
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
      case ANIM_ECLIPSE: { float k = fabsf(u0 - 0.5f) * 2; q = fois(CRGB(255, 180, 40), k * k); if (k < 0.15f) q = melangeCoul(q, CRGB(255, 240, 220), scintille(i, ts, 0.5f, 3)); break; }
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
      case ANIM_BOULE_NEIGE: q = melangeCoul(CRGB(12, 30, 80), CRGB(255, 255, 255), scintille(i, ts, 0.5f, 2)); break;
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

// ------------------------------------------------------------------ couches par-dessus
// La voix : elle naît au milieu du torse, file vers les côtés, puis descend dans le socle (mémoire m.hist)
static void coucheVoix(CRGB* p, int n, uint8_t z, const Monde& m, const Visage& v, uint32_t t) {
  float force = m.parle; if (force < 0.01f) return;
  CHSV h = rgb2hsv_approximate(m.coul); CRGB c2 = CHSV(h.hue + 38, 240, 255);
  bool anime = v.anim != ANIM_AUCUNE && t - v.debut < v.duree;
  uint8_t genre = m.phrase % 3;                                              // un dessin différent à chaque phrase
  for (int i = 0; i < n; i++) {
    float x = fabsf(placeLed(i, n) - 0.5f) * 2;
    float retard = z == Z_TORSE ? x * 9 : 10 + x * 12;                       // en pas de 20 ms
    int k = (int)retard; float L = m.hist[k] + (m.hist[k + 1] - m.hist[k]) * (retard - k);
    CRGB q;
    if (z == Z_TORSE && genre == 0) {                                        // vumètre : plus il parle fort, plus il s'ouvre
      float bord = m.voix * 1.1f - x;
      q = bord > 0 ? melangeCoul(m.coul, c2, x) : fois(m.coul, 0.07f);
      if (bord > 0 && bord < 0.14f) q = melangeCoul(q, CRGB::White, 0.6f);
      q = fois(q, bord > 0 ? 0.45f + 0.55f * m.voix : 1);
    } else if (z == Z_TORSE && genre == 1) q = fois(melangeCoul(m.coul, c2, x), 0.06f + 0.94f * L * L);      // chaque syllabe est une onde
    else if (z == Z_TORSE) {                                                 // des barres, comme sa bouche en égaliseur
      float b = m.voix * (0.55f + 0.65f * bruit01((i / 3) * 1.7f, t * 0.007f));
      q = fois((i / 3) & 1 ? m.coul : c2, 0.06f + 0.94f * b * b);
    } else q = anime ? fois(p[i], 0.25f + 0.75f * L) : fois(melangeCoul(c2, m.coul, x), 0.07f + 0.9f * L * L);   // une animation garde le socle
    p[i] = melangeCoul(p[i], q, force);
  }
}

// Jeux tactiles : ce que le cerveau vient de jouer comme bruit (JeuSon)
static void coucheJeu(CRGB* p, int n, uint8_t z, const Monde& m, uint32_t t) {
  if (!m.evt) return;
  float a = (float)(t - m.evtMs); CRGB c; float duree = 650;
  switch (m.evt) {
    case SJ_NOTE0: c = CRGB(20, 90, 255); break;                              // les couleurs des trois écrans
    case SJ_NOTE1: c = CRGB(255, 20, 50); break;
    case SJ_NOTE2: c = CRGB(255, 190, 0); break;
    case SJ_BIP: c = CRGB(90, 160, 255); break;
    case SJ_PARTEZ: case SJ_ATTRAPE: c = CRGB(40, 255, 90); break;
    case SJ_CADEAU: c = CRGB(255, 200, 40); break;
    case SJ_BULLE: c = CHSV((uint8_t)(m.evtSeq * 47), 220, 255); duree = 350; break;
    case SJ_FAUX: case SJ_RATE: c = CRGB(255, 30, 10); duree = 900; break;
    case SJ_MENU: case SJ_BRAVO: case SJ_PALIER: case SJ_FIN: duree = 2000; break;
    case SJ_RECORD: duree = 4000; break;
    default: return;                                                         // lutin qui sort : surprise, on ne dit rien
  }
  if (a >= duree) return;
  float k = 1 - a / duree;
  for (int i = 0; i < n; i++) {
    float x = fabsf(placeLed(i, n) - 0.5f) * 2;
    if (duree >= 2000) {                                                     // la fête : arc-en-ciel et confettis
      CRGB q = CHSV((uint8_t)(i * 9 + a * 0.2f + hauteur(z) * 90), 235, 255);
      q = melangeCoul(q, CRGB::White, scintille(i, a / 1000, 0.45f, 3)); p[i] = melangeCoul(p[i], q, fminf(1, k * 3) * fminf(1, a / 80));
    } else if (m.evt == SJ_FAUX || m.evt == SJ_RATE) p[i] = melangeCoul(p[i], fois(c, 0.5f * k), fminf(1, k * 2));   // doux : pas une punition
    else p[i] = melangeCoul(p[i], c, k * lisse((a / 160 - x) * 3 + 1));      // la couleur s'ouvre depuis le milieu
  }
}

// Dessine une zone (n LED). Appeler avancer() une fois par image avant les zones.
static void dessiner(CRGB* p, int n, uint8_t z, const Visage& v, const Monde& m, uint32_t t) {
  if (n <= 0) return;
  bool visage = v.vuMs && t - v.vuMs <= 5000;
  float ts = secondes(m, t), H = hauteur(z);
  if (!visage && !m.la) {                                    // ni visage ni cerveau : douce respiration bleue
    for (int i = 0; i < n; i++) p[i] = fois(CRGB(40, 190, 255), 0.2f + 0.15f * sinf(ts * 1.1f));
  } else {
    ambiance(p, n, z, m, t);
    if (visage) animation(p, n, z, v, t, m.coul);
    float pres = m.presence * fminf(1, fmaxf(0, (3200 - m.dist) / 2500));    // 0 = loin ou personne, 1 = à 70 cm
    float fond = m.la && v.expr != EXPR_ENDORMI ? 0.8f + 0.2f * pres : 1;
    if (fond < 0.995f) for (int i = 0; i < n; i++) p[i] = fois(p[i], fond);
    // Le regard : de la lumière du côté où Claudy regarde, plus large et plus forte quand on approche
    if (z <= Z_TORSE && visage && (v.regardX || pres > 0.05f)) {
      float g = 0.5f + v.regardX / 220.0f, coeur = 1;
      if (pres > 0.9f) { float b = fract(ts * 1.1f); coeur = 0.55f + 0.45f * (expf(-b * 7) + 0.7f * (b > 0.25f) * expf(-fmaxf(0, b - 0.25f) * 7)); }   // tout près : son cœur bat
      for (int i = 0; i < n; i++) p[i] += fois(m.coul, (0.3f + 0.45f * pres) * coeur * bosse(placeLed(i, n), g, 0.28f + 0.2f * pres));
    }
    if (m.bruit > 0.01f) {                                   // bruitage : tout vibre avec le son, un éclat au milieu
      for (int i = 0; i < n; i++) { float x = fabsf(placeLed(i, n) - 0.5f) * 2, L = m.hist[(int)(x * 6) + (z == Z_TORSE ? 0 : 5)];
        p[i] = fois(p[i], 1 - m.bruit * 0.55f * (1 - L)); p[i] += fois(m.coul, m.bruit * 0.45f * L * (1 - x)); }
    }
    if (z != Z_AUREOLE) coucheVoix(p, n, z, m, v, t);
    if (m.fete > 0.01f) {                                    // party : tout le corps sur le même temps (112 par minute), en douceur
      float b = fract(ts * 1.8667f - H * 0.12f), k = expf(-b * 3.5f);
      for (int i = 0; i < n; i++) { p[i] = fois(p[i], 1 - m.fete * 0.4f * (1 - k));
        p[i] = melangeCoul(p[i], CRGB(255, 245, 225), m.fete * scintille(i + z * 40, ts, 0.16f, 2.5f)); }
    }
    coucheJeu(p, n, z, m, t);
  }
  if (m.accueilMs && t - m.accueilMs < ACCUEIL_MS) {         // bonjour ! une vague dorée monte du socle à l'auréole
    float y = (t - m.accueilMs) / (float)ACCUEIL_MS * 1.7f - 0.2f;
    for (int i = 0; i < n; i++) { float o = H * 0.8f + 0.25f * fabsf(placeLed(i, n) - 0.5f) * 2;
      p[i] = melangeCoul(p[i], CRGB(255, 200, 90), bosse(o, y, 0.35f)); }
  }
  uint32_t age = t - m.naissance;
  if (m.naissance && age < MONTEE_MS) {                      // allumage : il se remplit de lumière, de bas en haut
    float y = age / (float)MONTEE_MS * 1.5f;
    for (int i = 0; i < n; i++) { float d = y - H * 0.8f - 0.35f * fabsf(placeLed(i, n) - 0.5f) * 2;
      p[i] = melangeCoul(fois(p[i], lisse(d * 6)), CRGB(235, 245, 255), bosse(d, 0.06f, 0.1f)); }
  }
  // Clignement : l'auréole cligne avec les yeux
  if (z == Z_AUREOLE && t - v.clignMs < 220) for (int i = 0; i < n; i++) p[i].nscale8(40);
  // Tapotement sur un œil : petite onde blanche
  if (t - v.tapotMs < 400) { float k = 1 - (t - v.tapotMs) / 400.0f; for (int i = 0; i < n; i++) p[i] += fois(CRGB::White, 0.5f * k); }
}

// L'auréole ne peut pas bouger pendant un son (ça grésille dans l'ampli) : une belle image fixe, à sa couleur
static void figee(CRGB* p, int n, const Monde& m) {
  for (int i = 0; i < n; i++) { float x = fabsf(placeLed(i, n) - 0.5f) * 2; p[i] = fois(melangeCoul(m.coul, CRGB::White, 0.35f * (1 - x)), 0.85f - 0.35f * x); }
}

}  // namespace lumieres
