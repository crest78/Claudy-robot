@echo off
rem ====================================================================
rem  Claudy : compile (et envoie) le cerveau (page de test, appli, servos via l'ESP du corps)
rem    compiler_arduino_cli.bat COM13  -> compile et envoie sur COM13
rem    compiler_arduino_cli.bat        -> compile seulement
rem ====================================================================
setlocal
cd /d "%~dp0"
set PORT=%1
rem messages ESP-NOW partagés (visages) : copie fraîche de firmware\commun
copy /Y ..\commun\claudy_envoi.h src\commun\ >nul
copy /Y ..\commun\claudy_canal.h src\commun\ >nul
copy /Y ..\commun\claudy_messages.h src\commun\ >nul
copy /Y ..\commun\claudy_maj.h src\commun\ >nul
copy /Y ..\commun\claudy_serveur.h src\commun\ >nul
copy /Y ..\commun\claudy_pause.h src\commun\ >nul
copy /Y ..\commun\claudy_box.h src\commun\ >nul
copy /Y ..\commun\claudy_corps.h src\commun\ >nul
copy /Y ..\commun\claudy_jeu.h src\commun\ >nul
copy /Y ..\commun\styles_visage.h src\commun\ >nul
copy /Y ..\commun\claudy_lumieres.h src\commun\ >nul
copy /Y ..\commun\jeux.h src\commun\ >nul
set URL=https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core update-index --additional-urls %URL%
arduino-cli core install esp32:esp32@2.0.17 --additional-urls %URL% || exit /b 1
arduino-cli lib install "FastLED@3.7.8" || exit /b 1
set FQBN=esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi
if "%PORT%"=="" (
  arduino-cli compile -b %FQBN% .
) else (
  arduino-cli compile -b %FQBN% --upload -p %PORT% .
  arduino-cli monitor -p %PORT% -c baudrate=115200
)
