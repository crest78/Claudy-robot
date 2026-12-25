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
#include "src/commun/claudy_jeu.h"
#include <array>
using std::max; using std::min;
struct String : std::string {
  String() {} String(const char* s) : std::string(s) {} String(const std::string& s) : std::string(s) {}
  String(int v) : std::string(std::to_string(v)) {}
  String substring(int a) const { return String(substr(a)); }
  String substring(int a, int b) const { return String(substr(a, b - a)); }
  bool startsWith(const char* p) const { return rfind(p, 0) == 0; }
  bool endsWith(const char* p) const { size_t n = strlen(p); return size() >= n && !compare(size() - n, n, p); }
};
String operator+(const String& a, const String& b) { return String((const std::string&)a + (const std::string&)b); }
uint32_t horloge = 1000; uint32_t millis() { return horloge; }
uint32_t esp_random() { return ((uint32_t)rand() << 16) ^ rand(); }
void journaliser(const String& s) { printf("   [%u s] %s\n", horloge / 1000, s.c_str()); }

// ---- le reste du programme, en faux ----
bool espnowOk = true, radarSuivi = true, actif[4] = {}; int demoPas = -1, presetJoue = -1;
float cible[4] = {}; std::vector<uint8_t> jouees; std::set<int> stylesVus; int styleOeil = 7; int perdus = 0;
void baseStop() {} void reglageFin() {} bool depuisCamera() { return false; } bool arrive() { return true; }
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
bool aleaMuet(); namespace lumieres { uint16_t DUREES[ANIM_NB]; }
uint32_t finSon = 0;
namespace son { void note(int, int) {} bool joue = false; const int FIC_VOIX = 1000, FIC_REPLIQUE = 2000; String dernier; void stop() { joue = false; } void fichier(int) { joue = true; finSon = horloge + 2500; } }
namespace mimique { void* enCours = nullptr; uint8_t exprMise = 0xFF; bool enPhrase() { return false; } void lancer(const String&, uint32_t) {} }
void baratineur();
namespace led { void evenement(uint8_t) {} }                             // les LED réagissent aux jeux (pieces.h)
std::vector<std::string> dites;
namespace rep { struct { char nom[32]; uint32_t dureeMs, grossier; } liste[160]; int nb = 0; bool dite[160] = {};   // sans extraits de film jusqu'à l'essai 13
  void oublier() { memset(dite, 0, sizeof dite); }
  int combien(bool trash, bool pasDites) { int k = 0; for (int i = 0; i < nb; i++) k += liste[i].grossier <= (trash ? 1u : 0u) && !(pasDites && dite[i]); return k; }
  int auHasard(bool trash, uint32_t = 0, bool (*)(const char*) = nullptr) { std::vector<int> v; for (int i = 0; i < nb; i++) if (liste[i].grossier <= (trash ? 1u : 0u) && !dite[i]) v.push_back(i); if (v.empty()) return -1; int r = v[esp_random() % v.size()]; dite[r] = true; return r; } }
namespace bruit {
struct Phrase { char nom[20]; uint32_t debut, taux, nb; }; const int MAX_PHRASES = 96; Phrase phrases[MAX_PHRASES]; int nbPhrases = 0;
uint32_t joueeA[MAX_PHRASES] = {}; uint32_t diteMs[MAX_PHRASES] = {}; bool trash = false, syncVu = true; String dernier; struct { uint8_t style = 7; } syncRecu;
#include "tirage.h"
bool jouer(const String&) { return true; }
}
bool claudyEnvoyerStyle(uint8_t s) { if (perdus-- > 0) return true; styleOeil = bruit::syncRecu.style = s; stylesVus.insert(s); return true; }
bool jeuEnCours();
#include "party.h"
#include "aleatoire.h"
bool suiviAvantPreset = false; const uint8_t DIFFUSION[6] = {}; int ordresJeu = 0; void esp_now_send(const uint8_t*, const uint8_t*, size_t) { ordresJeu++; }
#include "jeux_tactiles.h"
void jeuRecoit(bool ouvert) { ClaudyJeuEtat e = {}; e.magic = CLAUDY_JEU_MAGIC; e.version = CLAUDY_JEU_VERSION; e.type = JEU_MSG_ETAT; e.ouvert = ouvert; jeuRecu((const uint8_t*)&e, sizeof e); jeux::boucle(); }

void avancer(uint32_t ms) { for (uint32_t f = horloge + ms; horloge < f; horloge += 20) { visageLum.vuMs = horloge; alea::boucle(); if (son::joue && horloge > finSon) son::joue = false; party::boucle(); } }
int main() {
  FILE* p = fopen("sons/claudy_voix_trash.pcmpak", "rb"); assert(p);          // les vrais noms
  uint32_t t[2]; assert(fread(t, 4, 2, p) == 2); bruit::nbPhrases = t[1]; assert(t[1] <= 96 && fread(bruit::phrases, 32, t[1], p) == t[1]); fclose(p);
  std::fill(lumieres::DUREES, lumieres::DUREES + ANIM_NB, 6000);
  // 1) quelqu'un passe 200 fois
  bruit::trash = true;
  for (const char* b : {"t_coucou", "v_coucou", "t_vu", "t_peur", "v_peur", "t_bisou"}) {
    std::map<std::string, int> compte; std::string avant; int suite = 0;
    for (int k = 0; k < 200; k++) { int v = bruit::choisirPhrase(b, bruit::estPassage(b) ? bruit::PASSAGE : bruit::PRECIS); assert(v >= 0); bruit::direPhrase(v, false); std::string n = bruit::phrases[v].nom; suite += n == avant; avant = n; compte[n]++; }
    printf("%-9s %2zu répliques, répétées à la suite : %d\n", b, compte.size(), suite); assert(compte.size() == 1 || !suite);
    for (auto& c : compte) assert(c.first[0] == b[0]);                           // jamais une 😈 en 😇
  }
  bruit::trash = true; std::set<std::string> bouton; for (int k = 0; k < 60; k++) { int v = bruit::choisirPhrase("t_vu", bruit::PRECIS); bruit::direPhrase(v, false); bouton.insert(bruit::phrases[v].nom); }
  assert(bouton == (std::set<std::string>{"t_vu", "t_vu2", "t_vu3"}));            // le bouton « Je t'ai vu » reste sur « Je t'ai vu »
  son::joue = false;
  // 2) une party entière
  bruit::trash = true; party::lancer(); assert(bruit::trash && !radarSuivi); uint32_t debut = horloge; bool brasLeve = false;
  while (party::on) { avancer(100); brasLeve |= cible[2] < -100; assert(horloge - debut < 900000); }
  std::set<int> a(jouees.begin(), jouees.end());
  printf("party : %u s, %zu animations, %zu visages\n", (horloge - debut) / 1000, a.size(), stylesVus.size());
  assert(a.size() == ANIM_NB - 4 && !a.count(ANIM_DODO) && (int)stylesVus.size() == NB_STYLES_CHOIX - NB_STYLES_LIBRES && brasLeve);
  assert(bruit::trash && radarSuivi && visageLum.expr == EXPR_CURIEUX && cible[0] == 0 && cible[2] == 0);
  perdus = 3; avancer(4000); assert(styleOeil == 7 && !prefs.isKey("partySty"));   // le style revient même si 3 messages se perdent
  // 3) STOP au milieu, puis coupure de courant au milieu
  party::lancer(); avancer(20000); partyStop(false); avancer(2000); assert(!party::on && styleOeil == 7);
  party::lancer(); avancer(20000); party::on = false; party::styleARendre = -1; party::demarrer(); avancer(2000); assert(styleOeil == 7 && !prefs.isKey("partySty"));
  // 4) matt repasse en 😇 et prend un moteur pendant la party
  party::lancer(); avancer(5000); bruit::trash = false; partyDanse(false); cible[2] = -42; avancer(20000); partyStop(true);
  assert(cible[2] == -42 && !radarSuivi && !bruit::trash); radarSuivi = true;
  // 5) 😇 devant les enfants : une party entière et 500 passages, jamais une réplique 😈, même forcée par son numéro
  bruit::trash = false; std::set<std::string> douces; bruit::dernier = "";
  jouees.clear(); stylesVus.clear(); party::lancer(); while (party::on) { avancer(100); assert(bruit::dernier.rfind("t_", 0) != 0); assert(party::iAnim == 0 || !party::on || visageLum.expr != EXPR_FACHE); if (bruit::dernier.size()) douces.insert(bruit::dernier); }
  for (int k = 0; k < 100; k++) { tetePassage(true); avancer(1000); }
  for (uint8_t x : jouees) assert(!party::parmi(party::ANIMS_PAS_GENTILLES, x)); for (uint8_t x : party::STYLES_PAS_GENTILS) assert(!stylesVus.count(x));
  printf("😇 : %zu animations et %zu visages, tous gentils\n", std::set<int>(jouees.begin(), jouees.end()).size(), stylesVus.size()); avancer(15000);
  for (int k = 0; k < 500; k++) { bruit::direPhrase(bruit::choisirPhrase("v_peur", bruit::PASSAGE), false); assert(bruit::dernier.rfind("v_", 0) == 0); douces.insert(bruit::dernier); }
  for (int v = 0; v < bruit::nbPhrases; v++) { bruit::direPhrase(v, false); assert(bruit::dernier.rfind("t_", 0) != 0); }
  printf("😇 : %zu répliques entendues, aucune 😈\n", douces.size()); assert(douces.size() >= 17);
  bruit::trash = true;
  // 6) quelqu'un passe 30 fois en 5 minutes : 30 répliques, 30 têtes, puis le visage de matt revient
  avancer(3000); bruit::syncRecu.style = styleOeil = 7; jouees.clear(); stylesVus.clear(); dites.clear();
  for (int k = 0; k < 30; k++) { bruit::direPhrase(bruit::choisirPhrase("t_peur", bruit::PASSAGE), false); dites.push_back(bruit::dernier); tetePassage(true); avancer(10000); }
  avancer(5000); std::set<std::string> d(dites.begin(), dites.end()); std::set<int> an(jouees.begin(), jouees.end());
  int ecart = 99; for (size_t i = 0; i < dites.size(); i++) for (size_t j = i + 1; j < dites.size(); j++) if (dites[i] == dites[j]) { ecart = min(ecart, (int)(j - i)); break; }
  printf("30 passages : %zu répliques différentes (au moins %d passages avant de réentendre la même), %zu animations, %zu visages\n", d.size(), ecart, an.size(), stylesVus.size());
  assert(an.size() >= 18 && stylesVus.size() >= 10 && ecart >= 10 && styleOeil == 7 && !prefs.isKey("partySty"));
  // 7) matt change de visage pendant une tête au hasard : on garde le sien. Une party lancée pendant une tête rend le bon.
  tetePassage(true); avancer(2000); int choix = 0; while (choix == 7 || choix == styleOeil) choix++; bruit::syncRecu.style = styleOeil = choix; avancer(12000); assert(styleOeil == choix && !prefs.isKey("partySty"));
  tetePassage(false); avancer(3000); party::lancer(); avancer(20000); partyStop(true); avancer(3000); assert(styleOeil == choix && !prefs.isKey("partySty"));
  // 8) l'interrupteur : 😈 = vampire, 😇 = le visage de matt, même après des passages, un spectacle ou une coupure de courant
  bruit::trash = false; const int H = choix; assert(H != 32);
  party::changerMode(true); avancer(2000); assert(styleOeil == 32 && !prefs.isKey("partySty"));
  tetePassage(true); avancer(2000); for (int x : {styleOeil}) assert(party::parmi(party::STYLES_TRASH, x)); avancer(14000); assert(styleOeil == 32);
  tetePassage(true); avancer(2000); party::changerMode(false); avancer(2000); assert(styleOeil == H && !prefs.isKey("gentilSty")); avancer(15000); assert(styleOeil == H);
  party::changerMode(true); avancer(2000); party::lancer(true); avancer(30000); party::changerMode(false); jouees.clear(); avancer(60000); assert(party::on);
  for (size_t i = 1; i < jouees.size(); i++) assert(!party::parmi(party::ANIMS_PAS_GENTILLES, jouees[i])); partyStop(true); avancer(3000); assert(styleOeil == H);
  tetePassage(true); avancer(2000); party::changerMode(true); avancer(12000); assert(styleOeil == 32);
  bruit::trash = false; party::demarrer(); avancer(2000); assert(styleOeil == H && !prefs.isKey("gentilSty"));          // coupure en 😈
  // 9) Grand spectacle : il recommence, puis s'arrête seul après 5 tours ; le bouton l'arrête avant
  bruit::trash = true; partySpectacle(true); debut = horloge; while (party::on) { avancer(200); assert(horloge - debut < 5400000); }
  printf("Grand spectacle 😈 oublié : arrêté seul après %u min\n", (horloge - debut) / 60000); assert(party::tour == 5);
  partySpectacle(true); avancer(9000); partySpectacle(false); assert(!party::on);
  // 10) 🎲 aléatoire : tout passe une fois avant de recommencer, chacun de son côté, et jamais rien de méchant en 😇
  bruit::trash = false; avancer(3000); party::styleARendre = -1; jouees.clear(); stylesVus.clear(); styleOeil = bruit::syncRecu.style = 5;
  alea::mettre(alea::anims, true); assert(aleaMuet());
  while (alea::anims.n == 0 || alea::anims.i < alea::anims.n) avancer(100);
  std::set<int> tous(jouees.begin(), jouees.end()); assert(tous.size() == jouees.size() && tous.size() == ANIM_NB - 3 - sizeof party::ANIMS_PAS_GENTILLES && stylesVus.empty() && styleOeil == 5);
  for (uint8_t x : jouees) assert(!party::parmi(party::ANIMS_PAS_GENTILLES, x));
  avancer(60000); for (size_t i = 1; i < jouees.size(); i++) assert(jouees[i] != jouees[i - 1]);
  aleaArreter(); jouees.clear(); avancer(20000); assert(jouees.empty() && !aleaEnCours());
  alea::mettre(alea::styles, true); assert(!aleaMuet()); avancer(100); tetePassage(true);
  while (alea::styles.i < alea::styles.n) avancer(100);
  assert(jouees.empty() && (int)stylesVus.size() == NB_STYLES_CHOIX - NB_STYLES_LIBRES - (int)sizeof party::STYLES_PAS_GENTILS);
  for (uint8_t x : party::STYLES_PAS_GENTILS) assert(!stylesVus.count(x));
  changerMode(true); while (!alea::styles.n || alea::styles.i < alea::styles.n) avancer(100); assert((int)stylesVus.size() == NB_STYLES_CHOIX - NB_STYLES_LIBRES);
  int reste = styleOeil; alea::mettre(alea::styles, false); avancer(30000); assert(styleOeil == reste);      // il garde le visage affiché
  alea::mettre(alea::anims, true); party::lancer(); assert(!aleaEnCours() && party::on); alea::mettre(alea::styles, true); assert(!party::on);
  partyStop(false); assert(!aleaEnCours());
  // 11) 🎮 un enfant joue : party et 🎲 s'arrêtent, rien ne redémarre, et le suivi du cou ne revient que 4 s après la fin
  radarSuivi = true; alea::mettre(alea::anims, true); jeuRecoit(true); assert(jeuEnCours() && !radarSuivi && !aleaEnCours());
  party::lancer(); tetePassage(true); assert(!party::on && !party::passageMs);
  for (int k = 0; k < 40; k++) { avancer(200); jeuRecoit(true); } assert(jeuEnCours() && !radarSuivi);
  jeuRecoit(false); avancer(3500); jeux::boucle(); assert(jeuEnCours() && !radarSuivi);
  avancer(700); jeux::boucle(); assert(!jeuEnCours() && radarSuivi);
  jeuRecoit(true); avancer(2600); jeux::boucle(); assert(jeuEnCours()); avancer(4100); jeux::boucle(); assert(!jeuEnCours() && radarSuivi);   // l'œil s'est éteint
  jeuRecoit(true); jeuSansSuivi(); jeuRecoit(false); avancer(4100); jeux::boucle(); assert(!jeuEnCours() && !radarSuivi);                      // STOP
  jeux::commander(JEU_MENU); for (int k = 0; k < 20; k++) { avancer(40); jeux::boucle(); } assert(ordresJeu == 5);
  // 12) 🎬 extrait de film : le Baratineur pendant l'extrait, puis le visage d'avant ; jamais au hasard, jamais pendant un jeu
  auto extrait = [] { son::joue = true; finSon = horloge + 3000; baratineur(); };
  avancer(3000); party::styleARendre = -1; prefs.remove("partySty"); bruit::trash = false; styleOeil = bruit::syncRecu.style = 9;
  extrait(); avancer(1500); assert(styleOeil == STYLE_BARATINEUR); avancer(4000); assert(styleOeil == 9 && !prefs.isKey("partySty"));
  perdus = 2; extrait(); avancer(1500); assert(styleOeil == STYLE_BARATINEUR); avancer(4000); assert(styleOeil == 9);                      // messages perdus
  extrait(); avancer(2000); extrait(); avancer(2000); assert(styleOeil == STYLE_BARATINEUR); avancer(4000); assert(styleOeil == 9);        // deux de suite
  extrait(); avancer(1500); bruit::syncRecu.style = styleOeil = 20; avancer(5000); assert(styleOeil == 20 && !prefs.isKey("partySty"));   // matt en choisit un autre
  tetePassage(true); avancer(1500); extrait(); avancer(1500); assert(styleOeil == STYLE_BARATINEUR); avancer(5000); assert(styleOeil == 20);
  extrait(); avancer(1000); party::changerMode(true); avancer(6000); assert(styleOeil == 32); extrait(); avancer(1000); party::changerMode(false); avancer(6000); assert(styleOeil == 20);
  extrait(); avancer(1000); party::lancer(); avancer(20000); extrait(); avancer(100); partyStop(true); avancer(6000); assert(styleOeil == 20 && !prefs.isKey("partySty"));
  extrait(); avancer(1000); party::baratMs = 0; party::demarrer(); avancer(3000); assert(styleOeil == 20);                                // coupure de courant
  alea::mettre(alea::styles, true); avancer(1000); extrait(); avancer(2000); assert(styleOeil == STYLE_BARATINEUR); avancer(12000); assert(styleOeil < NB_STYLES_CHOIX); aleaArreter();
  avancer(3000); int fixe = styleOeil; jeuRecoit(true); extrait(); avancer(200); assert(styleOeil == fixe); jeuRecoit(false);
  // 13) 🎉 party du film : chaque extrait permis une fois, jamais un grossier en 😇, les lunettes tout du long, puis tout revient
  avancer(5000); jeux::boucle(); partyStop(true); party::styleARendre = -1; prefs.remove("partySty"); bruit::trash = false; party::lancer(false, true); assert(!party::on);   // pas de paquet : rien
  rep::nb = 121; for (int i = 0; i < 121; i++) { snprintf(rep::liste[i].nom, 32, "r%d", i); rep::liste[i].dureeMs = 2500; rep::liste[i].grossier = i < 44 ? 0 : i < 118 ? 1 : 2; }
  radarSuivi = true;
  for (int mode = 0; mode < 2; mode++) {
    bruit::trash = mode; visageLum.expr = EXPR_CURIEUX; styleOeil = bruit::syncRecu.style = 9; avancer(100); jouees.clear(); std::string avant; std::map<std::string, int> entendues; perdus = 3; bool bras = false;
    bruit::dernier = ""; party::lancer(false, true); assert(party::on && party::film && !radarSuivi); debut = horloge;
    while (party::on) { avancer(100); bras |= cible[2] < -90; if (party::on && horloge - debut > 3000) assert(styleOeil == STYLE_BARATINEUR); if (bruit::dernier != avant) { avant = bruit::dernier; entendues[avant]++; } assert(horloge - debut < 1500000); }
    printf("party du film %s : %zu répliques, %u s, %zu animations\n", mode ? "😈" : "😇", entendues.size(), (horloge - debut) / 1000, std::set<int>(jouees.begin(), jouees.end()).size());
    assert(bras && (int)entendues.size() == (mode ? 118 : 44)); for (auto& e : entendues) assert(e.second == 1 && (mode || e.first[0] == 'v'));
    if (!mode) for (uint8_t x : jouees) assert(!party::parmi(party::ANIMS_PAS_GENTILLES, x));
    avancer(3000); assert(styleOeil == 9 && radarSuivi && visageLum.expr == EXPR_CURIEUX && !prefs.isKey("partySty"));
  }
  // d'une party à l'autre, 😈 -> 😇 au milieu, puis arrêt : le visage, l'humeur et le suivi d'avant la première reviennent
  bruit::trash = false; party::lancer(); avancer(9000); party::lancer(false, true); avancer(9000); assert(party::film && styleOeil == STYLE_BARATINEUR);
  party::changerMode(true); avancer(20000); party::changerMode(false); for (int k = 0; k < 200; k++) { avancer(100); assert(!son::joue || bruit::dernier[0] == 'v'); }
  party::lancer(); avancer(9000); assert(party::on && !party::film); partyStop(true); avancer(3000); assert(styleOeil == 9 && radarSuivi && visageLum.expr == EXPR_CURIEUX);
  party::lancer(false, true); avancer(5000); jeuRecoit(true); assert(!party::on); jeuRecoit(false); avancer(5000); jeux::boucle();
  puts("TOUT EST BON");
}
