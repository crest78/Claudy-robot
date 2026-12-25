// =====================================================================
//  Claudy : CAMÉRA (ESP32-S3-CAM GOOUUU V1.5 + OV3660 ; marche aussi avec OV2640) — les yeux qui voient
//  19 déc. : brochage vérifié = celui de la GOOUUU (identique S3-EYE / Freenove) ; OV3660 réglé comme l'exemple Espressif.
//
//  Ce que fait la carte :
//   - se met sur le Wi-Fi « Claudy robot » de la base, adresse fixe
//     http://192.168.100.201 (sinon la box si on l'a enregistrée,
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
#include <driver/gpio.h>
#define CLAUDY_MAJ_CARTE MAJ_CAMERA
#include "src/commun/claudy_box.h"
#include "src/commun/claudy_maj.h"   // mise à jour par Wi-Fi : /maj (copie de firmware/commun)

// ---------------- Wi-Fi ----------------
const char* ROBOT_NOM = "Claudy robot";
const char* ROBOT_MDP = "claudy1234";
const IPAddress CAM_IP(192, 168, 100, 201), PASSERELLE(192, 168, 100, 1), MASQUE(255, 255, 255, 0);
const char* AP_NOM = "Claudy-cam";
const char* AP_MDP = "claudy1234";

// ---------------- API Claude ----------------
const char* API_URL = "https://api.anthropic.com/v1/messages";
const char* MODELE_DEFAUT = "claude-opus-5-5";
const char* CONSIGNE =
  "Tu es Claudy, un petit robot de bureau curieux et rigolo. Tu parles simplement, sans accent ni patois. "
  "Tu regardes par ta caméra. Réponds en français, en 2 phrases courtes maximum, à la première personne.";

WebServer serveur(80);
Preferences prefs;
String lire(IPAddress ip, const char* chemin);
bool camOk = false, enAP = false, surBox = false;
volatile bool majEssai = false;      // programme tout juste reçu par Wi-Fi, pas encore gardé (voir majGarder)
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
  // Horloge du capteur : 8 MHz et sortie la plus faible. À 20 MHz et force normale, elle brouille le Wi-Fi
  // (22 déc. : 0,4 s par réponse et photos de 1 à 8 s, contre ~10 ms et 0,13 s ainsi).
  c.xclk_freq_hz = 8000000;
  c.pixel_format = PIXFORMAT_JPEG;
  c.grab_mode = CAMERA_GRAB_LATEST;
  if (psramFound()) { c.frame_size = FRAMESIZE_VGA; c.jpeg_quality = 14; c.fb_count = 2; c.fb_location = CAMERA_FB_IN_PSRAM; }
  else { c.frame_size = FRAMESIZE_QVGA; c.jpeg_quality = 14; c.fb_count = 1; c.fb_location = CAMERA_FB_IN_DRAM; }
  esp_err_t e = esp_camera_init(&c);
  gpio_set_drive_capability(GPIO_NUM_15, GPIO_DRIVE_CAP_0);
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

// ---------------- photos (une seule tâche à la fois touche la caméra) ----------------
SemaphoreHandle_t verrouCam, verrouClaude;
struct Photo { uint8_t* buf = nullptr; size_t len = 0; };
Photo prendrePhoto() {                       // copie en PSRAM : la caméra est libérée tout de suite
  Photo p;
  if (!camOk) return p;
  xSemaphoreTake(verrouCam, portMAX_DELAY);
  camera_fb_t* fb = esp_camera_fb_get();
  if (fb) {
    p.buf = (uint8_t*)(psramFound() ? ps_malloc(fb->len) : malloc(fb->len));
    if (p.buf) { memcpy(p.buf, fb->buf, fb->len); p.len = fb->len; }
    esp_camera_fb_return(fb);
  }
  xSemaphoreGive(verrouCam);
  return p;
}
void libererPhoto(Photo& p) { if (p.buf) free(p.buf); p.buf = nullptr; p.len = 0; }

void routePhoto() {
  cors();
  if (!camOk) { serveur.send(503, "text/plain", "camera absente"); return; }
  Photo p = prendrePhoto();
  if (!p.buf) { serveur.send(503, "text/plain", "pas de photo"); return; }
  serveur.setContentLength(p.len);
  serveur.send(200, "image/jpeg", "");
  serveur.client().write(p.buf, p.len);
  libererPhoto(p);
}

// ---------------- Internet : la box, ou l'iPhone de matt par le cerveau (24 déc.) ----------------
// Le cerveau est sur le partage de connexion et fait suivre 192.168.100.164:8443 -> Gemini (cerveau_test_web/tel5g.h).
bool parTel = false;
bool internet() {
  static uint32_t t = 0;
  if (surBox) return true;
  if (t && millis() - t < 5000) return parTel;
  t = millis();
  String q = lire(IPAddress(192, 168, 100, 164), "/qui");
  parTel = q.indexOf("\"tel\":true") >= 0;
  int h = q.indexOf("\"heure\":");
  time_t s = h < 0 ? 0 : q.substring(h + 8).toInt();
  if (parTel && s > 1700000000 && time(nullptr) < 1700000000) {   // l'heure, pour les plafonds par jour
    setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1); tzset();
    timeval tv = {s, 0}; settimeofday(&tv, nullptr);
  }
  return parTel;
}

// ---------------- plafonds d'appels par jour ----------------
int jourActuel() { time_t t = time(nullptr); if (t < 1700000000) return -1; struct tm l; localtime_r(&t, &l); return l.tm_yday; }
bool plafondOk() {
  int j = jourActuel();
  if (j != jourAppels) { jourAppels = j; appelsJour = prefs.getInt(("n" + String(j)).c_str(), 0); }
  return appelsJour < prefs.getInt("max", 30);
}
void compterAppel() { appelsJour++; prefs.putInt(("n" + String(jourAppels)).c_str(), appelsJour); }
// réactions : compteur à part (beaucoup de petites photos), 150 par jour par défaut
bool plafondReacOk() { return prefs.getInt(("r" + String(jourActuel())).c_str(), 0) < prefs.getInt("rmax2", 400); }   // 23 déc. : 150 vidé en 1 h (gemini-3.5-flash-lite en permet plus)
void compterReac() { String k = "r" + String(jourActuel()); prefs.putInt(k.c_str(), prefs.getInt(k.c_str(), 0) + 1); }

// ---------------- appel à Claude (1 ou plusieurs photos, réponse texte ou JSON imposé) ----------------
String echapper(const String& s) { String r; for (char c : s) { if (c == '"' || c == '\\') r += '\\'; if (c == '\n') { r += "\\n"; continue; } r += c; } return r; }

// ---------------- Gemini (Google, offre gratuite) : même travail, autre format ----------------
// Clé gratuite : aistudio.google.com -> Get API key. Si une clé Gemini est enregistrée, elle passe avant Claude.
const char* GEMINI_DEFAUT = "gemini-flash-latest";
String appelGemini(const Photo* photos, int n, const char* const* legendes, const String& systeme,
                   const String& question, const char* schema, int& code) {
  if (!internet()) { code = 503; return "Pas d'Internet : box, ou « Ma 5G » dans l'appli."; }
  String modele = prefs.getString("modeleG", GEMINI_DEFAUT);
  String avant = "{\"system_instruction\":{\"parts\":[{\"text\":\"" + echapper(systeme) + "\"}]},\"contents\":[{\"role\":\"user\",\"parts\":[";
  String apres = "{\"text\":\"" + echapper(question) + "\"}]}]";
  if (schema) { apres += ",\"generationConfig\":{\"responseMimeType\":\"application/json\",\"responseJsonSchema\":"; apres += FPSTR(schema); apres += "}"; }
  apres += "}";
  size_t total = avant.length() + apres.length() + 1;
  for (int k = 0; k < n; k++) {
    size_t n64 = 0; mbedtls_base64_encode(nullptr, 0, &n64, photos[k].buf, photos[k].len);
    total += n64 + 120 + (legendes ? strlen(legendes[k]) * 2 : 0);
  }
  uint8_t* corps = (uint8_t*)(psramFound() ? ps_malloc(total) : malloc(total));
  if (!corps) { code = 500; return "Mémoire pleine."; }
  size_t pos = 0;
  auto ajoute = [&](const String& s) { memcpy(corps + pos, s.c_str(), s.length()); pos += s.length(); };
  ajoute(avant);
  for (int k = 0; k < n; k++) {
    if (!photos[k].buf) continue;
    if (legendes) ajoute("{\"text\":\"" + echapper(legendes[k]) + "\"},");
    ajoute("{\"inline_data\":{\"mime_type\":\"image/jpeg\",\"data\":\"");
    size_t ecrit = 0;
    mbedtls_base64_encode(corps + pos, total - pos, &ecrit, photos[k].buf, photos[k].len);
    pos += ecrit;
    ajoute("\"}},");
  }
  ajoute(apres);
  xSemaphoreTake(verrouClaude, portMAX_DELAY);
  WiFiClientSecure tls;
  tls.setInsecure();
  HTTPClient http;
  http.setTimeout(90000);
  if (!surBox) {                     // porte déjà ouverte par le cerveau : HTTPClient s'en sert telle quelle
    tls.connect(IPAddress(192, 168, 100, 164), 8443, "generativelanguage.googleapis.com", nullptr, nullptr, nullptr);
    tls.setTimeout(90);
  }
  http.begin(tls, "https://generativelanguage.googleapis.com/v1beta/models/" + modele + ":generateContent");
  http.addHeader("content-type", "application/json");
  http.addHeader("x-goog-api-key", prefs.getString("cleG", ""));
  code = http.POST(corps, pos);
  free(corps);
  String rep = code > 0 ? http.getString() : String("");
  http.end();
  xSemaphoreGive(verrouClaude);
  if (code <= 0) return "Pas de réponse de Gemini (Internet ?) : " + HTTPClient::errorToString(code);
  JsonDocument doc;
  if (deserializeJson(doc, rep)) { int c = code; code = 500; return "Réponse illisible (" + String(c) + ")"; }
  if (code != 200) {
    const char* m = doc["error"]["message"] | "erreur";
    return code == 429 ? String("Gemini : trop de photos pour l'offre gratuite, on réessaie plus tard.") : "Erreur " + String(code) + " : " + m;
  }
  String texte;
  for (JsonObject b : doc["candidates"][0]["content"]["parts"].as<JsonArray>()) {
    if (b["thought"] | false) continue;
    texte += (const char*)(b["text"] | "");
  }
  texte.trim();
  if (!texte.length()) { code = 204; return "Gemini n'a rien dit."; }
  return texte;
}

String appelClaude(const Photo* photos, int n, const char* const* legendes, const String& systeme,
                   const String& question, const char* schema, int& code) {
  String cle = prefs.getString("cle", "");
  String cleG = prefs.getString("cleG", "");
  if (!camOk) { code = 503; return "Pas de caméra."; }
  if (cleG.length()) return appelGemini(photos, n, legendes, systeme, question, schema, code);   // gratuit : prioritaire
  if (!cle.length()) { code = 400; return "Pas de clé API : mets une clé Gemini (gratuite) ou Claude dans les réglages de la caméra."; }
  if (!surBox) { code = 503; return "Pas d'Internet sur ce Wi-Fi : enregistre la box dans la caméra pour que Claude puisse voir."; }
  String modele = prefs.getString("modele", MODELE_DEFAUT);
  String effort = "{\"effort\":\"low\"";
  if (schema) { effort += ",\"format\":{\"type\":\"json_schema\",\"schema\":"; effort += FPSTR(schema); effort += "}"; }
  effort += "}";
  String avant = "{\"model\":\"" + echapper(modele) + "\",\"max_tokens\":4096,\"output_config\":" + effort + ","
                 "\"fallbacks\":\"default\",\"system\":\"" + echapper(systeme) + "\",\"messages\":[{\"role\":\"user\",\"content\":[";
  String apres = "{\"type\":\"text\",\"text\":\"" + echapper(question) + "\"}]}]}";
  // taille totale : morceaux de texte + photos en base64
  size_t total = avant.length() + apres.length() + 1;
  for (int k = 0; k < n; k++) {
    size_t n64 = 0; mbedtls_base64_encode(nullptr, 0, &n64, photos[k].buf, photos[k].len);
    total += n64 + 200 + (legendes ? strlen(legendes[k]) * 2 : 0);
  }
  uint8_t* corps = (uint8_t*)(psramFound() ? ps_malloc(total) : malloc(total));
  if (!corps) { code = 500; return "Mémoire pleine."; }
  size_t pos = 0;
  auto ajoute = [&](const String& s) { memcpy(corps + pos, s.c_str(), s.length()); pos += s.length(); };
  ajoute(avant);
  for (int k = 0; k < n; k++) {
    if (!photos[k].buf) continue;
    if (legendes) ajoute("{\"type\":\"text\",\"text\":\"" + echapper(legendes[k]) + "\"},");
    ajoute("{\"type\":\"image\",\"source\":{\"type\":\"base64\",\"media_type\":\"image/jpeg\",\"data\":\"");
    size_t ecrit = 0;
    mbedtls_base64_encode(corps + pos, total - pos, &ecrit, photos[k].buf, photos[k].len);
    pos += ecrit;
    ajoute("\"}},");
  }
  ajoute(apres);

  xSemaphoreTake(verrouClaude, portMAX_DELAY);   // un appel à la fois (mémoire TLS)
  WiFiClientSecure tls;
  tls.setInsecure();                 // chiffré, mais sans vérifier le certificat (simple pour un robot de bureau)
  HTTPClient http;
  http.setTimeout(90000);
  http.begin(tls, API_URL);
  http.addHeader("content-type", "application/json");
  http.addHeader("x-api-key", cle);
  http.addHeader("anthropic-version", "2026-10-21");
  http.addHeader("anthropic-beta", "server-side-fallback-2026-07-01");
  code = http.POST(corps, pos);
  free(corps);
  String rep = code > 0 ? http.getString() : String("");
  http.end();
  xSemaphoreGive(verrouClaude);
  if (code <= 0) return "Pas de réponse de Claude (Internet ?) : " + HTTPClient::errorToString(code);
  JsonDocument doc;
  if (deserializeJson(doc, rep)) { int c = code; code = 500; return "Réponse illisible (" + String(c) + ")"; }
  if (code != 200) { const char* m = doc["error"]["message"] | "erreur"; return "Erreur " + String(code) + " : " + m; }
  if (String((const char*)(doc["stop_reason"] | "")) == "refusal") { code = 451; return "Claude préfère ne pas répondre à ça."; }
  String texte;
  for (JsonObject b : doc["content"].as<JsonArray>()) if (String((const char*)(b["type"] | "")) == "text") texte += (const char*)(b["text"] | "");
  texte.trim();
  if (!texte.length()) { code = 204; return "Claude n'a rien dit."; }
  return texte;
}

// ---------------- Claude regarde (bouton « Qu'est-ce que tu vois ? ») ----------------
String decrire(const String& question, int& code) {
  if (!plafondOk()) { code = 429; return "Plafond du jour atteint (" + String(appelsJour) + " photos). Change-le dans les réglages."; }
  Photo p = prendrePhoto();
  if (!p.buf) { code = 503; return "Pas de photo."; }
  String r = appelClaude(&p, 1, nullptr, CONSIGNE, question.length() ? question : String("Qu'est-ce que tu vois ?"), nullptr, code);
  libererPhoto(p);
  if (code > 0) compterAppel();
  return r;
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

// ce que la détection de visages a trouvé (rempli par src/visages.h, montré par /etat)
struct EtatVisages {
  bool actif = true, dispo = false;
  bool bloque = false;                   // coupé d'office : la carte a planté pendant l'essai
  int n = 0;                             // visages sur la dernière image
  float angle = 0, haut = 0; int mm = 0; // le plus proche
  uint32_t ms = 0, dureeMs = 0, photoMs = 0;   // dernière image analysée, temps total, dont photo + décodage
  uint32_t images = 0; float note = 0;   // images analysées depuis le démarrage, meilleure note de la dernière
  float fov = 67;                        // angle de vue horizontal de l'objectif, réglable (/reglages?fov=)
} visages;
#include "src/vision.h"     // réactions, tour d'horizon, gyroscope
#include "src/visages.h"    // où sont les visages (détection dans la carte), pour aider le radar

extern int wifiPertes;
String jsonEtat() {
  JsonDocument d;
  d["pertes"] = wifiPertes; d["mem"] = ESP.getFreeHeap();   // Wi-Fi perdu combien de fois depuis l'allumage, mémoire interne libre
  if (majEssai) d["essai"] = true;
  d["cam"] = camOk; d["psram"] = psramFound(); d["reseau"] = reseau; d["ip"] = ip; d["internet"] = internet(); d["rssi"] = WiFi.RSSI();
  d["cle"] = prefs.getString("cle", "").length() > 0; d["modele"] = prefs.getString("modele", MODELE_DEFAUT);
  d["cleG"] = prefs.getString("cleG", "").length() > 0; d["modeleG"] = prefs.getString("modeleG", GEMINI_DEFAUT);
  plafondOk(); d["appels"] = appelsJour; d["max"] = prefs.getInt("max", 30);
  d["box"] = prefs.getString("ssid", ""); d["vflip"] = prefs.getBool("vflip", ov3660); d["capteur"] = ov3660 ? "OV3660" : "OV2640"; d["miroir"] = prefs.getBool("miroir", false);
  d["derniere"] = derniereReponse;
  visionEtat(d);
  String s; serializeJson(d, s); return s;
}

void routeReglages() {
  cors();
  bool redemarrer = false;
  if (serveur.hasArg("cle")) prefs.putString("cle", serveur.arg("cle"));
  if (serveur.hasArg("cleG")) prefs.putString("cleG", serveur.arg("cleG"));          // vide = on repasse à Claude
  if (serveur.hasArg("modeleG") && serveur.arg("modeleG").length()) prefs.putString("modeleG", serveur.arg("modeleG"));
  if (serveur.hasArg("modele") && serveur.arg("modele").length()) prefs.putString("modele", serveur.arg("modele"));
  if (serveur.hasArg("max")) prefs.putInt("max", constrain(serveur.arg("max").toInt(), 0, 500));
  sensor_t* s = esp_camera_sensor_get();
  if (serveur.hasArg("vflip")) { bool v = serveur.arg("vflip") == "1"; prefs.putBool("vflip", v); if (s) s->set_vflip(s, v); }
  if (serveur.hasArg("miroir")) { bool v = serveur.arg("miroir") == "1"; prefs.putBool("miroir", v); if (s) s->set_hmirror(s, v); }
  if (serveur.hasArg("visages")) { visages.actif = serveur.arg("visages") == "1"; prefs.putBool("visages", visages.actif);
    if (visages.actif && visages.bloque) { prefs.putBool("visEssai", false); redemarrer = true; } }
  if (serveur.hasArg("fov")) { visages.fov = constrain(serveur.arg("fov").toFloat(), 30.0f, 120.0f); prefs.putFloat("fov", visages.fov); }
  if (serveur.hasArg("ssid")) { prefs.putString("ssid", serveur.arg("ssid")); prefs.putString("mdp", serveur.arg("mdp")); redemarrer = true; }
  serveur.send(200, "application/json", jsonEtat());
  if (redemarrer) { delay(500); ESP.restart(); }
}

const char PAGE[] PROGMEM = R"HTML(<!DOCTYPE html><html lang="fr"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>Caméra de Claudy</title>
<style>body{font:16px -apple-system,sans-serif;background:#0d0b10;color:#f3eff7;margin:0;padding:14px}
img{display:block;width:100%;max-width:320px;margin:0 auto;border-radius:14px;background:#000;min-height:90px}input,button{font:inherit;border:0;border-radius:10px;padding:10px;margin:4px 0}
input{width:100%;box-sizing:border-box;background:#211c29;color:#fff}button{background:#ff2d6f;color:#fff;font-weight:600}
.c{background:#17141d;border-radius:14px;padding:12px;margin:12px 0}p{color:#9a91a8;font-size:14px}</style></head><body>
<h2>📷 Caméra de Claudy</h2><img id="ph" src="/photo"><p style="text-align:center;margin:4px 0"><button id="bA" onclick="apercu=!apercu;bA.textContent=apercu?'⏸️ Arrêter l\'aperçu':'▶️ Aperçu';if(apercu)suite()">⏸️ Arrêter l'aperçu</button></p><div class="c"><button onclick="dec()">🤔 Qu'est-ce que tu vois ?</button>
<p id="rep">—</p></div>
<div class="c"><b>😄 Réactions</b><p>Il te regarde et réagit (sourire, peur, grimace, coucou, bisou…), et au gyroscope (secoué, penché, couché). Personne devant = aucune dépense.</p>
<button id="bR" onclick="reac()">…</button> <span id="eR"></span><p id="lR">—</p>
<p><button onclick="fetch('/reaction?bras=coucou')">👋 Tester les bras</button> <button id="bB" onclick="fetch('/reaction?base='+(e.baseSuit?0:1)).then(maj)">…</button></p><p id="cap"></p></div>
<div class="c"><b>🗺️ Tour d'horizon</b><p>La base tourne sur place (8 × 45°), une photo à chaque fois, puis Claude fait la carte de la pièce. Laisse de la place autour !</p>
<button onclick="tour()">🔄 Faire le tour</button> <span id="eT"></span>
<svg id="carte" viewBox="-160 -160 320 320" style="width:100%;max-width:420px;display:block;margin:auto"></svg><p id="rT"></p></div>
<div class="c"><b>Réglages</b><p id="et">…</p>
<input id="cleG" type="password" placeholder="Clé Gemini GRATUITE (aistudio.google.com → Get API key)">
<input id="cle" type="password" placeholder="Clé API Claude (sk-ant-…), payante"><input id="mod" placeholder="Modèle (claude-opus-5-5)">
<input id="max" type="number" placeholder="Photos par jour (30)"><input id="rmax" type="number" placeholder="Réactions par jour (400)">
<input id="rsec" type="number" placeholder="Secondes entre deux regards (5)"><input id="cerv" placeholder="Adresse du cerveau (vide = automatique)">
<input id="tms" type="number" placeholder="Attente après chaque 45° du tour, ms (3500)"><button onclick="reg()">Enregistrer</button>
<p>Wi-Fi de la box (Internet pour Claude). Vide = Wi-Fi « Claudy robot ».</p>
<input id="ss" placeholder="Nom de la box"><input id="md" type="password" placeholder="Mot de passe"><button onclick="wifi()">Enregistrer et redémarrer</button>
<p><button onclick="f('vflip')">↕︎ Retourner</button> <button onclick="f('miroir')">↔︎ Miroir</button></p></div>
<script>let e={};const $=i=>document.getElementById(i);
function maj(){fetch('/etat').then(r=>r.json()).then(j=>{e=j;$('et').textContent=`Réseau ${j.reseau} (${j.ip}) · Internet ${j.internet?'oui':'non'} · ${j.cleG?'Gemini (gratuit) '+j.modeleG:j.cle?'Claude '+j.modele:'⚠️ aucune clé'} · ${j.appels}/${j.max} photos aujourd'hui · cerveau ${j.cerveau||'?'}`;
$('bR').textContent=j.reac?'⏸ Arrêter les réactions':'▶️ Lancer les réactions';
$('eR').textContent=`${j.reacN}/${j.reacMax} aujourd'hui · ${j.quelquun?'quelqu\'un est là':'personne'} · gyro ${j.gyro?Math.round(j.incl)+'°'+(j.gyroMsg?' ('+j.gyroMsg+')':''):'?'}`;
try{const r=JSON.parse(j.reaction);$('lR').textContent=r.erreur?'⚠️ '+r.erreur:r.personne?`Il voit : ${r.expression}, ${r.geste} → ${r.humeur}, 🔊 ${r.son}, ${r.animation}, bras ${r.bras} « ${r.texte} »`:'Personne devant.'}catch(x){}
$('bB').textContent=j.baseSuit?'🛞 La base se tourne vers toi : oui':'🛞 La base se tourne vers toi : non';
$('cap').textContent=`Radar : ${j.radar?(j.radarVoit?Math.round(j.dist/10)+' cm, '+j.angle+'°':'personne'):'?'} · devant la base : ${j.devant>0?Math.round(j.devant/10)+' cm':'—'} · visages : ${!j.visages.dispo?'coupés (la carte a planté)':!j.visages.actif?'coupés':j.visages.n?j.visages.n+' ('+Math.round(j.visages.angle)+'°)':'aucun'}`;
$('eT').textContent=j.tourEtape>=0?j.tourMsg:(j.tourMsg||'');if(j.carte&&j.carte!=window.dc){window.dc=j.carte;carte(j.carte)}})}
setInterval(maj,2000);
let apercu=true,tA=0;function suite(){clearTimeout(tA);tA=setTimeout(()=>{if(apercu&&!document.hidden)$('ph').src='/photo?'+Date.now();else if(apercu)suite()},3000)}$('ph').onload=$('ph').onerror=()=>{if(apercu)suite()};suite();maj();
function dec(){$('rep').textContent='Claudy regarde…';fetch('/decris').then(r=>r.json()).then(j=>{$('rep').textContent=j.texte;maj()})}
function reg(){const p=new URLSearchParams();if($('cle').value)p.set('cle',$('cle').value);if($('cleG').value)p.set('cleG',$('cleG').value);if($('mod').value)p.set('modele',$('mod').value);if($('max').value)p.set('max',$('max').value);fetch('/reglages?'+p).then(maj);$('cle').value='';$('cleG').value='';
const r=new URLSearchParams();if($('rmax').value)r.set('max',$('rmax').value);if($('rsec').value)r.set('sec',$('rsec').value);if($('cerv').value)r.set('cerveau',$('cerv').value);if(r.toString())fetch('/reaction?'+r);
if($('tms').value)fetch('/tour?ms='+$('tms').value+'&juste=1')}
function reac(){fetch('/reaction?on='+(e.reac?0:1)).then(maj)}
function tour(){if(confirmTour())fetch('/tour').then(maj)}
function confirmTour(){return e.tourEtape<0}
function esc(t){return String(t).replace(/[&<>"']/g,c=>'&#'+c.charCodeAt(0)+';')}
function carte(j){let c;try{c=JSON.parse(j)}catch(x){return}const n=c.n||8,s=$('carte');let h='<circle r="150" fill="#17141d" stroke="#333"/><text y="5" text-anchor="middle" fill="#ff2d6f" font-size="14">🤖 Claudy</text>';
for(const d of c.directions||[]){const k=d.photo-1,a=(k*360/n-90)*Math.PI/180,x=Math.cos(a)*105,y=Math.sin(a)*105;
h+=`<line x1="0" y1="0" x2="${Math.cos(a)*150}" y2="${Math.sin(a)*150}" stroke="#2a2433"/>`;
(d.quoi||[]).slice(0,3).forEach((q,i)=>{h+=`<text x="${x}" y="${y-12+i*13}" text-anchor="middle" fill="#f3eff7" font-size="10">${esc(q)}</text>`})}
h+='<text x="0" y="-152" text-anchor="middle" fill="#9a91a8" font-size="9">devant</text>';s.innerHTML=h;
$('rT').textContent=(c.piece?c.piece+' : ':'')+(c.resume||'')+(c.blague?' — « '+c.blague+' »':'')}
function wifi(){fetch('/reglages?ssid='+encodeURIComponent($('ss').value)+'&mdp='+encodeURIComponent($('md').value));$('et').textContent='Redémarrage…'}
function f(k){fetch('/reglages?'+k+'='+(e[k]?0:1)).then(maj)}</script></body></html>)HTML";

// ---------------- démarrage ----------------
void initWifi() {
  String ssid = prefs.getString("ssid", ""), mdp = prefs.getString("mdp", "");
  WiFi.setHostname("claudy-cam");
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);              // comme les autres cartes : réponses plus régulières
  // À l'allumage : la box d'abord (le cerveau y arrive après 1 min). Après un redémarrage voulu (Wi-Fi perdu, cerveau
  // muet) : « Claudy robot » visible = le cerveau ou la base n'est pas sur la box, on le suit.
  bool robotLa = esp_reset_reason() == ESP_RST_SW && claudyForceWifi(ROBOT_NOM) >= CLAUDY_ROBOT_FORTE;
  if (ssid.length() && !robotLa && claudyBoxForte(ssid)) {   // 1) la box : Internet, donc Claude peut voir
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

// ---------------- mise à jour par Wi-Fi sans risque (24 déc.) ----------------
// La caméra est collée : un nouveau programme qui démarre mal ne doit jamais obliger à la brancher en USB.
// Après une mise à jour il est donc « à l'essai » : il n'est gardé que si, après 1 min, la caméra marche, analyse des
// images et répond à /etat par le Wi-Fi. Plantage, coupure de courant ou 6 min sans y arriver : la carte
// redémarre sur l'ancien programme, toute seule. /etat dit "essai":true tant que ce n'est pas décidé.
extern "C" bool verifyRollbackLater() {          // appelé par le cœur Arduino avant setup() : true = c'est nous qui décidons
  esp_ota_img_states_t e;
  if (esp_ota_get_state_partition(esp_ota_get_running_partition(), &e) != ESP_OK || e != ESP_OTA_IMG_PENDING_VERIFY) return true;
  majEssai = true;
  xTaskCreate([](void*) {                         // tâche à part : marche même si setup() ou loop() reste bloqué
    vTaskDelay(pdMS_TO_TICKS(360000));
    if (majEssai) esp_restart();                  // redémarrer sans avoir gardé : la carte reprend l'ancien programme
    vTaskDelete(nullptr);
  }, "essai", 3072, nullptr, 5, nullptr);
  return true;
}
void majGarder() {
  if (!majEssai || millis() < 60000 || !camOk || WiFi.status() != WL_CONNECTED || (visages.actif && visages.images < 10)) return;
  if (esp_ota_mark_app_valid_cancel_rollback() == ESP_OK) majEssai = false;
}

// Vraiment reliée ? WiFi.status() ne suffit pas (24 déc.) : quand l'autre côté coupe avec la raison 2 (AUTH_EXPIRE), le cœur
// 2.0.17 laisse l'état à « connecté » et ne se reconnecte pas. La carte se croit en ligne et reste injoignable.
int wifiPertes = 0;
bool relie() { wifi_ap_record_t a; return WiFi.status() == WL_CONNECTED && esp_wifi_sta_get_ap_info(&a) == ESP_OK; }

void setup() {
  Serial.begin(115200);
  delay(500);
  prefs.begin("camera", false);
  prefs.remove("r-1"); prefs.remove("n-1");   // comptes faits sans connaître la date : ils ne se remettraient jamais à zéro
  verrouCam = xSemaphoreCreateMutex();
  verrouClaude = xSemaphoreCreateMutex();
  camOk = initCamera();
  initWifi();
  visionDemarrer();                  // réactions + tour d'horizon + gyroscope (tâche à part)
  visagesDemarrer();                 // visages -> cerveau (tâche à part)
  serveur.on("/", [] { serveur.send_P(200, "text/html; charset=utf-8", PAGE); });
  serveur.on("/photo", routePhoto);
  serveur.on("/decris", routeDecris);
  serveur.on("/reglages", routeReglages);
  serveur.on("/etat", [] { majGarder(); cors(); serveur.send(200, "application/json", jsonEtat()); });
  visionRoutes(serveur);
  claudyMajRoutes(serveur);          // mise à jour par Wi-Fi depuis l'appli (onglet 🔄)
  serveur.begin();
}

void loop() {
  serveur.handleClient();
  // sur son propre Wi-Fi : toutes les 30 s, regarde si la box ou « Claudy robot » est apparu, et redémarre pour s'y mettre
  static uint32_t t = 0;
  if (enAP && millis() - t > 30000) {
    t = millis();
    int n = WiFi.scanNetworks();
    static String box = prefs.getString("ssid", "");
    for (int i = 0; i < n; i++) if (WiFi.SSID(i) == ROBOT_NOM || (box.length() && WiFi.SSID(i) == box && WiFi.RSSI(i) >= CLAUDY_BOX_FORTE)) { Serial.println("Wi-Fi trouvé : redémarrage"); delay(200); ESP.restart(); }
  }
  // Sur la box mais le cerveau ne répond plus (il a quitté une box trop faible) : on le rejoint sur « Claudy robot »
  static uint32_t tCerveau = 0;
  static int muet = 0;
  static bool entendu = false;         // sur « Claudy robot », il a déjà répondu : son silence veut dire que notre liaison est morte
  if (!enAP && relie() && millis() - tCerveau > 10000) {
    tCerveau = millis();
    WiFiClient c;
    muet = c.connect(vision.cerveau ? vision.cerveau : IPAddress(192, 168, 100, 164), 80, 800) ? 0 : muet + 1;
    if (!muet) entendu = true;
    c.stop();
    if (muet >= 9) {                   // 90 s : au démarrage, le cerveau passe d'abord 1 min sur « Claudy robot »
      muet = 0;
      if (!surBox) { if (entendu) { Serial.println("cerveau muet : redémarrage"); delay(200); ESP.restart(); } }
      else if (claudyForceWifi(ROBOT_NOM) >= CLAUDY_ROBOT_FORTE) { Serial.println("le cerveau est sur « Claudy robot » : redémarrage pour le suivre"); delay(200); ESP.restart(); }
    }
  }
  // Wi-Fi parti depuis 1 min → redémarrage : la box d'abord, sinon « Claudy robot ». Marche dans les deux sens :
  // quand la base ou le cerveau retourne sur la box, « Claudy robot » s'arrête et la caméra les suit.
  static uint32_t perdu = 0;
  static uint32_t tRelance = 0;
  if (enAP || relie()) perdu = 0;
  else if (!perdu) { perdu = tRelance = millis(); wifiPertes++; }
  else if (millis() - tRelance > 4000) { tRelance = millis(); wifi_ap_record_t a; if (esp_wifi_sta_get_ap_info(&a) != ESP_OK) esp_wifi_connect(); }   // déjà reliée, adresse en attente : ne pas couper
  else if (millis() - perdu > CLAUDY_BOX_PERDUE_MS) { Serial.println("Wi-Fi perdu : redémarrage"); delay(200); ESP.restart(); }
}
