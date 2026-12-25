// Essai sur PC des répliques de film (repliques.h) : envoi du paquet en morceaux, liste, lecture MP3, tirage 😇/😈.
//   cd firmware/cerveau_test_web
//   g++ -std=c++17 -O2 -I. test/test_repliques.cpp -o /tmp/test_repliques && /tmp/test_repliques paquet.crp
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>
using std::min; using std::max;
struct String : std::string {
  String() {} String(const char* s) : std::string(s) {} String(const std::string& s) : std::string(s) {} String(int v) : std::string(std::to_string(v)) {}
  String(uint32_t v, int b = 10) { char t[16]; snprintf(t, 16, b == 16 ? "%x" : "%u", v); assign(t); }
};
String operator+(const String& a, const String& b) { return String((const std::string&)a + (const std::string&)b); }
const int HEX = 16;
uint32_t millis() { return 0; } void delay(int) {} uint32_t esp_random() { return ((uint32_t)rand() << 16) ^ rand(); }
void* ps_malloc(size_t n) { return malloc(n); } void journaliser(const String& s) { printf("   %s\n", s.c_str()); }
// flash : on ne peut qu'abaisser des bits, et seulement effacer par blocs
struct esp_partition_t { uint32_t size; std::vector<uint8_t> m; } spiffs{0x160000, std::vector<uint8_t>(0x160000, 0x55)};
enum { ESP_OK, ESP_FAIL, ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS };
const esp_partition_t* esp_partition_find_first(int, int, const char*) { return &spiffs; }
int esp_partition_read(const esp_partition_t* p, uint32_t d, void* t, size_t n) { if (d + n > p->size) return ESP_FAIL; memcpy(t, &p->m[d], n); return ESP_OK; }
int esp_partition_write(const esp_partition_t*, uint32_t d, const void* t, size_t n) { if (d + n > spiffs.size) return ESP_FAIL; for (size_t i = 0; i < n; i++) spiffs.m[d + i] &= ((const uint8_t*)t)[i]; return ESP_OK; }
int esp_partition_erase_range(const esp_partition_t*, uint32_t d, size_t n) { if (d % 4096 || n % 4096 || d + n > spiffs.size) return ESP_FAIL; std::fill_n(spiffs.m.begin() + d, n, 0xFF); return ESP_OK; }
enum { UPLOAD_FILE_START, UPLOAD_FILE_WRITE, UPLOAD_FILE_END, UPLOAD_FILE_ABORTED, HTTP_GET, HTTP_POST };
struct HTTPUpload { int status; size_t currentSize; uint8_t buf[1436]; } up;
struct { std::map<std::string, std::function<void()>> r; int code; String rep; int longueur;
  HTTPUpload& upload() { return up; } int clientContentLength() { return longueur; } void sendHeader(const char*, const char*) {}
  void send(int c, const char*, const String& s) { code = c; rep = s; }
  void on(const char* u, int m, std::function<void()> f, std::function<void()> = nullptr) { r[(m == HTTP_POST ? "P" : "G") + std::string(u)] = f; } } serveur;
float valN = 0; float arg(const char*, float = 0) { return valN; }
const int I2S_NUM_0 = 0; std::vector<int> taux; void i2s_set_sample_rates(int, int t) { taux.push_back(t); }
namespace son { volatile bool couper = false, joue = false; uint8_t volume = 100; const int TAUX = 16000; std::vector<int16_t> dit;
  void (*jouerReplique)(int) = nullptr; void stop() {} void debutVoix() {} void finVoix() {} void vider() {} void mesurerVoix(const int16_t*, size_t) {} void pousser(int16_t s) { dit.push_back(s); } }
#include "repliques.h"

void envoyer(const std::vector<uint8_t>& p, size_t jusque) {
  serveur.longueur = p.size() + 200; up.status = UPLOAD_FILE_START; rep::envoi();
  for (size_t i = 0; i < jusque; i += up.currentSize) { up.status = UPLOAD_FILE_WRITE; up.currentSize = min<size_t>(1436, jusque - i); memcpy(up.buf, &p[i], up.currentSize); rep::envoi(); }
  up.status = jusque < p.size() ? UPLOAD_FILE_ABORTED : UPLOAD_FILE_END; rep::envoi(); serveur.r["P/bruit/repliques"]();
}
int main(int, char** a) {
  FILE* f = fopen(a[1], "rb"); assert(f); std::vector<uint8_t> p(2000000); p.resize(fread(p.data(), 1, p.size(), f)); fclose(f);
  rep::routes(); rep::demarrer(); assert(rep::nb == 0);
  envoyer(p, p.size() / 2); assert(serveur.code == 400 && rep::nb == 0); puts("envoi coupé : rien de cassé");
  auto gros = p; gros.resize(1500000); auto avant = spiffs.m; envoyer(gros, gros.size()); assert(serveur.code == 400 && spiffs.m == avant); puts("trop gros : refusé sans rien effacer");
  auto faux = p; faux[0] = 'X'; envoyer(faux, faux.size()); assert(serveur.code == 400 && spiffs.m == avant); puts("autre fichier : refusé sans rien effacer");
  envoyer(p, p.size()); assert(serveur.code == 200); assert(!memcmp(p.data(), spiffs.m.data(), p.size()));
  uint32_t h = 2166136261u; for (uint8_t b : p) h = (h ^ b) * 16777619u; valN = p.size(); serveur.r["G/bruit/repliques/somme"](); assert(serveur.rep == String(h, HEX));
  serveur.r["G/bruit/repliques"](); FILE* o = fopen("/tmp/repliques.json", "w"); fputs(serveur.rep.c_str(), o); fclose(o);
  uint32_t total = 0; int sages = 0;
  for (int i = 0; i < rep::nb; i++) {
    son::dit.clear(); taux.clear(); son::jouerReplique(i);
    assert(taux.size() == 2 && taux[1] == 16000);
    int ms = ((int)son::dit.size() - 1536) * 1000LL / taux[0], pic = 0; for (int16_t s : son::dit) pic = max(pic, abs(s));
    if (abs(ms - (int)rep::liste[i].dureeMs) > 150 || pic < 6000) { printf("PROBLÈME %s : %d ms au lieu de %u, pic %d\n", rep::liste[i].nom, ms, rep::liste[i].dureeMs, pic); return 1; }
    total += ms; sages += !rep::liste[i].grossier;
  }
  printf("%d répliques décodées, %u s, %d sages\n", rep::nb, total / 1000, sages);
  std::set<int> vues; for (int k = 0; k < sages; k++) { int r = rep::auHasard(false); assert(!rep::liste[r].grossier); vues.insert(r); } assert((int)vues.size() == sages);
  for (int k = 0; k < 20000; k++) assert(!rep::liste[rep::auHasard(false, k % 2 ? 5000 : 0)].grossier);
  vues.clear(); memset(rep::dite, 0, sizeof rep::dite); int tirables = 0; for (int i = 0; i < rep::nb; i++) tirables += rep::liste[i].grossier < 2; for (int k = 0; k < tirables; k++) vues.insert(rep::auHasard(true)); assert((int)vues.size() == tirables); for (int r : vues) assert(rep::liste[r].grossier < 2);
  puts("tirage : jamais un grossier en 😇, tous passent avant de recommencer. TOUT EST BON");
}
