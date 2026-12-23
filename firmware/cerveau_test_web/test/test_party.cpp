// Essai sur PC du tirage des répliques (bruitages.h) et du mode 🎉 party (party.h), avec une fausse carte.
//   cd firmware/cerveau_test_web
//   (echo '// extrait'; sed -n '/ne pas se répéter/,/^\/\/ visage : la phrase/p' bruitages.h) > /tmp/tirage.h
//   g++ -std=c++17 -I. -I/tmp test/test_party.cpp -o /tmp/test_party && /tmp/test_party
#include <algorithm>
#include <cassert>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>
#include "src/commun/claudy_messages.h"
using std::max; using std::min;
struct String : std::string {
  String() {} String(const char* s) : std::string(s) {} String(const std::string& s) : std::string(s) {}
  String(int v) : std::string(std::to_string(v)) {}
  String substring(int a) const { return String(substr(a)); }
  String substring(int a, int b) const { return String(substr(a, b - a)); }
  bool startsWith(const char* p) const { return rfind(p, 0) == 0; }
};
String operator+(const String& a, const String& b) { return String((const std::string&)a + (const std::string&)b); }
uint32_t horloge = 1000; uint32_t millis() { return horloge; }
uint32_t esp_random() { return ((uint32_t)rand() << 16) ^ rand(); }
void journaliser(const String& s) { printf("   [%u s] %s\n", horloge / 1000, s.c_str()); }

// ---- le reste du programme, en faux ----
bool espnowOk = true, radarSuivi = true, actif[4] = {}; int demoPas = -1, presetJoue = -1;
float cible[4] = {}; std::vector<uint8_t> jouees; std::set<int> stylesVus; int styleOeil = 7; int perdus = 0;
void baseStop() {} bool arrive() { return true; }
float ample(int, float a) { return a; }
void aller(int i, float a) { cible[i] = a; actif[i] = true; }
struct { std::map<std::string, int> m; bool isKey(const char* k) { return m.count(k); } void putUChar(const char* k, uint8_t v) { m[k] = v; }
  uint8_t getUChar(const char* k, int d) { return m.count(k) ? m[k] : d; } void remove(const char* k) { m.erase(k); } } prefs;
struct { bool hasArg(const char*) { return false; } String header(const char*) { return ""; } void sendHeader(const char*, const char*) {}
  void send(int, const char*, const String&) {} template <class F> void on(const char*, F) {} } serveur;
float arg(const char*, float d = 0) { return d; }
struct { uint8_t expr = EXPR_CURIEUX; uint32_t vuMs = 1; } visageLum;
bool claudyEnvoyerAnimation(uint8_t a, uint16_t = 0) { if (a) jouees.push_back(a); return true; }
bool claudyEnvoyerHumeur(ClaudyExpression e, uint8_t = 0) { visageLum.expr = e; return true; }
namespace lumieres { uint16_t DUREES[ANIM_NB]; }
uint32_t finSon = 0;
namespace son { bool joue = false; const int FIC_VOIX = 1000; String dernier; void stop() { joue = false; } void fichier(int) { joue = true; finSon = horloge + 2500; } }
namespace mimique { void* enCours = nullptr; uint8_t exprMise = 0xFF; bool enPhrase() { return false; } void lancer(const String&, uint32_t) {} }
std::vector<std::string> dites;
namespace bruit {
struct Phrase { char nom[20]; uint32_t debut, taux, nb; }; const int MAX_PHRASES = 96; Phrase phrases[MAX_PHRASES]; int nbPhrases = 0;
uint32_t joueeA[MAX_PHRASES] = {}; bool trash = false, syncVu = true; String dernier; struct { uint8_t style = 7; } syncRecu;
#include "tirage.h"
bool jouer(const String&) { return true; }
}
bool claudyEnvoyerStyle(uint8_t s) { if (perdus-- > 0) return true; styleOeil = bruit::syncRecu.style = s; stylesVus.insert(s); return true; }
#include "party.h"

void avancer(uint32_t ms) { for (uint32_t f = horloge + ms; horloge < f; horloge += 20) { visageLum.vuMs = horloge; if (son::joue && horloge > finSon) son::joue = false; party::boucle(); } }
int main() {
  FILE* p = fopen("sons/claudy_voix_trash.pcmpak", "rb"); assert(p);          // les vrais noms
  uint32_t t[2]; assert(fread(t, 4, 2, p) == 2); bruit::nbPhrases = t[1]; assert(t[1] <= 96 && fread(bruit::phrases, 32, t[1], p) == t[1]); fclose(p);
  std::fill(lumieres::DUREES, lumieres::DUREES + ANIM_NB, 6000);
  // 1) quelqu'un passe 200 fois
  bruit::trash = true;
  for (const char* b : {"t_coucou", "v_coucou", "t_vu", "t_peur", "v_peur", "t_bisou"}) {
    std::map<std::string, int> compte; std::string avant; int suite = 0;
    for (int k = 0; k < 200; k++) { int v = bruit::choisirPhrase(b, true); assert(v >= 0); bruit::direPhrase(v, false); std::string n = bruit::phrases[v].nom; suite += n == avant; avant = n; compte[n]++; }
    printf("%-9s %2zu répliques, répétées à la suite : %d\n", b, compte.size(), suite); assert(compte.size() == 1 || !suite);
    for (auto& c : compte) assert(c.first[0] == b[0]);                           // jamais une 😈 en 😇
  }
  bruit::trash = true; std::set<std::string> bouton; for (int k = 0; k < 60; k++) { int v = bruit::choisirPhrase("t_vu", false); bruit::direPhrase(v, false); bouton.insert(bruit::phrases[v].nom); }
  assert(bouton == (std::set<std::string>{"t_vu", "t_vu2", "t_vu3"}));            // le bouton « Je t'ai vu » reste sur « Je t'ai vu »
  son::joue = false;
  // 2) une party entière
  bruit::trash = true; party::lancer(); assert(bruit::trash && !radarSuivi); uint32_t debut = horloge; bool brasLeve = false;
  while (party::on) { avancer(100); brasLeve |= cible[2] < -100; assert(horloge - debut < 900000); }
  std::set<int> a(jouees.begin(), jouees.end());
  printf("party : %u s, %zu animations, %zu visages\n", (horloge - debut) / 1000, a.size(), stylesVus.size());
  assert(a.size() == ANIM_NB - 2 && jouees.size() == a.size() && !a.count(ANIM_DODO) && (int)stylesVus.size() == NB_STYLES && brasLeve);
  assert(bruit::trash && radarSuivi && visageLum.expr == EXPR_CURIEUX && cible[0] == 0 && cible[2] == 0);
  perdus = 3; avancer(4000); assert(styleOeil == 7 && !prefs.isKey("partySty"));   // le style revient même si 3 messages se perdent
  // 3) STOP au milieu, puis coupure de courant au milieu
  party::lancer(); avancer(20000); partyStop(false); avancer(2000); assert(!party::on && styleOeil == 7);
  party::lancer(); avancer(20000); party::on = false; party::styleARendre = -1; party::demarrer(); avancer(2000); assert(styleOeil == 7 && !prefs.isKey("partySty"));
  // 4) matt repasse en 😇 et prend un moteur pendant la party
  party::lancer(); avancer(5000); bruit::trash = false; partyDanse(false); cible[2] = -42; avancer(20000); partyStop(true);
  assert(cible[2] == -42 && !radarSuivi && !bruit::trash);
  // 5) 😇 devant les enfants : une party entière et 500 passages, jamais une réplique 😈, même forcée par son numéro
  bruit::trash = false; std::set<std::string> douces; bruit::dernier = "";
  party::lancer(); while (party::on) { avancer(100); assert(bruit::dernier.rfind("t_", 0) != 0); if (bruit::dernier.size()) douces.insert(bruit::dernier); }
  for (int k = 0; k < 500; k++) { bruit::direPhrase(bruit::choisirPhrase("v_peur", true), false); assert(bruit::dernier.rfind("v_", 0) == 0); douces.insert(bruit::dernier); }
  for (int v = 0; v < bruit::nbPhrases; v++) { bruit::direPhrase(v, false); assert(bruit::dernier.rfind("t_", 0) != 0); }
  printf("😇 : %zu répliques entendues, aucune 😈\n", douces.size()); assert(douces.size() >= 17);
  bruit::trash = true;
  // 6) quelqu'un passe 30 fois en 5 minutes : 30 répliques, 30 têtes, puis le visage de matt revient
  avancer(3000); bruit::syncRecu.style = styleOeil = 7; jouees.clear(); stylesVus.clear(); dites.clear();
  for (int k = 0; k < 30; k++) { bruit::direPhrase(bruit::choisirPhrase("t_peur", true), false); dites.push_back(bruit::dernier); tetePassage(true); avancer(10000); }
  avancer(5000); std::set<std::string> d(dites.begin(), dites.end()); std::set<int> an(jouees.begin(), jouees.end());
  int ecart = 99; for (size_t i = 0; i < dites.size(); i++) for (size_t j = i + 1; j < dites.size(); j++) if (dites[i] == dites[j]) { ecart = min(ecart, (int)(j - i)); break; }
  printf("30 passages : %zu répliques différentes (au moins %d passages avant de réentendre la même), %zu animations, %zu visages\n", d.size(), ecart, an.size(), stylesVus.size());
  assert(an.size() == 30 && stylesVus.size() >= 30 && ecart >= 10 && styleOeil == 7 && !prefs.isKey("partySty"));
  // 7) matt change de visage pendant une tête au hasard : on garde le sien. Une party lancée pendant une tête rend le bon.
  tetePassage(true); avancer(2000); int choix = 0; while (choix == 7 || choix == styleOeil) choix++; bruit::syncRecu.style = styleOeil = choix; avancer(12000); assert(styleOeil == choix && !prefs.isKey("partySty"));
  tetePassage(false); avancer(3000); party::lancer(); avancer(20000); partyStop(true); avancer(3000); assert(styleOeil == choix && !prefs.isKey("partySty"));
  puts("TOUT EST BON");
}
