# Mettre à jour Claudy par Wi-Fi (sans câble)

Toutes les cartes avaient déjà 2 emplacements de programme (OTA) dans leur mémoire : pas besoin d'effacer ni de changer la table des partitions.

## 1. Un DERNIER flash USB, une seule fois par carte

Les programmes actuels ne savent pas encore recevoir par Wi-Fi. Il faut donc écrire une dernière fois, au câble, le nouveau fichier de chaque carte. **Tous à l'adresse 0x10000** (esptool-js dans Chrome) : les réglages et le Wi-Fi restent dans la carte.

| Carte | Fichier | Dossier |
|---|---|---|
| Cerveau | `claudy_cerveau_0x10000.bin` | `1_ACTUEL/firmwares/claudy_test_web/` |
| Base roulante | `claudy_base_0x10000.bin` | `1_ACTUEL/firmwares/base_roulante/` |
| Œil gauche | `claudy_oeil_gauche_0x10000.bin` | `1_ACTUEL/firmwares/claudy_wled/` |
| Œil droit | `claudy_oeil_droit_0x10000.bin` | `1_ACTUEL/firmwares/claudy_wled/` |
| Bouche | `claudy_bouche_0x10000.bin` | `1_ACTUEL/firmwares/claudy_wled/` |
| Télécommande | `claudy_telecommande_0x10000.bin` | `1_ACTUEL/firmwares/claudy_wled/` |
| Caméra (neuve) | `claudy_camera_COMPLET_0x0.bin` à **0x0** | `1_ACTUEL/firmwares/camera/` |

Yeux, bouche, télécommande : avant, on les flashait à 0x0 avec un fichier complet (ça effaçait leurs réglages). Maintenant c'est 0x10000 comme le cerveau.

## 2. Ensuite, tout se fait depuis l'appli

1. iPhone (ou PC) sur le Wi-Fi **Claudy robot**, appli ouverte (http://192.168.100.1).
2. Onglet ⚙️ **Réglages** → **🔄 Mettre à jour une carte**.
3. Choisis le fichier `…_0x10000.bin` : l'appli devine la carte d'après le nom.
4. **Envoyer**. La barre se remplit, la carte redémarre sur le nouveau programme.

- Cerveau, base, caméra : ils sont déjà sur le Wi-Fi, l'envoi part tout de suite.
- Yeux, bouche, télécommande (ESP-NOW seulement) : l'appli demande au cerveau (ou à la base) de les réveiller. La carte rejoint « Claudy robot » à son adresse fixe, son écran montre la mise à jour (anneau bleu puis vert sur les yeux, barre sur la bouche et la télécommande), puis elle redémarre normalement. Sans fichier pendant 10 minutes, elle redémarre seule.
- Sur PC : même chose dans le navigateur, sur le Wi-Fi « Claudy robot » → http://192.168.100.1.

Le cerveau a la même adresse à la maison et ailleurs : **http://192.168.100.164** (un seul raccourci iPhone).
Sur « Claudy robot », les adresses sont depuis le 22 déc. 2026 en 192.168.100.x (avant : 192.168.4.x). Les yeux, la bouche et la télécommande
programmés avant cette date se mettent à jour sur la box ; hors de la maison il faut d'abord leur nouvelle version.

Adresses : base 192.168.100.1, cerveau .164, caméra .201, œil gauche .211, œil droit .212, bouche .213, télécommande .214.

## Sécurité

- Chaque programme porte le nom de sa carte. Le fichier d'une autre carte, un fichier `COMPLET_0x0` ou un fichier coupé en route est **refusé** : l'ancien programme reste et la carte continue de marcher.
- Les réglages (NVS) ne sont jamais touchés.

## Si un jour on reflashe au câble

Après une mise à jour par Wi-Fi, la carte peut tourner sur son 2ᵉ emplacement. Un flash USB à 0x10000 seul ne serait alors pas pris en compte. Dans esptool-js, ajoute une 2ᵉ ligne : `retour_usb_0xe000.bin` à l'adresse **0xe000** (dans `1_ACTUEL/firmwares/`). Les réglages restent.

## Pour les développeurs

- Code commun : `firmware/commun/claudy_maj.h` (routes `/maj`, `/maj/reveil`, mode station des cartes ESP-NOW, marqueur `@CLAUDY_CARTE=<nom>@` vérifié à la réception).
- Message ESP-NOW `ClaudyMajMsg` (magic 0xCD), révision 8 de `claudy_messages.h`.
- Le panneau garde sa propre mise à jour (WLED).
