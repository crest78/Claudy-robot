@echo off
rem Envoie le paquet de bruitages au cerveau par Wi-Fi (il les garde, même après une mise à jour du firmware).
rem   envoyer_sons.bat                -> claudy.local (sur la box)
rem   envoyer_sons.bat 192.168.100.164  -> sur le Wi-Fi « Claudy robot »
set ADR=%1
if "%ADR%"=="" set ADR=claudy.local
curl.exe -f -F "paquet=@%~dp0claudy_sons.pak" http://%ADR%/bruit/paquet && echo. && echo Sons envoyes : Claudy doit dire « tadaa » !
