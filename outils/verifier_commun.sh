#!/bin/sh
# Vérifie que les messages ESP-NOW communs sont identiques ici et dans les sous-modules
# panneau/ (dalle-led-), deplacement/ (robot-claudy-deplacement) et voix/ (claudy-voix).
# Avec --copier : recopie la version de Claudy-robot (la référence) dans les sous-modules.
ICI="$(cd "$(dirname "$0")/.." && pwd)"
REF="$ICI/firmware/commun"
ok=1
verifier() {   # $1 = sous-module, puis la liste des fichiers
  SM="$1"; shift; DST="$ICI/$SM/firmware/commun"
  if [ ! -f "$DST/claudy_messages.h" ]; then
    echo "Sous-module $SM absent : git submodule update --init"; ok=0; return
  fi
  for f in "$@"; do
    if cmp -s "$REF/$f" "$DST/$f"; then echo "$SM/$f : identique"
    else echo "$SM/$f : DIFFÉRENT"; ok=0; [ "$ARG" = "--copier" ] && cp "$REF/$f" "$DST/$f" && echo "  -> recopié (à commiter dans le dépôt de $SM)"; fi
  done
  grep -h "define CLAUDY_MESSAGES_REVISION" "$DST/claudy_messages.h"
}
ARG="$1"
grep -h "define CLAUDY_MESSAGES_REVISION" "$REF/claudy_messages.h"
verifier panneau claudy_messages.h claudy_envoi.h claudy_canal.h
verifier deplacement claudy_messages.h claudy_envoi.h claudy_canal.h claudy_roues.h claudy_maj.h
verifier voix claudy_messages.h claudy_envoi.h claudy_canal.h
[ $ok = 1 ]
