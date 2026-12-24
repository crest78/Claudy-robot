// =====================================================================
//  vision.h — ce que Claudy fait de sa caméra (20 déc.)
//
//   1) RÉACTIONS : quand quelqu'un est devant lui, il regarde toutes les
//      quelques secondes et réagit comme un petit humain rigolo :
//      tu souris -> il sourit / rit ; tu lui fais peur -> il sursaute, lève
//      les bras ; grimace -> il louche ; bisou -> cœurs ; coucou de la main
//      -> il fait coucou avec le bras... + une petite phrase sur la bouche.
//      Claude regarde la photo et choisit (réponse JSON imposée par un schéma).
//      Personne devant : il ne dépense rien (il guette juste un mouvement,
//      en comparant la taille des JPEG, gratuit).
//      Ne bouge JAMAIS le cou ni la tête : seulement l'humeur, les animations
//      des yeux, le texte de la bouche et les 2 bras (par le cerveau).
//
//   2) TOUR D'HORIZON : la base tourne 8 fois de 45° (ESP-NOW, comme le
//      cerveau), une photo à chaque fois, puis Claude fait la carte de la
//      pièce (ce qu'il y a dans chaque direction). La carte est gardée dans
//      la carte (NVS) et Claudy s'en sert pour ses réactions.
//
//   3) GYROSCOPE (MPU6050 du torse, lu par le cerveau, /pieces) : on le
//      secoue -> tournis + « Hé, doucement ! » ; il penche -> il s'inquiète ;
//      couché -> « Au secours ! » ; relevé -> « Merci beaucoup ! ». Gratuit (pas
//      d'appel à Claude), et Claude sait aussi comment son corps est posé.
//
//   4) RADAR + BASE (fusion des capteurs) : le radar LD2450 du torse (lu par le
//      cerveau, /etat) dit où est la personne et à quelle distance : la caméra ne
//      dépense rien quand le radar ne voit personne, regarde tout de suite quand
//      quelqu'un arrive, sursaute (sans attendre Claude) quand on surgit vite,
//      fait coucou avec le bras du bon côté, et la BASE se tourne vers la personne
//      (angle précis du radar, mêmes réglages de sens que le suivi du cerveau).
//      Le capteur de distance de la base (VL53L5CX, /obstacle) : une main tout
//      près devant la base -> il glousse (chatouille).
//   5) PLUS VIF (23 déc.) : réflexes sans Internet (arrivée -> coucou, tout près -> il louche, départ ->
//      au revoir, surgit), et des gestes qui donnent toujours la même action (coucou, langue, peur, bisou).
//      L'IA regarde dès que ça bouge, 400 réactions par jour. Les textes suivent le mode 😇/😈 du cerveau.
//   + BRUITAGES : chaque réaction peut jouer un des sons du cerveau (/bruit?n=),
//      avant l'animation (qui a déjà son propre son).
//
//  Tout tourne dans une tâche à part : la page web reste fluide.
// =====================================================================
#pragma once
#include <Arduino.h>
#include <ESPmDNS.h>
#include "commun/claudy_envoi.h"
#include "commun/claudy_roues.h"

// (Photo, prendrePhoto, appelClaude, plafonds, prefs, cors... : définis dans claudy_camera.ino avant ce fichier)

#define AU_HASARD(t) t[random(sizeof(t) / sizeof(t[0]))]

// ---------------- ce que Claude peut choisir ----------------
struct NomAnim { const char* nom; uint8_t anim; };
const NomAnim ANIMS[] = {
  {"aucune", ANIM_AUCUNE}, {"rire", ANIM_RIRE}, {"amoureux", ANIM_AMOUREUX}, {"ebloui", ANIM_EBLOUI},
  {"larmes", ANIM_LARMES}, {"colere", ANIM_COLERE}, {"sursaut", ANIM_SURSAUT}, {"tournis", ANIM_TOURNIS},
  {"louche", ANIM_LOUCHE}, {"clin_oeil", ANIM_CLIN_OEIL}, {"roule_yeux", ANIM_ROULE_YEUX}, {"boude", ANIM_BOUDE},
  {"bisou_volant", ANIM_BISOU_VOLANT}, {"question", ANIM_QUESTION}, {"exclamation", ANIM_EXCLAMATION},
  {"hoquet", ANIM_HOQUET}, {"baille", ANIM_BAILLE}, {"dodo", ANIM_DODO}, {"musique", ANIM_MUSIQUE},
  {"fugue", ANIM_FUGUE}, {"glitch", ANIM_GLITCH}, {"eternue", ANIM_ETERNUE}, {"pompette", ANIM_POMPETTE},
  {"decompte", ANIM_DECOMPTE},
};
const char* const HUMEURS[] = {"neutre", "content", "triste", "fache", "surpris", "endormi", "curieux"};   // = ClaudyExpression

const char SCHEMA_REACTION[] PROGMEM = R"J({"type":"object","additionalProperties":false,
"required":["personne","expression","geste","nouveau","humeur","son","animation","bras","texte"],
"properties":{
"personne":{"type":"boolean","description":"quelqu'un est visible sur la photo"},
"expression":{"type":"string","enum":["sourire","rire","surprise","peur","fait_peur","triste","colere","grimace","langue","bisou","clin_oeil","yeux_fermes","baille","cache_visage","neutre","pas_de_visage"]},
"geste":{"type":"string","enum":["aucun","coucou","pouce","coeur_mains","pointe_claudy","mains_en_l_air","applaudit","montre_objet"]},
"nouveau":{"type":"boolean","description":"true si la situation a changé depuis tes dernières réactions (il faut réagir), false si c'est pareil"},
"humeur":{"type":"string","enum":["neutre","content","triste","fache","surpris","endormi","curieux"]},
"son":{"type":"string","enum":["aucun","coucou","cri","wouhou","youpi","bravo","tadaa","hihi","rire","ohoh","oups","beurk","bof","hein","he","pouet","boing","sifflet","charabia","miam","ouille","tambour","sirene","prout","rot","v_coucou","v_peur","v_sourire","v_rire","v_chatouille","v_bisou","v_triste","v_grimace","v_waouh","v_bravo","v_ouille","v_tournis","v_debout","v_hein","v_revoila","v_vu","v_aurevoir","v_langue","v_super","v_ennui"],"description":"un bruitage ou une phrase dite par ta voix (v_...), joué tout de suite (l'animation choisie a déjà son propre son, joué juste après)"},
"animation":{"type":"string","enum":["aucune","rire","amoureux","ebloui","larmes","colere","sursaut","tournis","louche","clin_oeil","roule_yeux","boude","bisou_volant","question","exclamation","hoquet","baille","dodo","musique","fugue","glitch","eternue","pompette","decompte"]},
"bras":{"type":"string","enum":["aucun","coucou","leves","tada"]},
"texte":{"type":"string","description":"ta réplique, 40 caractères maximum, vide si tu ne dis rien"}}})J";

const char CONSIGNE_REACTION[] PROGMEM =
  "Tu es Claudy, un petit robot de bureau rigolo et attachant. "
  "Ta caméra est dans ton nez. Tu reçois une photo de ce qui est devant toi, et tes dernières réactions. "
  "Ton but : réagir comme un petit humain plein d'humour à la personne devant toi, pour la faire rire.\n"
  "Ce que tu peux faire : ton humeur (le visage), un bruitage (son : cri, wouhou, youpi, bravo, tadaa, hihi, rire, ohoh, oups, beurk, "
  "bof, hein, he, pouet, boing, sifflet, charabia = tu baragouines en robot, miam, ouille, tambour, sirene, prout et rot = très rarement, pour une bêtise), OU une phrase dite à voix haute par ta vraie voix, à préférer souvent quand elle colle : v_coucou « Coucou toi ! », v_peur « Aaah ! Tu m'as fait peur ! », v_sourire « Oh, quel joli sourire ! », v_rire « Ha ha ha ! Trop drôle ! », v_chatouille « Hihi, ça chatouille ! », v_bisou « Un bisou ? Je rougis ! », v_triste « Oh, ça va pas ? », v_grimace « Beurk, quelle grimace ! », v_waouh « Waouh ! », v_bravo « Bravo, champion ! », v_ouille « Ouille, ça fait mal ! », v_tournis « Oh là là, ça tourne… », v_debout « Ouf, je suis debout ! », v_hein « Hein ? Quoi ? », v_revoila « Ah, te revoilà ! », v_vu « Je t'ai vu ! », v_aurevoir « Au revoir, reviens vite ! », v_langue « Pfff, la langue ? Pas sympa ! », v_super « Super, j'adore ! », v_ennui « Bon… on s'ennuie, là. » (ne répète pas la même phrase deux fois de suite ; avec une phrase, ta réplique écrite peut être la même ou une suite), "
  "une animation des yeux (qui a déjà son propre son), tes deux bras (coucou = un bras qui salue, "
  "leves = les deux bras en l'air, tada = un bras qui se lève), et une réplique courte affichée sur ta bouche. "
  "Tu ne peux pas bouger la tête.\n"
  "Idées (varie, surprends, ne fais pas toujours pareil) :\n"
  "- elle sourit : humeur content, parfois rire ou clin_oeil ; elle rit : rire, tu ris avec elle.\n"
  "- elle te fait peur (grosse grimace effrayante, surgit, cri, mains en griffes) : surpris + sursaut ou tournis, bras leves, une réplique de trouillard.\n"
  "- elle a peur ou est surprise : tu la rassures en rigolant.\n"
  "- grimace ou langue tirée : tu fais le malin (louche, roule_yeux, hoquet) et tu la charries gentiment.\n"
  "- triste : larmes par empathie, ou tu la consoles avec une blague douce ; fâchée : boude, ou colere pour rire.\n"
  "- bisou : bisou_volant ou amoureux ; cœur avec les mains : amoureux ; pouce : ebloui.\n"
  "- coucou de la main : bras coucou + un salut ; mains en l'air ou applaudit : bras leves, content.\n"
  "- cache son visage (cache-cache) : question ; quand le visage réapparaît : sursaut + « Coucou ! ».\n"
  "- yeux fermés, bâille : baille ou dodo ; montre un objet : exclamation et tu commentes l'objet.\n"
  "- personne de visible : humeur curieux ou neutre, animation aucune, bras aucun, texte vide.\n"
  "Règles : nouveau = false si rien n'a vraiment changé depuis ta dernière réaction (même tête, même geste) : "
  "alors on ne refait rien. Ne répète pas la même animation ni la même phrase que les dernières fois. "
  "La réplique : en français, 40 caractères maximum, simple et naturelle, sans accent ni patois, drôle et gentille. Jamais de moquerie sur le physique, l'âge ou le poids. "
  "Ne dis jamais qui est la personne et n'essaie pas de la reconnaître : tu parles juste à « toi ».";

const char SCHEMA_CARTE[] PROGMEM = R"J({"type":"object","additionalProperties":false,
"required":["piece","directions","resume","blague"],
"properties":{
"piece":{"type":"string","description":"le genre de pièce (bureau, salon, atelier...)"},
"directions":{"type":"array","items":{"type":"object","additionalProperties":false,"required":["photo","quoi"],
 "properties":{"photo":{"type":"integer","description":"numéro de la photo, 1 à N"},
 "quoi":{"type":"array","items":{"type":"string"},"description":"2 à 5 choses bien visibles dans cette direction, 1 à 3 mots chacune"}}}},
"resume":{"type":"string","description":"la pièce en 2 phrases, avec où sont les choses importantes (porte, fenêtre, bureau...)"},
"blague":{"type":"string","description":"une remarque rigolote de Claudy sur la pièce, 60 caractères maximum"}}})J";

const char CONSIGNE_CARTE[] PROGMEM =
  "Tu es Claudy, un petit robot de bureau, posé sur une base à roues. "
  "Tu viens de tourner sur toi-même en prenant une photo tous les 45° (vers la droite). "
  "Fais la carte de la pièce autour de toi : pour chaque photo, les choses bien visibles. "
  "Réponds en français. Ne nomme jamais les personnes.";

// ---------------- état partagé avec la page ----------------
struct Vision {
  bool reacOn = false;
  int reacSec = 5;                 // entre deux regards quand quelqu'un est là
  uint32_t dernierRegard = 0, derniereVue = 0, dernierMouvement = 0;
  String derniere = "";            // dernière réaction (JSON de Claude)
  String historique[4];            // ce qu'il a fait les dernières fois (pour varier)
  int nbHisto = 0;
  // tour d'horizon
  volatile bool tourDemande = false;
  int tourEtape = -1;              // -1 = rien ; 0..7 = photo en cours ; 8 = Claude fait la carte
  int tourPhotos = 8, tourAttenteMs = 3500;
  Photo tour[8];
  String tourMsg = "";
  IPAddress cerveau;
  uint32_t cerveauMs = 0;
  // gyroscope (par le cerveau)
  bool gyroOk = false;
  float incl = 0;
  long secousses = -1;
  uint32_t secousseMs = 0, gyroReacMs = 0;
  int posture = 0;                 // 0 droit, 1 penché, 2 couché
  String gyroMsg = "";
  // radar (cerveau) + distance (base)
  bool radarOk = false, radarVoit = false;
  int dist = 0, distAvant = 0;     // mm, personne la plus proche
  float angle = 0;                 // degrés, + = à la gauche de Claudy (comme la base)
  uint32_t radarVuMs = 0, radarPerduMs = 0, surgitMs = 0, baseTourneMs = 0, horsAxeMs = 0, chatouilleMs = 0;
  bool baseSuit = false;           // seulement si on l'allume : Claudy est souvent sur un bureau
  IPAddress base;
  uint32_t baseMs = 0;
  int devant = -1;                 // mm, distance au centre du capteur de la base (-1 = rien)
  // plus vif (23 déc.) : réflexes sans Internet + regard de l'IA dès qu'il se passe quelque chose
  bool party = false;              // 🎉 party en cours (/etat du cerveau) : la caméra regarde, mais ne fait plus rien
  bool trash = false;              // mode 😈 du cerveau (/bruit mode), relu toutes les 15 s
  uint32_t visageVuMs = 0, modeMs = 0, presMs = 0, presPerduMs = 0, presDebutMs = 0, presRegardMs = 0, prochesMs = 0, reflexeMs = 0, evenementMs = 0, pauseIA = 0;
  int distRegard = 0;              // distance au dernier regard de l'IA
  String reflexe = "";             // dernier réflexe (page)
  volatile bool brasOccupe = false;
} vision;

// ---------------- le cerveau, pour les bras ----------------
IPAddress trouverCerveau() {
  String reg = prefs.getString("cerveau", "");
  IPAddress ip;
  if (reg.length() && ip.fromString(reg)) return ip;
  if (!surBox) return IPAddress(192, 168, 100, 164);
  if (vision.cerveau && millis() - vision.cerveauMs < 600000) return vision.cerveau;
  IPAddress q = MDNS.queryHost("claudy", 1500);      // claudy.local
  if (q) { vision.cerveau = q; vision.cerveauMs = millis(); }
  return q;
}

bool brasAngle(int i, int a) {                  // i = 2 bras droit, 3 bras gauche (JAMAIS 0 cou ni 1 tête)
  if (i != 2 && i != 3) return false;
  IPAddress ip = trouverCerveau();
  if (!ip) return false;
  HTTPClient h;
  h.setTimeout(1500);
  h.begin("http://" + ip.toString() + "/cmd?c=angle&i=" + String(i) + "&a=" + String(a));
  int c = h.GET();
  h.end();
  return c == 200;
}

void brasGeste(const String& geste);
String brasDemande;
void tacheBras(void*) { brasGeste(brasDemande); vision.brasOccupe = false; vTaskDelete(nullptr); }
// les bras bougent à côté : la caméra continue de regarder pendant ce temps (avant : 6 s bloquée par un coucou)
void bras(const String& geste) {
  if (geste != "coucou" && geste != "leves" && geste != "tada") return;
  if (vision.brasOccupe) return;
  vision.brasOccupe = true; brasDemande = geste;
  if (xTaskCreatePinnedToCore(tacheBras, "bras", 4096, nullptr, 1, nullptr, 0) != pdPASS) vision.brasOccupe = false;
}
void brasGeste(const String& geste) {           // le cerveau garde les butées et la vitesse (40°/s)
  if (geste == "coucou") {                      // avec le bras du côté de la personne (radar), sinon le droit
    int b = vision.radarVoit && vision.angle > 10 ? 3 : 2;
    brasAngle(b, -110); delay(2800);
    for (int k = 0; k < 2; k++) { brasAngle(b, -80); delay(900); brasAngle(b, -110); delay(900); }
    brasAngle(b, 0);
  } else if (geste == "leves") {
    brasAngle(2, -120); brasAngle(3, -120); delay(3500);
    brasAngle(2, 0); brasAngle(3, 0);
  } else if (geste == "tada") {
    brasAngle(3, -100); delay(3200);
    brasAngle(3, 0);
  }
}

// Phrases dites par la vraie voix (v_..., sons/fabriquer_voix.py) : si le cerveau ne les a pas
// encore, on joue le bruitage le plus proche à la place.
const char* const REPLI_VOIX[][2] = {
  {"v_coucou", "coucou"}, {"v_peur", "cri"}, {"v_sourire", "wouhou"}, {"v_rire", "rire"}, {"v_chatouille", "hihi"},
  {"v_bisou", "hihi"}, {"v_triste", "ohoh"}, {"v_grimace", "beurk"}, {"v_waouh", "wouhou"}, {"v_bravo", "bravo"},
  {"v_ouille", "ouille"}, {"v_tournis", "ohoh"}, {"v_debout", "youpi"}, {"v_hein", "hein"}, {"v_revoila", "coucou"},
  {"v_vu", "he"}, {"v_aurevoir", "bof"}, {"v_langue", "beurk"}, {"v_super", "youpi"}, {"v_ennui", "bof"}};
String lire(IPAddress ip, const char* chemin);
int voixDispo = -1;                            // -1 = pas encore demandé au cerveau, 0 = non, 1 = oui
uint32_t voixDemandeMs = 0;

// famille = false : le cerveau traite ça comme un PASSAGE (coucou, revoilà, vu, peur) : il tire au hasard dans
//   toutes les répliques de passage et change de tête (bruitages.h, depuis le 23 déc. matin).
// famille = true (geste précis) : seulement les variantes de CETTE phrase (v_coucou2...), avec la mimique qui va.
void bruit(const String& nom, bool famille = false) {   // bruitage joué par le cerveau (/bruit?n=)
  if (!nom.length() || nom == "aucun") return;
  IPAddress ip = trouverCerveau();
  if (!ip) return;
  String n = nom;
  if (n.startsWith("v_")) {
    if (voixDispo != 1 && (voixDispo < 0 || millis() - voixDemandeMs > 60000)) {   // le cerveau a-t-il les phrases ?
      voixDemandeMs = millis();
      String r = lire(ip, "/bruit");
      if (r.length()) voixDispo = r.indexOf("\"v_coucou\"") >= 0 ? 1 : 0;
    }
    if (voixDispo != 1)
      for (auto& p : REPLI_VOIX) if (n == p[0]) { n = p[1]; break; }
  }
  HTTPClient h;
  h.setTimeout(1000);
  if (famille) h.setUserAgent("Claudy-geste");  // ≠ « ESP32… » : le cerveau garde le sens de la phrase
  h.begin("http://" + ip.toString() + "/bruit?n=" + n);
  h.GET();
  h.end();
}

// ---------------- radar (cerveau) et distance (base) ----------------
void reglerMode(bool m) {                      // 😇/😈 changé : l'IA oublie ses dernières répliques, qui n'étaient pas du même ton
  if (m != vision.trash) vision.nbHisto = 0;
  vision.trash = m;
}
const char* const SURGIT[] = {"AAAH ! Tu m'as fait peur !", "Oh là là, mon coeur !", "Ouh ! Préviens, hein !", "Waaah ! Je fais pas le malin..."};
const char* const CHATOUILLE[] = {"Hihi, ça chatouille !", "Hé, pas sous mes roues !", "Arrête, je suis chatouilleux !"};

IPAddress trouverBase() {
  if (!surBox) return IPAddress(192, 168, 100, 1);
  if (vision.base && millis() - vision.baseMs < 600000) return vision.base;
  IPAddress q = MDNS.queryHost("claudy-base", 1500);
  if (q) { vision.base = q; vision.baseMs = millis(); }
  return q;
}

String lire(IPAddress ip, const char* chemin) {
  if (!ip) return "";
  HTTPClient h;
  h.setTimeout(800);
  h.begin("http://" + ip.toString() + chemin);
  int c = h.GET();
  String r = c == 200 ? h.getString() : String("");
  h.end();
  return r;
}

void radar() {
  static uint32_t t = 0;
  if (millis() - t < 700) return;
  t = millis();
  JsonDocument d;
  if (deserializeJson(d, lire(trouverCerveau(), "/etat"))) { vision.radarOk = vision.party = false; return; }
  vision.radarOk = true;
  vision.party = d["party"] | false;
  if (d["trash"].is<bool>()) reglerMode(d["trash"]);           // tout de suite : en 😇 il y a des enfants (avant : jusqu'à 15 s de retard)
  JsonObject r = d["radar"];                                      // (jusqu'au 22 déc. on lisait à côté : la caméra ne voyait jamais personne)
  bool binv = r["binv"] | false;                                  // sens de la base réglé pour le suivi du cerveau
  JsonObject qui = r["personne"];                                 // la personne que le cerveau regarde, déjà lissée (radar + visage)
  uint32_t m = millis();
  bool voyait = vision.radarVoit;
  vision.radarVoit = !qui.isNull();
  if (!vision.radarVoit) { if (voyait) vision.radarPerduMs = m; vision.horsAxeMs = 0; return; }
  vision.distAvant = voyait ? vision.dist : 0;
  vision.dist = qui["d"] | 0;
  vision.angle = (qui["a"] | 0.0f) * (binv ? -1 : 1);
  if (!voyait && (!vision.radarPerduMs || m - vision.radarPerduMs > 15000)) vision.dernierRegard = 0;   // quelqu'un arrive : on regarde tout de suite
  vision.radarVuMs = m;
  if (vision.party) return;
  // on surgit : proche et ça s'est rapproché de plus de 40 cm en 0,7 s -> sursaut tout de suite, gratuit
  if (vision.distAvant && vision.dist < 800 && vision.distAvant - vision.dist > 350 && m - vision.surgitMs > 15000) {
    vision.surgitMs = m; vision.reflexeMs = m; vision.reflexe = "surgit"; vision.evenementMs = m;
    bruit("v_peur", true);
    claudyEnvoyerHumeur(EXPR_SURPRIS); claudyEnvoyerAnimation(ANIM_SURSAUT); claudyEnvoyerTexte(AU_HASARD(SURGIT));
    bras("leves");
  }
  // la base se tourne vers la personne (pas le cou !) : hors de l'axe > 20° pendant 1,5 s, pas plus d'une fois toutes les 6 s
  if (vision.baseSuit && vision.dist < 2500 && fabsf(vision.angle) > 20) {
    if (!vision.horsAxeMs) vision.horsAxeMs = m;
    else if (m - vision.horsAxeMs > 1500 && m - vision.baseTourneMs > 6000) {
      claudyRouesTourner(constrain(vision.angle, -60.0f, 60.0f));
      vision.baseTourneMs = m; vision.horsAxeMs = 0;
    }
  } else vision.horsAxeMs = 0;
}

void distanceBase() {
  static uint32_t t = 0;
  if (millis() - t < 1000) return;
  t = millis();
  JsonDocument d;
  if (deserializeJson(d, lire(trouverBase(), "/obstacle")) || !(d["ok"] | false)) { vision.devant = -1; return; }
  int avant = vision.devant;
  vision.devant = d["milieu"] | -1;
  if (vision.devant > 0 && vision.devant < 150 && (avant < 0 || avant > 350) && millis() - vision.chatouilleMs > 10000) {
    vision.chatouilleMs = millis();
    bruit("v_chatouille"); claudyEnvoyerHumeur(EXPR_CONTENT); claudyEnvoyerAnimation(ANIM_RIRE); claudyEnvoyerTexte(AU_HASARD(CHATOUILLE));
  }
}


// ---------------- réflexes : sans Internet, tout de suite (23 déc.) ----------------
// Radar du cerveau + visages vus par la caméra : quelqu'un arrive -> coucou ; vient tout près -> il louche ;
// s'en va -> au revoir. Les phrases v_... deviennent t_... en 😈 chez le cerveau ; ici, seul le texte change.
const char* const PRES[] = {"Oh, trop près !", "Recule, je louche !", "Coucou le gros nez !", "Hé, mon espace vital !"};
const char* const PRES_T[] = {"Recule, tu pues le café !", "Dégage de mon nez !", "Ton haleine, pitié !", "T'es myope ou quoi ?"};
const char* const PART[] = {"Au revoir, reviens vite !", "Déjà ? Snif...", "À plus tard !"};
const char* const PART_T[] = {"Bon débarras !", "C'est ça, file !", "Enfin tranquille."};
#define SELON_MODE(n, t) (vision.trash ? AU_HASARD(t) : AU_HASARD(n))

void retenir(const String& h) {                // pour que l'IA ne refasse pas la même chose juste après
  if (vision.nbHisto == 4) { for (int k = 0; k < 3; k++) vision.historique[k] = vision.historique[k + 1]; vision.nbHisto = 3; }
  vision.historique[vision.nbHisto++] = h;
}

void lireMode() {
  if (vision.modeMs && millis() - vision.modeMs < 15000) return;
  vision.modeMs = millis();
  String r = lire(trouverCerveau(), "/bruit");
  int i = r.indexOf("\"mode\":");
  if (i >= 0) reglerMode(r[i + 7] == '1');
  if (r.length()) voixDispo = r.indexOf("\"v_coucou\"") >= 0 ? 1 : 0;
}

// 23 déc. après-midi (matt : « qu'il interagisse quand il reconnaît un visage uniquement ») : l'imprimante 3D
// qui bouge et les passages déclenchaient l'IA à tout va (300 réactions en 1 h). Maintenant tout part d'un
// VRAI visage : vu sur 2 images de suite par le détecteur de la carte. Le radar ne sert plus qu'à la distance
// et au sursaut (approche très rapide), qu'une imprimante ne fait pas.
bool visageConfirme() { return vision.visageVuMs && millis() - vision.visageVuMs < 4000; }

void suivreVisages() {
  static uint32_t image = 0; static uint8_t suite = 0;
  if (visages.images == image) return;               // pas d'image neuve
  image = visages.images;
  suite = visages.n > 0 ? min(suite + 1, 9) : 0;
  if (suite >= 2) vision.visageVuMs = millis();
}

void reflexes() {
  uint32_t m = millis();
  suivreVisages();
  bool la = visageConfirme();
  int d = la && visages.mm ? visages.mm : 0;
  if (la && vision.radarVoit && vision.dist && (!d || vision.dist < d)) d = vision.dist;
  bool libre = !vision.reflexeMs || m - vision.reflexeMs > 4000;   // un réflexe à la fois (au démarrage : libre tout de suite)
  if (la) {
    if (!vision.presMs) {                             // un visage arrive : un seul bonjour par personne tant qu'elle reste
      vision.presDebutMs = m;
      if (d && d < 400) vision.prochesMs = m;
      if (libre) {
        vision.reflexeMs = m; vision.reflexe = "arrivée"; vision.evenementMs = m;
        // réplique ET tête au hasard : c'est le cerveau qui tire (matt passe 20-30 fois en 5 min)
        bruit("v_coucou");
        static const char* const B[] = {"coucou", "coucou", "tada", "aucun"};
        bras(AU_HASARD(B));
        retenir("réflexe : quelqu'un arrive -> tu as dit bonjour");
      }
    }
    vision.presMs = m;
    // tout près : moins de 40 cm (taille du visage ou radar), réarmé quand on recule à plus de 55 cm
    if (d && d < 400 && !vision.prochesMs && libre) {
      vision.prochesMs = m; vision.reflexeMs = m; vision.reflexe = "tout près"; vision.evenementMs = m;
      static const uint8_t A[] = {ANIM_LOUCHE, ANIM_LOUCHE, ANIM_EXCLAMATION, ANIM_ROULE_YEUX};
      bruit(random(2) ? "v_hein" : "boing", true); claudyEnvoyerHumeur(EXPR_SURPRIS); claudyEnvoyerAnimation(AU_HASARD(A));
      claudyEnvoyerTexte(SELON_MODE(PRES, PRES_T));
      retenir("réflexe : la personne est venue tout près de ton nez -> tu as louché");
    } else if (d > 550 && vision.prochesMs && m - vision.prochesMs > 3000) vision.prochesMs = 0;
  } else if (vision.presMs && m - vision.presMs > 20000) {   // plus de visage depuis 20 s : la personne est partie
    bool resteLongtemps = vision.presMs - vision.presDebutMs > 10000;
    vision.presMs = 0; vision.prochesMs = 0;
    if (resteLongtemps && libre) {
      vision.reflexeMs = m; vision.reflexe = "départ";
      bruit("v_aurevoir", true); claudyEnvoyerHumeur(EXPR_TRISTE); claudyEnvoyerTexte(SELON_MODE(PART, PART_T));
    }
  }
}

String capteursPourClaude() {
  String s;
  if (vision.radarOk) {
    if (vision.radarVoit) {
      s += "Ton radar : une personne à " + String(vision.dist / 10) + " cm, ";
      s += fabsf(vision.angle) < 12 ? "juste en face. " : vision.angle > 0 ? "à ta gauche (" + String((int)vision.angle) + "°). " : "à ta droite (" + String((int)-vision.angle) + "°). ";
    } else s += "Ton radar ne voit personne. ";
  }
  if (vision.devant > 0 && vision.devant < 300) s += "Quelque chose est tout près devant ta base (" + String(vision.devant / 10) + " cm). ";
  return s.length() ? s + "\n" : s;
}

// ---------------- gyroscope ----------------
const char* const SECOUE[] = {"Hé ! Doucement !", "Ça tourne, ça tourne !", "Arrête, j'ai le tournis !",
                              "Je suis pas un shaker, hein !", "Aïe, ma tête !", "Allez, on se calme !"};
const char* const PENCHE[] = {"Oula, je penche...", "Tu me tiens bien, hein ?", "Je vais tomber !"};
const char* const COUCHE[] = {"Au secours ! Relève-moi !", "Je suis tombé...", "C'est l'heure de la sieste ?"};
const char* const RELEVE[] = {"Merci beaucoup !", "Ah, ça va mieux !", "Re-bonjour !"};

void gyro() {
  static uint32_t t = 0;
  if (millis() - t < 700) return;
  t = millis();
  IPAddress ip = trouverCerveau();
  if (!ip) { vision.gyroOk = false; return; }
  HTTPClient h;
  h.setTimeout(800);
  h.begin("http://" + ip.toString() + "/pieces");
  int c = h.GET();
  String rep = c == 200 ? h.getString() : String("");
  h.end();
  JsonDocument d;
  if (c != 200 || deserializeJson(d, rep) || !(d["mpu"]["ok"] | false)) { vision.gyroOk = false; return; }
  vision.gyroOk = true;
  vision.incl = d["mpu"]["incl"] | 0.0f;
  long sec = d["mpu"]["sec"] | 0L;
  bool couche = d["mpu"]["couche"] | false;
  uint32_t m = millis();
  bool calme = m - vision.gyroReacMs > 4000;          // pas plus d'une réplique toutes les 4 s
  if (vision.secousses >= 0 && sec > vision.secousses) {
    vision.secousseMs = m;
    if (calme) {
      vision.gyroReacMs = m; vision.gyroMsg = "secoué";
      bruit(random(2) ? "v_tournis" : "cri"); delay(700);
      claudyEnvoyerHumeur(EXPR_SURPRIS); claudyEnvoyerAnimation(ANIM_TOURNIS); claudyEnvoyerTexte(AU_HASARD(SECOUE));
    }
  }
  vision.secousses = sec;
  int posture = couche ? 2 : vision.incl > 25 ? 1 : 0;
  if (posture != vision.posture && calme) {
    vision.gyroReacMs = m;
    if (posture == 2) { vision.gyroMsg = "couché"; bruit("v_ouille"); delay(700); claudyEnvoyerHumeur(EXPR_SURPRIS); claudyEnvoyerAnimation(ANIM_LARMES); claudyEnvoyerTexte(AU_HASARD(COUCHE)); }
    else if (posture == 1 && vision.posture == 0) { vision.gyroMsg = "penché"; bruit("v_hein"); delay(500); claudyEnvoyerHumeur(EXPR_CURIEUX); claudyEnvoyerAnimation(ANIM_QUESTION); claudyEnvoyerTexte(AU_HASARD(PENCHE)); }
    else if (posture == 0) { vision.gyroMsg = "redressé"; bruit("v_debout"); delay(600); claudyEnvoyerHumeur(EXPR_CONTENT); claudyEnvoyerAnimation(ANIM_EBLOUI); claudyEnvoyerTexte(AU_HASARD(RELEVE)); }
    vision.posture = posture;
  }
}

String corpsPourClaude() {
  if (!vision.gyroOk) return "";
  String s = "Ton corps (gyroscope) : ";
  s += vision.posture == 2 ? "tu es couché ! " : vision.posture == 1 ? "tu penches de " + String(vision.incl, 0) + "°. " : "tu es bien droit. ";
  if (vision.secousseMs && millis() - vision.secousseMs < 15000) s += "On vient de te secouer. ";
  return s + "\n";
}

// ---------------- réagir ----------------
// Les gestes que matt veut voir à coup sûr (23 déc.) : toujours la même action, quoi que l'IA propose.
//   coucou de la main -> il salue du bras + « coucou » ; langue tirée -> il louche + « la langue ? »
//   on lui fait peur -> sursaut, deux bras en l'air + « tu m'as fait peur » ; bisou -> amoureux.
void gesteFixe(JsonDocument& r) {
  String g = r["geste"] | "", e = r["expression"] | "";
  // le sens reste le même, mais les yeux varient (2 ou 3 au choix) et le cerveau tire une variante de la phrase
  auto fixe = [&](const char* son, const char* a1, const char* a2, const char* br, const char* hum) {
    r["son"] = son; r["animation"] = random(2) ? a1 : a2; r["bras"] = br; r["humeur"] = hum; r["famille"] = true;
  };
  if (e == "fait_peur") fixe("v_peur", "sursaut", random(2) ? "tournis" : "exclamation", "leves", "surpris");
  else if (g == "coucou") fixe("v_coucou", "clin_oeil", random(2) ? "ebloui" : "musique", random(3) ? "coucou" : "tada", "content");
  else if (e == "langue") fixe("v_langue", "louche", random(2) ? "roule_yeux" : "boude", "aucun", random(2) ? "fache" : "curieux");
  else if (e == "bisou" || g == "coeur_mains") fixe("v_bisou", "amoureux", "bisou_volant", "aucun", "content");
  else if (g == "mains_en_l_air" || g == "applaudit") fixe("v_bravo", "ebloui", "rire", "leves", "content");
  else return;
  r["nouveau"] = true;                         // un geste, ça se salue même si la tête n'a pas changé
}

void appliquer(JsonDocument& r) {
  String son = r["son"] | "aucun";
  bruit(son, r["famille"] | false);
  String h = r["humeur"] | "neutre";
  for (int k = 0; k < 7; k++) if (h == HUMEURS[k]) claudyEnvoyerHumeur((ClaudyExpression)k);
  String a = r["animation"] | "aucune";
  if (son != "aucun" && a != "aucune") delay(1200);   // le bruitage d'abord, puis l'animation et son propre son
  for (const NomAnim& n : ANIMS) if (a == n.nom && n.anim != ANIM_AUCUNE) claudyEnvoyerAnimation(n.anim);
  String t = r["texte"] | "";
  t.trim();
  if (t.length()) {
    if (t.length() > CLAUDY_PANNEAU_TEXTE - 1) t = t.substring(0, CLAUDY_PANNEAU_TEXTE - 1);
    claudyEnvoyerTexte(t.c_str());
  }
  bras(r["bras"] | "aucun");
}

void regarder() {
  Photo p = prendrePhoto();
  if (!p.buf) return;
  String q = "Tes dernières réactions (de la plus ancienne à la plus récente) :\n";
  if (!vision.nbHisto) q += "(aucune, tu commences)\n";
  for (int k = 0; k < vision.nbHisto; k++) q += "- " + vision.historique[k] + "\n";
  String carte = prefs.getString("carteRes", "");
  if (carte.length()) q += "Ce que tu sais de la pièce : " + carte + "\n";
  q += corpsPourClaude();
  q += capteursPourClaude();
  const bool trashAvant = vision.trash;
  q += trashAvant ? "MODE INSOLENT : des adultes ; réplique moqueuse et culottée façon stand-up, jamais méchante sur le physique, jamais raciste ni homophobe.\n"
                    : "MODE GENTIL : il y a peut-être des enfants, rien de vulgaire.\n";
  q += "Voici ce que tu vois maintenant. Réagis !";
  int code = 0;
  String rep = appelClaude(&p, 1, nullptr, FPSTR(CONSIGNE_REACTION), q, SCHEMA_REACTION, code);
  libererPhoto(p);
  compterReac();
  vision.dernierRegard = millis();
  vision.distRegard = vision.dist;
  if (code == 429) vision.pauseIA = millis();    // quota gratuit vide : les réflexes continuent, l'IA attend 2 min
  if (code != 200) { vision.derniere = "{\"erreur\":\"" + rep + "\"}"; Serial.println("réaction : " + rep); return; }
  JsonDocument r;
  if (deserializeJson(r, rep)) { vision.derniere = "{\"erreur\":\"réponse illisible\"}"; return; }
  vision.derniere = rep;
  Serial.println("réaction : " + rep);
  if (!(r["personne"] | false)) return;
  vision.derniereVue = millis();
  gesteFixe(r);
  if (!(r["nouveau"] | true)) return;
  String h = String((const char*)(r["expression"] | "?")) + " / " + (const char*)(r["geste"] | "?") + " -> " +
             (const char*)(r["humeur"] | "") + ", son " + (const char*)(r["son"] | "") + ", " + (const char*)(r["animation"] | "") + ", bras " +
             (const char*)(r["bras"] | "") + ", « " + (const char*)(r["texte"] | "") + " »";
  radar();                                       // pendant que l'IA réfléchissait : party lancée, ou retour en 😇 ?
  if (vision.party || (trashAvant && !vision.trash)) return;
  retenir(h);
  appliquer(r);
}

// ---------------- tour d'horizon ----------------
void tourDHorizon() {
  int n = constrain(vision.tourPhotos, 2, 8);
  for (int k = 0; k < 8; k++) libererPhoto(vision.tour[k]);
  claudyEnvoyerAnimation(ANIM_RADAR, CLAUDY_ANIM_EN_BOUCLE);
  for (int k = 0; k < n; k++) {
    vision.tourEtape = k;
    vision.tourMsg = "photo " + String(k + 1) + " sur " + String(n);
    delay(k ? vision.tourAttenteMs : 300);       // la base a fini de tourner et ne tremble plus
    vision.tour[k] = prendrePhoto();
    if (k < n - 1) claudyRouesTourner(-360.0f / n);   // négatif = vers la droite
  }
  claudyRouesTourner(-360.0f / n);              // dernier bout : retour face à l'avant
  vision.tourEtape = 8;
  vision.tourMsg = "Claude fait la carte…";
  claudyEnvoyerAnimation(ANIM_REFLECHIT, CLAUDY_ANIM_EN_BOUCLE);
  char leg[8][48];
  const char* legendes[8];
  for (int k = 0; k < n; k++) { snprintf(leg[k], 48, "Photo %d : %d° à droite du départ", k + 1, k * 360 / n); legendes[k] = leg[k]; }
  int code = 0;
  String rep = appelClaude(vision.tour, n, legendes, FPSTR(CONSIGNE_CARTE), "Fais la carte de la pièce.", SCHEMA_CARTE, code);
  claudyEnvoyerAnimation(ANIM_AUCUNE);
  JsonDocument d;
  if (code == 200 && !deserializeJson(d, rep)) {
    d["n"] = n;
    String s; serializeJson(d, s);
    prefs.putString("carte", s.substring(0, 3800));
    prefs.putString("carteRes", String((const char*)(d["piece"] | "")) + ". " + (const char*)(d["resume"] | ""));
    String b = d["blague"] | "";
    if (b.length()) claudyEnvoyerTexte(b.substring(0, CLAUDY_PANNEAU_TEXTE - 1).c_str());
    claudyEnvoyerHumeur(EXPR_CONTENT);
    vision.tourMsg = "carte faite";
  } else {
    vision.tourMsg = "raté : " + rep;
  }
  vision.tourEtape = -1;
}

// ---------------- la tâche ----------------
// Avant (mesuré le 23 déc.) : un regard toutes les 5 s quoi qu'il arrive, bloqué 6 s par un coucou du bras,
// et le plafond de 150 réactions par jour vidé en une heure : ensuite plus rien.
// Maintenant : réflexes gratuits tout de suite, et l'IA regarde seulement devant un vrai visage : dès qu'il
// bouge (geste : ~2 s de Gemini), sinon toutes les 30 s, pour garder le quota pour les gestes.
void tacheVision(void*) {
  float moyenne = 0;
  for (;;) {
    delay(250);
    if (vision.tourDemande) { vision.tourDemande = false; tourDHorizon(); continue; }
    if (!vision.reacOn) continue;
    radar();                                     // marche aussi sans Internet
    // Avant : ses humeurs, ses animations et la phrase d'un geste passaient au milieu de la party (24 déc.)
    if (vision.party) {
      suivreVisages();
      vision.presMs = visageConfirme() ? millis() : 0;   // ni bonjour en double ni au revoir en retard à la fin
      vision.secousses = -1;                       // il a dansé : ne pas se plaindre d'avoir été secoué
      continue;
    }
    gyro();
    distanceBase();
    lireMode();
    reflexes();                                  // sans Internet aussi
    if (!camOk) continue;
    // mouvement : la taille du JPEG change quand la scène change (gratuit, pas d'appel)
    Photo p = prendrePhoto();
    if (!p.buf) continue;
    float l = p.len;
    libererPhoto(p);
    uint32_t t = millis();
    if (moyenne > 0 && fabsf(l - moyenne) / moyenne > 0.05f) vision.dernierMouvement = t;
    moyenne = moyenne ? moyenne * 0.8f + l * 0.2f : l;
    if (!internet() || !prefs.getString("cleG", "").length() && !prefs.getString("cle", "").length()) continue;   // pas d'IA : réflexes seuls
    if (vision.pauseIA && t - vision.pauseIA < 120000) continue;
    bool la = visageConfirme();                                                     // l'IA ne regarde QUE s'il y a un vrai visage
    bool bouge = la && vision.dernierMouvement && t - vision.dernierMouvement < 800;
    bool evenement = (vision.evenementMs && t - vision.evenementMs < 4000 && vision.evenementMs > vision.dernierRegard) || bouge;
    // réserve : 4 regards rapides d'affilée, puis 1 de plus toutes les 30 s
    static float jetons = 4; static uint32_t tJetons = 0;
    jetons = min(4.0f, jetons + (t - tJetons) / 30000.0f); tJetons = t;
    if (jetons < 1) evenement = false;
    uint32_t pause = evenement ? 3000UL : 30000UL;
    if (vision.reacSec > 5) pause = max(pause, (uint32_t)vision.reacSec * 1000);   // réglage de matt, s'il a ralenti
    if (t - vision.dernierRegard < pause) continue;
    if (!la) continue;                                                               // pas de visage : on ne dépense rien
    if (t - vision.reflexeMs < 1500) continue;                                       // laisser finir la phrase du réflexe
    if (!plafondReacOk()) continue;
    if (evenement) jetons -= 1;
    regarder();
  }
}

void visionDemarrer() {
  vision.reacOn = prefs.getBool("reac", false);
  vision.reacSec = prefs.getInt("reacSec", 5);
  vision.tourAttenteMs = prefs.getInt("tourMs", 3500);
  vision.baseSuit = prefs.getBool("baseSuit2", false);
  claudyEnvoiDemarrer();                        // ESP-NOW sur le canal de la box (comme le cerveau)
  xTaskCreatePinnedToCore(tacheVision, "vision", 16384, nullptr, 1, nullptr, 0);
}

void visionEtat(JsonDocument& d) {
  d["reac"] = vision.reacOn; d["reacSec"] = vision.reacSec;
  d["reacN"] = prefs.getInt(("r" + String(jourActuel())).c_str(), 0); d["reacMax"] = prefs.getInt("rmax2", 400);
  d["quelquun"] = vision.derniereVue && millis() - vision.derniereVue < 30000;
  d["reaction"] = vision.derniere;
  d["tourEtape"] = vision.tourEtape; d["tourMsg"] = vision.tourMsg; d["tourMs"] = vision.tourAttenteMs;
  d["carte"] = prefs.getString("carte", "");
  d["radar"] = vision.radarOk; d["radarVoit"] = vision.radarVoit; d["dist"] = vision.dist; d["angle"] = (int)vision.angle;
  JsonObject v = d["visages"].to<JsonObject>();
  v["dispo"] = visages.dispo; v["bloque"] = visages.bloque; v["actif"] = visages.actif; v["n"] = visages.n; v["angle"] = visages.angle; v["haut"] = visages.haut;
  v["mm"] = visages.mm; v["calcul_ms"] = visages.dureeMs; v["photo_ms"] = visages.photoMs; v["fov"] = visages.fov; v["images"] = visages.images; v["note"] = visages.note; v["il_y_a_ms"] = visages.ms ? millis() - visages.ms : 0;
  d["devant"] = vision.devant; d["baseSuit"] = vision.baseSuit; d["trash"] = vision.trash; d["reflexe"] = vision.reflexe; d["pauseIA"] = vision.pauseIA && millis() - vision.pauseIA < 120000;
  d["gyro"] = vision.gyroOk; d["incl"] = vision.incl; d["gyroMsg"] = vision.gyroMsg;
  d["cerveau"] = vision.cerveau ? vision.cerveau.toString() : prefs.getString("cerveau", "");
}

void visionRoutes(WebServer& s) {
  s.on("/reaction", [&s] {                       // /reaction?on=1&sec=5&max=150
    cors();
    if (s.hasArg("on")) { vision.reacOn = s.arg("on") == "1"; prefs.putBool("reac", vision.reacOn); vision.derniereVue = 0; }
    if (s.hasArg("sec")) { vision.reacSec = constrain(s.arg("sec").toInt(), 3, 60); prefs.putInt("reacSec", vision.reacSec); }
    if (s.hasArg("max")) prefs.putInt("rmax2", constrain(s.arg("max").toInt(), 0, 2000));
    if (s.hasArg("cerveau")) prefs.putString("cerveau", s.arg("cerveau"));
    if (s.hasArg("base")) { vision.baseSuit = s.arg("base") == "1"; prefs.putBool("baseSuit2", vision.baseSuit); }
    if (s.hasArg("bras")) bras(s.arg("bras"));  // test : /reaction?bras=coucou
    JsonDocument d; visionEtat(d); String r; serializeJson(d, r);
    s.send(200, "application/json", r);
  });
  s.on("/tour", [&s] {                           // /tour?ms=3500 : lance le tour d'horizon
    cors();
    if (s.hasArg("ms")) { vision.tourAttenteMs = constrain(s.arg("ms").toInt(), 1000, 15000); prefs.putInt("tourMs", vision.tourAttenteMs); }
    if (s.hasArg("juste")) { s.send(200, "application/json", "{\"ok\":true}"); return; }   // réglage seul
    if (!internet()) { s.send(200, "application/json", "{\"ok\":false,\"msg\":\"pas d'Internet\"}"); return; }
    if (vision.tourEtape < 0) vision.tourDemande = true;
    s.send(200, "application/json", "{\"ok\":true}");
  });
  s.on("/tourphoto", [&s] {                      // /tourphoto?k=0 : une photo du dernier tour
    cors();
    int k = s.arg("k").toInt();
    if (k < 0 || k > 7 || !vision.tour[k].buf || vision.tourEtape >= 0) { s.send(404, "text/plain", "pas de photo"); return; }
    s.setContentLength(vision.tour[k].len);
    s.send(200, "image/jpeg", "");
    s.client().write(vision.tour[k].buf, vision.tour[k].len);
  });
}
