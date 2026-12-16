> ⚠️ **OBSOLÈTE** (écrit pour la v1.16) : pour la réimpression, suivre `docs/v1_18_reimpression_finale.md`.

# Montage de la tête de Claudy (v1.12b)

Version PDF : `cad/notice/montage_tete.pdf`. Matériel : servo MG90S (S1) et son palonnier simple, 2 vis d'origine du MG90S (servo), 12 vis M2×5 (4 par œil, 4 pour la bouche, dans les entretoises laiton), 1 vis M3×40, 4 fils de 40 cm (yeux, enfichés dans le connecteur du dos), 2 fils de 40 cm (bouche), un domino.

## 1. Prépare le servo de tête

![1. Prépare le servo de tête](montage_tete/etape_1.png)

- Mets le servo S1 au centre (90°) avec ton testeur ou le programme.
- Visse le palonnier simple, bras vers le bas, avec la petite vis du servo.

## 2. Glisse le servo dans la coque

![2. Glisse le servo dans la coque](montage_tete/etape_2.png)

- Coque posée sur la table, avant en bas, arrière ouvert vers toi.
- Glisse S1 par l'arrière : la patte du bas passe sous la griffe jusqu'à la butée.
- Une vis d'origine du MG90S dans la patte du haut, et une dans la patte du bas à travers la griffe (v1.12d). Tournevis court ou embout seul : on vise le long de la tête.

## 3. Pose la tête sur le cou

![3. Pose la tête sur le cou](montage_tete/etape_3.png)

- Cou droit, tête bien horizontale : descends-la d'aplomb.
- Le palonnier tombe dans la fente du poteau, l'axe gauche entre dans le palier en U.
- Rien à visser ici.

## 4. Verrouille la tête

![4. Verrouille la tête](montage_tete/etape_4.png)

- Par l'arrière ouvert : une vis M3×40 dans le trou sous l'axe gauche.
- Serre sans forcer : elle ferme le palier, la tête ne peut plus se soulever.

## 5. Écrans dans le visage (pièce à part)

![5. Écrans dans le visage (pièce à part)](montage_tete/etape_5.png)

- Bouche : soude d'abord 2 fils (rouge 5 V, noir masse) sur ses broches VBUS et GND. Yeux : fil étamé enfiché dans les trous VBUS et GND du connecteur du dos, une goutte de colle (jamais BAT).
- Yeux : par l'AVANT, USB-C en bas. Bouche : par l'AVANT aussi, USB-C à droite vu de face. Pousse jusqu'à ce que les entretoises laiton touchent les bras.
- Retourne le visage : 4 vis M2×5 par écran, par l'arrière, en croix, sans forcer (12 vis en tout).

## 6. Le cerveau

![6. Le cerveau](montage_tete/etape_6.png)

- Glisse la carte ESP32 par l'arrière dans ses 2 rails, broches vers le haut.
- Relie les fils 5 V et masse au domino, le signal du servo S1 au cerveau (voir le plan de câblage).

## 7. Clipse le visage sur la tête

![7. Clipse le visage sur la tête](montage_tete/etape_7.png)

- Passe les fils des écrans vers l'arrière, puis pousse le visage tout droit : 6 clips claquent.
- Pour le retirer : un tournevis plat dans l'encoche du haut ou du bas, et tire.

## 8. Ferme le dos

![8. Ferme le dos](montage_tete/etape_8.png)

- Le dos (avec le haut-parleur et l'ampli) se pose sur ses 4 aimants.
- Les USB-C du cerveau restent accessibles par la fenêtre du dos.

## 9. Plan de câblage

![Câblage](montage_tete/cablage_tete.png)

- Alimentation en étoile : tout le 5 V et la masse partent du même domino.
- Yeux : fil étamé enfiché dans les trous VBUS et GND du connecteur 2×7 du dos (jamais BAT), rien à souder sur l'œil. Bouche : 2 fils sur VBUS + GND.
- Pour reprogrammer un écran : robot débranché, puis branche le PC sur son USB-C.
