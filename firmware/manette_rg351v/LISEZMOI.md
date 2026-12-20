# Manette Claudy sur la RG351V

La console devient une manette Wi-Fi : l'image de la caméra de Claudy en grand, son humeur et le radar en haut, et à quoi sert chaque bouton en bas. **Rien à reflasher sur Claudy** : la manette utilise les adresses que l'appli iPhone utilise déjà.

## Les boutons

| Bouton | Ce que fait Claudy |
|---|---|
| Stick | Tourne le cou et la tête, les yeux suivent (mode marionnette) |
| Croix | Fait rouler la base (R2 tenu = plus vite) ; on lâche = stop |
| A / B / X / Y | Content / Surpris + bip / Colère / Pompette |
| L1 / R1 | Son « coucou » / Clin d'œil |
| **L2** | **TROLL** : fixe la personne, silence 2 s, puis sursaute avec l'alarme |
| START | STOP tout (base, servos, son) |
| SELECT | Regard libre, visage neutre |
| SELECT + START | Quitter |

En haut à droite : « RADAR : 1 personne à 1,4 m » en rouge quand quelqu'un est devant lui.

## Installation (une seule fois, ~20 min)

1. **Mettre ArkOS** sur une bonne carte microSD (image « RG351V » sur github.com/christianhaitian/arkos, flashée avec Rufus ou Win32 Disk Imager), dans le slot **TF1**.
2. **Wi-Fi** : brancher un dongle Wi-Fi USB si ta V n'en a pas (la RG351V a le Wi-Fi intégré), puis Options → Wi-Fi : choisir ta box d'abord (pour l'étape 3).
3. **Installer pygame** : Options → *Enable Remote Services*, puis depuis le PC : `ssh ark@<ip de la console>` (mot de passe `ark`) et taper :
   `sudo apt update && sudo apt install -y python3-pygame`
4. **Copier les 2 fichiers** `Claudy.sh` et `claudy_manette.py` dans le dossier `ports` de la carte (`/roms/ports/`, ou `/roms2/ports/` si tu as 2 cartes). Via le partage réseau Windows `\\<ip>\roms` ou en mettant la carte dans le PC.
5. **Wi-Fi de Claudy** : allumer Claudy (base + cerveau + caméra), puis sur la console Options → Wi-Fi → **« Claudy robot »**, mot de passe `claudy1234`.
6. Menu **Ports → Claudy**. C'est parti 😈

## Si quelque chose cloche

- **Un bouton fait autre chose que prévu** : appuie dessus, son numéro s'affiche en bas à droite (« btn 3 »). Change le numéro dans `BOUTONS` tout en haut de `claudy_manette.py`.
- **« caméra : en attente »** : la caméra doit être sur « Claudy robot » en 192.168.4.201 (voir `firmware/camera/LISEZMOI.md`).
- **« cerveau injoignable »** : le cerveau n'est pas sur « Claudy robot » (base éteinte ?).
- **Rien ne s'ouvre** : le message d'erreur est dans `/tmp/claudy_manette.log` sur la console.
- L'image vient photo par photo (environ 3 à 6 images par seconde), c'est normal : assez pour voir qui est devant la porte.
