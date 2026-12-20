#!/bin/bash
# À copier dans /roms/ports/ (ou /roms2/ports/) de la RG351V sous ArkOS.
# Il apparaît dans le menu « Ports » sous le nom « Claudy ».
cd "$(dirname "$0")"
python3 ./claudy_manette.py > /tmp/claudy_manette.log 2>&1
