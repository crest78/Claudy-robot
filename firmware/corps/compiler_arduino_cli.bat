@echo off
rem ====================================================================
rem  Claudy : compile (et envoie) l'ESP du corps (ESP32 DevKit classique, socle)
rem    compiler_arduino_cli.bat COM15  -> compile et envoie sur COM15
rem    compiler_arduino_cli.bat        -> compile seulement
rem ====================================================================
setlocal
cd /d "%~dp0"
set PORT=%1
copy /Y ..\commun\claudy_messages.h src\commun\ >nul
copy /Y ..\commun\claudy_corps.h src\commun\ >nul
copy /Y ..\commun\claudy_maj.h src\commun\ >nul
copy /Y ..\commun\claudy_pause.h src\commun\ >nul
copy /Y ..\commun\claudy_box.h src\commun\ >nul
copy /Y ..\commun\claudy_lumieres.h src\commun\ >nul
copy /Y ..\commun\jeux.h src\commun\ >nul
copy /Y ..\commun\claudy_jeu.h src\commun\ >nul
copy /Y ..\commun\styles_visage.h src\commun\ >nul
set URL=https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core update-index --additional-urls %URL%
arduino-cli core install esp32:esp32@2.0.17 --additional-urls %URL% || exit /b 1
arduino-cli lib install "FastLED@3.7.8" || exit /b 1
set FQBN=esp32:esp32:esp32
if "%PORT%"=="" (
  arduino-cli compile -b %FQBN% .
) else (
  arduino-cli compile -b %FQBN% --upload -p %PORT% .
  arduino-cli monitor -p %PORT% -c baudrate=115200
)
