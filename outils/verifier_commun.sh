#!/bin/sh
# Vérifie que les messages ESP-NOW communs sont identiques ici et dans le panneau (sous-module panneau/).
# Avec --copier : recopie la version de Claudy-robot (la référence) dans panneau/.
ICI="$(cd "$(dirname "$0")/.." && pwd)"
REF="$ICI/firmware/commun"; PAN="$ICI/panneau/firmware/commun"
[ -f "$PAN/claudy_messages.h" ] || { echo "Sous-module panneau absent : git submodule update --init"; exit 1; }
ok=1
for f in claudy_messages.h claudy_envoi.h; do
  if cmp -s "$REF/$f" "$PAN/$f"; then echo "$f : identique"
  else echo "$f : DIFFÉRENT"; ok=0; [ "$1" = "--copier" ] && cp "$REF/$f" "$PAN/$f" && echo "  -> recopié dans panneau/ (à commiter dans dalle-led-)"; fi
done
grep -h "define CLAUDY_MESSAGES_REVISION" "$REF/claudy_messages.h" "$PAN/claudy_messages.h"
[ $ok = 1 ]
