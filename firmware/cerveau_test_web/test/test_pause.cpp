// Essai sur PC du mode mise à jour (firmware/commun/claudy_pause.h) : il commence quand il faut, et surtout il FINIT toujours.
//   cd firmware/cerveau_test_web
//   g++ -Wall -std=c++17 -I../commun test/test_pause.cpp -o /tmp/test_pause && /tmp/test_pause
#include <cstdio>
#include <functional>
#include "claudy_pause.h"

int rates = 0;
void verifier(bool ok, const char* quoi) { printf("%s %s\n", ok ? "OK  " : "RATÉ", quoi); if (!ok) rates++; }
enum { BOUCHE = 5, OEIL = 3 };

// Le cerveau et un écran qui l'écoute, seconde par seconde. chaque(s) joue ce qui se passe ; rend l'heure de reprise de l'écran.
struct Scene {
  uint32_t t0; ClaudyPauseMeneur cerveau; ClaudyPauseEcran ecran; bool avant = false, cerveauMort = false; int fin = -1;
  explicit Scene(uint32_t depart) : t0(depart) {}
  void carte(uint32_t t, uint8_t phase, int pct) {          // annonce ESP-NOW d'une carte, entendue par les deux
    ClaudyPauseMsg m = {CLAUDY_PAUSE_MAGIC, CLAUDY_PAUSE_VERSION, BOUCHE, phase, BOUCHE, (int8_t)pct, {}};
    ecran.recevoir(m, t); if (!cerveauMort) cerveau.carteParle(t, phase, BOUCHE, pct);
  }
  int jouer(int duree, std::function<void(int, uint32_t)> chaque) {
    fin = -1;
    for (int s = 0; s < duree; s++) {
      uint32_t t = t0 + s * 1000;
      chaque(s, t);
      if (!cerveauMort) {
        bool on = cerveau.tic(t);
        ClaudyPauseMsg m = {CLAUDY_PAUSE_MAGIC, CLAUDY_PAUSE_VERSION, CLAUDY_PAUSE_MENEUR, on ? cerveau.phase : (uint8_t)PAUSE_FIN, cerveau.carte, cerveau.pct, {}};
        if (on || avant) ecran.recevoir(m, t);
        avant = on;
      }
      bool p = ecran.tic(t);
      if (p) fin = -1; else if (fin < 0) fin = s;
    }
    return fin;
  }
};

int main() {
  for (uint32_t depart : {1000u, 0xFFFFFFFFu - 20000u}) {          // la seconde fois, millis() repasse par zéro en route
    printf("--- départ à %u ms\n", depart);
    { Scene x(depart); int f = x.jouer(400, [&](int s, uint32_t t) { if (s == 0) x.cerveau.reveil(t, BOUCHE); });
      verifier(f > 100 && f <= 121, "carte réveillée, le PC n'envoie rien : reprise après 2 min"); }
    { Scene x(depart); bool tenu = true;
      int f = x.jouer(400, [&](int s, uint32_t t) { if (s == 0) x.cerveau.reveil(t, BOUCHE);
        if (s >= 8 && s < 38) x.carte(t, PAUSE_RECOIT, (s - 8) * 3);
        if (s == 38) x.carte(t, PAUSE_OK, 100);
        if (s > 1 && s < 50 && !x.ecran.actif) tenu = false; });
      verifier(tenu, "envoi normal : en pause du début à la fin");
      verifier(f >= 50 && f <= 55, "envoi normal : reprise 15 s après « OK »"); }
    { Scene x(depart); int f = x.jouer(400, [&](int s, uint32_t t) { if (s == 0) x.cerveau.reveil(t, BOUCHE); if (s >= 8 && s < 20) x.carte(t, PAUSE_RECOIT, 4); });
      verifier(f > 20 && f <= 60, "le PC se coupe en plein envoi et la carte meurt : reprise en moins de 45 s"); }
    { Scene x(depart); int f = x.jouer(400, [&](int s, uint32_t t) { if (s >= 8 && s < 20) x.carte(t, PAUSE_RECOIT, 4); if (s == 49) x.carte(t, PAUSE_RATE, 0); });
      verifier(f >= 60 && f <= 66, "la carte abandonne à 30 s : reprise peu après"); }
    { Scene x(depart); x.cerveauMort = true; int f = x.jouer(60, [&](int s, uint32_t t) { if (s < 20) x.carte(t, PAUSE_RECOIT, s); });
      verifier(f >= 28 && f <= 31, "ancien cerveau ou cerveau éteint : les écrans reprennent seuls 10 s après"); }
    { Scene x(depart); int f = x.jouer(100, [&](int s, uint32_t t) { if (s == 0) x.cerveau.demander(t, 300000); if (s == 20) x.cerveauMort = true; });
      verifier(f >= 28 && f <= 31, "le cerveau redémarre pendant la pause : les écrans reprennent seuls"); }
    { Scene x(depart); int f = x.jouer(700, [&](int s, uint32_t t) { if (s == 0) x.cerveau.demander(t, 300000); if (s >= 50 && s < 80) x.carte(t, PAUSE_RECOIT, s); if (s == 80) x.carte(t, PAUSE_OK, 100); });
      verifier(f >= 299 && f <= 301, "pause demandée 5 min : tient entre deux cartes, puis finit à l'heure"); }
    { Scene x(depart); int f = x.jouer(1000, [&](int s, uint32_t t) { if (s == 0) x.cerveau.demander(t, 99999999); });
      verifier(f <= 601, "pause demandée sans fin : 10 min au plus"); }
    { Scene x(depart); int f = x.jouer(1300, [&](int s, uint32_t t) { if (s < 1200) x.cerveau.carteParle(t, PAUSE_RECOIT, OEIL, 3); });
      verifier(f >= 1230 && f <= 1241, "carte qui annonce pendant 20 min : la pause finit 40 s après son dernier mot"); }
    { Scene x(depart); int f = x.jouer(60, [&](int s, uint32_t t) { if (s == 0) x.cerveau.demander(t, 300000); if (s == 30) x.cerveau.arreter(); });
      verifier(f == 30, "arrêt demandé : reprise tout de suite"); }
    { Scene x(depart); x.jouer(10, [&](int s, uint32_t t) { if (s == 3) x.carte(t, PAUSE_OK, 100); });
      verifier(!x.cerveau.actif, "une annonce « OK » perdue ne met pas le cerveau en pause"); }
  }
  const uint8_t reveil[4] = {0xCD, 1, 5, 0}, box[102] = {0xCD, 2, 5};
  verifier(!claudyPauseValide(reveil, 4) && !claudyPauseValide(box, 102) && sizeof(ClaudyPauseMsg) == 8, "message distinct des réveils (4 et 102 octets)");
  printf(rates ? "%d ESSAI(S) RATÉ(S)\n" : "tout est bon\n", rates);
  return rates;
}
