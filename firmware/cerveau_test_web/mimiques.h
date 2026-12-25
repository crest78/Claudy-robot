// =====================================================================
//  Claudy : LE VISAGE SUIT LA VOIX (22 déc.)
//
//  Pendant une phrase (rangée en flash) ou quand le PC parle (/bruit/pcm) :
//   - la bouche bouge avec le volume de la voix (ClaudyParoleMsg, 25 fois par seconde) ;
//   - pour une phrase lancée depuis l'appli, les yeux prennent l'humeur de la phrase et jouent
//     une ou deux animations, puis Claudy reprend l'humeur qu'il avait avant.
//  La caméra choisit déjà elle-même l'humeur et l'animation de ses réactions : pour ses phrases,
//  le cerveau ne s'occupe que des lèvres.
//
//  Rien à changer dans les yeux ni dans la bouche. Une animation des yeux entraîne d'habitude aussi la
//  bouche, et son propre son : tant qu'il parle, bruit::boucle() laisse la parole à la phrase et rend
//  la bouche aux lèvres (rendreLaBouche).
// =====================================================================
#pragma once

namespace mimique {
struct Mimique { const char* nom; uint8_t expr, anim1, anim2; };
// v_xxx = phrases 😇, t_xxx = répliques 😈. anim2 part au milieu de la phrase. ANIM_AUCUNE = l'humeur suffit.
static const Mimique TABLE[] = {
  {"v_coucou",     EXPR_CONTENT, ANIM_CLIN_OEIL,   ANIM_AUCUNE},
  {"v_peur",       EXPR_SURPRIS, ANIM_SURSAUT,     ANIM_AUCUNE},
  {"v_sourire",    EXPR_CONTENT, ANIM_EBLOUI,      ANIM_AUCUNE},
  {"v_rire",       EXPR_CONTENT, ANIM_RIRE,        ANIM_AUCUNE},
  {"v_chatouille", EXPR_CONTENT, ANIM_RIRE,        ANIM_AUCUNE},
  {"v_bisou",      EXPR_CONTENT, ANIM_AMOUREUX,    ANIM_AUCUNE},
  {"v_triste",     EXPR_TRISTE,  ANIM_AUCUNE,      ANIM_AUCUNE},
  {"v_grimace",    EXPR_FACHE,   ANIM_ROULE_YEUX,  ANIM_AUCUNE},
  {"v_waouh",      EXPR_SURPRIS, ANIM_EBLOUI,      ANIM_AUCUNE},
  {"v_bravo",      EXPR_CONTENT, ANIM_FEU_ARTIFICE, ANIM_AUCUNE},
  {"v_ouille",     EXPR_TRISTE,  ANIM_LARMES,      ANIM_AUCUNE},
  {"v_tournis",    EXPR_SURPRIS, ANIM_TOURNIS,     ANIM_AUCUNE},
  {"v_debout",     EXPR_CONTENT, ANIM_CLIN_OEIL,   ANIM_AUCUNE},
  {"v_hein",       EXPR_CURIEUX, ANIM_QUESTION,    ANIM_AUCUNE},
  {"v_revoila",    EXPR_CONTENT, ANIM_EBLOUI,      ANIM_AUCUNE},
  {"v_vu",         EXPR_CURIEUX, ANIM_CLIN_OEIL,   ANIM_AUCUNE},
  {"v_aurevoir",   EXPR_CONTENT, ANIM_CLIN_OEIL,   ANIM_AUCUNE},
  {"v_langue",     EXPR_FACHE,   ANIM_ROULE_YEUX,  ANIM_AUCUNE},
  {"v_super",      EXPR_CONTENT, ANIM_EBLOUI,      ANIM_AUCUNE},
  {"v_ennui",      EXPR_ENDORMI, ANIM_ROULE_YEUX,  ANIM_AUCUNE},

  {"t_coucou",     EXPR_FACHE,   ANIM_ROULE_YEUX,  ANIM_AUCUNE},      // Putain, encore toi. J'étais bien, là.
  {"t_peur",       EXPR_SURPRIS, ANIM_SURSAUT,     ANIM_COLERE},      // Ah ! Préviens, merde !
  {"t_sourire",    EXPR_CURIEUX, ANIM_ROULE_YEUX,  ANIM_CLIN_OEIL},   // Range ça, on dirait une prise de terre.
  {"t_rire",       EXPR_CONTENT, ANIM_RIRE,        ANIM_ROULE_YEUX},  // Ha ha ! C'était nul.
  {"t_chatouille", EXPR_FACHE,   ANIM_SURSAUT,     ANIM_COLERE},      // Hé ! Bas les pattes
  {"t_bisou",      EXPR_SURPRIS, ANIM_QUESTION,    ANIM_CLIN_OEIL},   // Un bisou ? ... Bon, vite fait.
  {"t_triste",     EXPR_TRISTE,  ANIM_AUCUNE,      ANIM_AUCUNE},      // reste douce
  {"t_grimace",    EXPR_CURIEUX, ANIM_QUESTION,    ANIM_CLIN_OEIL},   // J'avais pas vu la différence.
  {"t_waouh",      EXPR_SURPRIS, ANIM_EBLOUI,      ANIM_AUCUNE},      // Oh la vache !
  {"t_bravo",      EXPR_CONTENT, ANIM_CLIN_OEIL,   ANIM_ROULE_YEUX},  // Bravo, champion...
  {"t_ouille",     EXPR_FACHE,   ANIM_SURSAUT,     ANIM_COLERE},      // Aïe ! Mais t'es con
  {"t_tournis",    EXPR_SURPRIS, ANIM_TOURNIS,     ANIM_AUCUNE},      // Arrête, je vais gerber mes boulons.
  {"t_debout",     EXPR_FACHE,   ANIM_ROULE_YEUX,  ANIM_AUCUNE},      // Debout ! Et sans ton aide
  {"t_hein",       EXPR_CURIEUX, ANIM_QUESTION,    ANIM_ROULE_YEUX},  // Hein ? Articule
  {"t_revoila",    EXPR_FACHE,   ANIM_ROULE_YEUX,  ANIM_CLIN_OEIL},   // Tiens, le retour du boulet.
  {"t_vu",         EXPR_CURIEUX, ANIM_CLIN_OEIL,   ANIM_ROULE_YEUX},  // Je t'ai vu
  {"t_aurevoir",   EXPR_FACHE,   ANIM_ROULE_YEUX,  ANIM_CLIN_OEIL},   // C'est ça, casse-toi. Et ramène des bières.
  {"t_langue",     EXPR_SURPRIS, ANIM_QUESTION,    ANIM_ROULE_YEUX},  // T'as quel âge
  {"t_super",      EXPR_CONTENT, ANIM_EBLOUI,      ANIM_CLIN_OEIL},   // Putain, c'est bon, ça !
  {"t_ennui",      EXPR_ENDORMI, ANIM_ROULE_YEUX,  ANIM_AUCUNE},      // On se fait chier.

  {"t_cafe",       EXPR_CURIEUX, ANIM_QUESTION,    ANIM_CLIN_OEIL},   // Un café ? Ramène la machine entière
  {"t_lundi",      EXPR_FACHE,   ANIM_ROULE_YEUX,  ANIM_COLERE},      // Encore lundi ?
  {"t_reunion",    EXPR_FACHE,   ANIM_QUESTION,    ANIM_ROULE_YEUX},  // Une réunion ? Génial.
  {"t_chef",       EXPR_SURPRIS, ANIM_EXCLAMATION, ANIM_CLIN_OEIL},   // Chut, le chef arrive !
  {"t_retard",     EXPR_FACHE,   ANIM_EXCLAMATION, ANIM_ROULE_YEUX},  // T'as vu l'heure ?
  {"t_pause",      EXPR_CONTENT, ANIM_EBLOUI,      ANIM_CLIN_OEIL},   // C'est la pause !
  {"t_midi",       EXPR_TRISTE,  ANIM_LARMES,      ANIM_AUCUNE},      // J'ai la dalle.
  {"t_bug",        EXPR_CURIEUX, ANIM_GLITCH,      ANIM_ROULE_YEUX},  // Ça marche pas ?
  {"t_urgent",     EXPR_SURPRIS, ANIM_EXCLAMATION, ANIM_ROULE_YEUX},  // C'est urgent ? Alors assieds-toi
  {"t_bosse",      EXPR_FACHE,   ANIM_COLERE,      ANIM_AUCUNE},      // Bosse, feignasse !
  {"v_party",      EXPR_CONTENT, ANIM_FEU_ARTIFICE, ANIM_RIRE},       // C'est la fête ! (et v_party2)
  {"t_party",      EXPR_CONTENT, ANIM_FEU_ARTIFICE, ANIM_RIRE},       // 🎉 C'est la teuf, bande de barjots ! (et t_party2 à 6)
  {"t_collegue",   EXPR_CURIEUX, ANIM_QUESTION,    ANIM_ROULE_YEUX},  // C'est qui, lui ?
  {"t_weekend",    EXPR_CONTENT, ANIM_FEU_ARTIFICE, ANIM_AUCUNE},
  // extraits de film (repliques.h) : une de ces têtes au hasard, sur le Baratineur (party.h). Rien qui cache ses lunettes ou sa bouche.
  {"r_content",    EXPR_CONTENT, ANIM_CLIN_OEIL,   ANIM_AUCUNE},
  {"r_curieux",    EXPR_CURIEUX, ANIM_ROULE_YEUX,  ANIM_AUCUNE},
  {"r_surpris",    EXPR_SURPRIS, ANIM_AUCUNE,      ANIM_AUCUNE},
  {"r_fache",      EXPR_FACHE,   ANIM_ROULE_YEUX,  ANIM_AUCUNE},
};

const Mimique* chercher(const String& nom) {
  for (const Mimique& m : TABLE) if (nom == m.nom) return &m;
  if (nom.length() > 3 && isdigit((unsigned char)nom[nom.length() - 1])) return chercher(nom.substring(0, nom.length() - 1));   // variante : comme l'originale
  return nullptr;
}

bool parlait = false;                        // la bouche est en train de suivre la voix
uint32_t nbParoles = 0;                      // messages envoyés à la bouche depuis le démarrage (contrôle, /bruit)
uint32_t envoiMs = 0, finMs = 0, phraseMs = 0, phraseDuree = 0;
const Mimique* enCours = nullptr;            // phrase lancée par l'appli : humeur et animations à jouer
uint8_t etape = 0;                           // 1 : 1re animation partie, 2 : la 2e aussi
uint8_t exprAvant = EXPR_INCHANGEE, exprMise = EXPR_INCHANGEE;

// Une phrase vient d'être lancée (dureeMs) : le visage la joue. Appelé par bruit::jouer().
void lancer(const String& nom, uint32_t dureeMs) {
  enCours = espnowOk ? chercher(nom) : nullptr;
  if (!enCours) return;
  if (exprMise == EXPR_INCHANGEE) exprAvant = visageLum.vuMs ? visageLum.expr : (uint8_t)EXPR_NEUTRE;   // phrases enchaînées : on garde la vraie humeur d'avant
  exprMise = enCours->expr;
  phraseMs = millis(); phraseDuree = dureeMs; finMs = 0; etape = 1;
  claudyEnvoyerHumeur((ClaudyExpression)enCours->expr);
  if (enCours->anim1 != ANIM_AUCUNE) claudyEnvoyerAnimation(enCours->anim1);
}

// Il parle, ou la phrase est lancée et la tâche du son va la commencer
bool enPhrase() { return son::parle || (enCours && millis() - phraseMs < 300); }

// Les yeux gardent leur animation, la bouche arrête la sienne et revient aux lèvres.
void rendreLaBouche() {
  ClaudyAnimationMsg m = { CLAUDY_ANIM_MAGIC, CLAUDY_ANIM_VERSION, CIBLE_BOUCHE, ANIM_AUCUNE, 0 };
  esp_now_send(CLAUDY_DIFFUSION, (const uint8_t*)&m, sizeof m);
}

void boucle() {
  if (!espnowOk) return;
  uint32_t t = millis();
  if (son::parle) {
    if (t - envoiMs >= 40) {
      envoiMs = t; parlait = true; nbParoles++;
      uint8_t v = son::niveau;
      claudyEnvoyerParole(v, v < 20 ? VOY_M : VOY_AUTO);          // silence entre deux mots : lèvres fermées
    }
    if (enCours && etape == 1 && t - phraseMs > phraseDuree / 2) {
      etape = 2;
      if (enCours->anim2 != ANIM_AUCUNE) claudyEnvoyerAnimation(enCours->anim2);
    }
    return;
  }
  if (enPhrase()) return;
  if (!parlait && enCours) { enCours = nullptr; finMs = t; }       // coupée avant le premier mot
  if (parlait) { parlait = false; claudyEnvoyerParole(0, VOY_M, false); finMs = t; enCours = nullptr; }
  // un petit temps après la phrase, il reprend son humeur (sauf si quelqu'un l'a changée entre-temps)
  if (finMs && exprMise != EXPR_INCHANGEE && t - finMs > 900) {
    if (visageLum.expr == exprMise && exprAvant != exprMise && exprAvant < EXPR_NB) claudyEnvoyerHumeur((ClaudyExpression)exprAvant);
    exprMise = EXPR_INCHANGEE; finMs = 0;
  }
}
}  // namespace mimique
