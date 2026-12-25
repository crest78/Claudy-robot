// Test PC du suivi (aucune carte) :
//   g++ -std=c++17 -O2 -Wall -o /tmp/tp test/test_pisteur.cpp && /tmp/tp test/mesure_2026-12-22.csv test/mesure_2026-12-24.csv
// Rejoue 60 s mesurées sur le vrai Claudy (22 déc., 2,5 à 5 points par seconde, complétés à 10) dans l'ancien et le nouveau calcul,
// puis des cas fabriqués : bruit à 2 m, deux personnes, reflets, meuble, visage de la caméra.
#include "../src/pisteur.h"
#include <algorithm>
#include <cstdio>
#include <random>
#include <vector>
using namespace pisteur;

int rates = 0;
void verifier(bool ok, const char* quoi) { printf("%s %s\n", ok ? "OK  " : "RATÉ", quoi); if (!ok) rates++; }
struct Mes { uint32_t ms; float x, y; };
float angCou(float x, float y) { return atan2f(x, y + DEPORT) * 57.2958f; }

struct Moteur {                                    // cou : 40 °/s, butées ±40, comme rampe()
  float pos = 0, cible = 0;
  void avance(float dt) { float e = cible - pos, m = 40 * dt; pos += borne(e, -m, m); }
  void aller(float a) { cible = borne(a, -40, 40); }
};
struct Ancien {                                    // copie de suiviTrame() + radar() d'avant
  float sx = 0, sy = 0; bool a = false; uint32_t hors = 0; Moteur m; int ordres = 0;
  void trame(float x, float y) { if (!a) { sx = x; sy = y; a = true; } else { sx += .12f * (x - sx); sy += .12f * (y - sy); } }
  void cou(uint32_t ms) {
    float g = atan2f(sx, sy) * 57.2958f;
    if (fabsf(g - m.cible) > 8) { if (!hors) hors = ms; else if (ms - hors > 600) { hors = 0; m.aller(g); ordres++; } } else hors = 0;
  }
};
struct MoteurVif {                                 // cou pendant le suivi : GesteCou toutes les 20 ms
  float pos = 0, cible = 0; GesteCou g;
  void avance(float dt) { for (float t = 0; t < dt - 1e-4f; t += .02f) pos = g.pas(pos, cible, .02f); }
  void aller(float a) { cible = borne(a, -40, 40); }
};
struct Nouveau {
  Pisteur p; SuiviCou s; MoteurVif m;
  void cou(uint32_t ms, float zone = 4) {
    p.entretenir(ms);
    if (p.suivie < 0) { s.stop(); return; }
    float a = borne(p.angle(p.suivie), -40, 40);
    if (s.pas(a, m.cible, zone, p.distance(p.suivie), ms, p.p[p.suivie].visage)) m.aller(a);
  }
};
float mediane(std::vector<float> v, float q = 0.5f) { std::sort(v.begin(), v.end()); return v[(size_t)((v.size() - 1) * q)]; }

int main(int c, char** av) {
  std::vector<Mes> l;
  if (FILE* f = fopen(c > 1 ? av[1] : "test/mesure_2026-12-22.csv", "r")) {
    char b[200]; if (!fgets(b, 200, f)) return 1;
    unsigned ms; int x, y; while (fgets(b, 200, f)) if (sscanf(b, "%u,%d,%d", &ms, &x, &y) == 3) l.push_back({ms, (float)x, (float)y});
    fclose(f);
  }
  verifier(l.size() > 150, "mesure réelle lue");
  if (l.size() < 2) return 1;

  // 1) mesure réelle, remise à 10 trames/s ; erreur = cou réel - vraie direction de la personne
  {
    Ancien a; Nouveau n; std::vector<float> ea, en, la, ln; size_t k = 0; bool toujours = true;
    a.m.pos = a.m.cible = n.m.pos = n.m.cible = -11.5f;
    for (uint32_t ms = l[0].ms; ms < l.back().ms; ms += 100) {
      while (k + 2 < l.size() && l[k + 1].ms <= ms) k++;
      float u = (ms - l[k].ms) / (float)(l[k + 1].ms - l[k].ms);
      Point m{roundf(l[k].x + u * (l[k + 1].x - l[k].x)), roundf(l[k].y + u * (l[k + 1].y - l[k].y))};
      a.trame(m.x, m.y); n.p.trame(&m, 1, ms); a.cou(ms); n.cou(ms);
      a.m.avance(.1f); n.m.avance(.1f);
      if (ms < 3000) continue;                       // au démarrage, il faut 2,5 s pour croire quelqu'un qui bouge peu
      if (n.p.suivie < 0) toujours = false;
      float v = borne(angCou(m.x, m.y), -40, 40);
      (hypotf(m.x, m.y) < 700 ? ea : la).push_back(fabsf(a.m.pos - v));
      (hypotf(m.x, m.y) < 700 ? en : ln).push_back(fabsf(n.m.pos - v));
    }
    printf("     erreur du cou, plus de 70 cm : avant médiane %.1f° pire 10 %% %.1f° | après %.1f° / %.1f°\n", mediane(la), mediane(la, .9f), mediane(ln), mediane(ln, .9f));
    printf("     erreur du cou, moins de 70 cm : avant médiane %.1f° pire 10 %% %.1f° | après %.1f° / %.1f°\n", mediane(ea), mediane(ea, .9f), mediane(en), mediane(en, .9f));
    verifier(toujours, "mesure réelle : la personne n'est jamais perdue");
    verifier(mediane(en) < 0.7f * mediane(ea), "mesure réelle : cou nettement plus juste de près");
    verifier(mediane(ln, .9f) < mediane(la, .9f), "mesure réelle : cou plus juste au-delà de 70 cm");
  }
  std::mt19937 g(1); std::normal_distribution<float> bruit(0, 1);
  // 2) immobile à 2 m : le regard ne tremble pas. Mesure réelle : moins de 15 mm entre deux lectures ;
  //    ici un bruit indépendant de 30 mm à chaque trame, puis 60 mm (bien pire que le vrai radar)
  for (float mm : {30.f, 60.f}) {
    Nouveau n; std::vector<float> an; int bouge = 0; float avant = 0;
    for (uint32_t ms = 100; ms < 30000; ms += 100) {
      Point m{500 + mm * bruit(g), 1900 + mm * bruit(g)}; n.p.trame(&m, 1, ms); n.cou(ms); n.m.avance(.1f);
      if (ms > 5000) { an.push_back(n.p.angle(n.p.suivie)); if (n.m.cible != avant) bouge++; } avant = n.m.cible;
    }
    float d = mediane(an, .95f) - mediane(an, .05f);
    printf("     immobile à 2 m, bruit %.0f mm : l'angle tremble de %.1f° (90 %% du temps), centre %.1f° (vrai %.1f°), %d ordres au cou\n", mm, d, mediane(an), angCou(500, 1900), bouge);
    verifier(d < (mm < 40 ? 1.5f : 4) && fabsf(mediane(an) - angCou(500, 1900)) < 1, "immobile à 2 m : stable et juste");
    verifier(bouge < 10, "immobile à 2 m : le cou reste tranquille");
  }
  // 3) quelqu'un traverse à 1,5 m, 0,8 m/s : retard
  {
    Ancien a; Nouveau n; float ra = 0, rn = 0;
    for (uint32_t ms = 100; ms < 5000; ms += 100) {
      float x = ms < 2000 ? -800 : std::min(800.f, -800 + 0.8f * (ms - 2000));
      Point m{x + 30 * bruit(g), 1500 + 30 * bruit(g)}; a.trame(m.x, m.y); n.p.trame(&m, 1, ms); a.cou(ms); n.cou(ms); a.m.avance(.1f); n.m.avance(.1f);
      if (ms > 2000 && ms < 4000) { ra = std::max(ra, fabsf(a.m.pos - angCou(x, 1500))); rn = std::max(rn, fabsf(n.m.pos - angCou(x, 1500))); }
    }
    printf("     traversée : plus gros retard du cou %.0f° avant, %.0f° après\n", ra, rn);
    verifier(rn < 0.7f * ra, "traversée à 1,5 m : bien moins de retard");
  }
  // 3 bis) matt, 22 déc. : « pas assez franc, réaction pas super rapide ». Quelqu'un fait un grand pas de côté à 1,5 m
  {
    Nouveau n; float t90 = 99, dep = 99, trop = 0;
    for (uint32_t ms = 100; ms < 6000; ms += 100) {
      float x = ms < 3000 ? -500 : std::min(500.f, -500 + 1.5f * (ms - 3000));
      Point m{x + 15 * bruit(g), 1500 + 15 * bruit(g)}; n.p.trame(&m, 1, ms); n.cou(ms); float av = n.m.pos; n.m.avance(.1f);
      if (ms <= 3000) continue;
      if (dep > 90 && n.m.pos - av > 1) dep = (ms - 3000) / 1000.f;
      if (t90 > 90 && n.m.pos > angCou(500, 1500) - 3) t90 = (ms - 3000) / 1000.f;
      trop = std::max(trop, n.m.pos - angCou(500, 1500));
    }
    printf("     pas de côté de 1 m en 0,7 s : le cou part après %.1f s, arrivé après %.1f s, dépasse de %.1f°\n", dep, t90, trop);
    verifier(dep <= 0.3f && t90 <= 1.1f && trop < 4, "pas de côté : réaction franche");
  }
  // 4) deux personnes dont le radar échange les numéros : on garde la même
  {
    Pisteur p; bool saute = false; uint8_t id = 0;
    for (uint32_t ms = 100; ms < 8000; ms += 100) {
      Point m[2] = {{-500 + 30 * bruit(g), 1400}, {600 + 30 * bruit(g), 1700}}; if ((ms / 700) & 1) std::swap(m[0], m[1]);
      p.trame(m, 2, ms); if (ms > 3000) { if (!id) id = p.p[p.suivie].id; if (p.suivie < 0 || p.p[p.suivie].id != id) saute = true; }
    }
    verifier(!saute && p.angle(p.suivie) < 0, "deux personnes : ne saute pas de l'une à l'autre");
    for (uint32_t ms = 8000; ms < 11000; ms += 100) { Point m[2] = {{-500 + 5 * bruit(g), 1400}, {150 + 5 * bruit(g), std::max(600.f, 1500 - 0.8f * (ms - 8000))}}; p.trame(m, 2, ms); }
    verifier(p.suivie >= 0 && p.distance(p.suivie) < 800, "une personne vient bien plus près : il la regarde");
  }
  // 5) reflets isolés, trous de mesure, trop loin, meuble
  {
    Pisteur p; bool vu = false;
    for (uint32_t ms = 100; ms < 10000; ms += 100) { Point m{900 * bruit(g), 1200}; p.trame(&m, ms % 700 == 0, ms); if (p.suivie >= 0) vu = true; }
    verifier(!vu, "reflets isolés : personne");
    Pisteur q; bool perdu = false;
    for (uint32_t ms = 100; ms < 24000; ms += 100) { Point m{300, 1500.f + ms % 300}; q.trame(&m, ms % 4000 < 1500 ? 1 : 0, ms); if (ms > 6000 && q.suivie < 0) perdu = true; }
    verifier(!perdu, "2,5 s sans mesure : la personne est toujours là");
    for (uint32_t ms = 24000; ms < 30000; ms += 100) q.trame(nullptr, 0, ms);
    verifier(q.suivie < 0, "partie : oubliée");
    Pisteur r; for (uint32_t ms = 100; ms < 5000; ms += 100) { Point m{0, 3500}; r.trame(&m, 1, ms); }
    verifier(r.suivie < 0, "au-delà de la portée : ignorée");
    Pisteur s; bool debut = false; uint32_t ms = 100;
    for (; ms < 40000; ms += 100) { Point m{ms < 4000 ? 200.f - (4000 - ms) / 5 : 200.f, 1000}; s.trame(&m, 1, ms); if (ms == 5000) debut = s.suivie >= 0; }
    verifier(debut && s.suivie < 0, "point figé (veste) : plus regardé après 20 s");
    for (int k = 0; k < 10; k++, ms += 100) { Point m{200.f + 5 * k, 1000}; s.trame(&m, 1, ms); }
    verifier(s.suivie >= 0, "il rebouge : de nouveau regardé");
    for (int k = 0; k < 300; k++, ms += 100) { Point m{245, 1000}; s.trame(&m, 1, ms); if (k % 5 == 0) s.visage(angCou(245, 1000), 1000, ms); }
    verifier(s.suivie >= 0, "immobile mais visage vu : c'est bien quelqu'un");
  }
  // 5 bis) mesuré le 22 déc. : le point saute de 60 cm (la personne recule d'un coup). L'ancienne piste, plus
  //        proche mais vide, gardait le regard 4 s : il doit passer sur la personne visible en moins de 1 s
  {
    Pisteur p; float a = 0; const float vrai = angCou(-524, 1510);
    for (uint32_t ms = 100; ms < 6000; ms += 100) { Point m{-615 + 10 * bruit(g), 920 + 10 * bruit(g)}; p.trame(&m, 1, ms); }
    for (uint32_t ms = 6000; ms < 6900; ms += 100) { Point m{-524 + 10 * bruit(g), 1510 + 10 * bruit(g)}; p.trame(&m, 1, ms); }
    a = p.suivie < 0 ? 99 : p.angle(p.suivie);
    printf("     saut de 60 cm : regarde à %.1f° (vrai %.1f°) après 0,9 s\n", a, vrai);
    verifier(fabsf(a - vrai) < 2, "saut du radar : ne reste pas bloqué sur l'ancienne position");
    p.trame(nullptr, 0, 7800);
    verifier(p.suivie >= 0 && fabsf(p.angle(p.suivie) - vrai) < 2, "puis un trou de mesure : ne revient pas sur l'ancienne position");
  }
  // 5 ter) mesuré le 22 déc. : après un passage tout près, le radar garde un point à 30 cm, lent puis figé,
  //        pendant que la personne bouge à 2,4 m. Claudy restait tourné vers le point
  {
    auto essai = [&](bool lent, float xp, float yp) {
      Pisteur p; uint32_t ms = 100; int faux = 0, tot = 0;
      for (; ms < 5000; ms += 100) { Point m{123.f + (ms / 100) % 3, 264}; p.trame(&m, 1, ms); }
      for (; ms < 20000; ms += 100) {
        Point m[2] = {{xp + (lent ? (ms - 5000) / 250.f : 0), yp}, {-300 + 250 * sinf(ms / 1500.f), 2380 + 20 * bruit(g)}};
        p.trame(m, 2, ms); if (ms > 9000) { tot++; if (p.suivie < 0 || p.distance(p.suivie) < 1500) faux++; }
      }
      return faux * 100 / tot;
    };
    verifier(essai(true, 123, 264) == 0, "point lent à 30 cm : regarde la personne qui bouge plus loin");
    verifier(essai(false, 217, 154) == 0, "point figé à 30 cm : regarde la personne qui bouge plus loin");
    verifier(essai(false, 300, 900) == 0, "point figé à 90 cm : regarde la personne qui bouge plus loin");
    Pisteur q; for (uint32_t ms = 100; ms < 9000; ms += 100) { Point m{100, ms < 3000 ? 1200 - 0.3f * ms : 300.f}; q.trame(&m, 1, ms); }
    verifier(q.suivie >= 0, "venu à 30 cm puis immobile : toujours regardé");
  }
  // 6) la caméra corrige l'angle, et suffit seule si le radar perd la personne
  {
    Pisteur p; float vrai = angCou(500, 1800), moy = 0; int nb = 0;   // moyenne des 2 dernières s : le tremblement est jugé au test 2
    for (uint32_t ms = 100; ms < 6000; ms += 100) { Point m{620 + 60 * bruit(g), 1800}; p.trame(&m, 1, ms); if (ms % 400 == 0) p.visage(vrai, 1500, ms); if (ms > 4000) { moy += p.angle(p.suivie); nb++; } }
    moy /= nb;
    printf("     radar décalé de 3,5° : %.1f° au lieu de %.1f°\n", moy, vrai);
    verifier(fabsf(moy - vrai) < 1.5f, "la caméra ramène l'angle vers le visage");
    for (uint32_t ms = 6000; ms < 30000; ms += 100) { p.trame(nullptr, 0, ms); if (ms % 400 == 0) p.visage(vrai, 1500, ms); }
    verifier(p.suivie >= 0 && fabsf(p.angle(p.suivie) - vrai) < 0.5f, "caméra seule : la personne immobile reste suivie, angle juste");
    // quelqu'un marche, image vieille de 1 s : la caméra ne doit pas fausser l'angle
    Pisteur w; float pire = 0;
    auto xm = [](uint32_t ms) { return -900 + 0.6f * ms; };
    for (uint32_t ms = 100; ms < 3000; ms += 100) {
      Point m{xm(ms), 1500}; w.trame(&m, 1, ms); if (ms % 700 == 0 && ms > 1000) w.visage(angCou(xm(ms - 1000), 1500), 1500, ms, 1000);
      if (ms > 1000) pire = std::max(pire, fabsf(w.angle(w.suivie) - angCou(xm(ms), 1500)));
    }
    printf("     image en retard d'1 s pendant la marche : erreur maxi %.1f°\n", pire);
    verifier(pire < 8, "caméra en retard : ne fausse pas le suivi de quelqu'un qui marche");
    Pisteur q; for (uint32_t ms = 100; ms < 3000; ms += 400) q.visage(-12, 1700, ms);
    verifier(q.suivie >= 0 && fabsf(q.angle(q.suivie) + 12) < 0.5f && fabsf(q.distance(q.suivie) - 1700) < 5, "visage sans radar : suivi quand même");
  }
  // 7) mesuré le 24 déc. : l'écart radar/caméra change avec la place (20° assis en face, -7° à gauche). La caméra le corrige pour la
  //    personne qu'elle voit ; l'écart commun, lui, ne bouge jamais (appris, il montait vers 18 et ramenait la tête au centre pour quelqu'un à gauche)
  {
    Pisteur p; p.decalage = 10;
    auto radar = [&](float a, float ecart, float d) { a = (a - ecart) / 57.2958f; return Point{d * sinf(a) + 30 * bruit(g), d * cosf(a) - DEPORT + 30 * bruit(g)}; };
    uint32_t ms = 100; float moy = 0, sans = 0; int nb = 0;
    for (; ms < 120000; ms += 100) { Point m = radar(2, 20, 1300); p.trame(&m, 1, ms); if (ms % 1000 == 0) p.visage(2, 1300, ms, 900); if (ms > 117000) { moy += p.angle(p.suivie); nb++; } }
    verifier(fabsf(moy / nb - 2) < 2, "radar de travers, visage vu : angle juste");
    for (uint32_t t0 = ms; ms < t0 + 20000; ms += 100) { Point m = radar(2, 20, 1300); p.trame(&m, 1, ms); }
    verifier(p.suivie >= 0 && fabsf(p.angle(p.suivie) - 2) < 3, "visage perdu depuis 20 s, même place : toujours juste");
    p.trame(nullptr, 0, ms += 6000);
    std::vector<float> e; for (int k = 0; k < 100; k++, ms += 100) { Point m = radar(-25, -7, 1300); p.trame(&m, 1, ms); if (k > 30) e.push_back(p.angle(p.suivie)); }
    sans = mediane(e);
    printf("     après 2 min assis en face, quelqu'un à gauche sans visage : regardé à %.1f° (vrai -25°)\n", sans);
    verifier(p.decalage == 10 && sans < -5, "quelqu'un à gauche ensuite : la tête ne revient pas au centre");
    // écart de 17° avec la caméra : c'est bien la même personne, le radar ne doit pas être mis de côté
    for (uint32_t t0 = ms; ms < t0 + 5000; ms += 100) { Point m = radar(-25, -7, 1300); p.trame(&m, 1, ms); if (ms % 1000 == 0) p.visage(-25, 1300, ms, 900); }
    for (uint32_t t0 = ms; ms < t0 + 8000; ms += 100) { Point m = radar(-25, -7, 1300); p.trame(&m, 1, ms); }
    verifier(p.suivie >= 0 && fabsf(p.angle(p.suivie) + 25) < 3, "son visage vu quelques secondes : juste, et ça tient ensuite");
  }
  // 7 bis) matt derrière un meuble à gauche : le radar voit encore quelque chose à droite, la caméra voit son visage
  {
    Pisteur p; uint32_t ms = 100;
    for (; ms < 5000; ms += 100) { Point m{400 + 10 * bruit(g), 1200}; p.trame(&m, 1, ms); }
    for (; ms < 9000; ms += 100) { Point m{400 + 10 * bruit(g), 1200}; p.trame(&m, 1, ms); if (ms % 1000 == 0) p.visage(-25, 1500, ms, 900); }
    verifier(p.suivie >= 0 && fabsf(p.angle(p.suivie) + 25) < 3, "visage vu ailleurs que le radar : il regarde le visage");
  }
  // 7 ter) mesuré le 22 déc. : visage à 19,7°, la personne restait placée à 6,5°. Deux images doivent suffire
  {
    Pisteur p; p.decalage = 8; uint32_t ms = 100; float avant = 0, apres = 0;
    auto pt = [&](float a) { a = (a - 8) / 57.2958f; return Point{1070 * sinf(a) + 10 * bruit(g), 1070 * cosf(a) - DEPORT + 10 * bruit(g)}; };
    for (; ms < 5000; ms += 100) { Point m = pt(6.5f); p.trame(&m, 1, ms); }
    avant = p.angle(p.suivie);
    for (; ms < 7800; ms += 100) { Point m = pt(6.5f); p.trame(&m, 1, ms); if (ms == 5500 || ms == 6700) p.visage(19.7f, 1070, ms, 900); }
    apres = p.angle(p.suivie);
    for (; ms < 15000; ms += 100) { Point m = pt(6.5f); p.trame(&m, 1, ms); }
    printf("     visage 13° à côté du radar : %.1f° avant, %.1f° après 2 images, %.1f° 8 s plus tard sans bouger (vrai 19,7°)\n", avant, apres, p.angle(p.suivie));
    verifier(fabsf(apres - 19.7f) < 3 && fabsf(p.angle(p.suivie) - 19.7f) < 3, "la caméra commande vite, et ça tient tant qu'on ne bouge pas");
    Pisteur q; q.visage(-15, 1700, 100); q.entretenir(200);
    verifier(q.suivie < 0, "un seul visage isolé, sans radar : on attend une deuxième image");
  }
  // 7 quater) mesuré le 22 déc. à 1 m : matt bouge à peine (-4° d'après la caméra), le radar se balade de +3 à -19°
  //           et la tête balançait de +10 à -14°. Puis il part vraiment à droite, à 1 m/s
  {
    Pisteur p; p.decalage = 0; uint32_t ms = 100; float mi = 99, ma = -99;
    auto pt = [&](float a, float d) { a /= 57.2958f; return Point{d * sinf(a) + 10 * bruit(g), d * cosf(a) - DEPORT + 10 * bruit(g)}; };
    for (; ms < 40000; ms += 100) {
      Point m = pt(-8 + 11 * sinf(ms / 1900.f), 1000); p.trame(&m, 1, ms);
      if (ms % 1200 == 0) p.visage(-4 + bruit(g), 1000, ms, 1000);
      if (ms > 6000) { mi = std::min(mi, p.angle(p.suivie)); ma = std::max(ma, p.angle(p.suivie)); }
    }
    printf("     radar qui se balade de 22°, visage vu : regarde entre %.1f° et %.1f° (vrai -4°)\n", mi, ma);
    verifier(mi > -7.5f && ma < -0.5f, "visage vu : la tête ne balance pas avec le radar");
    float a0 = -8 + 11 * sinf(40000 / 1900.f), x0 = 1000 * sinf(a0 / 57.2958f), vrai = 0;
    for (uint32_t t0 = ms; ms < t0 + 1000; ms += 100) { Point m{x0 + 1.0f * (ms - t0), 940}; vrai = angCou(m.x, m.y); p.trame(&m, 1, ms); }
    printf("     puis il part à 1 m/s : regarde à %.1f° après 1 s (vrai %.1f°)\n", p.angle(p.suivie), vrai);
    verifier(fabsf(p.angle(p.suivie) - vrai) < 14, "il part vraiment : le radar reprend la main");
  }
  // 9) mesuré le 24 déc. chez matt (chambre pleine de meubles, une lecture par seconde, un seul point radar à la fois).
  //    Il traverse tout près de Claudy, le radar le perd et saute sur un point qui ne bouge pas d'un millimètre pendant 30 s :
  //    « il m'a suivi, mais il remet sa tête vers le centre ». Le cou doit rester là où il l'a vu en dernier.
  {
    struct L { int s; float x[2], y[2]; }; std::vector<L> r;
    if (FILE* f = fopen(c > 2 ? av[2] : "test/mesure_2026-12-24.csv", "r")) {
      char b[200]; if (!fgets(b, 200, f)) return 1;
      L t; while (fgets(b, 200, f)) if (sscanf(b, "%d,%f,%f,%f,%f", &t.s, &t.x[0], &t.y[0], &t.x[1], &t.y[1]) == 5) r.push_back(t);
      fclose(f);
    }
    verifier(r.size() > 200, "mesure du 24 déc. lue");
    Nouveau n; n.p.decalage = 19.6f; float vu = -99, mi = 99, ma = -99, revu = 99, pire = 0; int perdu = 0;
    for (size_t k = 0; k + 1 < r.size(); k++) for (int j = 0; j < 10; j++) {
      if (r[k + 1].s - r[k].s > 5 && j) break;         // trou entre les deux séries
      uint32_t ms = r[k].s * 1000 + j * 100; Point m[2]; int nb = 0;
      for (int q = 0; q < 2; q++) if (r[k].y[q] > 0) {  // entre deux lectures : il marche si c'est faisable en 1 s, sinon le radar a sauté
        float dx = r[k + 1].x[q] - r[k].x[q], dy = r[k + 1].y[q] - r[k].y[q], u = r[k + 1].y[q] > 0 && hypotf(dx, dy) < 750 ? j / 10.f : 0;
        m[nb++] = {roundf(r[k].x[q] + u * dx), roundf(r[k].y[q] + u * dy)};
      }
      n.p.trame(m, nb, ms); n.cou(ms); n.m.avance(.1f);
      int s = r[k].s;
      if (s == 607) vu = n.m.cible;
      if (s >= 609 && s <= 637) { mi = std::min(mi, n.m.cible); ma = std::max(ma, n.m.cible); }
      if (s == 645) revu = n.p.suivie < 0 ? 99 : n.p.distance(n.p.suivie);
      if (s >= 471 && s <= 491) { if (n.p.suivie < 0) perdu++; else pire = std::max(pire, fabsf(n.p.angle(n.p.suivie) - n.m.cible)); }   // il reste devant à 1 m
    }
    printf("     il traverse, le radar saute sur un point fixe : cou à %.0f° puis entre %.0f° et %.0f° pendant 29 s\n", vu, mi, ma);
    verifier(vu > 30 && mi > vu - 5, "24 déc. : le cou ne revient pas sur le point fixe");
    verifier(revu < 1400, "24 déc. : il rebouge, il est de nouveau suivi");
    verifier(!perdu && pire < 8, "24 déc. : debout devant à 1 m pendant 20 s, jamais lâché");
  }
  // 9 bis) quelqu'un qui marche puis s'arrête net : le même point se fige. Ce n'est pas un meuble : il est gardé
  {
    Pisteur p; uint32_t ms = 100; int perdu = 0;
    for (; ms < 3000; ms += 100) { Point m{-900 + 0.5f * ms, 1500}; p.trame(&m, 1, ms); }
    for (; ms < 21000; ms += 100) { Point m{600, 1500}; p.trame(&m, 1, ms); if (p.suivie < 0 || fabsf(p.angle(p.suivie) - angCou(600, 1500)) > 2) perdu += ms > 4500; }
    verifier(!perdu, "il s'arrête et ne bouge plus du tout : gardé");
    // le radar l'a perdu et le retrouve 1,5 m plus loin, vraiment vivant : repris en moins de 3 s
    float t = 99; uint32_t t0 = ms;
    for (; ms < t0 + 6000; ms += 100) { Point m{-700 + 8 * bruit(g), 1200 + 8 * bruit(g)}; p.trame(&m, 1, ms); if (t > 90 && p.suivie >= 0 && p.angle(p.suivie) < -25) t = (ms - t0) / 1000.f; }
    printf("     retrouvé 1,3 m plus loin, debout : repris après %.1f s\n", t);
    verifier(t < 3, "le radar le retrouve ailleurs : repris");
    t0 = ms; t = 99;
    for (; ms < t0 + 4000; ms += 100) { Point m{300 + 0.8f * (ms - t0), 1900}; p.trame(&m, 1, ms); if (t > 90 && p.suivie >= 0 && p.angle(p.suivie) > 5) t = (ms - t0) / 1000.f; }
    printf("     retrouvé en train de marcher : repris après %.1f s\n", t);
    verifier(t < 1.2f, "le radar le retrouve en marche : repris plus vite");
  }
  // 9 ter) 24 déc. : juste après un démarrage, le cou est parti à 48° et y est resté, sans personne. Un meuble n'est jamais cru
  {
    Pisteur p; bool vu = false; uint32_t ms = 100;
    for (; ms < 60000; ms += 100) { Point m{530, 900}; p.trame(&m, 1, ms); if (p.suivie >= 0) vu = true; }
    verifier(!vu, "démarrage devant un point figé : pas regardé");
    float t = 99; uint32_t t0 = ms;
    for (; ms < t0 + 4000; ms += 100) { Point m[2] = {{530, 900}, {-900 + 0.7f * (ms - t0), 1600}}; p.trame(m, 2, ms); if (t > 90 && p.suivie >= 0 && p.distance(p.suivie) > 1300) t = (ms - t0) / 1000.f; }
    printf("     quelqu'un arrive en marchant : regardé après %.1f s\n", t);
    verifier(t < 1, "quelqu'un arrive en marchant : regardé tout de suite");
    vu = false; for (t0 = ms; ms < t0 + 30000; ms += 100) { Point m{530, 900}; p.trame(&m, 1, ms); if (ms > t0 + 6000 && p.suivie >= 0) vu = true; }
    verifier(!vu, "il repart, le point figé vu en même temps que lui n'est pas pris pour lui");
    Pisteur q; t = 99; for (ms = 100; ms < 6000; ms += 100) { Point m{300 + 8 * bruit(g), 1500 + 8 * bruit(g)}; q.trame(&m, 1, ms); if (t > 90 && q.suivie >= 0) t = ms / 1000.f; }
    printf("     déjà là au démarrage, debout : regardé après %.1f s\n", t);
    verifier(t < 3, "déjà là au démarrage, debout : regardé");
    Pisteur v; for (ms = 100; ms < 3000; ms += 100) { Point m{530, 900}; v.trame(&m, 1, ms); if (ms % 1000 == 0) v.visage(angCou(530, 900), 1100, ms); }
    verifier(v.suivie >= 0, "déjà là, immobile, visage vu : regardé");
  }
  // 9 quater) mesuré le 24 déc. à 13 h 44 : la caméra voit matt à 1 m d'un côté, le radar suit autre chose tout près, de l'autre.
  //    Le cou allait vers matt, puis revenait sur cette chose 3 s après, dès que le visage n'était plus vu
  {
    struct C { float x0, y0, x1, y1, deg, mm; };       // le point du radar avant et 3 s après le visage ; le visage (angle du corps, distance)
    for (C e : {C{81, 558, 56, 505, -30.0f, 1032}, C{151, 254, 108, 375, -33.6f, 971}, C{129, 270, 39, 540, -37.9f, 970}, C{30, 205, 52, 191, 42.6f, 1265}}) {
      Nouveau n; n.p.decalage = 8.2f; uint32_t ms = 100; float avant = 0, pire = 0;
      auto pt = [&](float u) { return Point{e.x0 + u * (e.x1 - e.x0) + 3 * bruit(g), e.y0 + u * (e.y1 - e.y0) + 3 * bruit(g)}; };
      for (; ms < 6000; ms += 100) { Point m = pt(0); n.p.trame(&m, 1, ms); n.cou(ms); n.m.avance(.1f); }
      avant = n.m.cible;
      uint32_t t0 = ms;
      for (; ms < t0 + 20000; ms += 100) { Point m = pt(std::min(1.f, (ms - t0) / 3000.f)); n.p.trame(&m, 1, ms); if (ms == t0 || ms == t0 + 1600) n.p.visage(e.deg, e.mm, ms, 1300); n.cou(ms); n.m.avance(.1f); if (ms > t0 + 2500) pire = std::max(pire, fabsf(n.m.cible - e.deg)); }
      printf("     radar à %.0f° et %.0f mm, visage à %.0f° et %.0f mm : cou au pire à %.0f° du visage pendant 20 s\n", avant, hypotf(e.x0, e.y0), e.deg, e.mm, pire);
      verifier(pire < 5, "visage vu ailleurs que le radar : il reste tourné vers le visage");
    }
    // la même chose tout près, puis quelqu'un marche vraiment : le radar est de nouveau cru
    Pisteur p; p.decalage = 8.2f; uint32_t ms = 100;
    for (; ms < 5000; ms += 100) { Point m{81 + 3 * bruit(g), 558}; p.trame(&m, 1, ms); }
    p.visage(-14.6f, 1032, ms); p.visage(-14.6f, 1032, ms += 1600); uint32_t t0 = ms;
    for (; ms < t0 + 2000; ms += 100) { Point m{81 + 0.6f * (ms - t0), 558 + 0.3f * (ms - t0)}; p.trame(&m, 1, ms); }
    for (; ms < t0 + 5000; ms += 100) { Point m{1281 + 5 * bruit(g), 1158}; p.trame(&m, 1, ms); }
    verifier(p.suivie >= 0 && p.angle(p.suivie) > 40, "puis le radar suit quelqu'un qui marche : cru de nouveau");
  }
  // 9 quinquies) mesuré le 24 déc. à 14 h 02, points bruts du radar : une main (ou un enfant) tout près, aucun visage ; le cou balayait 40° toutes les 2 à 3 s
  {
    struct R { float s, x, y; };
    const std::vector<R> l{{0, -42, 343}, {2, 38, 245}, {3, 81, 267}, {8, 74, 263}, {10, 140, 183}, {13, -8, 166}, {16, 132, 160}, {18, -49, 142}, {21, 118, 144}, {24, 4, 150}};
    Nouveau n; n.p.decalage = 18; uint32_t ms = 100; float voyage = 0;
    for (size_t i = 0; ms < 24000;) {
      while (l[i + 1].s * 1000 <= ms) i++;
      float u = (ms / 1000.f - l[i].s) / (l[i + 1].s - l[i].s), av = n.m.pos;
      Point m{l[i].x + u * (l[i + 1].x - l[i].x) + 2 * bruit(g), l[i].y + u * (l[i + 1].y - l[i].y) + 2 * bruit(g)};
      n.p.trame(&m, 1, ms); n.cou(ms); n.m.avance(.1f); voyage += fabsf(n.m.pos - av); ms += 100;
    }
    printf("     main qui bouge tout près, 24 s : le cou parcourt %.0f°\n", voyage);
    verifier(voyage < 75, "main qui bouge tout près : le cou bouge deux fois moins (151° avant)");
    // la suite, 14 h 05 min 44 à 14 h 06 min 05, une lecture toutes les 1 à 2 s : le cou relevé allait de -7 à -41° et revenait
    const std::vector<R> l2{{0, 205, 486}, {2, 147, 361}, {4, 98, 295}, {6, 30, 255}, {8, 43, 243}, {10, 57, 186}, {12, 132, 150}, {14, -27, 154}, {16, 108, 208}, {18, 137, 162}, {20, 36, 137}, {21, -10, 139}};
    Nouveau o; o.p.decalage = 10; ms = 100; voyage = 0;
    for (size_t i = 0; ms < 21000;) {
      while (l2[i + 1].s * 1000 <= ms) i++;
      float u = (ms / 1000.f - l2[i].s) / (l2[i + 1].s - l2[i].s), av = o.m.pos;
      Point m{l2[i].x + u * (l2[i + 1].x - l2[i].x) + 2 * bruit(g), l2[i].y + u * (l2[i + 1].y - l2[i].y) + 2 * bruit(g)};
      o.p.trame(&m, 1, ms); o.cou(ms); o.m.avance(.1f); if (ms > 6000) voyage += fabsf(o.m.pos - av); ms += 100;
    }
    printf("     matt collé à un meuble, 15 s : le cou parcourt %.0f°\n", voyage);
    verifier(voyage < 50, "point qui saute tout près : le cou ne balaie pas");
    // quelqu'un qui reste tout près sur le côté est quand même regardé
    Nouveau q; float vu = 0;
    for (uint32_t t = 100; t < 12000; t += 100) { Point m{200 + 3 * bruit(g), 230 + 3 * bruit(g)}; q.p.trame(&m, 1, t); q.cou(t); q.m.avance(.1f); if (!vu && q.m.pos > 25) vu = t / 1000.f; }
    printf("     quelqu'un qui reste tout près sur le côté : regardé après %.1f s\n", vu);
    verifier(vu > 0 && vu < 7, "quelqu'un qui reste tout près : le cou va vers lui");
    // le même remuement, mais la caméra voit un visage : suivi normal
    Nouveau f; for (uint32_t t = 100; t < 6000; t += 100) { Point m{-200 + 0.1f * t, 330}; f.p.trame(&m, 1, t); if (t % 700 == 0) f.p.visage(atan2f(m.x, m.y + DEPORT) * 57.2958f, 390, t); f.cou(t); f.m.avance(.1f); }
    verifier(f.m.pos > 30, "tout près mais visage vu : suivi normal");
  }
  printf(rates ? "\n%d test(s) raté(s)\n" : "\nTout est bon\n", rates);
  return rates;
}
