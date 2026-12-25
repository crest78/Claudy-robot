// Essai sur PC : Claudy se répète-t-il quand la caméra voit quelqu'un ? (bruitages.h et repliques.h, le vrai code)
//   cd firmware/cerveau_test_web
//   (echo '// extrait'; sed -n '/ne pas se répéter/,/^\/\/ Le son de chaque animation/p' bruitages.h) > /tmp/tirage.h
//   (echo '// extrait'; sed -n '/^\/\/ Au hasard, sans redire/,/^}/p' repliques.h) > /tmp/film.h
//   g++ -std=c++17 -w -I. -I/tmp test/test_repetitions.cpp -o /tmp/test_repetitions && /tmp/test_repetitions [paquet.crp]
// Sans le paquet d'extraits (il n'est pas dans le dépôt), quelques faux extraits le remplacent.
#include <algorithm>
#include <cassert>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <vector>
struct String : std::string {
  String() {} String(const char* s) : std::string(s) {} String(const std::string& s) : std::string(s) {}
  String substring(int a) const { return String(substr(a)); }
  String substring(int a, int b) const { return String(substr(a, b - a)); }
  bool startsWith(const char* p) const { return rfind(p, 0) == 0; }
  bool endsWith(const char* p) const { size_t n = strlen(p); return size() >= n && !compare(size() - n, n, p); }
};
String operator+(const String& a, const String& b) { return String((const std::string&)a + (const std::string&)b); }
uint32_t horloge = 5000; uint32_t millis() { return horloge; }
uint32_t esp_random() { return ((uint32_t)rand() << 16) ^ rand(); }
int tetes = 0; void tetePassage(bool) { tetes++; } void baratineur() {}
namespace son { bool joue = false; const int FIC_VOIX = 1000, FIC_REPLIQUE = 2000; String dernier; void stop() {} void fichier(int) {} }
namespace mimique { void lancer(const String&, uint32_t) {} }
namespace rep {
struct Entree { char nom[32]; char texte[48]; uint32_t debut, taille, dureeMs, grossier; }; const int MAX_REP = 160; Entree liste[MAX_REP]; int nb = 0;
#include "film.h"
}
namespace bruit {
struct Phrase { char nom[20]; uint32_t debut, taux, nb; }; const int MAX_PHRASES = 96; Phrase phrases[MAX_PHRASES]; int nbPhrases = 0;
struct { char nom[20]; } sons[1]; int chercher(const String&) { return -1; }
uint32_t joueeA[MAX_PHRASES] = {}, diteMs[MAX_PHRASES] = {}; bool trash = false; String dernier;
String selonMode(const String& n) { if (!trash) return n; String t = String("t_") + n.substring(2); for (int v = 0; v < nbPhrases; v++) if (t == String(phrases[v].nom)) return t; return n; }
#include "tirage.h"
}
void redemarrer() { memset(bruit::joueeA, 0, sizeof bruit::joueeA); memset(bruit::diteMs, 0, sizeof bruit::diteMs); memset(rep::dite, 0, sizeof rep::dite); }

int main(int argc, char** argv) {
  srand(7);
  FILE* p = fopen("sons/claudy_voix_trash.pcmpak", "rb"); uint32_t t[2];
  assert(p && fread(t, 4, 2, p) == 2); bruit::nbPhrases = t[1]; assert(fread(bruit::phrases, 32, t[1], p) == t[1]); fclose(p);
  if (argc > 1) {
    p = fopen(argv[1], "rb"); char tete[40]; assert(p && fread(tete, 1, 40, p) == 40); memcpy(&rep::nb, tete + 4, 4);
    assert(rep::nb <= rep::MAX_REP && fread(rep::liste, 96, rep::nb, p) == (size_t)rep::nb); fclose(p);
    for (const char* n : bruit::FILM_SAGE) { int ok = 0; for (int i = 0; i < rep::nb; i++) ok += !strcmp(n, rep::liste[i].nom) && !rep::liste[i].grossier && rep::liste[i].dureeMs <= 5000; if (!ok) { printf("extrait inconnu : %s\n", n); return 1; } }
  } else for (int i = 0; i < 60; i++) { auto& e = rep::liste[rep::nb++]; snprintf(e.nom, 32, i < 18 ? "%s" : "x%d", i < 18 ? bruit::FILM_SAGE[i] : (const char*)(intptr_t)i); if (i >= 18) snprintf(e.nom, 32, "x%d", i); e.dureeMs = 2000; e.grossier = i < 18 ? 0 : i < 58 ? 1 : 2; }
  std::map<std::string, uint32_t> grossier; for (int i = 0; i < rep::nb; i++) grossier[rep::liste[i].nom] = rep::liste[i].grossier;

  for (bool trash : {false, true}) {
    bruit::trash = trash; redemarrer();
    // un après-midi : 400 réactions, 15 s d'écart. Ce que la caméra demande : un visage arrive, il surgit, tout près, il s'en va, et l'IA
    static const struct { const char* n; bool geste; } DEMANDES[] = {{"v_coucou", false}, {"v_coucou", false}, {"v_coucou", false}, {"v_peur", true}, {"v_hein", true},
      {"v_aurevoir", true}, {"v_sourire", false}, {"v_coucou", true}, {"v_vu", false}, {"v_revoila", false}, {"v_langue", true}};
    std::vector<std::string> dites; int film = 0; std::map<std::string, int> compte;
    for (int k = 0; k < 400; k++) {
      auto& d = DEMANDES[esp_random() % 11]; horloge += 15000;
      assert(bruit::jouer(d.n, true, d.geste, true));
      std::string n = bruit::dernier; bool f = grossier.count(n.substr(2)); film += f;
      if (f) assert(grossier[n.substr(2)] <= (trash ? 1u : 0u));                 // les sensibles jamais, les grossiers jamais en 😇
      if (!trash) { assert(n[0] == 'v'); if (f) assert(bruit::filmSage(n.c_str() + 2)); }
      dites.push_back(n); compte[n]++;
    }
    int suite = 0, vite = 0, vite5 = 0; for (size_t i = 0; i < dites.size(); i++) for (size_t j = i + 1; j < dites.size() && j <= i + 10; j++) if (dites[i] == dites[j]) { suite += j == i + 1; vite5 += j <= i + 5; vite++; break; }
    int pire = 0; std::string qui; for (auto& c : compte) if (c.second > pire) { pire = c.second; qui = c.first; }
    printf("%s 400 réactions : %zu répliques différentes, %d extraits ; à la suite %d, dans les 5 suivantes %d, dans les 10 suivantes %d ; la plus dite : %s, %d fois\n", trash ? "😈" : "😇", compte.size(), film, suite, vite5, vite, qui.c_str(), pire);
    assert(!suite && vite5 <= 2 && (int)compte.size() >= (trash ? 60 : 30));
  }
  // après un redémarrage, la première réplique n'est pas toujours dans les mêmes
  bruit::trash = false; std::set<std::string> premieres; for (int k = 0; k < 300; k++) { redemarrer(); bruit::jouer("v_coucou", true, false, true); premieres.insert(bruit::dernier); }
  printf("première réplique après un redémarrage : %zu possibles\n", premieres.size()); assert(premieres.size() >= 30);
  // le premier sursaut reste un sursaut ; triste reste triste ; un bouton de l'appli joue toujours sa phrase
  redemarrer(); bruit::jouer("v_peur", true, true, true); assert(bruit::dernier.startsWith("v_peur"));
  for (int k = 0; k < 20; k++) { bruit::jouer("v_triste", true, false, true); assert(bruit::dernier == String("v_triste")); bruit::jouer("v_sourire", true, true, false); assert(bruit::dernier == String("v_sourire")); }
  puts("TOUT EST BON");
}
