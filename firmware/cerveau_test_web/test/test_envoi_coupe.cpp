// Essai sur PC d'un envoi de programme par Wi-Fi qui se coupe, avec le VRAI serveur web du cœur ESP32 2.0.17 et le vrai claudy_maj.h.
// Le 25 déc., la bouche est restée figée sur « RECEPTION » : le serveur web attend l'octet suivant sans limite de temps.
//   cd firmware/cerveau_test_web ; C=<cœur esp32 2.0.17> ; WS=$C/libraries/WebServer/src
//   g++ -w -fpermissive -std=c++17 -pthread -Itest/faux_wifi -I../commun -I$WS -I<dossier de http_parser.h, dans $C/tools/sdk> test/test_envoi_coupe.cpp $WS/*.cpp $WS/detail/*.cpp -o /tmp/test_envoi
//   for i in normal coupure silence debut ferme refuse rien; do /tmp/test_envoi $i & done; wait       (30 s de silence ramenées à 3)
#define CLAUDY_MAJ_CARTE MAJ_BOUCHE
#define CLAUDY_MAJ_COUPE_MS 3000UL
#define CLAUDY_MAJ_TRACE
#include "claudy_maj.h"
#include <arpa/inet.h>

std::atomic<int> relances{0}, annonces{0}, dernierePhase{-1}; std::atomic<uint32_t> relanceMs{0};
std::atomic<int> ecranVu{-1};
void redemarrer() { if (!relances++) relanceMs = millis(); for (;;) delay(1000); }           // comme sur la carte : on n'en revient pas
int esp_now_send(const uint8_t*, const uint8_t* d, int n) { if (claudyPauseValide(d, n)) { annonces++; dernierePhase = d[3]; } return ESP_OK; }

int ouvrir() { int s = socket(AF_INET, SOCK_STREAM, 0); sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_port = htons(WiFiServer::portEssai()); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  for (int i = 0; i < 50 && connect(s, (sockaddr*)&a, sizeof a); i++) delay(50); return s; }
void dire(int s, const std::string& t) { for (size_t k = 0; k < t.size();) { int n = send(s, t.data() + k, t.size() - k, MSG_NOSIGNAL); if (n <= 0) return; k += n; } }

int main(int, char** v) {
  std::string cas = v[1];
  WiFiServer::portEssai() = 20000 + getpid() % 20000;               // les essais tournent en même temps
  claudyMajEcran = [](uint8_t e, int) { ecranVu = e; };
  claudyMajDemander();
  std::thread([] { for (;;) claudyMajBoucle(); }).detach();        // loop() de la bouche
  int s = ouvrir();
  std::string prog(cas == "refuse" ? 200000 : 400000, '\x55'); prog[0] = '\xE9'; prog[12] = 9; prog[13] = 0;
  if (cas != "refuse") prog.replace(100000, strlen(claudyMajMarqueur()), claudyMajMarqueur());
  std::string avant = "--XX\r\nContent-Disposition: form-data; name=\"bin\"; filename=\"claudy_bouche.bin\"\r\nContent-Type: application/octet-stream\r\n\r\n", apres = "\r\n--XX--\r\n";
  uint32_t t0 = millis();
  if (cas != "rien") dire(s, "POST /maj?taille=" + std::to_string(prog.size()) + " HTTP/1.1\r\nHost: x\r\nContent-Type: multipart/form-data; boundary=XX\r\nContent-Length: " +
          std::to_string(avant.size() + prog.size() + apres.size()) + "\r\n\r\n" + avant);
  if (cas == "normal" || cas == "refuse") dire(s, prog + apres);
  if (cas == "coupure") {                                          // le Wi-Fi tombe 1,2 s, revient, et l'envoi se finit : la trace le raconte
    dire(s, prog.substr(0, 60000)); delay(300); memoireLibre = 9000;
    WiFi.arrive(ARDUINO_EVENT_WIFI_STA_DISCONNECTED, 200); delay(1200); WiFi.arrive(ARDUINO_EVENT_WIFI_STA_GOT_IP);
    memoireLibre = 150000; dire(s, prog.substr(60000) + apres);
  }
  if (cas == "silence" || cas == "ferme") dire(s, prog.substr(0, 60000));    // puis plus rien : le PC ou le Wi-Fi a disparu
  if (cas == "ferme") { shutdown(s, SHUT_WR); close(s); }
  uint32_t fin = cas == "rien" ? 3000 : 9500;
  while (!relances && millis() - t0 < fin) delay(20);
  float apresS = (relanceMs - t0) / 1000.0f;
  bool ok = cas == "normal" || cas == "coupure" ? relances && Update.fini && dernierePhase == PAUSE_OK && ecranVu == MAJ_ECRAN_OK
          : cas == "rien"   ? !relances
          : relances && apresS > 2 && !Update.fini && dernierePhase == PAUSE_RATE && ecranVu == MAJ_ECRAN_ERREUR && annonces > 0;
  claudyMajAvantDernier_ = claudyMajTrace_;                        // ce que la carte lit à son réveil suivant
  const ClaudyMajTrace& tr = claudyMajAvantDernier_;
  if (cas == "coupure") ok = ok && tr.coupures == 1 && tr.raison == 200 && tr.libreMin == 9000 && tr.rssiMin == -61 && tr.retourMs - tr.coupeMs >= 1190;
  if (cas == "silence") ok = ok && tr.coupures == 0 && tr.recu > 50000 && tr.dureeMs > 2000;
  if (cas == "coupure" || cas == "silence") printf("%s\n", claudyMajInfo().c_str());
  printf("%s %-8s : %s", ok ? "OK  " : "RATÉ", cas.c_str(), relances ? "redémarre" : "ne redémarre pas");
  if (relances) printf(" après %.1f s", apresS);
  printf(", nouveau programme %s, dernière annonce %d\n", Update.fini ? "installé" : "PAS installé (l'ancien reste)", (int)dernierePhase);
  fflush(stdout); _exit(!ok);
}
