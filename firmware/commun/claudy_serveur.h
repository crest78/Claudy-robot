// =====================================================================
//  Claudy : le serveur web des cartes, plus vif pour l'appli iPhone (26 déc. 2026)
//
//  Le serveur du cœur ESP32 2.0.17 s'occupe d'un seul visiteur à la fois, et
//  attend jusqu'à 5 s qu'il parle. Or un navigateur ouvre des liaisons
//  d'avance, sans rien demander : tout le reste patientait derrière. Ici, un
//  visiteur muet se met de côté dès que quelqu'un d'autre attend, et il est
//  servi quand il parle. Il n'est pas coupé : sa demande (un STOP…) se perdrait.
//
//  page() : l'appli part compressée, et le téléphone la garde. Si elle n'a pas
//  changé, on répond « 304 » en quelques octets au lieu de tout renvoyer.
//  -> il faut collectHeaders(…"If-None-Match"…)
//
//  Essai sur PC : claudy-robot, cerveau_test_web/test/test_serveur_vif.cpp
//  (même fichier dans claudy-robot et robot-claudy-deplacement)
// =====================================================================
#pragma once
#include <WebServer.h>
#ifndef CLAUDY_COTE
#define CLAUDY_COTE 4                                  // liaisons muettes mises de côté
#endif

class ClaudyServeur : public WebServer {
 public:
  using WebServer::WebServer;

  void handleClient() override {
    const uint32_t t = millis();
    if (_currentStatus == HC_WAIT_READ && t - _statusChange > MUET_MS && !_currentClient.available() && _server.hasClient()) {
      Attente* a = &cote_[0];                          // une place libre, sinon celle du plus ancien
      for (Attente& x : cote_) if (!x.c) { a = &x; break; } else if (t - x.depuis > t - a->depuis) a = &x;
      a->c = _currentClient; a->depuis = _statusChange;
      _currentClient = WiFiClient();
      _currentStatus = HC_NONE;
    }
    if (_currentStatus == HC_NONE) {
      for (Attente& x : cote_) {
        if (!x.c) { x.c = WiFiClient(); continue; }    // parti : on rend sa liaison à la carte
        if (x.c.available()) {                         // il parle enfin : à lui
          _currentClient = x.c; _currentStatus = HC_WAIT_READ; _statusChange = t;
          x.c = WiFiClient();
          break;
        }
        if (t - x.depuis > HTTP_MAX_DATA_WAIT) x.c = WiFiClient();      // 5 s sans rien dire, comme le serveur d'origine
      }
    }
    WebServer::handleClient();
  }

  // Page rangée en gzip ; version = change avec son contenu (fabriquée avec elle)
  void page(const uint8_t* gz, size_t taille, const char* version) {
    const String etiquette = String("\"") + version + "\"";
    sendHeader("ETag", etiquette);
    sendHeader("Cache-Control", "no-cache");           // le téléphone la garde, mais demande si elle a changé
    if (header("If-None-Match").indexOf(etiquette) >= 0) { send(304, "text/html; charset=utf-8", ""); return; }
    sendHeader("Content-Encoding", "gzip");
    send_P(200, "text/html; charset=utf-8", (PGM_P)gz, taille);
  }

 private:
  static constexpr uint32_t MUET_MS = 50;              // une vraie demande suit l'ouverture de quelques ms
  struct Attente { WiFiClient c; uint32_t depuis = 0; };
  Attente cote_[CLAUDY_COTE];                                    // un iPhone en ouvre quelques-unes ; la carte a 16 liaisons en tout
};
