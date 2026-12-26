// Essai sur PC de commun/claudy_serveur.h, avec le VRAI serveur web du cœur ESP32 2.0.17.
//   cd firmware/cerveau_test_web ; C=<cœur esp32 2.0.17> ; WS=$C/libraries/WebServer/src
//   g++ -w -fpermissive -std=c++17 -pthread -Itest/faux_wifi -I../commun -I$WS -I<dossier de http_parser.h, dans $C/tools/sdk> test/test_serveur_vif.cpp $WS/*.cpp $WS/detail/*.cpp -o /tmp/test_vif && /tmp/test_vif
#include "Arduino.h"
#include "claudy_serveur.h"
#include <arpa/inet.h>

const uint8_t PAGE_GZ[] = {0x1f, 0x8b, 0, 1, 2, 0, 3, 4};           // des zéros dedans : la longueur ne doit pas s'y arrêter
int port = 0, rates = 0;
int ouvrir() { int s = socket(AF_INET, SOCK_STREAM, 0); sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_port = htons(port); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  for (int i = 0; i < 50 && connect(s, (sockaddr*)&a, sizeof a); i++) delay(20); return s; }
std::string lire(int s) { std::string r; char b[4096]; int n; while ((n = recv(s, b, sizeof b, 0)) > 0) r.append(b, n); close(s); return r; }
std::string demander(const std::string& chemin, const std::string& plus = "", int avantMs = 0) {
  int s = ouvrir(); if (avantMs) delay(avantMs);
  std::string q = "GET " + chemin + " HTTP/1.1\r\nHost: x\r\n" + plus + "\r\n"; send(s, q.data(), q.size(), MSG_NOSIGNAL); return lire(s);
}
void voir(bool ok, const char* quoi) { printf("%s %s\n", ok ? "OK  " : "RATÉ", quoi); if (!ok) rates++; }
template <class S> uint32_t attente(S& srv) {                        // une liaison ouverte sans rien dire, puis une vraie demande
  int muet = ouvrir(); delay(50);
  uint32_t t = millis(); std::string r = demander("/etat"); t = millis() - t;
  close(muet); return r.find("coucou") != std::string::npos ? t : 99999;
}
template <class S> void tourner(S* s) { static const char* h[] = {"If-None-Match"}; s->collectHeaders(h, 1);
  s->on("/etat", [s] { s->send(200, "text/plain", "coucou"); }); s->begin(); std::thread([s] { for (;;) { s->handleClient(); } }).detach(); }

int main() {
  port = WiFiServer::portEssai() = 20000 + getpid() % 20000;
  auto* avant = new WebServer(80); tourner(avant);
  uint32_t a = attente(*avant);
  port = WiFiServer::portEssai() = port + 1;
  auto* apres = new ClaudyServeur(80); apres->on("/", [apres] { apres->page(PAGE_GZ, sizeof PAGE_GZ, "abc123"); }); tourner(apres);
  uint32_t b = attente(*apres);
  printf("derrière une liaison muette : %u ms avant, %u ms maintenant\n", a, b);
  voir(a > 4000 && a < 6000, "le serveur d'origine fait bien attendre environ 5 s");
  voir(b < 400, "le nouveau répond tout de suite");
  {   // des liaisons d'avance, dépassées par d'autres, puis utilisées : aucune demande ne doit se perdre (un STOP, par exemple)
    int m[3]; for (int& x : m) x = ouvrir();
    for (int i = 0; i < 4; i++) demander("/etat");
    int ok = 0; const char q[] = "GET /etat HTTP/1.1\r\nHost: x\r\n\r\n";
    for (int x : m) { send(x, q, sizeof q - 1, MSG_NOSIGNAL); ok += lire(x).find("coucou") != std::string::npos; }
    printf("%d demandes servies sur 3\n", ok); voir(ok == 3, "une liaison dépassée est servie quand elle parle enfin");
    int trop[7]; for (int& x : trop) x = ouvrir();
    uint32_t t = millis(); demander("/etat"); t = millis() - t; for (int x : trop) close(x);
    printf("derrière 7 liaisons muettes : %u ms\n", t); voir(t < 1000, "beaucoup de liaisons muettes ne bloquent pas");
  }
  voir(demander("/etat", "", 600).find("coucou") != std::string::npos, "un visiteur lent, seul, est toujours servi");
  std::string r = demander("/");
  size_t corps = r.find("\r\n\r\n") + 4;
  voir(r.find(" 200 ") < 20 && r.find("Content-Encoding: gzip") != std::string::npos && r.size() - corps == sizeof PAGE_GZ && !memcmp(r.data() + corps, PAGE_GZ, sizeof PAGE_GZ), "la page part compressée, entière");
  r = demander("/", "If-None-Match: \"abc123\"\r\n");
  voir(r.find(" 304 ") < 20 && r.find("gzip") == std::string::npos && r.size() < 250, "page déjà connue : 304, rien à renvoyer");
  voir(demander("/", "If-None-Match: \"vieux\"\r\n").find(" 200 ") < 20, "autre version : la page repart");
  fflush(stdout); _exit(rates);
}
