// =====================================================================
//  accessoires.h — ce que Claudy porte devant les yeux : bandeau de pirate,
//  lunettes, lunettes de soleil, cils, gros sourcils, attache des boules de
//  Noël... et les petites touffes du canard et du lapin.
//
//  Inclus par dessin_oeil.h. Aucune dépendance Arduino.
// =====================================================================
#pragma once

struct ReperesOeil {
  float cx, cy, rI;        // centre et rayon de l'iris à l'écran
  const float* haut;       // bord de la paupière du haut, par colonne
  bool classique;          // l'œil normal (pas un cœur, un motif...)
};

inline void accessoiresOeil(CoucheVec& c, const ImageOeil& im, const StyleVisage& st, const ReperesOeil& o) {
  const float C = ECRAN_TAILLE / 2.0f;
  const float nez = im.cote == 0 ? -1.0f : 1.0f;       // sens du nez à l'écran
  auto bord = [&](float x) { int i = (int)x; return o.haut[i < 0 ? 0 : (i > ECRAN_TAILLE - 1 ? ECRAN_TAILLE - 1 : i)]; };
  float leve = im.accessoireLeve; leve = leve < 0 ? 0 : (leve > 1 ? 1 : leve);

  switch (st.accessoire) {
    case ACC_BANDEAU: {
      if (im.cote != 1) break;                           // l'autre œil voit
      c.decaler(0, -500 * leve + im.regardY * 0.08f);     // relevé quand l'œil a quelque chose à montrer
      const CoulVec cuir = { 112, 66, 40 }, cuirBas = { 58, 32, 22 }, fil = { 224, 180, 120 }, sangle = { 74, 44, 30 };
      c.capsule(-30, 96, 15, 500, 40, 15, sangle);
      c.capsule(-30, 91, 3, 500, 35, 3, { 120, 76, 50 });
      c.ovale(C, 250, 190, 178, 0, { 40, 22, 14 });
      c.ovale(C, 247, 184, 172, 0, cuir); c.versLeBas(cuirBas);
      c.ovale(C - 40, 160, 90, 38, -0.25f, { 160, 100, 66 }, 0.35f);     // le cuir brille
      for (int i = 0; i < 26; i++) {                                   // la couture
        float a = i * (6.2831853f / 26), b = a + 0.12f;
        c.capsule(C + 164 * cosf(a), 247 + 152 * sinf(a), 2.6f, C + 164 * cosf(b), 247 + 152 * sinf(b), 2.6f, fil);
      }
      c.decaler(0, 0);
      break;
    }
    case ACC_LUNETTES: {
      const CoulVec ecaille = { 196, 84, 30 }, ecailleBas = { 120, 40, 22 }, clair = { 255, 176, 96 };
      c.capsule(C + nez * 205, 205, 15, C + nez * 250, 190, 15, ecaille);      // le pont
      c.anneau(C, C, 208, 34, { 58, 18, 12 });
      c.anneau(C, C, 208, 27, ecaille); c.versLeBas(ecailleBas);
      c.anneau(C - 1.5f, C - 2.5f, 214, 3.5f, clair, 0.75f);                    // l'arête prend la lumière
      c.capsule(C - 150, C - 40, 9, C - 40, C - 150, 9, { 255, 255, 255 }, 0.20f);   // reflet sur le verre
      c.capsule(C - 138, C - 4, 4, C - 4, C - 138, 4, { 255, 255, 255 }, 0.16f);
      break;
    }
    case ACC_SOLEIL: {
      // Surpris, il regarde par-dessus : la paupière grande ouverte fait descendre les lunettes
      float s = (-im.forme.haut - 172) / 40; s = s < 0 ? 0 : (s > 1 ? 1 : s);
      s = s * s * (3 - 2 * s);
      c.decaler(0, 262 * s * (1 - leve) - 500 * leve);
      c.boite(C + nez * 225, C - 86, 40, 17, 12, 0, { 236, 178, 60 });          // le pont doré
      c.boite(C, C - 2, 222, 160, 92, 0, { 255, 214, 110 }); c.versLeBas({ 168, 104, 28 });
      c.boite(C, C - 2, 210, 148, 82, 0, { 38, 22, 84 }); c.versLeBas({ 255, 106, 96 });   // verre miroir : un coucher de soleil
      c.ovale(C + 40, C + 74, 44, 44, 0, { 255, 214, 120 }, 0.85f);
      for (int i = 0; i < 3; i++) c.capsule(C - 60 + i * 14, C + 104 + i * 12, 2.4f, C + 150 - i * 20, C + 104 + i * 12, 2.4f, { 120, 40, 90 }, 0.55f);
      float g = fmodf(im.temps, 4200) / 700;                                      // un éclat qui passe
      if (g < 1.4f) {
        float x = C - 300 + 460 * g;
        c.capsule(x, C + 118, 15, x + 120, C - 118, 15, { 255, 255, 255 }, 0.22f);
        c.capsule(x + 44, C + 118, 5, x + 164, C - 118, 5, { 255, 255, 255 }, 0.22f);
      }
      c.capsule(C - 150, C - 96, 7, C - 60, C - 118, 5, { 255, 255, 255 }, 0.5f);
      c.decaler(0, 0);
      break;
    }
    case ACC_CILS: {
      if (!o.classique) break;
      for (int i = 0; i < 9; i++) {                                              // de plus en plus longs vers l'oreille
        float t = i / 8.0f, u = -1 + 2 * t, vers = -nez * u;                      // vers : -1 au nez, 1 à l'oreille
        float x = C + u * 150, y = bord(x) + 3, l = 44 + 26 * (vers + 1) * 0.5f;
        float bat = 2.5f * sinf(im.temps * 0.002f + i);
        float x1 = x + u * 20 - nez * 12, y1 = y - l * 0.62f, x2 = x + u * 46 - nez * 30 + bat, y2 = y - l;
        c.capsule(x, y, 6.5f, x1, y1, 4.2f, { 14, 6, 22 });
        c.capsule(x1, y1, 4.2f, x2, y2, 1.0f, { 14, 6, 22 });
      }
      break;
    }
    case ACC_SOURCILS: {
      if (!o.classique) break;
      for (int passe = 0; passe < 2; passe++) for (int i = 0; i < 17; i++) {      // deux couches de poils
        float t = i / 16.0f, u = -1 + 2 * t, vers = -nez * u;
        float x = C + u * 138, y = bord(x) - 20 - 20 * (1 - u * u) + (passe ? 0 : -12);
        float vent = 3.5f * sinf(im.temps * 0.0017f + i * 0.9f + passe * 2);
        float dx = -nez * (22 + 16 * vers) + vent + ((i * 7) % 5 - 2) * 3, dy = -30 - ((i * 5) % 7) * 3.0f + 14 * fabsf(u);
        CoulVec k = passe ? CoulVec{ (uint8_t)(206 + (i * 13) % 40), (uint8_t)(210 + (i * 13) % 40), (uint8_t)(222 + (i * 13) % 33) } : CoulVec{ 150, 156, 176 };
        c.capsule(x, y, 11, x + dx, y + dy, 2.5f, k);
      }
      break;
    }
    case ACC_BOULE: {
      if (!o.classique || o.rI < 40) break;
      float y = o.cy - o.rI;
      c.anneau(o.cx, y - 42, 17, 6, { 206, 206, 220 });
      c.boite(o.cx, y - 8, 36, 20, 6, 0, { 255, 226, 130 }); c.versLeBas({ 172, 116, 26 });
      for (int i = 0; i < 5; i++) c.capsule(o.cx - 28 + i * 14, y - 22, 2, o.cx - 28 + i * 14, y + 6, 2, { 140, 90, 20 }, 0.6f);
      for (int i = 0; i < 11; i++) {                                              // une guirlande peinte sur la boule
        float u = -0.8f + 1.6f * i / 10, r = o.rI;
        float scint = 0.6f + 0.4f * sinf(im.temps * 0.004f + i * 1.9f);
        c.disque(o.cx + u * r, o.cy + r * (0.62f - 0.42f * u * u) + (i & 1 ? 9 : -7), i & 1 ? 6 : 9, { 255, 222, 120 }, scint);
      }
      break;
    }
    case ACC_AVIATEUR: {
      // Les sourcils se voient au-dessus de la monture, et montent quand il s'étonne
      float s = (-im.forme.haut - 150) / 50; s = s < -0.6f ? -0.6f : (s > 1 ? 1 : s);
      const float ys = 66 - 20 * s, penche = im.forme.pente * 0.35f;
      const CoulVec poil = { 74, 44, 26 }, poilClair = { 116, 74, 44 };
      for (int passe = 0; passe < 2; passe++) for (int i = 0; i < 10; i++) {
        auto Y = [&](float u) { return ys + 26 * u * u + penche * nez * u; };
        const float u = -1 + i / 5.0f, w = u + 0.2f, vers = -nez * u, ep = 15 - 4 * (vers + 1);     // épais côté nez, fin côté oreille
        if (!passe) c.capsule(C + u * 118, Y(u), ep, C + w * 118, Y(w), 15 - 4 * (-nez * w + 1), poil);
        else c.capsule(C + u * 112 + 8, Y(u) + 5, 2, C + u * 112 + 8 - nez * 16, Y(u) - 8, 1, poilClair, 0.8f);      // quelques poils
      }
      c.decaler(0, 14 - 6 * s - 500 * leve);
      const float a = -nez * 0.13f;                                               // le bas des verres file vers l'oreille
      const CoulVec or0 = { 255, 224, 138 }, or1 = { 158, 100, 26 };
      c.boite(C, C, 192, 158, 118, a, { 84, 28, 92 }, 0.46f); c.versLeBas({ 255, 140, 60 });      // verre dégradé, prune en haut, ambre en bas
      // la monture : le tour du verre, quatre côtés et quatre coins
      const float hw = 192, hh = 158, r = 118, ca = cosf(a), sa = sinf(a);
      auto bout = [&](float x0, float y0, float x1, float y1, int n) {             // de l'or clair en haut à l'or sombre en bas
        for (int i = 0; i < n; i++) {
          const float ya = y0 + (y1 - y0) * i / n, yb = y0 + (y1 - y0) * (i + 1) / n;
          c.capsule(x0 + (x1 - x0) * i / n, ya, 9, x0 + (x1 - x0) * (i + 1) / n, yb, 9, melangeVec(or1, or0, 0.5f - ((ya + yb) * 0.5f - C) / 340));
        }
      };
      float px = 0, py = 0;
      for (int coin = 0, n = 0; coin < 4; coin++) for (int i = 0; i <= 7; i++, n++) {
        const float t = (coin + i / 7.0f) * 1.5707963f;
        const float lx = (coin == 0 || coin == 3 ? hw - r : r - hw) + r * cosf(t), ly = (coin < 2 ? hh - r : r - hh) + r * sinf(t);
        const float x = C + lx * ca - ly * sa, y = C + lx * sa + ly * ca;
        if (n) bout(px, py, x, y, i ? 1 : 3);
        px = x; py = y;
      }
      { const float lx = hw, ly = hh - r; bout(px, py, C + lx * ca - ly * sa, C + lx * sa + ly * ca, 3); }
      c.capsule(C + nez * 176, C - 74, 8, C + nez * 260, C - 92, 8, or0);              // le double pont
      c.capsule(C + nez * 188, C - 6, 7, C + nez * 260, C - 20, 7, { 206, 146, 56 });
      c.capsule(C - 132, C - 62, 9, C - 58, C - 122, 6, { 255, 255, 255 }, 0.42f);      // reflets
      c.capsule(C - 126, C - 30, 4, C - 26, C - 116, 3, { 255, 255, 255 }, 0.26f);
      float g = fmodf(im.temps, 3600) / 600;                                         // l'éclat qui passe sur l'or
      if (g < 1) {
        const float x = C - nez * 120, y = C - 150, e = 30 * sinf(g * 3.1416f);
        c.capsule(x - e, y, 1, x + e, y, 1, { 255, 255, 255 }); c.capsule(x, y - e, 1, x, y + e, 1, { 255, 255, 255 });
        c.disque(x, y, e * 0.28f, { 255, 255, 255 });
      }
      c.decaler(0, 0);
      break;
    }
    default: break;
  }

  if (st.peau == PEAU_CANARD || st.peau == PEAU_LAPIN) {                          // petite touffe au-dessus de l'œil
    bool canard = st.peau == PEAU_CANARD;
    CoulVec clair = canard ? CoulVec{ 255, 232, 130 } : CoulVec{ 236, 224, 232 }, sombre = canard ? CoulVec{ 226, 160, 20 } : CoulVec{ 158, 138, 154 };
    for (int i = 0; i < 5; i++) {
      float u = (i - 2) / 2.0f, x = C + u * 34, vent = 3 * sinf(im.temps * 0.002f + i);
      c.capsule(x, 60, 7, x + u * 26 + vent, 18 + 10 * fabsf(u), 2, i & 1 ? sombre : clair);
    }
    for (int i = 0; i < 6; i++) {                                                  // quelques poils sur la joue
      float x = C - nez * (70 + i * 17), y = 418 - i * 9;
      c.capsule(x, y, 2.2f, x - nez * 14, y + 13, 0.8f, sombre, 0.8f);
    }
    if (canard) c.ovale(C - nez * 60, 436, 52, 24, 0, { 255, 150, 90 }, 0.5f);       // joue rose
  }
  if (st.peau == PEAU_NEIGE) {
    for (int i = 0; i < 9; i++) {                                                   // la neige scintille
      float a = i * 0.698f + 0.3f, s = sinf(im.temps * 0.003f + i * 2.4f);
      if (s > 0.2f) c.disque(C + cosf(a) * 200, C + sinf(a) * 200, 2 + 3 * s, { 255, 255, 255 }, s);
    }
    if (o.classique && o.rI > 40) {                                                  // les facettes du charbon
      const float r = o.rI;
      c.ovale(o.cx - r * 0.28f, o.cy + r * 0.30f, r * 0.42f, r * 0.24f, 0.5f, { 22, 23, 30 }, 0.75f);
      c.ovale(o.cx + r * 0.42f, o.cy - r * 0.10f, r * 0.34f, r * 0.22f, -0.7f, { 92, 95, 114 }, 0.5f);
      c.ovale(o.cx + r * 0.22f, o.cy + r * 0.52f, r * 0.30f, r * 0.16f, -0.3f, { 104, 108, 128 }, 0.4f);
      c.ovale(o.cx + r * 0.05f, o.cy - r * 0.52f, r * 0.26f, r * 0.14f, 0.2f, { 28, 29, 38 }, 0.7f);
    }
  }
}
