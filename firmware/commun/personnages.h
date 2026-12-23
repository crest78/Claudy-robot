// =====================================================================
//  personnages.h — les petits visiteurs qui se promènent dans les écrans
//  de Claudy (fantôme, papillon, train, canards...), en dessin « pixel ».
//
//  Chaque dessin fait 16 cases de large et 16 de haut (ou moins), une lettre
//  par case, voir COULEURS_PERSO. Les personnages regardent vers la DROITE.
//  Un contour noir d'une case est ajouté tout seul : ils restent bien
//  lisibles sur l'iris lumineux ou sur la bouche.
//
//  Pour en ajouter un : un nom dans Personnage, un dessin dans PERSOS (même
//  ordre), et une trajectoire dans voyages.h.
//  Aucune dépendance Arduino. Dessins originaux, faits pour Claudy.
// =====================================================================
#pragma once
#include <stdint.h>
#include <math.h>

enum Personnage : uint8_t {
  PERSO_FANTOME1 = 0, PERSO_FANTOME2,
  PERSO_PAPILLON1, PERSO_PAPILLON2,
  PERSO_LOCO, PERSO_WAGON_R, PERSO_WAGON_B, PERSO_WAGON_V,
  PERSO_FUSEE1, PERSO_FUSEE2,
  PERSO_SOUCOUPE1, PERSO_SOUCOUPE2, PERSO_FAISCEAU,
  PERSO_POISSON_O, PERSO_POISSON_B, PERSO_POISSON_J,
  PERSO_SERPENT, PERSO_POMME,
  PERSO_ABEILLE1, PERSO_ABEILLE2,
  PERSO_CANE, PERSO_CANETON1, PERSO_CANETON2,
  PERSO_RENNE1, PERSO_RENNE2, PERSO_TRAINEAU, PERSO_CADEAU,
  PERSO_PIZZA1, PERSO_PIZZA2, PERSO_PIZZA3, PERSO_PIZZA4,
  PERSO_ARAIGNEE1, PERSO_ARAIGNEE2,
  PERSO_NB
};

static const char* const PERSOS[PERSO_NB][16] = {
  { // fantôme
    ".....WWWWWW.....", "...WWWWWWWWWW...", "..WWWWWWWWWWWW..", "..WWWWWWWWWWWW..",
    ".WWWKKWWWWKKWWW.", ".WWWKKWWWWKKWWW.", ".WWWKKWWWWKKWWW.", ".WPPWWWWWWWWPPW.",
    ".WWWWWWKKWWWWWW.", ".WWWWWKKKKWWWWW.", ".WWWWWWKKWWWWWW.", ".WWWWWWWWWWWWWW.",
    ".WWWWWWWWWWWWWH.", ".WWWWWWWWWWWWHH.", ".WWW.WWWW.WWWHH.", "..W...WW...WHH.." },
  { // fantôme, le drap ondule
    ".....WWWWWW.....", "...WWWWWWWWWW...", "..WWWWWWWWWWWW..", "..WWWWWWWWWWWW..",
    ".WWWKKWWWWKKWWW.", ".WWWKKWWWWKKWWW.", ".WWWKKWWWWKKWWW.", ".WPPWWWWWWWWPPW.",
    ".WWWWWWKKWWWWWW.", ".WWWWWKKKKWWWWW.", ".WWWWWWKKWWWWWW.", ".WWWWWWWWWWWWWW.",
    ".WWWWWWWWWWWWWH.", ".WWWWWWWWWWWWHH.", ".W.WWWW.WWWW.HH.", "....WW...WW...H." },
  { // papillon, ailes ouvertes
    "................", ".LLL...K.K..LLL.", "LLPPL...K..LPPLL", "LPPPPL..K.LPPPPL",
    "LPYPPPL.K.LPPYPL", "LPPPPPPLKLPPPPPL", ".LPPPPPLKLPPPPL.", "..LLPPPLKLPPLL..",
    "...LLLLLKLLLL...", "..LOOOOLKLOOOL..", ".LOOYOOLKLOYOOL.", ".LOOOOL.K.LOOOL.",
    "..LOOL..K..LOL..", "...LL.......L...", "................", "................" },
  { // papillon, ailes à moitié fermées
    "................", ".....L.K.K.L....", "....LPL.K.LPL...", "....LPPLKLPPL...",
    "....LPPLKLPPL...", "....LYPLKLPYL...", "....LPPLKLPPL...", ".....LPLKLPL....",
    ".....LLLKLLL....", ".....LOLKLOL....", ".....LYLKLYL....", ".....LOLKLOL....",
    "......L.K.L.....", "................", "................", "................" },
  { // locomotive
    "................", ".RRRRRRR........", ".RRRRRRR...KKK..", "..RCCCR....KKK..",
    "..RCCCR.....K...", "..RCCCR.YY..K...", "..RRRRRBBBBBBBB.", "..RRRRRBBBBBBBBB",
    "..RRRRRBBBBBBBBY", "..RRRRRBBBBBBBBY", "..RRRRRbbbbbbbbb", "GGrrrrrbbbbbbbb.",
    "..KKKKKKKKKKKKKR", "..KGGKKGGKKGGKRR", "..KGGKKGGKKGGK..", "..KKKKKKKKKKKK.." },
  { // wagon rouge, plein d'étoiles
    "................", "................", "................", "...Y...Y...Y....",
    "..YYY.YYY.YYY...", "...Y...Y...Y....", ".RRRRRRRRRRRRR..", ".RRRRRRRRRRRRR..",
    ".RWWRRRWWRRRWR..", ".RWWRRRWWRRRWR..", ".RRRRRRRRRRRRR..", "GrrrrrrrrrrrrrGG",
    "..KKKKKKKKKKK...", "..KGGK...KGGK...", "..KGGK...KGGK...", "..KKKK...KKKK..." },
  { // wagon bleu, plein de ballons
    "...R..Y...V.....", "..RRRYYY.VVV....", "..RRRYYY.VVV....", "...R..Y...V.....",
    "...G..G...G.....", "...G..G...G.....", ".BBBBBBBBBBBBB..", ".BBBBBBBBBBBBB..",
    ".BYBBYBBYBBYBB..", ".BYBBYBBYBBYBB..", ".BBBBBBBBBBBBB..", "GbbbbbbbbbbbbbGG",
    "..KKKKKKKKKKK...", "..KGGK...KGGK...", "..KGGK...KGGK...", "..KKKK...KKKK..." },
  { // wagon vert, la fenêtre et son passager
    "................", ".VVVVVVVVVVVVV..", ".VVVVVVVVVVVVV..", ".VCCCCCVCCCCCV..",
    ".VCSSSCVCSSSCV..", ".VCKSKCVCKSKCV..", ".VCSSSCVCSRSCV..", ".VVVVVVVVVVVVV..",
    ".VYYYYYYYYYYYV..", ".VVVVVVVVVVVVV..", ".VVVVVVVVVVVVV..", "GvvvvvvvvvvvvvGG",
    "..KKKKKKKKKKK...", "..KGGK...KGGK...", "..KGGK...KGGK...", "..KKKK...KKKK..." },
  { // fusée, le nez vers la droite
    "................", "................", "...RRR..........", "...RRRR.........",
    "...RRRRR........", "..GWWWWWWWWR....", "O.GWWWWCCWWRRR..", "YOGWWWCBBCWRRRRR",
    "YOGWWWCBBCWRRRRR", "O.GHHHHCCHHRRR..", "..GHHHHHHHHR....", "...RRRRR........",
    "...RRRR.........", "...RRR..........", "................", "................" },
  { // fusée, grande flamme
    "................", "................", "...RRR..........", "...RRRR.........",
    "...RRRRR........", "O.GWWWWWWWWR....", "YOGWWWWCCWWRRR..", "YYGWWWCBBCWRRRRR",
    "YYGWWWCBBCWRRRRR", "YOGHHHHCCHHRRR..", "O.GHHHHHHHHR....", "...RRRRR........",
    "...RRRR.........", "...RRR..........", "................", "................" },
  { // soucoupe et son pilote
    "................", "................", ".....CCCCCC.....", "....CCVVVVCC....",
    "...CCVKVVKVCC...", "...CCVVVVVVCC...", "...CCVVKKVVCC...", "..GGGGGGGGGGGG..",
    ".GGHHHHHHHHHHGG.", "GGYGGRGGYGGRGGYG", ".ggggggggggggggg", "...gggggggggg...",
    "................", "................", "................", "................" },
  { // soucoupe, lumières inversées
    "................", "................", ".....CCCCCC.....", "....CCVVVVCC....",
    "...CCVKVVKVCC...", "...CCVVVVVVCC...", "...CCVVKKVVCC...", "..GGGGGGGGGGGG..",
    ".GGHHHHHHHHHHGG.", "GGRGGYGGRGGYGGRG", ".ggggggggggggggg", "...gggggggggg...",
    "................", "................", "................", "................" },
  { // faisceau de la soucoupe
    ".....jjjjjj.....", ".....jjjjjj.....", "................", "....jjjjjjjj....",
    "....jjjjjjjj....", "................", "...jjjjjjjjjj...", "...jjjjjjjjjj...",
    "................", "..jjjjjjjjjjjj..", "..jjjjjjjjjjjj..", "................",
    ".jjjjjjjjjjjjjj.", ".jjjjjjjjjjjjjj.", "................", "jjjjjjjjjjjjjjjj" },
  { // poisson orange
    "................", "................", ".......OOO......", "O.....OOOOOO....",
    "OO...OOOWOOOO...", "OOO.OOOOWWOOOO..", ".OOOOOOOWWOWKOO.", ".OOOOOOOWWOKKOO.",
    ".OOOOOOOWWOOOOOO", "OOO.OOOOWWOOORR.", "OO...OOOWOOOOO..", "O.....OOOOOO....",
    ".......OO.......", "................", "................", "................" },
  { // poisson bleu
    "................", "................", ".......YYY......", "Y.....BBBBBB....",
    "YY...BBBYBBBB...", "YYY.BBBBYYBBBB..", ".YBBBBBBYYBWKBB.", ".YBBBBBBYYBKKBB.",
    ".YBBBBBBYYBBBBBB", "YYY.BBBBYYBBBRR.", "YY...BBBYBBBBB..", "Y.....BBBBBB....",
    ".......YY.......", "................", "................", "................" },
  { // petit poisson jaune
    "................", "................", "................", "................",
    "......YYYYY.....", "Y...YYYYYYYY....", "YY.YYYOYYYWKY...", ".YYYYYOYYYKKYY..",
    "YY.YYYOYYYYYYR..", "Y...YYYYYYYY....", "......YYYYY.....", "................",
    "................", "................", "................", "................" },
  { // tête du serpent
    "................", "................", "...VVVVVVVV.....", "..VVVVVVVVVV....",
    ".VVVVVVVWWVVV...", ".VVVVVVVWKVVVV..", ".VVVVVVVWKVVVV..", ".VVVVVVVVVVVVVRR",
    ".VVVVVVVVVVVVVRR", ".VVVVVVVWKVVVV..", ".VVVVVVVWKVVVV..", ".VVVVVVVWWVVV...",
    "..VVVVVVVVVV....", "...VVVVVVVV.....", "................", "................" },
  { // pomme
    "................", "........M.......", ".......M.VV.....", ".......MVVV.....",
    "...RRRRMRRRR....", "..RRRRRRRRRRR...", ".RRWWRRRRRRRRR..", ".RRWWRRRRRRRRR..",
    ".RRWRRRRRRRRRR..", ".RRRRRRRRRRRRR..", ".RRRRRRRRRRRRR..", "..RRRRRRRRRRr...",
    "..rRRRRRRRRrr...", "...rrRRRRrrr....", "....rr..rr......", "................" },
  { // abeille, ailes en haut
    "................", ".....CC..CC.....", "....CWWCCWWC....", "....CWWCCWWC.K..",
    ".....CWCCWC.K...", "......CCCC.K.K..", "...YKKYYKKYYYK..", "..YYKKYYKKYYYYY.",
    "K.YYKKYYKKYYKYY.", ".KYYKKYYKKYYKYY.", "K.YYKKYYKKYYYYY.", "..YYKKYYKKYYRY..",
    "...YKKYYKKYYY...", "................", "................", "................" },
  { // abeille, ailes en bas
    "................", "................", "................", ".............K..",
    "..CCCCCCCC..K...", ".CWWWCCWWWC..K..", "..CCKKCCCKYYYK..", "..YYKKYYKKYYYYY.",
    "K.YYKKYYKKYYKYY.", ".KYYKKYYKKYYKYY.", "K.YYKKYYKKYYYYY.", "..YYKKYYKKYYRY..",
    "...YKKYYKKYYY...", "................", "................", "................" },
  { // maman canard
    ".........WWWW...", "........WWWWWW..", "........WWWKWW..", "........WWWKWOOO",
    "........WWWWWOO.", "........WWWWW...", "........RRRRR...", "W......WWWWWW...",
    "WWW..WWWWWWWWW..", "WWWWWWHHHHWWWW..", ".WWWWHHHHWWWWW..", ".WWWWWWWWWWWWW..",
    "..WWWWWWWWWWW...", "....WWWWWWW.....", ".....O...O......", "....OO..OO......" },
  { // caneton
    "................", "................", "........YYYY....", ".......YYYYYY...",
    ".......YYYKYY...", ".......YYYKYOOO.", ".......YYYYYOO..", "Y.....YYYYYY....",
    "YYY.YYYYYYYYY...", "YYYYYyyyYYYYY...", ".YYYYYyyYYYYY...", "..YYYYYYYYYY....",
    "....YYYYYY......", ".....O..O.......", "....OO.OO.......", "................" },
  { // caneton, l'autre patte
    "................", "........YYYY....", ".......YYYYYY...", ".......YYYKYY...",
    ".......YYYKYOOO.", ".......YYYYYOO..", "......YYYYYY....", "Y...YYYYYYYYY...",
    "YYYYYyyyYYYYY...", "YYYYYYyyYYYYY...", ".YYYYYYYYYYY....", "...YYYYYYYY.....",
    "......OO........", ".....O..O.......", "....O....OO.....", "................" },
  { // renne au galop
    "..........m.m.m.", "..........mmm.m.", "............mmm.", "..........MMMM..",
    ".........MMMKMM.", ".........MMMMMMR", "........MMMMMMRR", "M.......MMMM....",
    "MMMMMMMMMMMM....", ".MMMMMMMMMMM....", ".MMMMMMMMMMM....", ".MMMMMMMMMM.....",
    ".MM.MM..MM.MM...", "MM...MM..MM.MM..", "m.....m...m..m..", "................" },
  { // renne, pattes rassemblées
    "..........m.m.m.", "..........mmm.m.", "............mmm.", "..........MMMM..",
    ".........MMMKMM.", ".........MMMMMMR", "........MMMMMMRR", "M.......MMMM....",
    "MMMMMMMMMMMM....", ".MMMMMMMMMMM....", ".MMMMMMMMMMM....", ".MMMMMMMMMM.....",
    "..MM.MM.MMMM....", "...MMM...MMM....", "....mm...mm.....", "................" },
  { // traîneau et son sac de cadeaux
    "................", "...YY..VV.......", "..RYYRVVVV......", "..RRRRRVVBB.....",
    ".MMMMMMMMBBB....", ".MMMMMMMMMMM....", "RMMMMMMMMMMMM..R", "RRRRRRRRRRRRRRRR",
    "YRRRRRRRRRRRRRR.", ".RRRYRRRYRRRYRR.", ".RRRRRRRRRRRRR..", "..rrrrrrrrrrr...",
    "...Y...Y...Y...Y", "...Y...Y...Y..YY", "YYYYYYYYYYYYYYY.", "................" },
  { // cadeau
    "................", "....YY..YY......", "...Y..YY..Y.....", "....YYYYYY......",
    ".PPPPPYYPPPPP...", ".PPPPPYYPPPPP...", ".pppppYYppppp...", "..PPPPYYPPPP....",
    "..PPPPYYPPPP....", "..YYYYYYYYYY....", "..YYYYYYYYYY....", "..PPPPYYPPPP....",
    "..PPPPYYPPPP....", "..ppppYYpppp....", "................", "................" },
  { // part de pizza entière
    "..MMMMMMMMMMMM..", ".MSSSSSSSSSSSSM.", ".MSSSSSSSSSSSSM.", "..YYYYYYYYYYYY..",
    "..YYRRYYYYYYYY..", "..YRRRRYYYRRYY..", "...RRRRYYRRRR...", "...YRRYYYRRRR...",
    "....YYVYYYRR....", "....YYYYYYYY....", ".....YYRRYY.....", ".....YRRRRY.....",
    "......YRRY......", "......YYYY......", ".......YY.......", ".......Y........" },
  { // pizza, la pointe croquée
    "..MMMMMMMMMMMM..", ".MSSSSSSSSSSSSM.", ".MSSSSSSSSSSSSM.", "..YYYYYYYYYYYY..",
    "..YYRRYYYYYYYY..", "..YRRRRYYYRRYY..", "...RRRRYYRRRR...", "...YRRYYYRRRR...",
    "....YYVYYYRR....", "....YYYYYYYY....", ".....Y....Y.....", "................",
    "................", "................", "................", "................" },
  { // pizza, à moitié
    "..MMMMMMMMMMMM..", ".MSSSSSSSSSSSSM.", ".MSSSSSSSSSSSSM.", "..YYYYYYYYYYYY..",
    "..YYRRYYYYYYYY..", "..YRRRRYYYRRYY..", "...R..RYYR..R...", "........Y.......",
    "................", "................", "................", "................",
    "................", "................", "................", "................" },
  { // il ne reste que la croûte
    "..MMMMM...MMMM..", ".MSSSSM..MSSSSM.", ".MSSSSS.SSSSSSM.", "..Y..YYYY..YY...",
    "................", "................", "................", "................",
    "................", "................", "................", "................",
    "................", "................", "................", "................" },
  { // araignée rigolote
    "................", ".K............K.", "..K..LLLLLL..K..", "...KLLLLLLLLK...",
    "K..LLLLLLLLLL..K", ".KKLWWWLLWWWLKK.", "...LWKWLLWKWL...", ".KKLWWWLLWWWLKK.",
    "K..LLLLLLLLLL..K", "...LLWKKKKWLL...", "..KKLLWKKWLLKK..", ".K...LLLLLL...K.",
    ".K............K.", "................", "................", "................" },
  { // araignée, l'autre pas
    "................", "................", ".KK..LLLLLL..KK.", "K..KLLLLLLLLK..K",
    "...LLLLLLLLLL...", "KKKLWWWLLWWWLKKK", "...LKWWLLKWWL...", "KKKLWWWLLWWWLKKK",
    "...LLLLLLLLLL...", "...LLWKKKKWLL...", ".KKKLLWKKWLLKKK.", "K....LLLLLL....K",
    "................", "................", "................", "................" },
};

// Couleur d'une lettre. false = case vide
static inline bool couleurPerso(char c, uint8_t& r, uint8_t& v, uint8_t& b) {
  switch (c) {
    case 'K': r = 26;  v = 22;  b = 38;  return true;   // noir
    case 'W': r = 255; v = 255; b = 255; return true;   // blanc
    case 'H': r = 205; v = 212; b = 235; return true;   // blanc à l'ombre
    case 'G': r = 165; v = 172; b = 188; return true;   // gris
    case 'g': r = 92;  v = 98;  b = 120; return true;
    case 'R': r = 240; v = 50;  b = 55;  return true;   // rouge
    case 'r': r = 165; v = 25;  b = 45;  return true;
    case 'O': r = 255; v = 140; b = 35;  return true;   // orange
    case 'Y': r = 255; v = 220; b = 60;  return true;   // jaune
    case 'y': r = 225; v = 165; b = 30;  return true;
    case 'V': r = 95;  v = 220; b = 90;  return true;   // vert
    case 'v': r = 40;  v = 140; b = 60;  return true;
    case 'B': r = 60;  v = 125; b = 255; return true;   // bleu
    case 'b': r = 35;  v = 70;  b = 175; return true;
    case 'C': r = 150; v = 230; b = 255; return true;   // vitre
    case 'P': r = 255; v = 130; b = 185; return true;   // rose
    case 'p': r = 205; v = 70;  b = 135; return true;
    case 'M': r = 175; v = 110; b = 60;  return true;   // brun
    case 'm': r = 115; v = 68;  b = 40;  return true;
    case 'S': r = 245; v = 205; b = 150; return true;   // croûte, peau
    case 'L': r = 165; v = 85;  b = 235; return true;   // violet
    case 'j': r = 215; v = 255; b = 130; return true;   // lumière
    default: return false;
  }
}

// Le demi-côté dessiné, contour compris, pour un personnage de demi-côté t
static const float PERSO_MARGE = 1.125f;

// Prépare la rotation d'un personnage, puis donne la couleur d'un point
struct TracePerso {
  const char* const* dessin;
  float c, s, k;
  bool miroir, contour;
  // demi : demi-côté (pixels) ; miroir : regarde à gauche ; angle : en tours / 256
  TracePerso(uint8_t id, float demi, bool m, uint8_t angle) {
    dessin = PERSOS[id < PERSO_NB ? id : 0];
    float a = angle * (6.2831853f / 256);
    c = angle ? cosf(a) : 1; s = angle ? sinf(a) : 0;
    k = 8.0f / (demi > 1 ? demi : 1); miroir = m; contour = id != PERSO_FAISCEAU;
  }
  char lettre(int x, int y) const { return ((unsigned)x < 16 && (unsigned)y < 16) ? dessin[y][x] : '.'; }
  bool point(float dx, float dy, uint8_t& r, uint8_t& v, uint8_t& b) const {
    float x = (dx * c + dy * s) * k, y = (-dx * s + dy * c) * k;
    if (miroir) x = -x;
    int X = (int)floorf(x + 8), Y = (int)floorf(y + 8);
    if (X < -1 || X > 16 || Y < -1 || Y > 16) return false;
    if (couleurPerso(lettre(X, Y), r, v, b)) return true;
    if (!contour) return false;
    if (lettre(X - 1, Y) == '.' && lettre(X + 1, Y) == '.' && lettre(X, Y - 1) == '.' && lettre(X, Y + 1) == '.') return false;
    r = v = b = 0;
    return true;
  }
};
