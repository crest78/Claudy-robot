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
//    ruban LED torse + socle : DIN GPIO 23 (5 V et GND du ruban sur les Wago)
//    MPU6050 (GY-521) : SDA GPIO 21, SCL GPIO 22, VCC 3V3 de cette carte, GND, AD0 au GND (0x68)
//    LED bleue de la carte (GPIO 2) : clignote vite = ordres du cerveau reçus,
//                                     lent = Wi-Fi OK mais pas de cerveau, fixe éteinte = pas de Wi-Fi
//
//  Wi-Fi : la box si elle est enregistrée (appli : Réglages > Wi-Fi de la box),
//  http://claudy-corps.local ; sinon « Claudy robot » (base ou cerveau seul) en 192.168.100.215.
//  Il essaie l'un puis l'autre tant qu'il n'est pas connecté.
//  Mise à jour par Wi-Fi : /maj (appli : Réglages > Mettre à jour > Corps).
//  Sans ordre du cerveau, les servos gardent leur dernière position.
//  Moniteur série 115200 : « e » = état, « 0 1500 » = voie 0 à 1500 µs, « x » = tout relâcher.
// =====================================================================
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <Wire.h>
#include <FastLED.h>
#include "src/commun/claudy_messages.h"
#include "src/commun/claudy_corps.h"
#include "src/commun/claudy_lumieres.h"   // effet 6 « Vivant » : le torse et le socle suivent le visage
#define CLAUDY_MAJ_CARTE MAJ_CORPS
#include "src/commun/claudy_box.h"
#include "src/commun/claudy_maj.h"

const int PIN_VOIE[CLAUDY_CORPS_NB_VOIES] = {25, 26, 32, 33, 27, 13, 4, 19};
#define PIN_LED 2
#define RESOLUTION 16                  // LEDC 50 Hz sur 16 bits : 1 pas = 0,3 µs
const IPAddress IP_CORPS(192, 168, 100, 215), PASSERELLE(192, 168, 100, 1), MASQUE(255, 255, 255, 0);
const uint8_t DIFFUSION[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

WebServer serveur(80);
void envoyerMpu();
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

// ---------------- ruban LED torse + socle (réglages envoyés par le cerveau) ----------------
namespace led {
const int PIN = 23, MAX = 120;
const uint8_t LUM_MAX = 153;          // 60 % maxi (revue électrique 16 déc. : fusible 5 A pour tout Claudy)
CRGB leds[MAX];
ClaudyLedsMsg r = {CLAUDY_LEDS_MAGIC, CLAUDY_CORPS_VERSION, 0, -1, {0, 0, 0}, {0, 0, 0}, {}};   // éteint avant le 1er message
volatile bool nouveau = false;
ClaudyLedsMsg recu;
bool change = true;
lumieres::Visage visage;                 // ce que fait le visage (synchro de l'œil gauche)
volatile bool syncNouvelle = false;
ClaudyYeuxSync sync;
lumieres::Monde monde;                   // la voix, les gens, les jeux : dit par le cerveau (ClaudyAmbianceMsg)
volatile bool ambNouvelle = false;
ClaudyAmbianceMsg amb;
uint32_t dessinUs = 0;                   // temps de calcul d'une image, en moyenne (/etat)
void demarrer() {
  FastLED.addLeds<WS2812B, PIN, GRB>(leds, MAX);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, 1000);   // 1 A maxi pour ce ruban (fusible 5 A pour tout Claudy)
  FastLED.clear(true);
}
void boucle() {
  if (nouveau) { nouveau = false; if (memcmp(&r, &recu, sizeof r)) { r = recu; change = true; } }
  if (syncNouvelle) { ClaudyYeuxSync s = sync; syncNouvelle = false; lumieres::recuSync(visage, s, millis()); }
  if (ambNouvelle) { ClaudyAmbianceMsg a = amb; ambNouvelle = false; lumieres::recuAmbiance(monde, a, millis()); }
  static uint32_t t = 0;
  // 60 images/s ; 40 pendant un son, comme avant, pour ne rien changer à ce que l'ampli entend
  if (millis() - t < (monde.est(AMB_SON) ? 25 : 16)) return;
  t = millis();
  uint32_t t0 = micros();
  lumieres::avancer(monde, visage, t);
  bool anime = false, vivant = true;       // vivant : toutes les zones allumées suivent Claudy
  fill_solid(leds, MAX, CRGB::Black);
  int total = min(MAX, r.n[0] + r.n[1] + r.n[2]);
  if (r.compte >= 0) {
    for (int i = 0; i < total; i += 10) leds[i] = CRGB(40, 0, 0);
    if (r.compte < MAX) leds[r.compte] = CRGB(0, 255, 0);
    anime = true;
  } else {
    // ordre réel sur le ruban : il part de l'ESP (socle) → socle avant, socle reste, puis il monte au torse
    const int ORDRE[3] = {1, 2, 0};
    int d = 0;
    for (int j = 0; j < CLAUDY_LEDS_NZ; j++) {
      int k = j < 3 ? ORDRE[j] : j;
      int n = r.n[k];
      CRGB c(r.rgb[k][0], r.rgb[k][1], r.rgb[k][2]);
      if (r.effet[k] == LED_VIVANT) {           // zones : torse = 1, socle avant = 2, socle reste = 3
        lumieres::dessiner(leds + d, min(n, MAX - d), (uint8_t)(k + 1), visage, monde, t);
        anime = true; d += n; continue;
      }
      if (n && r.effet[k]) vivant = false;
      if (r.effet[k] > LED_VIVANT) {            // 7 à 12 : une ambiance fixe
        lumieres::effetChoisi(leds + d, min(n, MAX - d), (uint8_t)(k + 1), r.effet[k], c, monde, t);
        anime = true; d += n; continue;
      }
      for (int i = 0; i < n && d + i < MAX; i++) {
        CRGB& p = leds[d + i];
        switch (r.effet[k]) {
          case 1: p = c; break;                                                                         // fixe
          case 2: p = c; p.nscale8(40 + scale8(sin8(millis() / 12), 215)); anime = true; break;          // respire
          case 3: p = CHSV((millis() / 15) + i * 256 / max(n, 1), 255, 255); anime = true; break;          // arc-en-ciel
          case 4: { int pos = (millis() / 60) % max(n, 1); int e = (i - pos + n) % n; p = c; p.nscale8(e < 4 ? 255 - e * 60 : 0); anime = true; break; }
          case 5: p = random8() < 20 ? c : CRGB(c).nscale8(25); anime = true; break;                    // scintille
          default: break;                                                                               // éteint
        }
      }
      d += n;
    }
  }
  dessinUs += ((int32_t)(micros() - t0) - (int32_t)dessinUs) / 16;
  if (anime || change) {
    float lum = r.lum * (vivant && r.compte < 0 ? lumieres::elan(monde, t) : 1);        // la voix et les surprises poussent la lumière
    FastLED.setBrightness((uint8_t)min<float>(lum, LUM_MAX)); FastLED.show(); change = false;
  }
}
}  // namespace led

// ---------------- MPU6050 (lu ici, calculs faits par le cerveau) ----------------
namespace mpu {
const uint8_t ADR = 0x68;
bool ok = false; uint8_t id = 0;
int16_t v[7];
bool ecrire(uint8_t reg, uint8_t x) { Wire.beginTransmission(ADR); Wire.write(reg); Wire.write(x); return Wire.endTransmission() == 0; }
void chercher() {
  Wire.beginTransmission(ADR);
  if (Wire.endTransmission() != 0) { ok = false; return; }
  Wire.beginTransmission(ADR); Wire.write(0x75); Wire.endTransmission(false);
  Wire.requestFrom(ADR, (uint8_t)1); id = Wire.available() ? Wire.read() : 0;
  ok = ecrire(0x6B, 0x01) && ecrire(0x1A, 0x03) && ecrire(0x1B, 0x08) && ecrire(0x1C, 0x08);   // réveil, filtre 44 Hz, ±500 °/s, ±4 g
  if (ok) Serial.printf("MPU6050 trouvé (0x68, puce 0x%02X)\n", id);
}
void boucle() {
  static uint32_t t = 0, cherche = 0;
  if (!ok) { if (millis() - cherche > 5000) { cherche = millis(); chercher(); } }
  if (millis() - t < 20) return;
  t = millis();
  if (ok) {
    Wire.beginTransmission(ADR); Wire.write(0x3B);
    if (Wire.endTransmission(false) != 0 || Wire.requestFrom(ADR, (uint8_t)14) != 14) { ok = false; Serial.println("MPU6050 perdu"); }
    else for (int i = 0; i < 7; i++) { v[i] = Wire.read() << 8; v[i] |= Wire.read(); }
  }
  static uint32_t te = 0;
  if (ok || millis() - te > 1000) { te = millis(); envoyerMpu(); }   // absent : on le dit 1 fois/s
}
}  // namespace mpu

// ---------------- ESP-NOW ----------------
void recu(const uint8_t* mac, const uint8_t* d, int n) {
  if (claudyMajRecu(d, n)) return;
  if (n == (int)sizeof(ClaudyServosMsg) && d[0] == CLAUDY_SERVOS_MAGIC && d[1] == CLAUDY_CORPS_VERSION) {
    const ClaudyServosMsg* m = (const ClaudyServosMsg*)d;
    for (int v = 0; v < CLAUDY_CORPS_NB_VOIES; v++) usDemande[v] = m->us[v];
    nouveau = true; dernierOrdre = millis(); ordresCompte++;
  } else if (n == (int)sizeof(ClaudyYeuxSync) && d[0] == CLAUDY_SYNC_MAGIC && d[1] == CLAUDY_SYNC_VERSION && !led::syncNouvelle) {
    memcpy(&led::sync, d, sizeof led::sync); led::syncNouvelle = true;
  } else if (n == (int)sizeof(ClaudyAmbianceMsg) && d[0] == CLAUDY_AMBIANCE_MAGIC && d[1] == CLAUDY_CORPS_VERSION && !led::ambNouvelle) {
    memcpy(&led::amb, d, sizeof led::amb); led::ambNouvelle = true;
  } else if (n == (int)sizeof(ClaudyLedsMsg) && d[0] == CLAUDY_LEDS_MAGIC && d[1] == CLAUDY_CORPS_VERSION && !led::nouveau) {
    memcpy(&led::recu, d, sizeof led::recu); led::nouveau = true;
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
void envoyerMpu() {
  if (!espnowOk) return;
  ClaudyMpuMsg m = {CLAUDY_MPU_MAGIC, CLAUDY_CORPS_VERSION, (uint8_t)mpu::ok, mpu::id, {}};
  memcpy(m.v, mpu::v, sizeof m.v);
  esp_now_send(DIFFUSION, (const uint8_t*)&m, sizeof m);
}
void envoyerEtat() {
  if (!espnowOk) return;
  ClaudyCorpsMsg e = {};
  e.magic = CLAUDY_CORPS_MAGIC; e.version = CLAUDY_CORPS_VERSION;
  if (radarTrouve) { e.radarRx = MODES[mode].rx; e.radarTx = MODES[mode].tx; e.radarBaud = MODES[mode].baud; }
  e.radarTramesS = tramesS; e.servosRecus = ordresS; e.secondes = millis() / 1000;
  esp_now_send(DIFFUSION, (const uint8_t*)&e, sizeof e);
}

// ---------------- Wi-Fi : la box, sinon « Claudy robot » ----------------
bool connecte = false, essaiBox = false, surBox = false;
Preferences prefsWifi;
String boxSsid, boxMdp;
void rejoindre(bool box) {
  WiFi.disconnect(false, false);
  connecte = false;                  // sinon un changement rapide passe inaperçu et la carte se croit sur l'ancien Wi-Fi
  essaiBox = box;
  if (box) { WiFi.config(INADDR_NONE, INADDR_NONE, INADDR_NONE); WiFi.begin(boxSsid.c_str(), boxMdp.c_str()); }
  else { WiFi.config(IP_CORPS, PASSERELLE, MASQUE); WiFi.begin(CLAUDY_MAJ_WIFI, CLAUDY_MAJ_MDP); }
  Serial.printf("Wi-Fi : j'essaie « %s »\n", box ? boxSsid.c_str() : CLAUDY_MAJ_WIFI);
}
void wifi() {
  bool c = WiFi.status() == WL_CONNECTED;
  if (c && !connecte) {
    surBox = essaiBox;
    Serial.printf("Wi-Fi « %s » OK : http://%s (canal %d)\n", surBox ? boxSsid.c_str() : CLAUDY_MAJ_WIFI, WiFi.localIP().toString().c_str(), WiFi.channel());
    espnowDemarrer();            // le canal a pu changer (base <-> cerveau seul)
  }
  if (!c && connecte) Serial.println("Wi-Fi perdu : les servos gardent leur position, je cherche le Wi-Fi");
  connecte = c;
}

String jsonEtat() {
  String s = "{\"carte\":\"corps\",\"wifi\":"; s += connecte ? "true" : "false";
  s += ",\"reseau\":\""; s += connecte ? (surBox ? "box" : "claudy") : ""; s += "\"";
  s += ",\"canal\":" + String(WiFi.channel());
  s += ",\"cerveau\":"; s += (dernierOrdre && millis() - dernierOrdre < 1500) ? "true" : "false";
  s += ",\"ordres_s\":" + String(ordresS) + ",\"us\":[";
  for (int v = 0; v < CLAUDY_CORPS_NB_VOIES; v++) { if (v) s += ","; s += usActuel[v]; }
  s += "],\"radar\":{\"ok\":"; s += radarTrouve ? "true" : "false";
  s += ",\"rx\":" + String(MODES[mode].rx) + ",\"tx\":" + String(MODES[mode].tx) + ",\"baud\":" + String(MODES[mode].baud);
  s += ",\"trames_s\":" + String(tramesS) + "},\"mpu\":{\"ok\":"; s += mpu::ok ? "true" : "false";
  s += ",\"az\":" + String(mpu::v[2] / 8192.0f, 2) + "},\"led\":{\"lum\":" + String(led::r.lum);
  s += ",\"n\":[" + String(led::r.n[0]) + "," + String(led::r.n[1]) + "," + String(led::r.n[2]) + "],\"dessin_us\":" + String(led::dessinUs) + ",\"ambiance\":" + (led::monde.la ? "true" : "false") + "},\"secondes\":" + String(millis() / 1000) + "}";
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
  led::demarrer();
  Wire.begin(21, 22, 400000);
  Wire.setTimeOut(20);
  mpu::chercher();
  if (!mpu::ok) Serial.println("MPU6050 absent (SDA 21, SCL 22, VCC 3V3)");
  prefsWifi.begin("wifi", false);
  boxSsid = prefsWifi.getString("ssid", ""); boxMdp = prefsWifi.getString("mdp", "");
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.setHostname("claudy-corps");
  WiFi.setAutoReconnect(true);
  rejoindre(false);                  // comme le cerveau : « Claudy robot » d'abord, la box ensuite
  if (MDNS.begin("claudy-corps")) MDNS.addService("http", "tcp", 80);
  serveur.on("/", [] { claudyMajCors(serveur); serveur.send(200, "application/json", jsonEtat()); });
  serveur.on("/wifi", [] {           // /wifi?ssid=MaBox&mdp=xxx ; /wifi?ssid= pour oublier (l'appli l'envoie à toutes les cartes)
    prefsWifi.putString("ssid", serveur.arg("ssid")); prefsWifi.putString("mdp", serveur.arg("mdp"));
    claudyMajCors(serveur); serveur.send(200, "application/json", "{\"ok\":true}");
    Serial.println("box enregistrée : redémarrage"); delay(600); ESP.restart();
  });
  serveur.on("/etat", [] { claudyMajCors(serveur); serveur.send(200, "application/json", jsonEtat()); });
  claudyMajRoutes(serveur);
  serveur.begin();
  Serial.println("Servos relâchés. J'attends le Wi-Fi et les ordres du cerveau.");
}

void loop() {
  serveur.handleClient();
  wifi();
  static uint32_t tWifi = 0;
  if (connecte) tWifi = millis();
  else if (millis() - tWifi > 10000) {   // pas de Wi-Fi depuis 10 s : on essaie l'autre (box <-> « Claudy robot »)
    tWifi = millis();
    rejoindre(boxSsid.length() && !essaiBox);
  }
  // Connecté, mais le cerveau ne parle plus : il est peut-être sur l'autre Wi-Fi (box trop faible en bas). On va le
  // rejoindre seulement si cet autre Wi-Fi est là, sinon rien ne change.
  static uint32_t tSuivre = 0;
  if (!connecte || (dernierOrdre && millis() - dernierOrdre < 15000)) tSuivre = millis();
  else if (millis() - tSuivre > 15000) {
    tSuivre = millis();
    bool versBox = !surBox;
    if (versBox ? claudyBoxForte(boxSsid) : claudyForceWifi(CLAUDY_MAJ_WIFI) >= CLAUDY_ROBOT_FORTE) rejoindre(versBox);
  }
  // Servos réveillés UN PAR UN (16 déc., revue électrique) : un servo relâché qui reçoit un ordre attend 400 ms
  // après le réveil du précédent → pas de gros appel de courant quand tout démarre en même temps.
  static uint32_t dernierReveil = 0;
  static bool enAttente = false;
  if (nouveau || enAttente) {
    nouveau = false; enAttente = false;
    for (int v = 0; v < CLAUDY_CORPS_NB_VOIES; v++) {
      uint16_t us = usDemande[v]; us = us ? constrain(us, 500, 2500) : 0;
      if (us && !usActuel[v]) {                                          // réveil d'un servo relâché
        if (millis() - dernierReveil < 400) { enAttente = true; continue; }
        dernierReveil = millis();
      }
      sortie(v, us);
    }
  }
  radar();
  led::boucle();
  mpu::boucle();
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
