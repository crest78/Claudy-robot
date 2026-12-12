// =====================================================================
//  Claudy : ESP32 de la BASE ROULANTE
//
//  ESP-NOW (cerveau, télécommande)  ->  cet ESP32  ->  SKR Mini E3 (Marlin)
//        ClaudyRouesMsg                    port TFT, G-code 115200 bauds
//
//  Moniteur série 115200, fin de ligne « Nouvelle ligne », pour tester sans
//  le cerveau :
//    a 20      avancer de 20 cm          r 10   reculer de 10 cm
//    g 90      tourner à gauche de 90°   d 45   tourner à droite de 45°
//    v 30 90   virage de 90° sur 30 cm de rayon (angle négatif = à droite)
//    c 30      carré de 30 cm            s      stop     l   roue libre
//    m         adresse MAC et état de la SKR
//
//  Réglages de la base (diamètre des roues, voie) : claudy_roues_skr.h.
// =====================================================================
#include <Arduino.h>
// Inclus ici pour que PlatformIO trouve la bibliothèque WiFi : il ne lit pas
// les en-têtes de ../commun (claudy_envoi.h) pour chercher les dépendances.
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include "claudy_roues.h"
#include "claudy_roues_skr.h"

#ifndef PORT_SKR
#define PORT_SKR Serial2
#endif

ClaudyRoues roues(PORT_SKR);
static bool skrOk = false;
static QueueHandle_t fileOrdres;

// --- réception ESP-NOW (tâche Wi-Fi : on ne fait que ranger le message) ---
static void surReception(const uint8_t* mac, const uint8_t* data, int len) {
  if (len == sizeof(ClaudyRouesMsg) && data[0] == CLAUDY_ROUES_MAGIC && data[1] == CLAUDY_ROUES_VERSION) {
    ClaudyRouesMsg m;
    memcpy(&m, data, sizeof m);
    if (m.ordre == ROUES_STOP) xQueueReset(fileOrdres);   // le stop passe devant tout le reste
    xQueueSend(fileOrdres, &m, 0);
  }
}

static void repondre(uint8_t numero, bool ok) {
  ClaudyRouesEtat e = { CLAUDY_ROUES_ETAT_MAGIC, CLAUDY_ROUES_VERSION, numero, (uint8_t)ok, (uint8_t)skrOk };
  esp_now_send(CLAUDY_DIFFUSION, (const uint8_t*)&e, sizeof e);
}

static bool connecterSkr() {
  skrOk = roues.demarrer();
  Serial.println(skrOk ? "SKR : ok" : "SKR muette : alim/interrupteur, TX->RX, RX<-TX, GND ?");
  return skrOk;
}

static bool executer(const ClaudyRouesMsg& m) {
  if (!skrOk && !connecterSkr()) return false;
  float v = m.vitesse;
  switch (m.ordre) {
    case ROUES_STOP:    return roues.stop();
    case ROUES_AVANCER: return roues.avancer(m.a / 10.0f, v);
    case ROUES_TOURNER: return roues.tourner(m.a / 10.0f, v);
    case ROUES_VIRAGE:  return roues.virage(m.a / 10.0f, m.b / 10.0f, v);
    case ROUES_LIBRE:   return roues.roueLibre();
  }
  return false;
}

// --- commandes du moniteur série ---
static void commandeSerie(String l) {
  l.trim();
  if (!l.length()) return;
  char c = l[0];
  float x = 0, y = 0;
  sscanf(l.c_str() + 1, "%f %f", &x, &y);
  bool ok = true;
  if (!skrOk && c != 'm' && !connecterSkr()) return;
  switch (c) {
    case 'a': ok = roues.avancer(x ? x : 10); break;
    case 'r': ok = roues.reculer(x ? x : 10); break;
    case 'g': ok = roues.tourner(x ? x : 90); break;
    case 'd': ok = roues.tourner(-(x ? x : 90)); break;
    case 'v': ok = roues.virage(x, y); break;
    case 'c':
      for (int i = 0; i < 4 && ok; i++) ok = roues.avancer(x ? x : 20) && roues.tourner(90);
      break;
    case 's': ok = roues.stop(); break;
    case 'l': ok = roues.roueLibre(); break;
    case 'm':
      Serial.printf("MAC %s, canal %d, SKR %s\n", WiFi.macAddress().c_str(), CLAUDY_CANAL_ESPNOW,
                    connecterSkr() ? "ok" : "muette");
      return;
    default:
      Serial.println("a 20 | r 10 | g 90 | d 45 | v 30 90 | c 30 | s | l | m");
      return;
  }
  Serial.println(ok ? "ok" : "refusé par la SKR (ou pas de réponse)");
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.printf("\nClaudy : base roulante (messages rev %d)\n", CLAUDY_MESSAGES_REVISION);
  fileOrdres = xQueueCreate(16, sizeof(ClaudyRouesMsg));
  if (claudyEnvoiDemarrer()) {
    esp_now_register_recv_cb(surReception);
    Serial.printf("ESP-NOW prêt (canal %d), MAC %s\n", CLAUDY_CANAL_ESPNOW, WiFi.macAddress().c_str());
  } else {
    Serial.println("ESP-NOW : échec");
  }
  delay(1500);          // la SKR démarre en même temps (même interrupteur)
  connecterSkr();
}

void loop() {
  static int dernierNumero = -1;
  static uint32_t dernierInstant = 0;
  ClaudyRouesMsg m;
  if (xQueueReceive(fileOrdres, &m, pdMS_TO_TICKS(20)) == pdTRUE) {
    // un même numéro reçu 2 fois en moins d'1 s = doublon
    if (m.numero == dernierNumero && millis() - dernierInstant < 1000) return;
    dernierNumero = m.numero;
    dernierInstant = millis();
    bool ok = executer(m);
    if (!ok) skrOk = false;
    Serial.printf("ordre %u (n°%u) : %s\n", m.ordre, m.numero, ok ? "ok" : "échec");
    repondre(m.numero, ok);
  }
  static String ligne;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n') { commandeSerie(ligne); ligne = ""; }
    else if (c != '\r') ligne += c;
  }
}
