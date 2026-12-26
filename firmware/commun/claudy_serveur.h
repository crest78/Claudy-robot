// =====================================================================
//  Claudy : le serveur web des cartes, plus vif pour l'appli iPhone (26 déc. 2026)
//
//  Le serveur du cœur ESP32 2.0.17 s'occupe d'un seul visiteur à la fois, et
//  attend jusqu'à 5 s qu'il parle. Or un navigateur ouvre des liaisons
//  d'avance, sans rien demander : tout le reste patientait derrière. Ici, un
//  visiteur muet laisse sa place dès que quelqu'un d'autre attend.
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

#ifndef CLAUDY_SERVEUR_MUET_MS
#define CLAUDY_SERVEUR_MUET_MS 150     // une vraie demande suit l'ouverture de quelques ms ; large pour un Wi-Fi faible
#endif

class ClaudyServeur : public WebServer {
 public:
  using WebServer::WebServer;

  void handleClient() override {
    if (_currentStatus == HC_WAIT_READ && millis() - _statusChange > CLAUDY_SERVEUR_MUET_MS &&
        !_currentClient.available() && _server.hasClient()) {
      _currentClient = WiFiClient();   // ferme la liaison muette
      _currentStatus = HC_NONE;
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
};
