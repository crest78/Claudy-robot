# Alim de bureau de Claudy (Mean Well S-100F-5, 5 V 20 A)

Pour Claudy posé sur le bureau. Quand il est sur sa base roulante, c'est l'alim 24 V de la remorque qui sert.

## Pièce
`capot_alim_bureau_GRIS.stl` (~65 g) : un capot qui s'enfile sur le bout bornier de l'alim (15 mm de recouvrement, à coller) et qui cache tout le 230 V.
- Cotes : 200 × 100 × 38 mm (mesures de matt ; plan Mean Well : 199 × 98 × 38, case 902).
- Impression : PETG de préférence (sinon du PLA, car l'alim chauffe peu à faible charge). Face avant sur le plateau, sans supports.
- Face avant, côté L/N : trou Ø10 pour un câble secteur fixe 3G1,5. À l'intérieur, un passage pour un **collier de serrage** (serre-câble anti-arrachement).
- Côté +V (v1.18, « tout en XT30 ») : **cordon fixe** 2 × 1,5 mm² (Ø ≤ 7) par un trou Ø7,4, tenu par un collier dans le passant du fond, terminé par une **fiche XT30 femelle** qui se branche dans la prise XT30 du socle de Claudy (la même que le cordon de la base roulante).

## Câblage
- Secteur : brun → **L**, bleu → **N**, vert/jaune → **⏚** (obligatoire, le capot métal est relié à la terre).
- 5 V : **+V** → **fusible 5 A** (porte-fusible en ligne, dans le capot) → fil rouge du cordon → **+** de la XT30 (repère « + » moulé sur la fiche) ; **COM (−V)** → fil noir → **−** de la XT30.
- Régler l'ADJ (si besoin) **avant** de coller le capot. Pas d'interrupteur : une multiprise avec interrupteur suffit.
- ⚠️ 230 V : faire vérifier le câblage par quelqu'un de compétent avant le premier branchement. Ne jamais ouvrir le capot sous tension.
