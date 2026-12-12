// =====================================================================
//  Claudy — ESP32 de la BASE ROULANTE (v2.0)
//
//  L'ESP32 parle à la carte BTT SKR Mini E3 V3 (Marlin « Claudy base »,
//  voir marlin/) par son connecteur TFT, en G-code :
//      SKR TX -> GPIO16 (RX2)   SKR RX <- GPIO17 (TX2)   GND -- GND
//  Roue gauche = moteur X (prise XM), roue droite = moteur Y (prise YM).
//
//  On le pilote de 3 façons :
//    1. page web : Wi-Fi « Claudy-roues » (mot de passe claudy1234), http://192.168.4.1
//    2. ESP-NOW : ordres ClaudyRouesMsg (commun/claudy_roues.h) du cerveau ou de la télécommande
//    3. HTTP pour un script : /v?g=50&d=50, /avancer?mm=200, /tourner?deg=90, /stop, /urgence, /etat
//  Le moniteur série USB (115200) affiche ce que répond la SKR et transmet ce qu'on y tape.
//
//  Les réglages (sens des roues, vitesse, accélération, courant) se changent
//  sur la page web et restent en mémoire : pas besoin de recompiler.
// =====================================================================
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <deque>
#include "claudy_messages.h"   // CLAUDY_CANAL_ESPNOW
#include "claudy_roues.h"

#ifndef SKR_RX
#define SKR_RX 16
#endif
#ifndef SKR_TX
#define SKR_TX 17
#endif
#define SKR_BAUD 115200

// --- géométrie : doit suivre cad/gen_base_roulante.py ---
const float ROUE_D = 80.0f;                         // diamètre des roues (mm)
const float VOIE   = 203.0f;                        // entraxe des roues (mm)
const float PAS_MM = 200.0f * 16.0f / (PI * ROUE_D);  // 12,73 pas/mm (16 micropas)

const char* WIFI_NOM = "Claudy-roues";
const char* WIFI_MDP = "claudy1234";

const int   EN_VOL_MAX = 4;        // commandes envoyées sans « ok » (≈ 0,3 s de mouvement d'avance)
const float DT_SEGMENT = 0.08f;    // durée d'un segment de conduite continue (s)

struct Reglages {
  bool invG = false, invD = true, echange = false;   // la roue droite est montée en miroir
  int vmax = 150;        // mm/s à 100 %
  int accel = 400;       // mm/s²
  int courant = 800;     // mA
} R;
Preferences prefs;

HardwareSerial SKR(2);
WebServer web(80);

// ---------------------------------------------------------------- liaison avec la SKR
std::deque<String> file;           // commandes en attente d'envoi
int enVol = 0;
unsigned long dernierEnvoi = 0, dernierPing = 0;
bool skrPret = false, skrArret = false, aInitialiser = true;
String skrDerniere = "";
unsigned long nbOk = 0;

float cibleG = 0, cibleD = 0;      // conduite continue, en % (-100..100)
unsigned long dernierOrdreVitesse = 0;
unsigned long urgenceJusqua = 0, dernierM410 = 0;
float odoX = 0, odoY = 0, odoA = 0;   // position estimée (mm, mm, rad), d'après les ordres envoyés
unsigned long nbEspNow = 0;

void skrEnvoyer(const String& g) {
  SKR.print(g); SKR.print('\n');
  enVol++; dernierEnvoi = millis();
  Serial.println("ESP> " + g);
}

void traiterLigne(String l) {
  l.trim();
  if (!l.length()) return;
  if (l.startsWith("ok")) {
    if (enVol > 0) enVol--;
    nbOk++;
    if (!skrPret) { skrPret = true; aInitialiser = true; }
    return;
  }
  if (l.startsWith("start")) { skrPret = false; enVol = 0; file.clear(); }      // la SKR vient de redémarrer
  if (l.indexOf("halted") >= 0 || l.startsWith("Error")) skrArret = true;
  skrDerniere = l;
  Serial.println("SKR> " + l);
}

void skrLire() {
  static String ligne;
  while (SKR.available()) {
    char c = SKR.read();
    if (c == '\r') continue;
    if (c == '\n') { traiterLigne(ligne); ligne = ""; }
    else if (ligne.length() < 200) ligne += c;
  }
  if (enVol > 0 && millis() - dernierEnvoi > 4000) enVol = 0;   // un « ok » perdu ne doit pas tout bloquer
}

void initialiserSKR() {
  file.clear();
  file.push_back("G91");                                        // mouvements relatifs
  file.push_back("M211 S0");                                    // pas de limites de plateau
  file.push_back("M92 X" + String(PAS_MM, 2) + " Y" + String(PAS_MM, 2));
  file.push_back("M203 X" + String(R.vmax * 2) + " Y" + String(R.vmax * 2));
  file.push_back("M201 X" + String(R.accel) + " Y" + String(R.accel));
  file.push_back("M204 P" + String(R.accel) + " T" + String(R.accel));
  file.push_back("M906 X" + String(R.courant) + " Y" + String(R.courant));
  aInitialiser = false;
}

// ---------------------------------------------------------------- mouvements
// g, d : déplacement de chaque roue en mm (avant = positif) ; vitesse de chaque roue en mm/s
String segment(float g, float d, float vg, float vd) {
  float a = sqrtf(g * g + d * d);
  if (a < 0.05f) return "";
  odoA += (d - g) / VOIE;                                       // odométrie (estimation)
  odoX += (g + d) / 2 * cosf(odoA); odoY += (g + d) / 2 * sinf(odoA);
  float f = sqrtf(vg * vg + vd * vd) * 60.0f;                   // F = vitesse vectorielle X/Y en mm/min
  if (R.echange) { float t = g; g = d; d = t; }
  if (R.invG) g = -g;
  if (R.invD) d = -d;
  return "G1 X" + String(g, 2) + " Y" + String(d, 2) + " F" + String((int)max(f, 60.0f));
}

void stopDoux() { cibleG = cibleD = 0; file.clear(); }

void urgence() {
  stopDoux();
  SKR.print("M410\n");                 // traité tout de suite par Marlin (EMERGENCY_PARSER)
  urgenceJusqua = millis() + 500;      // puis répété 0,5 s pour vider aussi ce qui était en file
  dernierM410 = millis();
  Serial.println("ESP> M410 (urgence)");
}

void vitesse(float g, float d) {
  cibleG = constrain(g, -100, 100); cibleD = constrain(d, -100, 100);
  dernierOrdreVitesse = millis();
}

void avancer(float mm, float v) {
  if (v <= 0) v = R.vmax * 0.6f;
  cibleG = cibleD = 0;
  String s = segment(mm, mm, v, v); if (s.length()) file.push_back(s);
}

void tourner(float deg, float v) {
  if (v <= 0) v = R.vmax * 0.4f;
  cibleG = cibleD = 0;
  float arc = deg * PI / 180.0f * VOIE / 2;
  String s = segment(-arc, arc, v, v); if (s.length()) file.push_back(s);
}

void pompe() {
  if (urgenceJusqua) {
    if (millis() > urgenceJusqua) { urgenceJusqua = 0; enVol = 0; }
    else if (millis() - dernierM410 > 50) { SKR.print("M410\n"); dernierM410 = millis(); }
    return;
  }
  if (!skrPret) {                                               // on attend que Marlin réponde
    if (millis() - dernierPing > 1500) { dernierPing = millis(); enVol = 0; skrEnvoyer("M115"); }
    return;
  }
  if (aInitialiser) initialiserSKR();
  if ((cibleG != 0 || cibleD != 0) && millis() - dernierOrdreVitesse > CLAUDY_ROUES_CHIEN_MS) cibleG = cibleD = 0;
  while (!file.empty() && enVol < EN_VOL_MAX) { skrEnvoyer(file.front()); file.pop_front(); }
  if (file.empty() && (cibleG != 0 || cibleD != 0) && enVol < EN_VOL_MAX && !skrArret) {
    float vg = cibleG / 100.0f * R.vmax, vd = cibleD / 100.0f * R.vmax;
    String s = segment(vg * DT_SEGMENT, vd * DT_SEGMENT, fabsf(vg), fabsf(vd));
    if (s.length()) skrEnvoyer(s);
  }
}

// ---------------------------------------------------------------- ESP-NOW
volatile bool espNouveau = false;
ClaudyRouesMsg espMsg;

void espRecu(const uint8_t* data, int len) {
  if (len != sizeof(ClaudyRouesMsg) || data[0] != CLAUDY_ROUES_MAGIC || data[1] != CLAUDY_ROUES_VERSION) return;
  memcpy((void*)&espMsg, data, sizeof(espMsg));
  espNouveau = true;
}
#if ESP_ARDUINO_VERSION_MAJOR >= 3
void espRecuCb(const esp_now_recv_info_t*, const uint8_t* data, int len) { espRecu(data, len); }
#else
void espRecuCb(const uint8_t*, const uint8_t* data, int len) { espRecu(data, len); }
#endif

void traiterEspNow() {
  if (!espNouveau) return;
  ClaudyRouesMsg m; memcpy(&m, (const void*)&espMsg, sizeof(m)); espNouveau = false;
  nbEspNow++;
  switch (m.ordre) {
    case ROUES_VITESSE: vitesse(m.a, m.b); break;
    case ROUES_AVANCER: avancer(m.a, m.vitesse); break;
    case ROUES_TOURNER: tourner(m.a, m.vitesse); break;
    case ROUES_URGENCE: urgence(); break;
    default: stopDoux();
  }
}

// ---------------------------------------------------------------- page web
const char PAGE[] PROGMEM = R"HTML(<!DOCTYPE html><html lang="fr"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,user-scalable=no"><title>Claudy roues</title><style>
body{font-family:system-ui,sans-serif;background:#14161a;color:#eee;margin:0;padding:12px;text-align:center;user-select:none}
h1{font-size:20px;margin:4px 0 10px}#pad{width:260px;height:260px;border-radius:50%;background:#262a31;margin:0 auto;position:relative;touch-action:none}
#bout{width:84px;height:84px;border-radius:50%;background:#c5322d;position:absolute;left:88px;top:88px}
.r{display:flex;gap:8px;justify-content:center;flex-wrap:wrap;margin:10px 0}button{background:#333943;color:#fff;border:0;border-radius:10px;padding:12px 14px;font-size:15px}
#urg{background:#c5322d;font-size:20px;width:260px;padding:16px}#etat{font-size:13px;color:#9aa;min-height:36px}
details{text-align:left;max-width:320px;margin:12px auto;background:#1d2026;padding:10px;border-radius:10px}label{display:block;margin:6px 0}
input[type=number]{width:70px}</style></head><body>
<h1>Claudy : base roulante</h1>
<div id="pad"><div id="bout"></div></div>
<div class="r"><button onclick="go('/avancer?mm=200')">▲ 20 cm</button><button onclick="go('/avancer?mm=-200')">▼ 20 cm</button>
<button onclick="go('/tourner?deg=90')">↺ ¼ tour</button><button onclick="go('/tourner?deg=-90')">↻ ¼ tour</button></div>
<button id="urg" onclick="go('/urgence')">STOP</button>
<div id="etat">…</div>
<details><summary>Réglages</summary>
<label><input type="checkbox" id="invG"> inverser la roue gauche</label>
<label><input type="checkbox" id="invD"> inverser la roue droite</label>
<label><input type="checkbox" id="echange"> échanger gauche et droite</label>
<label>vitesse max <input type="number" id="vmax"> mm/s</label>
<label>accélération <input type="number" id="accel"> mm/s²</label>
<label>courant moteur <input type="number" id="courant"> mA</label>
<div class="r"><button onclick="sauver()">Enregistrer</button><button onclick="go('/m999')">Relancer la SKR (M999)</button></div>
</details>
<script>
const go=u=>fetch(u).catch(()=>{});const $=i=>document.getElementById(i);
const pad=$('pad'),bout=$('bout');let jx=0,jy=0,actif=false,t=null;
function maj(e){const r=pad.getBoundingClientRect();let x=(e.clientX-r.left-130)/100,y=(e.clientY-r.top-130)/100;
 const n=Math.hypot(x,y);if(n>1){x/=n;y/=n}jx=x;jy=-y;bout.style.left=(88+x*100)+'px';bout.style.top=(88+y*100)+'px'}
function envoie(){const a=jy*100,tr=jx*60;go('/v?g='+Math.round(a+tr)+'&d='+Math.round(a-tr))}
pad.onpointerdown=e=>{pad.setPointerCapture(e.pointerId);actif=true;maj(e);envoie();clearInterval(t);t=setInterval(envoie,150)};
pad.onpointermove=e=>{if(actif)maj(e)};
pad.onpointerup=pad.onpointercancel=()=>{actif=false;clearInterval(t);jx=jy=0;bout.style.left=bout.style.top='88px';go('/stop')};
function sauver(){go('/reglages?invG='+(+$('invG').checked)+'&invD='+(+$('invD').checked)+'&echange='+(+$('echange').checked)
 +'&vmax='+$('vmax').value+'&accel='+$('accel').value+'&courant='+$('courant').value)}
let premier=true;
setInterval(()=>fetch('/etat').then(r=>r.json()).then(s=>{
 $('etat').textContent=(s.pret?(s.arret?'SKR arrêtée : '+s.derniere:'SKR prête'):'SKR ne répond pas (câble TFT ? alimentation ?)')
  +' · x '+s.x+' y '+s.y+' mm · '+s.angle+'°'+' · ESP-NOW '+s.espnow;
 if(premier){premier=false;['invG','invD','echange'].forEach(k=>$(k).checked=s[k]);['vmax','accel','courant'].forEach(k=>$(k).value=s[k])}
}).catch(()=>{}),1000);
</script></body></html>)HTML";

void repondre() { web.send(200, "text/plain", "ok"); }

void routes() {
  web.on("/", [] { web.send_P(200, "text/html", PAGE); });
  web.on("/v", [] { vitesse(web.arg("g").toFloat(), web.arg("d").toFloat()); repondre(); });
  web.on("/avancer", [] { avancer(web.arg("mm").toFloat(), web.arg("v").toFloat()); repondre(); });
  web.on("/tourner", [] { tourner(web.arg("deg").toFloat(), web.arg("v").toFloat()); repondre(); });
  web.on("/stop", [] { stopDoux(); repondre(); });
  web.on("/urgence", [] { urgence(); repondre(); });
  web.on("/m999", [] { skrArret = false; file.push_front("M999"); aInitialiser = true; repondre(); });
  web.on("/gcode", [] { file.push_back(web.arg("c")); repondre(); });
  web.on("/reglages", [] {
    if (web.hasArg("invG")) R.invG = web.arg("invG") == "1";
    if (web.hasArg("invD")) R.invD = web.arg("invD") == "1";
    if (web.hasArg("echange")) R.echange = web.arg("echange") == "1";
    if (web.hasArg("vmax")) R.vmax = constrain(web.arg("vmax").toInt(), 20, 600);
    if (web.hasArg("accel")) R.accel = constrain(web.arg("accel").toInt(), 50, 2000);
    if (web.hasArg("courant")) R.courant = constrain(web.arg("courant").toInt(), 200, 1200);
    prefs.putBool("invG", R.invG); prefs.putBool("invD", R.invD); prefs.putBool("echange", R.echange);
    prefs.putInt("vmax", R.vmax); prefs.putInt("accel", R.accel); prefs.putInt("courant", R.courant);
    aInitialiser = true; repondre();
  });
  web.on("/etat", [] {
    String der = skrDerniere.substring(0, 80); der.replace("\\", "/"); der.replace("\"", "'");
    char b[420];
    snprintf(b, sizeof(b), "{\"pret\":%s,\"arret\":%s,\"enVol\":%d,\"file\":%u,\"x\":%d,\"y\":%d,\"angle\":%d,\"espnow\":%lu,"
             "\"invG\":%s,\"invD\":%s,\"echange\":%s,\"vmax\":%d,\"accel\":%d,\"courant\":%d,\"derniere\":\"%s\"}",
             skrPret ? "true" : "false", skrArret ? "true" : "false", enVol, (unsigned)file.size(), (int)odoX, (int)odoY,
             (int)(odoA * 180 / PI) % 360, nbEspNow, R.invG ? "true" : "false", R.invD ? "true" : "false",
             R.echange ? "true" : "false", R.vmax, R.accel, R.courant, der.c_str());
    web.send(200, "application/json", b);
  });
}

// ---------------------------------------------------------------- démarrage
void setup() {
  Serial.begin(115200);
  SKR.begin(SKR_BAUD, SERIAL_8N1, SKR_RX, SKR_TX);
  prefs.begin("roues", false);
  R.invG = prefs.getBool("invG", R.invG); R.invD = prefs.getBool("invD", R.invD); R.echange = prefs.getBool("echange", R.echange);
  R.vmax = prefs.getInt("vmax", R.vmax); R.accel = prefs.getInt("accel", R.accel); R.courant = prefs.getInt("courant", R.courant);

  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(WIFI_NOM, WIFI_MDP, CLAUDY_CANAL_ESPNOW);         // même canal que les autres cartes de Claudy
  esp_wifi_set_channel(CLAUDY_CANAL_ESPNOW, WIFI_SECOND_CHAN_NONE);
  if (esp_now_init() == ESP_OK) esp_now_register_recv_cb(espRecuCb);
  else Serial.println("ESP-NOW : échec de démarrage");
  routes();
  web.begin();
  Serial.printf("\nClaudy base roulante — Wi-Fi « %s » -> http://%s  (ESP-NOW canal %d, messages rév. %d)\n",
                WIFI_NOM, WiFi.softAPIP().toString().c_str(), CLAUDY_CANAL_ESPNOW, CLAUDY_MESSAGES_REVISION);
}

void loop() {
  web.handleClient();
  skrLire();
  traiterEspNow();
  if (Serial.available()) { String l = Serial.readStringUntil('\n'); l.trim(); if (l.length()) file.push_back(l); }
  pompe();
}
