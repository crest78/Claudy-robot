// =====================================================================
//  Exemple côté robot : télécommande ESP-NOW du panneau LED et des yeux de Claudy
//
//  Moniteur série (115200), une lettre :
//    n c t f s e q  -> neutre, content, triste, fâché, surpris, endormi, curieux
//    b cligner   r réplique Claudy/Pixel   d démo on   x démo off
//    g / h       regarder à gauche / à droite   l regard libre
//    a<numéro>   animation des yeux et de la bouche (ex. a4 = pompette, a0 = arrêter)
//    p           la bouche parle 3 s (faux volume, comme le fera le cerveau)
//  Sans rien taper, change d'humeur toute seule toutes les 8 s.
// =====================================================================
#include <Arduino.h>
#include "claudy_envoi.h"

const ClaudyExpression CYCLE[] = { EXPR_CONTENT, EXPR_NEUTRE, EXPR_CURIEUX, EXPR_SURPRIS,
                                   EXPR_NEUTRE, EXPR_TRISTE, EXPR_FACHE, EXPR_ENDORMI };
int etape = 0;
uint32_t prochain = 0;
bool automatique = true;
uint32_t parleJusqua = 0, prochainVolume = 0;

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println(claudyEnvoiDemarrer() ? "ESP-NOW pret" : "ESP-NOW : echec");
}

void loop() {
  while (Serial.available()) {
    char c = Serial.read();
    automatique = false;
    switch (c) {
      case 'n': claudyEnvoyerHumeur(EXPR_NEUTRE);  break;
      case 'c': claudyEnvoyerHumeur(EXPR_CONTENT); break;
      case 't': claudyEnvoyerHumeur(EXPR_TRISTE);  break;
      case 'f': claudyEnvoyerHumeur(EXPR_FACHE);   break;
      case 's': claudyEnvoyerHumeur(EXPR_SURPRIS); break;
      case 'e': claudyEnvoyerHumeur(EXPR_ENDORMI); break;
      case 'q': claudyEnvoyerHumeur(EXPR_CURIEUX); break;
      case 'b': claudyEnvoyerAction(ACTION_CLIGNER); break;
      case 'r': claudyEnvoyerAction(ACTION_REPLIQUE, CIBLE_PANNEAU); break;
      case 'd': claudyEnvoyerAction(ACTION_DEMO_ON); break;
      case 'x': claudyEnvoyerAction(ACTION_DEMO_OFF); break;
      case 'g': claudyEnvoyerRegard(-100, 0); break;
      case 'h': claudyEnvoyerRegard(100, 0); break;
      case 'l': claudyRegardLibre(); break;
      case 'a': claudyEnvoyerAnimation((uint8_t)Serial.parseInt()); break;
      case 'p': parleJusqua = millis() + 3000; break;
      default: continue;
    }
    Serial.printf("Envoye : %c\n", c);
  }
  // Parole : le volume du son 25 fois par seconde (ici, inventé)
  if (parleJusqua) {
    if (millis() > parleJusqua) { claudyEnvoyerParole(0, VOY_M, false); parleJusqua = 0; }
    else if (millis() > prochainVolume) {
      prochainVolume = millis() + 40;
      float v = 0.5f + 0.5f * sinf(millis() * 0.03f) * sinf(millis() * 0.0071f);
      claudyEnvoyerParole((uint8_t)(v * 255));
    }
  }
  if (automatique && millis() > prochain) {
    claudyEnvoyerHumeur(CYCLE[etape]);
    Serial.printf("Humeur automatique %d\n", CYCLE[etape]);
    etape = (etape + 1) % (int)(sizeof(CYCLE) / sizeof(CYCLE[0]));
    prochain = millis() + 8000;
  }
}
