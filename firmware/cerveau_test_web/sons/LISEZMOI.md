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

`fabriquer_voix.py` (Python 3 seul) demande 20 courtes phrases à la voix « Leda » de Google
(Gemini TTS, offre gratuite), sans accent, et les ajoute aux bruitages sous les noms `v_…`
(v_coucou, v_peur, v_rire, v_chatouille…). Résultat : `claudy_sons_voix.pak`, envoyé au
cerveau avec `--envoyer claudy.local`. La clé Google se met dans `cle_gemini.txt` (jamais
versionné). La caméra les utilise dans ses réactions ; si le cerveau ne les a pas, elle joue
le bruitage le plus proche.

## La voix de Claudy : Fenrir, sans compression (22 déc.)

Matt trouvait la voix trop robotique. Les 20 phrases sont refaites avec la voix « Fenrir » (un garçon
narquois) et rangées en PCM 16 bits 48 kHz, sans compression, dans la flash du cerveau au-delà de 4 Mo
(carte N16R8, table des partitions inchangée). Le cerveau les joue avant les phrases compressées
ci-dessus, qui ne servent plus que de secours.

- `claudy_voix.pcmpak` : le paquet prêt à envoyer :
  `curl -F paquet=@claudy_voix.pcmpak http://claudy.local/bruit/voix`. Il reste dans la carte quand on
  met à jour le programme.
- `fabriquer_phrases.py [--envoyer adresse]` : refait les phrases (numpy + clé Google), nettoie le son
  (coupe-bas 350 Hz, car le petit haut-parleur déforme en dessous) et relit la carte après l'envoi.
- Contrôle : `GET /bruit/voix/somme?n=<taille du paquet>` donne la somme de ce qui est en flash.
- L'auréole se fige pendant qu'il parle : son rafraîchissement toutes les 25 ms s'entendait
  (`/led?son=1` remet l'ancien comportement jusqu'au redémarrage).
