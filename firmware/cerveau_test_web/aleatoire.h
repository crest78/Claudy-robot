// =====================================================================
//  Claudy : ALÉATOIRE (demande de matt, 24 déc.)
//
//  Deux boutons 🎲 de l'onglet Visage, indépendants, sans aucun bruit et sans moteurs :
//    animations : toutes, dans le désordre, sur le visage choisi ;
//    visages    : tous les styles, dans le désordre, sans animation ajoutée.
//  Rien ne revient avant que tout soit passé, puis on remélange, jusqu'à l'arrêt.
//  Suit 😇/😈 comme la party. À l'arrêt, le visage affiché reste : on s'arrête sur celui qui plaît.
//  La party, STOP et BOOT l'arrêtent. (« Grand spectacle » = tout en même temps, avec le son : party.h.)
//
//    /alea                 état : {"anims":true,"styles":false,"style":12,"anim":71,"faitA":3,"totalA":78,"faitS":0,"totalS":47}
//    /alea?anims=1|0       /alea?styles=1|0
// =====================================================================
#pragma once

namespace alea {
const uint32_t STYLE_MS = 6000, SOUFFLE_MS = 900;      // un visage toutes les 6 s ; un petit repos entre deux animations

struct Sac {                                 // on pioche tout avant de remélanger
  uint8_t v[ANIM_NB > NB_STYLES ? ANIM_NB : NB_STYLES]; int n = 0, i = 0, dernier = -1;
  bool on = false; uint32_t suite = 0;
  template <class F> uint8_t piocher(int debut, int fin, F permis) {
    if (i >= n) {
      n = i = 0;
      for (int k = debut; k < fin; k++) if (permis(k)) v[n++] = k;
      party::melanger(v, n);
      if (n > 1 && v[0] == dernier) std::swap(v[0], v[n - 1]);       // pas deux fois de suite la même
    }
    return dernier = v[i++];
  }
  void vider() { n = i = 0; }
};
Sac anims, styles;

bool animPermise(uint8_t a) { return a == ANIM_DODO || party::animPermise(a); }
void mettre(Sac& s, bool on) {
  if (on == s.on) return;
  if (on) { if (party::on) party::arreter(true); s.vider(); }
  s.on = on; s.suite = millis();
}
void arreterAnims() { if (anims.on) { mettre(anims, false); claudyEnvoyerAnimation(ANIM_AUCUNE); } }

void boucle() {
  uint32_t t = millis();
  if (!espnowOk || party::on || mimique::enPhrase()) return;         // il parle : on attend
  if (anims.on && (int32_t)(t - anims.suite) >= 0) {
    uint8_t a = anims.piocher(1, ANIM_NB, animPermise);
    claudyEnvoyerAnimation(a);
    anims.suite = t + lumieres::DUREES[a] + SOUFFLE_MS;
  }
  if (styles.on && party::styleARendre < 0 && !party::baratMs && (int32_t)(t - styles.suite) >= 0) {
    claudyEnvoyerStyle(styles.piocher(0, NB_STYLES, party::stylePermis));
    styles.suite = t + STYLE_MS;
  }
}

String json() {
  int style = bruit::syncVu ? bruit::syncRecu.style : -1;
  return String("{\"anims\":") + (anims.on ? "true" : "false") + ",\"styles\":" + (styles.on ? "true" : "false") +
         ",\"style\":" + String(style) + ",\"anim\":" + String(anims.on ? anims.dernier : 0) +
         ",\"faitA\":" + String(anims.i) + ",\"totalA\":" + String(anims.n) + ",\"faitS\":" + String(styles.i) + ",\"totalS\":" + String(styles.n) + "}";
}
void routes() {
  serveur.on("/alea", [] {
    if (serveur.hasArg("anims")) { if (arg("anims", 0) > 0) mettre(anims, true); else arreterAnims(); }
    if (serveur.hasArg("styles")) mettre(styles, arg("styles", 0) > 0);
    boucle();                                                          // ça part tout de suite, et la réponse est à jour
    serveur.sendHeader("Access-Control-Allow-Origin", "*"); serveur.send(200, "application/json", json());
  });
}
}  // namespace alea

// Appelés par le reste du programme, écrit plus haut
bool aleaMuet() { return alea::anims.on; }
bool aleaEnCours() { return alea::anims.on || alea::styles.on; }
void aleaArreter() { alea::arreterAnims(); alea::mettre(alea::styles, false); }
void aleaMode() { alea::anims.vider(); alea::styles.vider(); }
