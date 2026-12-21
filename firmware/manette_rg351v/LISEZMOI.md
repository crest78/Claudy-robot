# Manette Claudy sur la RG351V

La console devient une manette Wi-Fi : l'image de la caméra de Claudy en grand, son humeur et le radar en haut, et à quoi sert chaque bouton en bas. **Rien à reflasher sur Claudy.** La manette cherche toute seule chaque carte, d'abord sur la box « Matt » (cerveau 192.168.100.164, base .121, caméra .176), puis sur le Wi-Fi de secours « Claudy robot ».

## Les boutons

| Bouton | Ce que fait Claudy |
|---|---|
| Stick | Les yeux suivent le stick, vers le haut les deux bras se lèvent (cou et tête retirés tant que le servo de tête est cassé : voir `STICK_SERVOS` en haut du script) |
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
2. **Wi-Fi** (intégré à la V) : Options → Wi-Fi, choisir ta box d'abord (pour l'étape 3).
3. **Installer pygame** : Options → *Enable Remote Services*, puis depuis le PC : `ssh ark@<ip de la console>` (mot de passe `ark`) et taper :
   `sudo apt update && sudo apt install -y python3-pygame`
4. **Copier les 2 fichiers** `Claudy.sh` et `claudy_manette.py` dans le dossier `ports` de la carte (`/roms/ports/`, ou `/roms2/ports/` si tu as 2 cartes). Via le partage réseau Windows `\\<ip>\roms` ou en mettant la carte dans le PC.
5. **Wi-Fi** : la console reste sur ta box « Matt », comme Claudy. Hors de la maison : Options → Wi-Fi → « Claudy robot » (`claudy1234`), la manette bascule toute seule.
6. Menu **Ports → Claudy**. C'est parti 😈

## Si quelque chose cloche

- **Un bouton fait autre chose que prévu** : appuie dessus, son numéro s'affiche en bas à droite (« btn 3 »). Change le numéro dans `BOUTONS` tout en haut de `claudy_manette.py`.
- **« caméra : je la cherche »** ou **« cerveau injoignable »** : la console et Claudy ne sont pas sur le même Wi-Fi, ou l'adresse a changé dans la box. Ajoute la nouvelle adresse en tête de `ADRESSES` en haut du script.
- **Rien ne s'ouvre** : le message d'erreur est dans `/tmp/claudy_manette.log` sur la console.
- L'image vient photo par photo (environ 3 à 6 images par seconde), c'est normal : assez pour voir qui est devant la porte.
