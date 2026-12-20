// =====================================================================
//  Claudy : CAMÉRA (ESP32-S3-CAM GOOUUU V1.5 + OV3660 ; marche aussi avec OV2640) — les yeux qui voient
//  19 déc. : brochage vérifié = celui de la GOOUUU (identique S3-EYE / Freenove) ; OV3660 réglé comme l'exemple Espressif.
//
//  Ce que fait la carte :
//   - se met sur le Wi-Fi « Claudy robot » de la base, adresse fixe
//     http://192.168.4.201 (sinon la box si on l'a enregistrée,
//     sinon son propre Wi-Fi « Claudy-cam » / claudy1234 -> http://192.168.4.1)
//   - /photo : une photo JPEG (l'appli iPhone la rafraîchit = vidéo lente)
//   - /decris : prend une photo et demande à Claude ce qu'il voit
//     (API Claude, il faut Internet : caméra sur la box -> http://claudy-cam.local) ; plafond d'appels par jour
//   - / : petite page de réglages (clé API, modèle, plafond, Wi-Fi de la box)
//
//  Broches caméra : brochage « ESP32-S3-EYE », celui des cartes ESP32-S3-CAM
//  à 2 boutons (XCLK 15, SIOD 4, SIOC 5, D0..D7 = 11 9 8 10 12 18 17 16,
//  VSYNC 6, HREF 7, PCLK 13). Si l'image ne vient pas, voir LISEZMOI.md.
//
//  Cœur ESP32 2.0.17, carte « ESP32S3 Dev Module », PSRAM « OPI », flash 16 Mo.
//  Bibliothèque : ArduinoJson 7.
// =====================================================================
#include <WiFi.h>
#include <ESPmDNS.h>
#include <WebServer.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <mbedtls/base64.h>
#include <time.h>
#include "esp_camera.h"
#define CLAUDY_MAJ_CARTE MAJ_CAMERA
#include "src/commun/claudy_maj.h"   // mise à jour par Wi-Fi : /maj (copie de firmware/commun)

// ---------------- Wi-Fi ----------------
const char* ROBOT_NOM = "Claudy robot";
const char* ROBOT_MDP = "claudy1234";
const IPAddress CAM_IP(192, 168, 4, 201), PASSERELLE(192, 168, 4, 1), MASQUE(255, 255, 255, 0);
const char* AP_NOM = "Claudy-cam";
const char* AP_MDP = "claudy1234";

// ---------------- API Claude ----------------
const char* API_URL = "https://api.anthropic.com/v1/messages";
const char* MODELE_DEFAUT = "claude-opus-5-5";
const char* CONSIGNE =
  "Tu es Claudy, un petit robot de bureau belge, curieux et rigolo, avec un accent bruxellois. "
  "Tu regardes par ta caméra. Réponds en français, en 2 phrases courtes maximum, à la première personne.";

WebServer serveur(80);
Preferences prefs;
bool camOk = false, enAP = false, surBox = false;
String reseau = "", ip = "", derniereReponse = "";
int appelsJour = 0, jourAppels = -1;

// ---------------- caméra ----------------
bool ov3660 = false;
bool initCamera() {
  camera_config_t c = {};
  c.ledc_channel = LEDC_CHANNEL_0; c.ledc_timer = LEDC_TIMER_0;
  c.pin_d0 = 11; c.pin_d1 = 9; c.pin_d2 = 8; c.pin_d3 = 10; c.pin_d4 = 12; c.pin_d5 = 18; c.pin_d6 = 17; c.pin_d7 = 16;
  c.pin_xclk = 15; c.pin_pclk = 13; c.pin_vsync = 6; c.pin_href = 7;
  c.pin_sccb_sda = 4; c.pin_sccb_scl = 5; c.pin_pwdn = -1; c.pin_reset = -1;
  c.xclk_freq_hz = 20000000;
  c.pixel_format = PIXFORMAT_JPEG;
  c.grab_mode = CAMERA_GRAB_LATEST;
  if (psramFound()) { c.frame_size = FRAMESIZE_VGA; c.jpeg_quality = 12; c.fb_count = 2; c.fb_location = CAMERA_FB_IN_PSRAM; }
  else { c.frame_size = FRAMESIZE_QVGA; c.jpeg_quality = 14; c.fb_count = 1; c.fb_location = CAMERA_FB_IN_DRAM; }
  esp_err_t e = esp_camera_init(&c);
  if (e != ESP_OK) { Serial.printf("caméra : erreur 0x%x (nappe bien enfoncée ? brochage ?)\n", e); return false; }
  sensor_t* s = esp_camera_sensor_get();
  if (s) {
    ov3660 = s->id.PID == OV3660_PID;
    if (ov3660) { s->set_brightness(s, 1); s->set_saturation(s, -2); }   // OV3660 : image à l'envers et terne d'origine
    s->set_vflip(s, prefs.getBool("vflip", ov3660)); s->set_hmirror(s, prefs.getBool("miroir", false));
  }
  Serial.printf("caméra OK (capteur 0x%x = %s, PSRAM %s)\n", s ? s->id.PID : 0, ov3660 ? "OV3660" : "autre (OV2640 ?)", psramFound() ? "oui" : "non");
  return true;
}

void cors() { serveur.sendHeader("Access-Control-Allow-Origin", "*"); serveur.sendHeader("Cache-Control", "no-store"); }

void routePhoto() {
  cors();
  if (!camOk) { serveur.send(503, "text/plain", "camera absente"); return; }
  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) { serveur.send(503, "text/plain", "pas de photo"); return; }
  serveur.setContentLength(fb->len);
  serveur.send(200, "image/jpeg", "");
  serveur.client().write(fb->buf, fb->len);
  esp_camera_fb_return(fb);
}

// ---------------- plafond d'appels par jour ----------------
int jourActuel() { time_t t = time(nullptr); if (t < 1700000000) return -1; struct tm l; localtime_r(&t, &l); return l.tm_yday; }
bool plafondOk() {
  int j = jourActuel();
  if (j != jourAppels) { jourAppels = j; appelsJour = prefs.getInt(("n" + String(j)).c_str(), 0); }
  return appelsJour < prefs.getInt("max", 30);
}
void compterAppel() { appelsJour++; prefs.putInt(("n" + String(jourAppels)).c_str(), appelsJour); }

// ---------------- Claude regarde ----------------
String echapper(const String& s) { String r; for (char c : s) { if (c == '"' || c == '\\') r += '\\'; if (c == '\n') { r += "\\n"; continue; } r += c; } return r; }

String decrire(const String& question, int& code) {
  String cle = prefs.getString("cle", "");
  if (!camOk) { code = 503; return "Pas de caméra."; }
  if (!cle.length()) { code = 400; return "Pas de clé API : mets-la dans les réglages de la caméra."; }
  if (!surBox) { code = 503; return "Pas d'Internet sur ce Wi-Fi : enregistre la box dans la caméra pour que Claude puisse voir."; }
  if (!plafondOk()) { code = 429; return "Plafond du jour atteint (" + String(appelsJour) + " photos). Change-le dans les réglages."; }
  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) { code = 503; return "Pas de photo."; }
  size_t n64 = 0;
  mbedtls_base64_encode(nullptr, 0, &n64, fb->buf, fb->len);
  String modele = prefs.getString("modele", MODELE_DEFAUT);
  String q = question.length() ? question : "Qu'est-ce que tu vois ?";
  String avant = "{\"model\":\"" + echapper(modele) + "\",\"max_tokens\":2048,\"output_config\":{\"effort\":\"low\"},"
                 "\"fallbacks\":\"default\",\"system\":\"" + echapper(CONSIGNE) + "\","
                 "\"messages\":[{\"role\":\"user\",\"content\":[{\"type\":\"image\",\"source\":{\"type\":\"base64\",\"media_type\":\"image/jpeg\",\"data\":\"";
  String apres = "\"}},{\"type\":\"text\",\"text\":\"" + echapper(q) + "\"}]}]}";
  size_t total = avant.length() + n64 + apres.length();
  uint8_t* corps = (uint8_t*)(psramFound() ? ps_malloc(total + 1) : malloc(total + 1));
  if (!corps) { esp_camera_fb_return(fb); code = 500; return "Mémoire pleine."; }
  memcpy(corps, avant.c_str(), avant.length());
  size_t ecrit = 0;
  mbedtls_base64_encode(corps + avant.length(), n64 + 1, &ecrit, fb->buf, fb->len);
  esp_camera_fb_return(fb);
  memcpy(corps + avant.length() + ecrit, apres.c_str(), apres.length());
  total = avant.length() + ecrit + apres.length();

  WiFiClientSecure tls;
  tls.setInsecure();                 // chiffré, mais sans vérifier le certificat (simple pour un robot de bureau)
  HTTPClient http;
  http.setTimeout(60000);
  http.begin(tls, API_URL);
  http.addHeader("content-type", "application/json");
  http.addHeader("x-api-key", cle);
  http.addHeader("anthropic-version", "2026-10-21");
  http.addHeader("anthropic-beta", "server-side-fallback-2026-07-01");
  code = http.POST(corps, total);
  free(corps);
  String rep = code > 0 ? http.getString() : String("");
  http.end();
  compterAppel();
  if (code <= 0) return "Pas de réponse de Claude (Internet ?) : " + HTTPClient::errorToString(code);
  JsonDocument doc;
  if (deserializeJson(doc, rep)) return "Réponse illisible (" + String(code) + ")";
  if (code != 200) { const char* m = doc["error"]["message"] | "erreur"; return "Erreur " + String(code) + " : " + m; }
  if (String((const char*)(doc["stop_reason"] | "")) == "refusal") return "Claude préfère ne pas répondre à ça.";
  String texte;
  for (JsonObject b : doc["content"].as<JsonArray>()) if (String((const char*)(b["type"] | "")) == "text") texte += (const char*)(b["text"] | "");
  texte.trim();
  return texte.length() ? texte : "Claude n'a rien dit.";
}

void routeDecris() {
  cors();
  int code = 0;
  derniereReponse = decrire(serveur.arg("q"), code);
  JsonDocument d;
  d["ok"] = code == 200; d["code"] = code; d["texte"] = derniereReponse; d["appels"] = appelsJour; d["max"] = prefs.getInt("max", 30);
  String s; serializeJson(d, s);
  serveur.send(200, "application/json", s);
}

String jsonEtat() {
  JsonDocument d;
  d["cam"] = camOk; d["psram"] = psramFound(); d["reseau"] = reseau; d["ip"] = ip; d["internet"] = surBox;
  d["cle"] = prefs.getString("cle", "").length() > 0; d["modele"] = prefs.getString("modele", MODELE_DEFAUT);
  plafondOk(); d["appels"] = appelsJour; d["max"] = prefs.getInt("max", 30);
  d["box"] = prefs.getString("ssid", ""); d["vflip"] = prefs.getBool("vflip", ov3660); d["capteur"] = ov3660 ? "OV3660" : "OV2640"; d["miroir"] = prefs.getBool("miroir", false);
  d["derniere"] = derniereReponse;
  String s; serializeJson(d, s); return s;
}

void routeReglages() {
  cors();
  if (serveur.hasArg("cle")) prefs.putString("cle", serveur.arg("cle"));
  if (serveur.hasArg("modele") && serveur.arg("modele").length()) prefs.putString("modele", serveur.arg("modele"));
  if (serveur.hasArg("max")) prefs.putInt("max", constrain(serveur.arg("max").toInt(), 0, 500));
  sensor_t* s = esp_camera_sensor_get();
  if (serveur.hasArg("vflip")) { bool v = serveur.arg("vflip") == "1"; prefs.putBool("vflip", v); if (s) s->set_vflip(s, v); }
  if (serveur.hasArg("miroir")) { bool v = serveur.arg("miroir") == "1"; prefs.putBool("miroir", v); if (s) s->set_hmirror(s, v); }
  bool redemarrer = false;
  if (serveur.hasArg("ssid")) { prefs.putString("ssid", serveur.arg("ssid")); prefs.putString("mdp", serveur.arg("mdp")); redemarrer = true; }
  serveur.send(200, "application/json", jsonEtat());
  if (redemarrer) { delay(500); ESP.restart(); }
}

const char PAGE[] PROGMEM = R"HTML(<!DOCTYPE html><html lang="fr"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>Caméra de Claudy</title>
<style>body{font:16px -apple-system,sans-serif;background:#0d0b10;color:#f3eff7;margin:0;padding:14px}
img{width:100%;border-radius:14px;background:#000;min-height:120px}input,button{font:inherit;border:0;border-radius:10px;padding:10px;margin:4px 0}
input{width:100%;box-sizing:border-box;background:#211c29;color:#fff}button{background:#ff2d6f;color:#fff;font-weight:600}
.c{background:#17141d;border-radius:14px;padding:12px;margin:12px 0}p{color:#9a91a8;font-size:14px}</style></head><body>
<h2>📷 Caméra de Claudy</h2><img id="ph" src="/photo"><div class="c"><button onclick="dec()">🤔 Qu'est-ce que tu vois ?</button>
<p id="rep">—</p></div><div class="c"><b>Réglages</b><p id="et">…</p>
<input id="cle" type="password" placeholder="Clé API Claude (sk-ant-…)"><input id="mod" placeholder="Modèle (claude-opus-5-5)">
<input id="max" type="number" placeholder="Photos par jour (30)"><button onclick="reg()">Enregistrer</button>
<p>Wi-Fi de la box (Internet pour Claude). Vide = Wi-Fi « Claudy robot ».</p>
<input id="ss" placeholder="Nom de la box"><input id="md" type="password" placeholder="Mot de passe"><button onclick="wifi()">Enregistrer et redémarrer</button>
<p><button onclick="f('vflip')">↕︎ Retourner</button> <button onclick="f('miroir')">↔︎ Miroir</button></p></div>
<script>let e={};const $=i=>document.getElementById(i);
function maj(){fetch('/etat').then(r=>r.json()).then(j=>{e=j;$('et').textContent=`Réseau ${j.reseau} (${j.ip}) · Internet ${j.internet?'oui':'non'} · clé ${j.cle?'OK':'manquante'} · ${j.modele} · ${j.appels}/${j.max} photos aujourd'hui`})}
setInterval(()=>{$('ph').src='/photo?'+Date.now()},1500);maj();
function dec(){$('rep').textContent='Claudy regarde…';fetch('/decris').then(r=>r.json()).then(j=>{$('rep').textContent=j.texte;maj()})}
function reg(){const p=new URLSearchParams();if($('cle').value)p.set('cle',$('cle').value);if($('mod').value)p.set('modele',$('mod').value);if($('max').value)p.set('max',$('max').value);fetch('/reglages?'+p).then(maj);$('cle').value=''}
function wifi(){fetch('/reglages?ssid='+encodeURIComponent($('ss').value)+'&mdp='+encodeURIComponent($('md').value));$('et').textContent='Redémarrage…'}
function f(k){fetch('/reglages?'+k+'='+(e[k]?0:1)).then(maj)}</script></body></html>)HTML";

// ---------------- démarrage ----------------
void initWifi() {
  String ssid = prefs.getString("ssid", ""), mdp = prefs.getString("mdp", "");
  WiFi.setHostname("claudy-cam");
  WiFi.mode(WIFI_STA);
  if (ssid.length()) {                                   // 1) la box : Internet, donc Claude peut voir
    WiFi.begin(ssid.c_str(), mdp.c_str());
    for (uint32_t t = millis(); WiFi.status() != WL_CONNECTED && millis() - t < 15000;) delay(200);
    if (WiFi.status() == WL_CONNECTED) { surBox = true; reseau = ssid; }
    else WiFi.disconnect(true, false);
  }
  if (!surBox) {                                         // 2) le Wi-Fi de Claudy (base ou cerveau)
    WiFi.config(CAM_IP, PASSERELLE, MASQUE);
    WiFi.begin(ROBOT_NOM, ROBOT_MDP);
    for (uint32_t t = millis(); WiFi.status() != WL_CONNECTED && millis() - t < 12000;) delay(200);
    if (WiFi.status() == WL_CONNECTED) reseau = ROBOT_NOM;
  }
  if (WiFi.status() == WL_CONNECTED) {
    WiFi.setAutoReconnect(true);
    ip = WiFi.localIP().toString();
  } else {                                               // 3) son propre Wi-Fi
    WiFi.disconnect(true, false);
    WiFi.mode(WIFI_AP_STA);                              // STA gardé pour chercher « Claudy robot »
    WiFi.softAP(AP_NOM, AP_MDP);
    enAP = true; reseau = AP_NOM; ip = WiFi.softAPIP().toString();
  }
  if (surBox) configTime(3600, 3600, "pool.ntp.org");    // heure belge, pour le plafond par jour
  if (MDNS.begin("claudy-cam")) MDNS.addService("http", "tcp", 80);   // http://claudy-cam.local
  Serial.printf("Wi-Fi %s : http://%s\n", reseau.c_str(), ip.c_str());
}

void setup() {
  Serial.begin(115200);
  delay(500);
  prefs.begin("camera", false);
  camOk = initCamera();
  initWifi();
  serveur.on("/", [] { serveur.send_P(200, "text/html; charset=utf-8", PAGE); });
  serveur.on("/photo", routePhoto);
  serveur.on("/decris", routeDecris);
  serveur.on("/reglages", routeReglages);
  serveur.on("/etat", [] { cors(); serveur.send(200, "application/json", jsonEtat()); });
  claudyMajRoutes(serveur);          // mise à jour par Wi-Fi depuis l'appli (onglet 🔄)
  serveur.begin();
}

void loop() {
  serveur.handleClient();
  // sur son propre Wi-Fi : toutes les 30 s, regarde si « Claudy robot » est apparu, et redémarre pour s'y mettre
  static uint32_t t = 0;
  if (enAP && millis() - t > 30000) {
    t = millis();
    int n = WiFi.scanNetworks();
    for (int i = 0; i < n; i++) if (WiFi.SSID(i) == ROBOT_NOM) { Serial.println("« Claudy robot » trouvé : redémarrage"); delay(200); ESP.restart(); }
  }
  // sur la box : partie depuis 1 min → redémarrage (on retombe sur « Claudy robot »)
  static uint32_t perdu = 0;
  if (!surBox || WiFi.status() == WL_CONNECTED) perdu = 0;
  else if (!perdu) perdu = millis();
  else if (millis() - perdu > CLAUDY_BOX_PERDUE_MS) { Serial.println("box perdue : redémarrage"); delay(200); ESP.restart(); }
}
