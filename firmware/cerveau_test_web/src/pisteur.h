// =====================================================================
//  pisteur.h — qui est devant Claudy, et où exactement (22 déc.)
//
//  Le LD2450 donne jusqu'à 3 points 10 fois par seconde, mais bruts : un point
//  saute de quelques centimètres, change de numéro, disparaît une trame quand la
//  personne ne bouge plus. Ici chaque personne devient une PISTE suivie dans le temps :
//   - un point n'est une personne qu'après 4 trames (un reflet isolé ne compte pas)
//   - une piste garde son identité même si le radar change le numéro du point
//   - une personne qui ne bouge plus reste là 4 s sans mesure, puis elle est oubliée
//   - position lissée : très stable quand on est immobile, rapide quand on marche
//   - l'angle est vu de l'axe du COU (le radar est 58 mm devant), sinon il est faux de près
//   - Claudy garde la même personne : il ne change que si une autre est nettement plus proche
//   - un point figé au millimètre depuis 20 s (veste sur une chaise) ne compte plus
//   - si quelqu'un bouge, un point figé depuis 2,5 s ou collé au torse passe après lui
//   - tout nouveau point (démarrage, saut du radar, arrivée) doit prouver qu'il est vivant avant que Claudy le regarde
//   - la CAMÉRA, quand elle voit un visage, corrige l'angle et garde la personne immobile
//
//  Aucune dépendance Arduino : testé sur PC par test/test_pisteur.cpp.
// =====================================================================
#pragma once
#include <math.h>
#include <stdint.h>

namespace pisteur {

const int   NP = 4;                    // pistes en même temps (3 points radar + 1 vue par la caméra seule)
const float DEPORT = 58;               // mm : l'axe du cou est derrière le radar
const float ANGLE_MAX = 65;            // degrés : au-delà le LD2450 n'est plus fiable (±60° annoncés)
const float SAUT_MAX = 450;            // mm : plus loin que ça, ce n'est pas la même personne
const int   CONFIRME = 4;              // trames avant de croire à une personne
const uint32_t OUBLI_MS = 4000;        // personne confirmée sans aucune mesure
const int NH = 24;                     // mémoire des angles radar (2,4 s) : l'image de la caméra a du retard
const float MARCHE = 350;              // mm/s : au-dessus, la personne marche vraiment
const uint32_t VIDE_MS = 500;          // plus mesurée depuis ça : une personne visible passe devant
const uint32_t DOUTE_MS = 2500;        // figée depuis ça : quelqu'un qui bouge passe devant
const float COLLE = 450;               // mm : si près, c'est une main ou un reste d'écho : quelqu'un d'autre qui bouge passe devant
const uint32_t FIGE_MS = 20000;        // point rigoureusement immobile : un meuble, pas quelqu'un
const uint32_t VISAGE_MS = 3000;       // un visage vu il y a moins longtemps : la caméra confirme

const float AILLEURS = 700;            // mm : un point qui naît moins loin que ça de la personne suivie est encore elle ; sinon il faut une preuve
const uint32_t PREUVE_MS = 2500;       // preuve : il a bougé (même de quelques mm) pendant ce temps en tout...
const float PREUVE_PAS = 400;          // ... ou il s'est vraiment déplacé de tant (mm)

const float ANGLE_AUTRE = 24;          // degrés (écart radar/visage de la même personne : jusqu'à 21° mesurés) : un visage plus loin que ça du point radar, c'est quelqu'un d'autre que ce point...
const float DIST_AUTRE = 1.6f;         // ... ou un visage tant de fois plus loin (ou plus près) que lui
const float BIAIS_PAS = 500;           // mm : la correction de la caméra vaut pour cette place, pas plus loin
const float AUTRE_PAS = 700;           // mm : ce point est de nouveau cru s'il s'est déplacé de tant

struct Point { float x, y; };          // mm, x sur le côté, y devant (repère du radar)

struct Piste {
  bool prise = false, sure = false;
  uint8_t id = 0;
  float x = 0, y = 0;                  // position lissée
  float vx = 0, vy = 0;                // mm/s, lissée
  float brutX = 0, brutY = 0;          // dernière mesure, remise droite (decalage)
  float srcX = 0, srcY = 0;            // la même, telle que le radar l'a donnée
  float biais = 0;                     // degrés : écart caméra - radar, ajouté aux mesures du radar
  float biX = 0, biY = 0;              // où était le point du radar à ce moment-là
  int vues = 0;
  bool doute = false; float neX = 0, neY = 0; uint32_t vieMs = 0;   // pas encore cru
  bool autre = false; float auX = 0, auY = 0;     // la caméra voit la personne ailleurs : ce point est autre chose
  uint32_t vuMs = 0, radarMs = 0, bougeMs = 0, visageMs = 0;
  bool visage = false;
  // visage vu : la direction est fixée par la caméra, le radar ne sert plus qu'à voir un vrai départ
  bool ancre = false; float ancreDeg = 0, ancreX = 0, ancreY = 0; uint32_t partMs = 0;
  float hA[NH] = {}; uint32_t hT[NH] = {}; uint8_t hN = 0;   // angle brut du radar (degrés, axe du cou) et son heure
};

inline float borne(float v, float a, float b) { return v < a ? a : v > b ? b : v; }

class Pisteur {
 public:
  float portee = 2500;                 // mm : au-delà on ne s'intéresse pas (réglable)
  Piste p[NP];
  float decalage = 0;                  // degrés : radar monté de travers par rapport à la tête, réglé à la main (c=camera&dec=)
  int suivie = -1;                     // piste regardée, -1 = personne

  void oublier() { for (auto& q : p) q = Piste(); suivie = -1; dernierMs = 0; }   // la base a tourné : tout a bougé

  // une trame du radar : n points valables, à l'instant ms
  void trame(const Point* m, int n, uint32_t ms) {
    float dt = tMs ? borne((ms - tMs) / 1000.0f, 0.02f, 0.5f) : 0.1f;
    tMs = ms;
    bool pris[8] = {};
    if (n > 8) n = 8;
    for (int k = 0; k < n; k++) pris[k] = !recevable(m[k]);
    bool mesuree[NP] = {};
    // chaque piste prend le point le plus proche d'elle, en commençant par la paire la plus serrée
    for (;;) {
      int bi = -1, bk = -1; float bd = SAUT_MAX;
      for (int i = 0; i < NP; i++) if (p[i].prise && !mesuree[i]) for (int k = 0; k < n; k++) if (!pris[k]) {
        Point c = droit(m[k]);
        float d = hypotf(c.x - p[i].x - p[i].vx * dt, c.y - p[i].y - p[i].vy * dt);
        if (d < bd) { bd = d; bi = i; bk = k; }
      }
      if (bi < 0) break;
      mesuree[bi] = pris[bk] = true;
      mesurer(p[bi], m[bk], dt, ms);
    }
    for (int k = 0; k < n; k++) if (!pris[k]) naitre(m[k], ms);
    for (int i = 0; i < NP; i++) if (p[i].prise && !mesuree[i]) { p[i].vx *= 0.7f; p[i].vy *= 0.7f; }
    entretenir(ms);
  }

  // un visage vu par la caméra : angle depuis l'axe du corps (degrés), distance estimée (mm)
  // ageMs = temps écoulé depuis la photo : on compare avec l'endroit où était la personne à ce moment-là
  void visage(float deg, float dist, uint32_t ms, uint32_t ageMs = 0) {
    int b = -1; float be = ANGLE_AUTRE;
    for (int i = 0; i < NP; i++) if (p[i].prise) {
      float brut;
      float e = fabsf((avant(p[i], ms - ageMs, brut) ? brut + p[i].biais : angle(i)) - deg);
      if (p[i].ancre) e = fminf(e, fabsf(p[i].ancreDeg - deg));
      if (ailleurs(i, e, dist, ms)) continue;
      if (e < be) { be = e; b = i; }
    }
    float r = b >= 0 ? distance(b) : dist;
    float a = deg / 57.2958f;
    float x = r * sinf(a), y = r * cosf(a) - DEPORT;
    if (b < 0) {
      if (dist > portee * 1.15f) return;
      b = libre(); if (b < 0) return;
      p[b] = Piste(); p[b].prise = true; p[b].id = ++compteur; p[b].x = x; p[b].y = y; p[b].vues = CONFIRME - 2;
      p[b].brutX = p[b].brutY = 1e9f;
    } else {                           // la caméra est bien plus précise en angle, pas en distance
      Piste& q = p[b];
      if (q.brutX < 1e8f && ms - q.radarMs < 300) {    // le radar garde la vivacité, la caméra donne la justesse
        float brut;
        if (avant(q, ms - ageMs, brut)) {
          // l'écart n'est corrigé que pour cette personne, à cette place. Le 24 déc. il allait de -7° à 20° selon l'endroit de la
          // chambre : en faire une moyenne pour tout le monde (22 déc.) ramenait la tête au centre pour quelqu'un à gauche
          q.biais = borne(q.biais + 0.7f * (deg - brut - q.biais), -ANGLE_AUTRE, ANGLE_AUTRE); q.biX = q.brutX; q.biY = q.brutY;
        }
      } else { q.x += 0.6f * (x - q.x); q.y += 0.6f * (y - q.y); }
    }
    Piste& q = p[b];
    q.autre = false;
    // mesuré le 24 déc. : visage à 1 m d'un côté, le radar suit autre chose à 50 cm de l'autre ; le cou y revenait après 3 s.
    // Deux images d'accord : ce que le radar suivait n'est pas la personne
    if (q.vues + 1 >= CONFIRME && (!q.radarMs || ms - q.radarMs > 300)) for (int i = 0; i < NP; i++) {
      float e = fabsf(angle(i) - deg);
      if (i != b && p[i].prise && !p[i].visage && ailleurs(i, e, dist, ms)) { p[i].autre = true; p[i].auX = p[i].x; p[i].auY = p[i].y; }
    }
    if (hypotf(q.vx, q.vy) < MARCHE || !q.radarMs || ms - q.radarMs > 300) {   // en marche, la photo a déjà 1 s : trop tard
      q.ancreDeg = q.ancre && fabsf(deg - q.ancreDeg) < 3 ? q.ancreDeg + 0.5f * (deg - q.ancreDeg) : deg;
      q.ancre = true; q.ancreX = q.x; q.ancreY = q.y; q.partMs = 0;
    }
    if (++q.vues >= CONFIRME) q.sure = true;
    q.vuMs = q.bougeMs = q.visageMs = ms; q.visage = true; q.doute = false;
    entretenir(ms);
  }

  void entretenir(uint32_t ms) {       // oublie les absents, choisit la personne regardée
    for (int i = 0; i < NP; i++) {
      Piste& q = p[i];
      if (!q.prise) continue;
      if (q.visage && ms - q.visageMs > VISAGE_MS) q.visage = q.ancre = false;
      if (ms - q.vuMs > (q.sure ? OUBLI_MS : q.visage ? VISAGE_MS : 350)) { q = Piste(); if (suivie == i) suivie = -1; }
    }
    bool vif = false;                  // quelqu'un bouge, au-delà de COLLE
    for (int i = 0; i < NP; i++) if (valable(i, ms) && ms - p[i].bougeMs < 1000 && distance(i) > COLLE) vif = true;
    int b = -1; float bs = 1e9f;
    for (int i = 0; i < NP; i++) {
      if (!valable(i, ms)) continue;
      float s = distance(i) - (i == suivie ? 500 : 0) - (p[i].visage ? 1200 : 0) + (!p[i].visage && ms - p[i].vuMs > VIDE_MS ? 5000 : 0);
      if (vif && !p[i].visage && (distance(i) < COLLE || ms - p[i].bougeMs > DOUTE_MS)) s += 5000;
      if (s < bs) { bs = s; b = i; }
    }
    // la piste quittée était vide et tout près de la nouvelle : même personne, le radar a sauté
    if (suivie >= 0 && b >= 0 && b != suivie && ms - p[suivie].vuMs > VIDE_MS &&
        hypotf(p[suivie].x - p[b].x, p[suivie].y - p[b].y) < 1000) p[suivie] = Piste();
    suivie = b;
    if (b >= 0) { dernierX = p[b].x; dernierY = p[b].y; dernierMs = ms ? ms : 1; }
  }

  bool valable(int i, uint32_t ms) const {
    return p[i].prise && p[i].sure && !p[i].doute && !p[i].autre && (ms - p[i].bougeMs < FIGE_MS || p[i].visage);
  }
  float angle(int i) const { return p[i].ancre ? p[i].ancreDeg : atan2f(p[i].x, p[i].y + DEPORT) * 57.2958f; }   // vu de l'axe du cou
  float distance(int i) const { return hypotf(p[i].x, p[i].y + DEPORT); }

  // angle brut du radar au moment t : moyenne des mesures à 250 ms près (une seule est trop bruitée)
  static bool avant(const Piste& q, uint32_t t, float& a) {
    float somme = 0; int n = 0;
    for (int k = 0; k < NH; k++) if (q.hT[k] && (q.hT[k] > t ? q.hT[k] - t : t - q.hT[k]) <= 250) { somme += q.hA[k]; n++; }
    if (n) a = somme / n;
    return n > 0;
  }

 private:
  uint32_t tMs = 0;
  uint8_t compteur = 0;
  float dernierX = 0, dernierY = 0; uint32_t dernierMs = 0;   // où était la personne suivie, et quand (0 = jamais)

  bool ailleurs(int i, float ecart, float dist, uint32_t ms) const {     // ce point radar ne peut pas être ce visage
    if (!p[i].radarMs || ms - p[i].radarMs > 300) return false;
    float r = dist / distance(i);
    return ecart > ANGLE_AUTRE || r > DIST_AUTRE || r < 1 / DIST_AUTRE;
  }
  bool recevable(const Point& m) const {
    if (m.y < 60) return false;
    if (hypotf(m.x, m.y) > portee * (suivie >= 0 ? 1.15f : 1.0f)) return false;   // marge : ne clignote pas à la limite
    return fabsf(atan2f(m.x, m.y)) * 57.2958f < ANGLE_MAX;
  }
  int libre() const { for (int i = 0; i < NP; i++) if (!p[i].prise) return i; return -1; }
  void naitre(const Point& src, uint32_t ms) {
    Point m = droit(src);
    int i = libre(); if (i < 0) return;
    p[i] = Piste(); p[i].prise = true; p[i].id = ++compteur; p[i].x = p[i].brutX = m.x; p[i].y = p[i].brutY = m.y;
    p[i].srcX = src.x; p[i].srcY = src.y; p[i].vues = 1; p[i].vuMs = p[i].radarMs = p[i].bougeMs = ms;
    p[i].neX = m.x; p[i].neY = m.y;
    // mesuré le 24 déc. : matt passe tout près, le radar le perd et saute sur un point figé 30 s ; le cou y revenait. Même chose juste après un démarrage
    p[i].doute = !(dernierMs && ms - dernierMs < FIGE_MS && hypotf(m.x - dernierX, m.y - dernierY) < AILLEURS);
  }
  Point droit(const Point& m) const {    // point remis droit, autour de l'axe du cou
    float d = hypotf(m.x, m.y + DEPORT), a = atan2f(m.x, m.y + DEPORT) + decalage / 57.2958f;
    return {d * sinf(a), d * cosf(a) - DEPORT};
  }
  void mesurer(Piste& q, const Point& src, float dt, uint32_t ms) {
    Point m = droit(src);
    // filtre « 1 euro » : il coupe bas à l'arrêt (stable) et s'ouvre avec la vitesse (pas de retard)
    float kv = dt / (dt + 0.25f);      // vitesse lissée
    q.vx += kv * ((m.x - q.brutX) / dt - q.vx);
    q.vy += kv * ((m.y - q.brutY) / dt - q.vy);
    if (q.brutX > 1e8f) q.vx = q.vy = 0;
    float vit = hypotf(q.vx, q.vy);    // sous 150 mm/s c'est du bruit, pas quelqu'un qui marche
    float coupure = 0.5f + 0.008f * (vit > 150 ? vit - 150 : 0);   // Hz : 0,5 immobile, ~3,4 à 0,5 m/s
    float k = dt / (dt + 1.0f / (6.2832f * coupure));
    if (ms - q.visageMs > 2000 && hypotf(m.x - q.biX, m.y - q.biY) > BIAIS_PAS) q.biais *= 1 - dt / 2;   // il a changé de place sans qu'on voie son visage : la correction s'efface
    float bx = m.x, by = m.y;
    if (q.biais != 0) {                // même distance, angle corrigé par la caméra
      float d = hypotf(m.x, m.y + DEPORT), a = atan2f(m.x, m.y + DEPORT) + q.biais / 57.2958f;
      bx = d * sinf(a); by = d * cosf(a) - DEPORT;
    }
    q.x += k * (bx - q.x); q.y += k * (by - q.y);
    if (q.ancre) {                     // parti pour de bon : vite, loin de là où on a vu son visage, et 0,3 s de suite
      if (vit > MARCHE && hypotf(q.x - q.ancreX, q.y - q.ancreY) > 200) { if (!q.partMs) q.partMs = ms; else if (ms - q.partMs >= 300) q.ancre = false; }
      else q.partMs = 0;
    }
    if (src.x != q.srcX || src.y != q.srcY) q.bougeMs = ms;
    if (q.autre && hypotf(m.x - q.auX, m.y - q.auY) > AUTRE_PAS) q.autre = false;
    if (q.doute) {
      if (ms - q.bougeMs < 500) q.vieMs += (uint32_t)(dt * 1000);
      if (q.vieMs >= PREUVE_MS || hypotf(m.x - q.neX, m.y - q.neY) > PREUVE_PAS) q.doute = false;
    }
    q.srcX = src.x; q.srcY = src.y; q.brutX = m.x; q.brutY = m.y;
    q.hA[q.hN] = atan2f(m.x, m.y + DEPORT) * 57.2958f; q.hT[q.hN] = ms; q.hN = (q.hN + 1) % NH;
    q.vuMs = q.radarMs = ms;
    if (++q.vues >= CONFIRME) q.sure = true;
  }
};

// ---------------- le cou : part vite, suit sans à-coups, s'arrête net ----------------
// Avant : attendre 0,6 s hors de la zone morte, faire UN pas, recommencer (saccadé, en retard).
// Maintenant : dès que la personne sort de la zone, il la suit en continu jusqu'à être en face.
class SuiviCou {
 public:
  bool enRoute = false;
  // a = angle de la personne, cou = angle demandé au cou, zone = zone morte réglée, dist en mm
  // rend true quand il faut donner l'ordre a au cou
  // visage = la caméra vient de voir le visage de cette personne
  bool pas(float a, float cou, float zone, float dist, uint32_t ms, bool visage = true) {
    // mesuré le 24 déc. : une main tout près, sans visage, et le cou balayait 40° toutes les 2 à 3 s.
    // Si près, le radar passe de la main au bras et au torse : le cou attend que ça se pose.
    pres = !visage && dist < (pres ? COLLE + 100 : COLLE);
    if (!pres) poseMs = 0;
    else {
      if (!poseMs || fabsf(a - poseA) > POSE_DEG) { poseA = a; poseMs = ms ? ms : 1; }
      if (ms - poseMs < POSE_MS) { enRoute = false; horsMs = 0; return false; }
    }
    zone *= borne(900.0f / (dist < 1 ? 1 : dist), 1.0f, 1.5f);   // tout près, un petit geste fait un grand angle
    float e = fabsf(a - cou);
    if (!enRoute) {
      if (e <= zone) { horsMs = 0; return false; }
      if (!horsMs) horsMs = ms ? ms : 1;
      if (ms - horsMs < 80) return false;
      enRoute = true; pretMs = 0;
    }
    if (e < 1.5f) {
      if (!pretMs) pretMs = ms ? ms : 1;
      if (ms - pretMs > 500) { enRoute = false; horsMs = 0; }
      return false;
    }
    pretMs = 0;
    return true;
  }
  void stop() { enRoute = pres = false; horsMs = pretMs = poseMs = 0; }
 private:
  static constexpr float POSE_DEG = 8;             // degrés
  static constexpr uint32_t POSE_MS = 2000;
  uint32_t horsMs = 0, pretMs = 0, poseMs = 0;
  bool pres = false; float poseA = 0;
};

// Le geste : départ et freinage progressifs (rien ne claque), mais une vraie vitesse au milieu.
// Avant : 40 °/s constants, quelle que soit la distance à faire.
class GesteCou {
 public:
  float vmax, ACC;                     // °/s (réglable), °/s²
  float v = 0;
  GesteCou(float vm = 130, float acc = 700) : vmax(vm), ACC(acc) {}
  float pas(float pos, float cible, float dt) {   // rend la nouvelle position
    float e = cible - pos;
    if (fabsf(e) < 0.3f && fabsf(v) < 20) { v = 0; return cible; }
    float voulu = borne(sqrtf(2 * 0.5f * ACC * fabsf(e)), 0, borne(fabsf(e) * 9, 6, vmax));   // assez lent pour s'arrêter pile
    if (e < 0) voulu = -voulu;
    v += borne(voulu - v, -ACC * dt, ACC * dt);
    float p = pos + v * dt;
    if ((cible - p) * e <= 0) { v = 0; p = cible; }
    return p;
  }
};

// ---------------- la tête : un petit appoint, haut et bas ----------------
// Elle est lourde et peine à revenir vers l'avant : les yeux font déjà le haut et le bas, elle ne fait que les aider.
// Seulement un visage vu 2 fois au même endroit, nettement trop haut ou trop bas ; un geste toutes les 6 s au plus,
// 10° vers le haut (la butée de matt) et 7° vers le bas au plus, et droite après 8 s sans visage.
// « Tête chercheuse » (idée de matt, 24 déc.) : le radar sent quelqu'un mais la caméra ne voit aucun visage depuis 4 s, elle se
// lève une fois pour le chercher (adulte debout), et pas de nouveau avant 2 min. Visage trouvé : elle attend 30 s avant de redescendre.
class SuiviTete {
 public:
  static constexpr float ZONE = 6, PART = 0.6f, AMPLITUDE = 7, HAUT = 10, UTILE = 2;
  static constexpr uint32_t PAUSE_MS = 6000, RETOUR_MS = 8000, SUITE_MS = 4000;
  static constexpr uint32_t CHERCHE_MS = 4000, ENCORE_MS = 120000, TROUVE_MS = 30000;
  int8_t sens = 1;                     // 1 : un angle positif lève la tête
  // haut = hauteur du visage dans l'image (degrés, + au-dessus), tete = angle de la tête sur la photo
  bool visage(float haut, float tete, uint32_t ms, float& ordre) {
    if (cherche) { cherche = false; trouve = true; }
    n = n && ms - vuMs < SUITE_MS && fabsf(haut - avant) < 5 ? n + 1 : 1;
    vuMs = ms; avant = haut;
    if (n < 2 || fabsf(haut) <= ZONE || (gesteMs && ms - gesteMs < PAUSE_MS)) return false;
    float a = sens * borne(sens * tete + PART * haut, -AMPLITUDE, HAUT);
    if (fabsf(a - tete) < UTILE) return false;
    gesteMs = ms ? ms : 1; n = 0; mien = true; dernier = a; ordre = a;
    return true;
  }
  // pret = quelqu'un de vrai devant, à bonne distance, le cou ne tourne plus, la caméra répond ; visageMs = dernier visage vu (0 = jamais)
  bool chercher(bool pret, float tete, uint32_t visageMs, uint32_t ms, float& ordre) {
    if (!pret || fabsf(tete) > 1) { pretMs = 0; return false; }
    if (!pretMs) pretMs = ms ? ms : 1;
    if (ms - pretMs < CHERCHE_MS || (visageMs && ms - visageMs < CHERCHE_MS) || (gesteMs && ms - gesteMs < PAUSE_MS) || (chercheMs && ms - chercheMs < ENCORE_MS)) return false;
    chercheMs = gesteMs = ms ? ms : 1; vuMs = ms; n = 0; cherche = mien = true; trouve = false; pretMs = 0; dernier = ordre = sens * HAUT;
    return true;
  }
  bool enRecherche() const { return cherche; }
  void posee(float cible) { dernier = cible; }     // l'ordre vraiment donné, une fois dans les butées
  bool aMoi(float cible) const { return mien && fabsf(cible - dernier) < 0.2f; }   // penchée par le suivi, pas par matt ni un preset
  bool retour(float cible, uint32_t ms) {
    if (!mien || ms - vuMs < (trouve ? TROUVE_MS : RETOUR_MS) || ms - gesteMs < PAUSE_MS) return false;
    bool oui = aMoi(cible); stop();
    if (oui) gesteMs = chercheMs = ms ? ms : 1;       // pas de nouvelle recherche juste après être redescendue
    return oui;
  }
  void stop() { mien = cherche = trouve = false; n = 0; pretMs = 0; }
 private:
  bool cherche = false, trouve = false; uint32_t chercheMs = 0, pretMs = 0;
  bool mien = false; int n = 0; float avant = 0, dernier = 0; uint32_t vuMs = 0, gesteMs = 0;
};

}  // namespace pisteur
