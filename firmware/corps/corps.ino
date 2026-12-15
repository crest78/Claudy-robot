// =====================================================================
//  Claudy — ESP DU CORPS (ESP32 DevKit classique dans le socle)
//
//  Remplace la PCA9685 (15 déc.) : plus de bus I2C fragile qui monte dans
//  le cou. Le cerveau (tête) garde toute la logique et envoie par ESP-NOW
//  les impulsions des servos ; cette carte les applique directement et lui
//  renvoie les trames du radar LD2450.
//
//  Brochage (ESP32 classique, broches sûres : ni 6-11 flash, ni 0/2/5/12/15 strapping)
//    voie 0  cou S0 ............ GPIO 25
//    voie 1  (libre) ........... GPIO 26
//    voie 2  bras droit S2 ..... GPIO 32
//    voie 3  bras gauche S3 .... GPIO 33
//    voies 4-7 (libres) ........ GPIO 27, 13, 4, 19
//    radar LD2450 : TX radar -> GPIO 16, RX radar <- GPIO 17 (inversion détectée toute seule)
//    réservé : LED torse/socle GPIO 23, MPU6050 SDA 21 / SCL 22
//    LED bleue de la carte (GPIO 2) : clignote vite = ordres du cerveau reçus,
//                                     lent = Wi-Fi OK mais pas de cerveau, fixe éteinte = pas de Wi-Fi
//
//  Wi-Fi : rejoint « Claudy robot » (base ou cerveau seul) en 192.168.4.215.
//  Mise à jour par Wi-Fi : http://192.168.4.215/maj (appli : Réglages > Mettre à jour > Corps).
//  Sans ordre du cerveau, les servos gardent leur dernière position.
//  Moniteur série 115200 : « e » = état, « 0 1500 » = voie 0 à 1500 µs, « x » = tout relâcher.
// =====================================================================
#include <WiFi.h>
#include <WebServer.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include "src/commun/claudy_messages.h"
#include "src/commun/claudy_corps.h"
#define CLAUDY_MAJ_CARTE MAJ_CORPS
#include "src/commun/claudy_maj.h"

const int PIN_VOIE[CLAUDY_CORPS_NB_VOIES] = {25, 26, 32, 33, 27, 13, 4, 19};
#define PIN_LED 2
#define RESOLUTION 16                  // LEDC 50 Hz sur 16 bits : 1 pas = 0,3 µs
const IPAddress IP_CORPS(192, 168, 4, 215), PASSERELLE(192, 168, 4, 1), MASQUE(255, 255, 255, 0);
const uint8_t DIFFUSION[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

WebServer serveur(80);
bool espnowOk = false;
volatile uint16_t usDemande[CLAUDY_CORPS_NB_VOIES];
volatile bool nouveau = false;
volatile uint32_t dernierOrdre = 0, ordresCompte = 0;
uint16_t usActuel[CLAUDY_CORPS_NB_VOIES];
uint16_t ordresS = 0;

// ---------------- servos (LEDC) ----------------
void sortie(int v, uint16_t us) {
  if (us == usActuel[v]) return;
  usActuel[v] = us;
  uint32_t duty = us ? (uint32_t)us * 65536UL / 20000UL : 0;   // 0 = plus d'impulsion : servo relâché
  ledcWrite(v, duty);
}
void relacherTout() { for (int v = 0; v < CLAUDY_CORPS_NB_VOIES; v++) sortie(v, 0); }

// ---------------- radar LD2450 ----------------
struct ModeRadar { int8_t rx, tx; uint32_t baud; };
const ModeRadar MODES[] = { {16, 17, 256000}, {17, 16, 256000}, {16, 17, 115200}, {17, 16, 115200} };
int mode = 0;
uint8_t trame[30]; int trameN = 0;
uint32_t trameMs = 0, modeMs = 0, trames = 0;
uint16_t tramesS = 0;
bool radarTrouve = false;

void radarOuvrir(int m) {
  mode = m;
  Serial2.end();
  Serial2.setRxBufferSize(1024);
  Serial2.begin(MODES[m].baud, SERIAL_8N1, MODES[m].rx, MODES[m].tx);
  trameN = 0; modeMs = millis();
}
void radar() {
  static const uint8_t ENTETE[4] = {0xAA, 0xFF, 0x03, 0x00};
  while (Serial2.available()) {
    uint8_t c = Serial2.read();
    if (trameN < 4) { trameN = (c == ENTETE[trameN]) ? trameN + 1 : (c == 0xAA ? 1 : 0); if (trameN) trame[trameN - 1] = c; continue; }
    trame[trameN++] = c;
    if (trameN == 30) {
      if (trame[28] == 0x55 && trame[29] == 0xCC) {
        if (!radarTrouve) Serial.printf("radar OK : RX GPIO %d, TX GPIO %d, %u bauds\n", MODES[mode].rx, MODES[mode].tx, MODES[mode].baud);
        radarTrouve = true; trames++; trameMs = millis();
        if (espnowOk) {
          ClaudyRadarMsg r = {CLAUDY_RADAR_MAGIC, CLAUDY_CORPS_VERSION, {}};
          memcpy(r.trame, trame, 30);
          esp_now_send(DIFFUSION, (const uint8_t*)&r, sizeof r);
        }
      }
      trameN = 0;
    }
  }
  if (millis() - trameMs > 2500 && millis() - modeMs > 2500) { radarTrouve = false; radarOuvrir((mode + 1) % 4); }
}

// ---------------- ESP-NOW ----------------
void recu(const uint8_t* mac, const uint8_t* d, int n) {
  if (claudyMajRecu(d, n)) return;
  if (n == (int)sizeof(ClaudyServosMsg) && d[0] == CLAUDY_SERVOS_MAGIC && d[1] == CLAUDY_CORPS_VERSION) {
    const ClaudyServosMsg* m = (const ClaudyServosMsg*)d;
    for (int v = 0; v < CLAUDY_CORPS_NB_VOIES; v++) usDemande[v] = m->us[v];
    nouveau = true; dernierOrdre = millis(); ordresCompte++;
  }
}
void espnowDemarrer() {
  if (espnowOk) esp_now_deinit();
  espnowOk = esp_now_init() == ESP_OK;
  if (!espnowOk) { Serial.println("ESP-NOW indisponible"); return; }
  esp_now_register_recv_cb(recu);
  esp_now_peer_info_t p = {}; memcpy(p.peer_addr, DIFFUSION, 6); p.channel = 0; p.ifidx = WIFI_IF_STA;
  esp_now_add_peer(&p);
  Serial.printf("ESP-NOW prêt (canal %d)\n", WiFi.channel());
}
void envoyerEtat() {
  if (!espnowOk) return;
  ClaudyCorpsMsg e = {};
  e.magic = CLAUDY_CORPS_MAGIC; e.version = CLAUDY_CORPS_VERSION;
  if (radarTrouve) { e.radarRx = MODES[mode].rx; e.radarTx = MODES[mode].tx; e.radarBaud = MODES[mode].baud; }
  e.radarTramesS = tramesS; e.servosRecus = ordresS; e.secondes = millis() / 1000;
  esp_now_send(DIFFUSION, (const uint8_t*)&e, sizeof e);
}

// ---------------- Wi-Fi « Claudy robot » ----------------
bool connecte = false;
void wifi() {
  bool c = WiFi.status() == WL_CONNECTED;
  if (c && !connecte) {
    Serial.printf("Wi-Fi « %s » OK : http://%s (canal %d)\n", CLAUDY_MAJ_WIFI, WiFi.localIP().toString().c_str(), WiFi.channel());
    espnowDemarrer();            // le canal a pu changer (base <-> cerveau seul)
  }
  if (!c && connecte) Serial.println("Wi-Fi perdu : les servos gardent leur position, je cherche « Claudy robot »");
  connecte = c;
}

String jsonEtat() {
  String s = "{\"carte\":\"corps\",\"wifi\":"; s += connecte ? "true" : "false";
  s += ",\"canal\":" + String(WiFi.channel());
  s += ",\"cerveau\":"; s += (dernierOrdre && millis() - dernierOrdre < 1500) ? "true" : "false";
  s += ",\"ordres_s\":" + String(ordresS) + ",\"us\":[";
  for (int v = 0; v < CLAUDY_CORPS_NB_VOIES; v++) { if (v) s += ","; s += usActuel[v]; }
  s += "],\"radar\":{\"ok\":"; s += radarTrouve ? "true" : "false";
  s += ",\"rx\":" + String(MODES[mode].rx) + ",\"tx\":" + String(MODES[mode].tx) + ",\"baud\":" + String(MODES[mode].baud);
  s += ",\"trames_s\":" + String(tramesS) + "},\"secondes\":" + String(millis() / 1000) + "}";
  return s;
}

void serie() {
  if (!Serial.available()) return;
  String l = Serial.readStringUntil('\n'); l.trim();
  if (!l.length()) return;
  if (l[0] == 'e') Serial.println(jsonEtat());
  else if (l[0] == 'x') { relacherTout(); Serial.println("tout relâché"); }
  else if (l[0] >= '0' && l[0] <= '7') { int v = l[0] - '0'; int us = l.substring(1).toInt(); sortie(v, us ? constrain(us, 500, 2500) : 0); Serial.printf("voie %d -> %d µs\n", v, usActuel[v]); }
  else Serial.println("? e = état, x = tout relâcher, « 0 1500 » = voie 0 à 1500 µs");
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.printf("\nClaudy — ESP du corps (messages rév. %d), compilé le " __DATE__ " " __TIME__ "\n", CLAUDY_MESSAGES_REVISION);
  pinMode(PIN_LED, OUTPUT);
  for (int v = 0; v < CLAUDY_CORPS_NB_VOIES; v++) {
    ledcSetup(v, 50, RESOLUTION);
    ledcAttachPin(PIN_VOIE[v], v);
    ledcWrite(v, 0);                 // démarre relâché : rien ne bouge avant un ordre du cerveau
  }
  radarOuvrir(0);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.config(IP_CORPS, PASSERELLE, MASQUE);
  WiFi.setAutoReconnect(true);
  WiFi.begin(CLAUDY_MAJ_WIFI, CLAUDY_MAJ_MDP);
  serveur.on("/", [] { claudyMajCors(serveur); serveur.send(200, "application/json", jsonEtat()); });
  serveur.on("/etat", [] { claudyMajCors(serveur); serveur.send(200, "application/json", jsonEtat()); });
  claudyMajRoutes(serveur);
  serveur.begin();
  Serial.println("Servos relâchés. J'attends « Claudy robot » et les ordres du cerveau.");
}

void loop() {
  serveur.handleClient();
  wifi();
  if (!connecte) {                     // pas de Wi-Fi depuis 20 s : on relance la connexion
    static uint32_t t = 0;
    if (millis() - t > 20000) { t = millis(); WiFi.disconnect(false, false); WiFi.begin(CLAUDY_MAJ_WIFI, CLAUDY_MAJ_MDP); }
  }
  if (nouveau) {
    nouveau = false;
    for (int v = 0; v < CLAUDY_CORPS_NB_VOIES; v++) { uint16_t us = usDemande[v]; sortie(v, us ? constrain(us, 500, 2500) : 0); }
  }
  radar();
  static uint32_t t1 = 0, n0 = 0, o0 = 0;
  if (millis() - t1 >= 1000) { tramesS = trames - n0; n0 = trames; ordresS = ordresCompte - o0; o0 = ordresCompte; t1 = millis(); }
  static uint32_t te = 0;
  if (millis() - te >= 500) { te = millis(); envoyerEtat(); }
  // LED bleue : vite = cerveau entendu, lent = Wi-Fi sans cerveau, éteinte = pas de Wi-Fi
  bool cerveau = dernierOrdre && millis() - dernierOrdre < 1500;
  digitalWrite(PIN_LED, !connecte ? LOW : ((millis() / (cerveau ? 120 : 800)) & 1));
  serie();
  delay(1);
}
