// =====================================================================
//  pont_wled.h — la bouche prévient les dalles LED (WLED) de l'humeur de Claudy
//
//  La bouche connaît déjà tout ce que fait le visage (elle suit l'œil
//  gauche). Si on lui donne le Wi-Fi de la box, elle envoie à WLED, par
//  l'API JSON (http://IP/json/state) :
//    humeur        -> preset 1 + ClaudyExpression      (1 neutre ... 7 curieux)
//    animation     -> preset 30 + ClaudyAnimation      (34 pompette, 36 amoureux...)
//                     puis retour au preset de l'humeur quand elle est finie
//    scène panneau -> preset 10 + ClaudyScene, fête -> 20 + ClaudyFete
//    message       -> preset 14, puis le texte défile (nom du segment 0)
//  Numéros = ceux de dalle-led-/wled/presets.json (et du usermod claudy_humeur).
//
//  Réglage au moniteur série (gardé en mémoire) :
//    #wifi NomDeLaBox|motdepasse     se connecter à la box
//    #wifi off                       oublier le Wi-Fi
//    #wled 192.168.100.124           adresse des dalles WLED
//    #wled off                       ne plus rien envoyer
//
//  Le canal : connectée à la box, la bouche parle ESP-NOW sur le canal de la
//  box. Elle envoie alors la balise de claudy_canal.h et les yeux viennent sur
//  ce canal tout seuls. Le cerveau doit être sur la même box (sinon, deux
//  Wi-Fi sur deux canaux : les yeux suivent le premier trouvé).
//
//  Claudy rend la main : si quelqu'un choisit un autre effet ou un autre
//  preset dans WLED, la bouche n'envoie plus rien. Elle reprend dès qu'on
//  relance un preset de Claudy (1-7, 11-16, 21-26, 31-55, 60, 61).
//  Un message de la télécommande s'affiche MESSAGE_WLED_S secondes, puis
//  les dalles reviennent à l'humeur.
//
//  Les envois HTTP se font dans une tâche à part : l'image de la bouche
//  ne saccade pas, même si WLED ne répond pas.
// =====================================================================
#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include "claudy_messages.h"

#define WLED_BASE_HUMEURS    1
#define WLED_BASE_SCENES     10
#define WLED_BASE_FETES      20
#define WLED_BASE_ANIMATIONS 30
#define WLED_PRESET_MESSAGE  (WLED_BASE_SCENES + SCENE_MESSAGE)
#define WLED_TEXTE_MAX       64
#ifndef MESSAGE_WLED_S
#define MESSAGE_WLED_S       30
#endif

class PontWled {
 public:
  void demarrer(Preferences& p) {
    prefs = &p;
    ssid = prefs->getString("wifi_ssid", "");
    mdp = prefs->getString("wifi_mdp", "");
    ip = prefs->getString("wled_ip", WLED_IP_DEFAUT);
    verrou = xSemaphoreCreateMutex();
    if (ssid.length()) connecter();
    xTaskCreatePinnedToCore(tache, "pont_wled", 6144, this, 1, nullptr, 0);
  }

  // Mise à jour de la bouche : plus d'envoi aux dalles, et la mémoire de la tâche est rendue. Sans retour.
  void arreter() {
    arret = true;
    for (int i = 0; i < 60 && !arretee; i++) delay(50);      // un envoi en cours se finit (3 s au plus)
  }

  // ---- ce que fait le visage ----
  // appelée à chaque synchro des yeux (~20 fois/s) : n'envoie que les changements
  void humeur(uint8_t h) {
    if (h >= EXPR_NB) return;
    if (h == humeurCourante && humeurEnvoyee) return;
    humeurCourante = h;
    humeurEnvoyee = false;
    if (animEnCours || sceneCourante != SCENE_VISAGE) return;   // on y reviendra
    revenirHumeur();
  }
  void animation(uint8_t a) {
    if (a == ANIM_AUCUNE || a >= ANIM_NB) { finAnimation(); return; }
    if (sceneCourante != SCENE_VISAGE) return;
    animEnCours = true;
    demander(WLED_BASE_ANIMATIONS + a);
  }
  void finAnimation() {
    if (!animEnCours) return;
    animEnCours = false;
    if (sceneCourante == SCENE_VISAGE) revenirHumeur();
  }
  void panneau(const ClaudyPanneauMsg& m, int taille) {
    if (m.version != CLAUDY_PANNEAU_VERSION || m.scene >= SCENE_NB) return;
    sceneCourante = m.scene;
    switch (m.scene) {
      case SCENE_VISAGE: animEnCours = false; revenirHumeur(); break;
      case SCENE_FETE:   demander(m.param ? WLED_BASE_FETES + m.param : WLED_BASE_SCENES + SCENE_FETE); break;
      case SCENE_MESSAGE: {
        char t[WLED_TEXTE_MAX];
        int n = taille - (int)offsetof(ClaudyPanneauMsg, texte);
        if (n < 0) n = 0;
        if (n > CLAUDY_PANNEAU_TEXTE) n = CLAUDY_PANNEAU_TEXTE;
        char brut[CLAUDY_PANNEAU_TEXTE + 1];
        memcpy(brut, m.texte, n); brut[n] = 0;
        enAscii(brut, t, sizeof(t));
        demander(WLED_PRESET_MESSAGE, t);
        finMessage = millis() + MESSAGE_WLED_S * 1000UL;
        break;
      }
      default: demander(WLED_BASE_SCENES + m.scene); break;
    }
  }

  // à appeler dans loop() : fin des messages temporaires
  void tic() {
    if (finMessage && (int32_t)(millis() - finMessage) >= 0) {
      finMessage = 0;
      if (sceneCourante == SCENE_MESSAGE) { sceneCourante = SCENE_VISAGE; revenirHumeur(); }
    }
  }

  // ---- moniteur série : lignes qui commencent par # ----
  void commande(String l) {
    l.trim();
    if (l.startsWith("wifi ")) {
      String a = l.substring(5); a.trim();
      if (a == "off") { ssid = ""; mdp = ""; WiFi.disconnect(false, true); }
      else { int b = a.indexOf('|'); ssid = b < 0 ? a : a.substring(0, b); mdp = b < 0 ? "" : a.substring(b + 1); }
      prefs->putString("wifi_ssid", ssid); prefs->putString("wifi_mdp", mdp);
      if (ssid.length()) { Serial.printf("Wi-Fi : connexion a %s...\n", ssid.c_str()); connecter(); }
      else Serial.println("Wi-Fi oublie");
    } else if (l.startsWith("wled ")) {
      ip = l.substring(5); ip.trim();
      if (ip == "off") ip = "";
      prefs->putString("wled_ip", ip);
      Serial.printf("WLED : %s\n", ip.length() ? ip.c_str() : "desactive");
      if (ip.length()) revenirHumeur();
    } else Serial.println("Commandes : #wifi Box|motdepasse, #wifi off, #wled 192.168.x.y, #wled off");
  }

  void etat() {
    if (!ssid.length()) { Serial.println("WLED : pas de Wi-Fi (#wifi NomDeLaBox|motdepasse)"); return; }
    Serial.printf("Wi-Fi %s : %s", ssid.c_str(), WiFi.status() == WL_CONNECTED ? "connecte" : "NON connecte");
    if (WiFi.status() == WL_CONNECTED) {
      Serial.printf(" (%s, canal %d)", WiFi.localIP().toString().c_str(), WiFi.channel());
    }
    Serial.printf("\nWLED %s : %u envois ok, %u echecs, dernier preset %d%s\n",
                  ip.length() ? ip.c_str() : "(desactive)", nbOk, nbEchecs, dernierPreset,
                  enPause ? " -- EN PAUSE (effet choisi a la main dans WLED : relance un preset Claudy)" : "");
  }

 bool wifiRegle() const { return ssid.length() > 0; }

 private:
  Preferences* prefs = nullptr;
  String ssid, mdp, ip;
  SemaphoreHandle_t verrou = nullptr;
  // dernier ordre en attente (on n'envoie que le plus récent)
  volatile bool attente = false;
  volatile bool arret = false, arretee = false;
  int presetAttente = 0;
  char texteAttente[WLED_TEXTE_MAX] = {0};
  int dernierPreset = 0;
  uint32_t nbOk = 0, nbEchecs = 0;
  uint8_t humeurCourante = EXPR_NEUTRE;
  uint8_t sceneCourante = SCENE_VISAGE;
  bool animEnCours = false;
  bool humeurEnvoyee = false;
  uint32_t finMessage = 0;
  volatile bool enPause = false;     // quelqu'un a pris la main dans WLED
  uint32_t nbPause = 0;

  static bool presetClaudy(int ps) {
    return (ps >= 1 && ps <= 7) || (ps >= 11 && ps <= 16) || (ps >= 21 && ps <= 26) ||
           (ps >= 31 && ps <= 55) || ps == 60 || ps == 61;
  }

  // Preset affiché par WLED en ce moment (-1 = effet choisi à la main), -2 = pas de réponse
  int presetActuel() {
    HTTPClient http;
    http.setConnectTimeout(800);
    http.setTimeout(1500);
    if (!http.begin("http://" + ip + "/json/state")) return -2;
    int code = http.GET();
    int ps = -2;
    if (code == 200) {
      String r = http.getString();
      int i = r.indexOf("\"ps\":");
      ps = i < 0 ? -1 : r.substring(i + 5).toInt();
      int j = r.indexOf("\"pl\":");             // playlist de Claudy (démo) : on peut y aller
      if (j >= 0 && presetClaudy(r.substring(j + 5).toInt())) ps = r.substring(j + 5).toInt();
    }
    http.end();
    return ps;
  }

  void revenirHumeur() {
    demander(WLED_BASE_HUMEURS + humeurCourante);
    humeurEnvoyee = true;
  }

  void connecter() {
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);          // ESP-NOW reste réactif
    WiFi.setAutoReconnect(true);
    WiFi.begin(ssid.c_str(), mdp.c_str());
  }

  void demander(int preset, const char* texte = nullptr) {
    if (!ip.length() || !verrou) return;
    xSemaphoreTake(verrou, portMAX_DELAY);
    presetAttente = preset;
    if (texte) strlcpy(texteAttente, texte, sizeof(texteAttente)); else texteAttente[0] = 0;
    attente = true;
    xSemaphoreGive(verrou);
    dernierPreset = preset;
  }

  bool poster(const String& json) {
    HTTPClient http;
    http.setConnectTimeout(800);
    http.setTimeout(1500);
    if (!http.begin("http://" + ip + "/json/state")) return false;
    http.addHeader("Content-Type", "application/json");
    int code = http.POST(json);
    http.end();
    return code == 200;
  }

  static void echapper(const char* s, String& out) {
    for (; *s; s++) {
      if (*s == '"' || *s == '\\') out += '\\';
      out += *s;
    }
  }

  // La police de WLED n'a que l'ASCII : é -> e, ç -> c, œ -> oe...
  static void enAscii(const char* in, char* out, size_t taille) {
    size_t o = 0;
    const uint8_t* s = (const uint8_t*)in;
    while (*s && o + 2 < taille) {
      if (*s < 0x80) { out[o++] = (*s >= 32) ? *s : ' '; s++; continue; }
      uint16_t c = 0;
      if ((*s & 0xE0) == 0xC0 && s[1]) { c = ((s[0] & 0x1F) << 6) | (s[1] & 0x3F); s += 2; }
      else { s++; while ((*s & 0xC0) == 0x80) s++; out[o++] = '?'; continue; }
      const char* r = "?";
      if (c >= 0xE0 && c <= 0xE5) r = "a"; else if (c >= 0xC0 && c <= 0xC5) r = "A";
      else if (c >= 0xE8 && c <= 0xEB) r = "e"; else if (c >= 0xC8 && c <= 0xCB) r = "E";
      else if (c >= 0xEC && c <= 0xEF) r = "i"; else if (c >= 0xCC && c <= 0xCF) r = "I";
      else if (c >= 0xF2 && c <= 0xF6) r = "o"; else if (c >= 0xD2 && c <= 0xD6) r = "O";
      else if (c >= 0xF9 && c <= 0xFC) r = "u"; else if (c >= 0xD9 && c <= 0xDC) r = "U";
      else if (c == 0xE7) r = "c"; else if (c == 0xC7) r = "C";
      else if (c == 0x153) r = "oe"; else if (c == 0x152) r = "OE";
      else if (c == 0xAB || c == 0xBB) r = "\"";
      else if (c == 0xA0) r = " ";
      while (*r && o + 1 < taille) out[o++] = *r++;
    }
    out[o] = 0;
  }

  static void tache(void* arg) {
    PontWled* p = (PontWled*)arg;
    for (;;) {
      vTaskDelay(pdMS_TO_TICKS(80));
      if (p->arret) { p->arretee = true; vTaskDelete(nullptr); }
      if (!p->attente || WiFi.status() != WL_CONNECTED) continue;
      xSemaphoreTake(p->verrou, portMAX_DELAY);
      int preset = p->presetAttente;
      char texte[WLED_TEXTE_MAX];
      strlcpy(texte, p->texteAttente, sizeof(texte));
      p->attente = false;
      xSemaphoreGive(p->verrou);

      // Claudy rend la main : on n'écrase pas un effet choisi à la main
      int actuel = p->presetActuel();
      if (actuel == -2) { p->nbEchecs++; continue; }
      if (!presetClaudy(actuel)) { p->enPause = true; p->nbPause++; continue; }
      p->enPause = false;
      bool ok = p->poster("{\"ps\":" + String(preset) + "}");
      if (ok && texte[0]) {
        vTaskDelay(pdMS_TO_TICKS(300));            // le preset se met en place
        String j = "{\"seg\":[{\"id\":0,\"n\":\"";
        echapper(texte, j);
        j += "\"}]}";
        ok = p->poster(j);
      }
      if (ok) p->nbOk++; else p->nbEchecs++;
    }
  }
};
