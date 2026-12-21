# Bruitages de Claudy

87 sons **100 % originaux** (cris, rires, bêtises, et un son par animation des yeux),
fabriqués de toutes pièces par `fabriquer_sons.py` (synthèse : aucune voix ni aucun
échantillon de quelqu'un d'autre, donc libres de droits).

- `claudy_sons.pak` : tous les sons en un paquet (16 kHz, IMA ADPCM, ~1,2 Mo), écrit tel quel
  dans la partition « spiffs » du cerveau (1,4 Mo, inutilisée avant).
- Envoi par Wi-Fi : `envoyer_sons.bat` (ou `curl -F paquet=@claudy_sons.pak http://claudy.local/bruit/paquet`).
  Le paquet reste dans la carte quand on met à jour le firmware.
- Refaire les sons : `python fabriquer_sons.py` (numpy, scipy) → `fichiers/*.ima`, `apercu/*.wav` (pour écouter sur le PC) et le paquet.

Les sons des animations sont calés sur le timing des yeux (`yeux/src/animations.h`,
`commun/voyages.h`) : « atchoum » à 1,5 s quand les yeux se ferment, « gloups » à 4,3 s
quand la bouche avale la balle, le résultat du jackpot (calculé avec la même graine que
les yeux), le morse bipé en même temps que les clignements…

Dans l'appli : onglet **🤪 Bruits**. Adresses du cerveau : voir `bruitages.h`.

## Phrases dites par une vraie voix (21 déc.)

`fabriquer_voix.py` (Python 3 seul) demande 20 courtes phrases à la voix « Puck » de Google
(Gemini TTS, offre gratuite), sans accent, et les ajoute aux bruitages sous les noms `v_…`
(v_coucou, v_peur, v_rire, v_chatouille…). Résultat : `claudy_sons_voix.pak`, envoyé au
cerveau avec `--envoyer claudy.local`. La clé Google se met dans `cle_gemini.txt` (jamais
versionné). La caméra les utilise dans ses réactions ; si le cerveau ne les a pas, elle joue
le bruitage le plus proche.
