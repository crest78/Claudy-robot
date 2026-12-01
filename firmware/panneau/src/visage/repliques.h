// =====================================================================
//  repliques.h — petits dialogues en texte défilant entre Claudy et Pixel
//
//  Le texte défile en haut de l'écran : en cyan quand c'est Claudy qui
//  parle, en orange quand c'est Pixel. Les accents sont convertis pour la
//  police intégrée (é, è, à, ç...). Ajoute tes répliques dans les tableaux.
//  Inclus par main.cpp (utilise image, rgb(), Expression).
// =====================================================================
#pragma once

struct Replique { const char* claudy; const char* pixel; };

// Une réplique de Claudy suivie de la réponse de Pixel (nullptr = Pixel se tait)
const Replique R_NEUTRE[]  = {
  { "Bonjour ! Moi c'est Claudy.", "Et moi Pixel. Miaou." },
  { "Il fait calme aujourd'hui...", "Parfait pour une sieste." },
  { "Tu as vu ma nouvelle tête ?", "192 pixels de large, la classe." },
};
const Replique R_CONTENT[] = {
  { "Youpi !", "Youpi aussi ! Ronron..." },
  { "Quelle belle journée !", "Une fois ! Une fois !" },
  { "Je suis content de te voir.", "Moi aussi, surtout s'il y a des croquettes." },
};
const Replique R_TRISTE[]  = {
  { "Il pleut dans mon cœur...", "Je te prête ma couverture." },
  { "Personne ne joue avec moi.", "Et moi alors ?" },
};
const Replique R_FACHE[]   = {
  { "Grrr ! Qui a débranché mon Wi-Fi ?", "C'est pas moi... enfin peut-être." },
  { "Je suis fâché tout rouge !", "Ça te fait des flammes partout." },
};
const Replique R_SURPRIS[] = {
  { "Oh ! Une souris !", "Où ça ?! Où ça ?!" },
  { "Quoi ?! Déjà l'heure ?", "Le temps file, mon vieux." },
};
const Replique R_ENDORMI[] = {
  { "Zzz... encore cinq minutes...", "Zzz... croquettes... zzz" },
  { "Je rêve de moutons électriques.", nullptr },
};
const Replique R_CURIEUX[] = {
  { "Hmm, c'est quoi ce bouton ?", "N'appuie pas dessus !" },
  { "Tiens, qu'est-ce que tu fais ?", "Je surveille. C'est mon métier." },
};

#define NB(tab) (int)(sizeof(tab) / sizeof(tab[0]))

const Replique* repliquesPour(Expression e, int& n) {
  switch (e) {
    case CONTENT: n = NB(R_CONTENT); return R_CONTENT;
    case TRISTE:  n = NB(R_TRISTE);  return R_TRISTE;
    case FACHE:   n = NB(R_FACHE);   return R_FACHE;
    case SURPRIS: n = NB(R_SURPRIS); return R_SURPRIS;
    case ENDORMI: n = NB(R_ENDORMI); return R_ENDORMI;
    case CURIEUX: n = NB(R_CURIEUX); return R_CURIEUX;
    default:      n = NB(R_NEUTRE);  return R_NEUTRE;
  }
}

// ---------- Conversion UTF-8 -> police intégrée (code page 437) ----------
// Ne garde qu'un texte "affichable" : on remplace les lettres accentuées
// par leur code CP437, et le reste hors ASCII par '?'.
void versCP437(const char* src, char* dst, int taille) {
  int j = 0;
  for (int i = 0; src[i] && j < taille - 1; i++) {
    uint8_t c = src[i];
    if (c < 0x80) { dst[j++] = c; continue; }
    if (c == 0xC3 && src[i + 1]) {
      uint8_t d = src[++i];
      char o = '?';
      switch (d) {
        case 0xA9: o = 0x82; break;  // é
        case 0xA8: o = 0x8A; break;  // è
        case 0xAA: o = 0x88; break;  // ê
        case 0xAB: o = 0x89; break;  // ë
        case 0xA0: o = 0x85; break;  // à
        case 0xA2: o = 0x83; break;  // â
        case 0xA7: o = 0x87; break;  // ç
        case 0xAE: o = 0x8C; break;  // î
        case 0xAF: o = 0x8B; break;  // ï
        case 0xB4: o = 0x93; break;  // ô
        case 0xBB: o = 0x96; break;  // û
        case 0xB9: o = 0x97; break;  // ù
        case 0x89: o = 0x90; break;  // É
        case 0x80: o = 'A';  break;  // À
      }
      dst[j++] = o;
      continue;
    }
    if (c == 0xC5 && (uint8_t)src[i + 1] == 0x93) { i++; if (j < taille - 2) { dst[j++] = 'o'; dst[j++] = 'e'; } continue; } // œ
    // autre caractère multi-octets : on saute ses octets de suite
    while ((uint8_t)src[i + 1] >= 0x80 && (uint8_t)src[i + 1] < 0xC0) i++;
    dst[j++] = '?';
  }
  dst[j] = 0;
}

// ---------- Défilement ----------
enum Orateur : uint8_t { PERSONNE, ORATEUR_CLAUDY, ORATEUR_PIXEL };

char texteEnCours[96];
Orateur orateur = PERSONNE;
const char* texteSuivant = nullptr;   // réplique de Pixel en attente
float texteX = 0;
int texteLargeur = 0;
uint32_t pauseAvantSuivant = 0;
const float VITESSE_TEXTE = 1.0f;      // pixels par image (50 px/s)

void lancerTexte(const char* utf8, Orateur qui) {
  versCP437(utf8, texteEnCours, sizeof(texteEnCours));
  orateur = qui;
  texteX = ECRAN_LARGEUR;
  texteLargeur = strlen(texteEnCours) * 6;   // police 6 px par caractère
}

void lancerDialogue(Expression e) {
  int n; const Replique* tab = repliquesPour(e, n);
  const Replique& r = tab[random(0, n)];
  lancerTexte(r.claudy, ORATEUR_CLAUDY);
  texteSuivant = r.pixel;
}

bool dialogueEnCours() { return orateur != PERSONNE || texteSuivant != nullptr; }

// À appeler à chaque image ; dessine le texte sur la bande du haut (y 0..7)
void repliquesMettreAJourEtDessiner(uint32_t t, bool pixelPresent) {
  if (orateur == PERSONNE) {
    if (texteSuivant && t > pauseAvantSuivant) {
      if (pixelPresent) lancerTexte(texteSuivant, ORATEUR_PIXEL);
      texteSuivant = nullptr;
    }
    return;
  }
  texteX -= VITESSE_TEXTE;
  if (texteX < -texteLargeur) {             // le texte est sorti de l'écran
    orateur = PERSONNE;
    pauseAvantSuivant = t + 400;
    return;
  }
  image.fillRect(0, 0, ECRAN_LARGEUR, 8, 0);   // bande noire sous le texte
  image.cp437(true);
  image.setTextWrap(false);
  image.setTextSize(1);
  image.setTextColor(orateur == ORATEUR_CLAUDY ? rgb(0, 190, 255) : rgb(255, 140, 20));
  image.setCursor((int)texteX, 0);
  image.print(texteEnCours);
}
