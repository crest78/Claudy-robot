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
  PERSO_DENTIER_O, PERSO_DENTIER_F,
  PERSO_OEUF1, PERSO_OEUF2, PERSO_POUSSIN1, PERSO_POUSSIN2, PERSO_POUSSIN_COQUILLE,
  PERSO_RAQUETTE_R, PERSO_RAQUETTE_B,
  PERSO_CRANE,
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
  { // dentier baladeur, ouvert
    "................", "...PPPPPPPPPP...", ".PPPPPPPPPPPPPP.", "PPPPPPPPPPPPPPPP",
    "PPWWHWWHWWHWWHPP", "PPWWHWWHWWHWWHPP", ".PWWHWWHWWHWWHP.", "................",
    "................", "................", ".PWWHWWHWWHWWHP.", "PPWWHWWHWWHWWHPP",
    "PPPPPPPPPPPPPPPP", ".PPPPPPPPPPPPPP.", "...pppppppppp...", "................" },
  { // dentier, clac !
    "................", "................", "................", "...PPPPPPPPPP...",
    ".PPPPPPPPPPPPPP.", "PPPPPPPPPPPPPPPP", "PPWWHWWHWWHWWHPP", ".PWWHWWHWWHWWHP.",
    ".HHHHHHHHHHHHHH.", ".PWWHWWHWWHWWHP.", "PPWWHWWHWWHWWHPP", "PPPPPPPPPPPPPPPP",
    ".PPPPPPPPPPPPPP.", "...pppppppppp...", "................", "................" },
  { // oeuf
    "......SSSS......", "....SSWWWWSS....", "...SWWWWWWWWS...", "...SWWWWPWWWS...",
    "..SWWWWWWWWWWS..", "..SWWPWWWWWWWS..", ".SWWWWWWWWPWWWS.", ".SWWWWWWWWWWWWS.",
    ".SWWWWWWWWWWWWS.", ".SWWWPWWWWWWWWS.", ".SWWWWWWWWPWWWS.", ".SSWWWWWWWWWWSS.",
    "..SSWWWWWWWWSS..", "...SSSWWWWSSS...", ".....SSSSSS.....", "................" },
  { // oeuf fendu
    "......SSSS......", "....SSWWWWSS....", "...SWWWWWWWWS...", "...SWWWWPWWWS...",
    "..SWWWWWWWWWWS..", "..SWWPWKWWWWWS..", ".SKWWWKWKWWPKWS.", ".SWKWKWWWKWKWKS.",
    ".SWWKWWWWWKWWWS.", ".SWWWPWWWWWWWWS.", ".SWWWWWWWWPWWWS.", ".SSWWWWWWWWWWSS.",
    "..SSWWWWWWWWSS..", "...SSSWWWWSSS...", ".....SSSSSS.....", "................" },
  { // poussin
    "................", ".......Y.Y......", "........Y.......", ".....YYYYYYY....",
    "....YYYYYYYYY...", "...YYYYYYKWYY...", "...YYYYYYKKYYOO.", "...YYYYYYYYYOOOO",
    "...YYYYYYPPYYOO.", "..YYYyyyYYYYY...", ".YYYYYyyyYYYY...", "..YYYYYYYYYYY...",
    "...YYYYYYYYY....", ".....YYYYY......", ".....O...O......", "....OO..OO......" },
  { // poussin, ailes levées
    "................", ".......Y.Y......", "........Y.......", ".....YYYYYYY....",
    "....YYYYYYYYY...", "...YYYYYYKWYY...", ".yYYYYYYYKKYYOO.", "yyyYYYYYYYYYO...",
    ".yyyYYYYYPPYYOO.", "..yyyYYYYYYYY...", "...YYYYYYYYYY...", "...YYYYYYYYYY...",
    "....YYYYYYYY....", ".....YYYYY......", "......O.O.......", ".....OO.OO......" },
  { // poussin et son chapeau de coquille
    "......SWWS......", "....SWWWWWWS....", "...SWWWPWWWWS...", "...SWWWWWWWWS...",
    "...SWYWWYWWYS...", "...YYYYYYKWYY...", "...YYYYYYKKYYOO.", "...YYYYYYYYYOOOO",
    "...YYYYYYPPYYOO.", "..YYYyyyYYYYY...", ".YYYYYyyyYYYY...", "..YYYYYYYYYYY...",
    "...YYYYYYYYY....", ".....YYYYY......", ".....O...O......", "....OO..OO......" },
  { // raquette rouge
    "....RRRRRR......", "..RRRRRRRRRR....", ".RRRRRRRRRRRR...", ".RRWRRRRRRRRR...",
    "RRWWRRRRRRRRRR..", "RRWRRRRRRRRRRR..", "RRRRRRRRRRRRRR..", "RRRRRRRRRRRRRr..",
    ".RRRRRRRRRRRr...", ".rRRRRRRRRRrr...", "..rrRRRRRrrr....", "....SSSSSS......",
    ".....MMMM.......", ".....MmMM.......", ".....MmMM.......", ".....MMMM......." },
  { // raquette bleue
    "....BBBBBB......", "..BBBBBBBBBB....", ".BBBBBBBBBBBB...", ".BBWBBBBBBBBB...",
    "BBWWBBBBBBBBBB..", "BBWBBBBBBBBBBB..", "BBBBBBBBBBBBBB..", "BBBBBBBBBBBBBb..",
    ".BBBBBBBBBBBb...", ".bBBBBBBBBBbb...", "..bbBBBBBbbb....", "....SSSSSS......",
    ".....MMMM.......", ".....MmMM.......", ".....MmMM.......", ".....MMMM......." },
  { // petit crâne rigolo (bandeau du pirate)
    "................", "....WWWWWWWW....", "..WWWWWWWWWWWW..", ".WWWWWWWWWWWWWW.",
    ".WWWWWWWWWWWWWW.", ".WWKKKWWWWKKKWW.", ".WKKKKKWWKKKKKW.", ".WKKKKKWWKKKKKW.",
    ".WWKKKWWWWKKKWW.", "..WWWWWKKWWWWW..", "...WWWWWWWWWW...", "....WWWWWWWW....",
    "....WKWKKWKW....", "....WWWWWWWW....", ".....WWWWWW.....", "................" },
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

// ---------------------------------------------------------------------
//  Dessin net à toutes les tailles (24 déc.) : les cases ne sont plus des
//  carrés. Quand deux voisines qui se touchent par un coin ont la même
//  couleur, le coin est coupé en biais : les escaliers deviennent des
//  pentes. Et le bord entre deux couleurs est lissé (2 x 2 points).
//  La grille (contour compris) d'un personnage est calculée une fois.
// ---------------------------------------------------------------------
struct GrillePerso {
  static const int C = 22;                 // 16 cases, 1 de contour et 2 de marge de chaque côté
  int id = -1;
  uint32_t vu = 0;
  char l[C][C];                            // '#' = contour, '.' = vide
  bool uni[C][C];                          // les 8 voisines sont pareilles : rien à lisser
  uint8_t coupe[C][C];                     // coins coupés en biais : 1 haut gauche, 2 haut droit, 4 bas gauche, 8 bas droit
  void remplir(uint8_t p) {
    id = p;
    const char* const* d = PERSOS[p < PERSO_NB ? p : 0];
    auto brut = [&](int x, int y) { return ((unsigned)x < 16 && (unsigned)y < 16) ? d[y][x] : '.'; };
    bool contour = p != PERSO_FAISCEAU;
    for (int y = 0; y < C; y++) for (int x = 0; x < C; x++) {
      int X = x - 3, Y = y - 3;
      char c = brut(X, Y);
      if (c == '.' && contour && (brut(X - 1, Y) != '.' || brut(X + 1, Y) != '.' || brut(X, Y - 1) != '.' || brut(X, Y + 1) != '.')) c = '#';
      l[y][x] = c;
    }
    for (int y = 0; y < C; y++) for (int x = 0; x < C; x++) {
      bool u = true;
      for (int j = -1; j <= 1 && u; j++) for (int i = -1; i <= 1; i++) {
        int a = x + i, b = y + j;
        if (((unsigned)a < (unsigned)C && (unsigned)b < (unsigned)C ? l[b][a] : '.') != l[y][x]) { u = false; break; }
      }
      uni[y][x] = u;
      uint8_t k = 0;
      if (!u && x > 0 && y > 0 && x < C - 1 && y < C - 1) for (int q = 0; q < 4; q++) {
        const int ix = q & 1 ? 1 : -1, iy = q & 2 ? 1 : -1;
        const char h = l[y][x + ix];
        // les deux voisines de ce coin sont pareilles, et ce n'est ni un trait fin ni une pointe
        if (h == l[y + iy][x] && h != l[y][x] && l[y][x - ix] != h && l[y - iy][x] != h) k |= 1 << q;
      }
      coupe[y][x] = k;
    }
  }
};

// Les grilles des derniers personnages dessinés (jamais plus de 8 différents à la fois)
class CachePersos {
public:
  const GrillePerso* prendre(uint8_t id) {
    tour++;
    int vieux = 0;
    for (int i = 0; i < NB; i++) {
      if (g[i].id == id) { g[i].vu = tour; return &g[i]; }
      if (g[i].vu < g[vieux].vu) vieux = i;
    }
    g[vieux].remplir(id); g[vieux].vu = tour;
    return &g[vieux];
  }
private:
  static const int NB = 10;
  GrillePerso g[NB];
  uint32_t tour = 0;
};

// Prépare la rotation d'un personnage, puis donne la couleur d'un point
struct TracePerso {
  const GrillePerso* g = nullptr;
  float c = 1, s = 0, k = 1;
  bool miroir = false;
  TracePerso() {}
  // demi : demi-côté (pixels) ; miroir : regarde à gauche ; angle : en tours / 256
  TracePerso(const GrillePerso* grille, float demi, bool m, uint8_t angle) {
    g = grille;
    float a = angle * (6.2831853f / 256);
    c = angle ? cosf(a) : 1; s = angle ? sinf(a) : 0;
    k = 8.0f / (demi > 1 ? demi : 1); miroir = m;
  }
  // La lettre au point (x, y), en cases depuis le coin de la grille
  char lettre(float x, float y) const {
    const int C = GrillePerso::C;
    if (x < 1 || y < 1 || x >= C - 1 || y >= C - 1) return '.';
    int X = (int)x, Y = (int)y;
    char e = g->l[Y][X];
    const uint8_t cp = g->coupe[Y][X];
    if (!cp) return e;
    float fx = x - X, fy = y - Y;
    const int q = (fx < 0.5f ? 0 : 1) | (fy < 0.5f ? 0 : 2);               // le coin le plus proche
    if (!(cp >> q & 1)) return e;
    const char h = g->l[Y][X + (q & 1 ? 1 : -1)];
    float a = fx < 0.5f ? fx : 1 - fx, b = fy < 0.5f ? fy : 1 - fy;
    return a + b < 0.5f ? h : e;                                            // le coin est coupé en biais
  }
  static void couleur(char l, uint8_t& r, uint8_t& v, uint8_t& b) {
    if (l == '#') r = v = b = 0; else couleurPerso(l, r, v, b);
  }
  // Combien de points de suite, à partir de (dx, dy) et vers la droite, ont la même lettre l, sans bord
  // à lisser ? 0 : à détailler avec point(). '.' = vide.
  int suite(float dx, float dy, char& l) const {
    float x = (dx * c + dy * s) * k, y = (-dx * s + dy * c) * k, px = c * k, py = -s * k;
    if (miroir) { x = -x; px = -px; }
    x += 11; y += 11;
    const int C = GrillePerso::C;
    if (x < 1 || y < 1 || x >= C - 1 || y >= C - 1) return 0;
    const int X = (int)x, Y = (int)y;
    l = g->l[Y][X];
    float n = 1000;
    if (g->uni[Y][X]) {
      if (px > 1e-4f) n = (X + 1 - x) * inverse_(px); else if (px < -1e-4f) n = (x - X) * inverse_(-px);
      if (py > 1e-4f || py < -1e-4f) { const float m = py > 0 ? (Y + 1 - y) * inverse_(py) : (y - Y) * inverse_(-py); if (m < n) n = m; }
      return n < 1 ? 1 : (n > 500 ? 500 : (int)n);
    }
    if (s != 0) return 0;
    // Case droite : le milieu est uni ; on s'arrête avant les coins coupés et les bords
    const float q = k * 0.26f, fx = x - X, fy = y - Y;
    if (fy < q || fy > 1 - q) return 0;
    const uint8_t cp = g->coupe[Y][X];
    float a = q, b = 1 - q;
    if (cp & 3) { const float e = 0.5f - fy + 2 * q; if (cp & 1 && e > a) a = e; if (cp & 2 && 1 - e < b) b = 1 - e; }
    if (cp & 12) { const float e = fy - 0.5f + 2 * q; if (cp & 4 && e > a) a = e; if (cp & 8 && 1 - e < b) b = 1 - e; }
    if (fx < a || fx > b) return 0;
    n = (px > 0 ? b - fx : fx - a) * inverse_(k);
    return 1 + (int)n;
  }
  static inline float inverse_(float x) {                    // 1 / x, un peu en dessous (la division est lente sur l'ESP32)
    union { float f; uint32_t i; } u = { x };
    u.i = 0x7EF311C7u - u.i;
    float y = u.f; y = y * (2 - x * y); y = y * (2 - x * y);
    return y * 0.9999f;
  }
  // Renvoie la couverture du point : 0 (vide) à 4 (plein)
  int point(float dx, float dy, uint8_t& r, uint8_t& v, uint8_t& b) const {
    float x = (dx * c + dy * s) * k, y = (-dx * s + dy * c) * k;
    if (miroir) x = -x;
    x += 11; y += 11;
    const int C = GrillePerso::C;
    if (x < 1 || y < 1 || x >= C - 1 || y >= C - 1) return 0;
    int X = (int)x, Y = (int)y;
    if (g->uni[Y][X]) { char l = g->l[Y][X]; if (l == '.') return 0; couleur(l, r, v, b); return 4; }
    float q = k * 0.25f;
    char l[4] = { lettre(x - q, y - q), lettre(x + q, y - q), lettre(x - q, y + q), lettre(x + q, y + q) };
    if (l[0] == l[1] && l[1] == l[2] && l[2] == l[3]) { if (l[0] == '.') return 0; couleur(l[0], r, v, b); return 4; }
    int n = 0, R = 0, V = 0, B = 0;
    for (char m : l) if (m != '.') { uint8_t a, d, e; couleur(m, a, d, e); R += a; V += d; B += e; n++; }
    if (!n) return 0;
    r = R / n; v = V / n; b = B / n;
    return n;
  }
};
