# Télécommande de poche de Claudy (M5StickC Plus2)

Le M5StickC Plus2 pilote les yeux de Claudy par ESP-NOW, sans fil et sans box. Il utilise les mêmes messages que le futur cerveau (`../commun/claudy_messages.h`). Le jour où le cerveau existera, les deux pourront parler aux yeux en même temps.

## Flasher (sans rien installer)

> Le `.bin` de `binaires/` est la **version 1.3** (avec le mode VISAGES). Il a été compilé avec arduino-cli
> (cœur esp32 2.0.17, M5Unified 0.3.1) et n'a pas encore été essayé sur le Stick.

1. Branche le M5StickC Plus2 en USB-C sur le PC.
2. Ouvre https://espressif.github.io/esptool-js/ dans Chrome ou Edge, puis clique **Connect** et choisis le port COM du Stick.
   Si aucun port n'apparaît, installe le pilote USB **CH9102** (on le trouve sur le site de M5Stack).
3. Mets l'adresse **0x0** (pas 0x1000, qui est proposé par défaut) et choisis `binaires/claudy_telecommande.bin`, puis **Program**.
4. Une fois que c'est fini, appuie sur le bouton **PWR** (sur le côté gauche) pour redémarrer.

Ce flash remplace le programme d'usine du Stick. On peut le remettre quand on veut avec M5Burner.

## Les boutons

| Bouton | Effet |
|---|---|
| **B** (côté droit) | mode suivant (appui long : mode précédent) |
| **A** (le gros bouton M5) | action du mode, voir ci-dessous |
| **PWR** (côté gauche) | appui court : couper ou remettre le son ; 2 s : allumer ; 6 s : éteindre |

| Mode | A (appui court) | A (appui long) |
|---|---|---|
| **HUMEURS** | humeur suivante (neutre, content, triste, fâché, surpris, endormi, curieux), envoyée tout de suite | démo : Claudy vit sa vie tout seul |
| **ANIMATIONS** | animation suivante, jouée tout de suite (25 animations : pompette, amoureux, hoquet, atchoum…). Le panneau LED la joue aussi, en grand | arrêter l'animation |
| **PANNEAU** | scène suivante du panneau LED : Auto, Visage, Horloge, Aquarium, Pong, Message, Fête (envoyée tout de suite) | dépend de la scène : luminosité (Auto, Visage, Aquarium), renvoyer l'heure (Horloge), nouvelle partie (Pong), message suivant (Message), fête suivante (Fête) |
| **REGARD** | recentrer (la position actuelle devient « tout droit ») | inverser le sens si les yeux partent à l'envers |
| **PARLER** | garder A enfoncé et parler : les yeux écoutent, puis réfléchissent | |
| **TÉLÉ** | marche/arrêt de la télé par infrarouge | changer de marque (Toutes, Samsung, LG, Philips, Sony, Panasonic) |
| **VISAGES** | style de visage suivant (yeux + bouche : Néon, Dessin animé, Pixel 8 bits, Matrice LED, Robot...) | style précédent |

**Dans tous les modes, si tu secoues la télécommande, Claudy a le tournis.**

**Pong** (mode PANNEAU, scène Pong) : penche la télécommande vers l'avant ou vers l'arrière pour monter ou descendre la raquette de Claudy. Pixel joue la raquette d'en face. Si la raquette part à l'envers, utilise « A long » en mode REGARD (Haut/bas inversé), ça vaut aussi pour le Pong.

**Messages perso** : la liste est en haut de `src/main.cpp` (tableau `MESSAGES`), ajoute les tiens (64 caractères max).

## L'heure

Le Stick a une horloge (RTC) qui continue de tourner quand il est éteint. Il envoie l'heure au panneau LED et aux yeux à l'allumage puis toutes les minutes : c'est ce qui permet au panneau d'afficher l'horloge, de dormir la nuit et de fêter Noël, Halloween ou l'anniversaire de Claudy.

- Quand tu compiles et flashes avec PlatformIO, le Stick se met tout seul à l'heure de la compilation (à une minute près).
- Pour la corriger : moniteur série (115200), tape `T2026-12-24 18:30` puis Entrée.
- Le panneau garde l'heure tout seul une fois reçue, même si le Stick s'éteint ensuite.

L'écran montre un petit Claudy qui imite ce que font les yeux. En mode REGARD, ses yeux suivent l'inclinaison. Le buzzer fait un bip différent pour chaque humeur.

L'écran baisse après 45 s sans rien faire (le premier appui le rallume seulement), et le Stick s'éteint tout seul après 5 min pour ménager sa petite batterie. Pour le rallumer, appuie sur PWR.

## Ce qui attend le cerveau

- **Micro (mode PARLER)** : la voix est déjà enregistrée (16 kHz, jusqu'à 8 s). Le format pour l'envoyer au cerveau est prêt (`ClaudyAudioPaquet`, magic 0xC6). L'envoi est coupé pour l'instant : il faut mettre `ENVOYER_AUDIO` à 1 quand le cerveau saura recevoir la voix.
- **Événements** : à l'allumage, au début et à la fin de la parole, et quand on secoue, la télécommande envoie un `ClaudyTelecoMsg` (magic 0xC5, avec la batterie). Les yeux et le panneau l'ignorent.
- **Infrarouge** : il ne fait que marche/arrêt pour l'instant. On pourra ajouter d'autres touches dans `src/tele_ir.h`.

## Compiler soi-même

Avec PlatformIO, il suffit de lancer `pio run -t upload`. Avec arduino-cli, lance `compiler_arduino_cli.bat COM7`. Les deux utilisent le cœur ESP32 2.0.17 (le même que les yeux), M5Unified 0.3.1 et IRremoteESP8266.

Le canal ESP-NOW se règle tout seul : la télécommande suit le cerveau sur le canal de son Wi-Fi, et les yeux restent avec elle quand le cerveau est éteint (canal 11). Le canal s'affiche en bas de l'écran ; `c` au moniteur série en dit plus.
