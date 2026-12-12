@echo off
rem ====================================================================
rem  Claudy : compile (et envoie) le firmware de l'ESP32 de la base roulante
rem    compiler_arduino_cli.bat              -> compile pour un ESP32 classique
rem    compiler_arduino_cli.bat COM5         -> compile et envoie sur COM5
rem    compiler_arduino_cli.bat COM5 s3      -> idem pour un ESP32-S3 DevKitC-1
rem  Installe au besoin le coeur ESP32 2.0.17 (rien d'autre : WebServer et Preferences y sont).
rem ====================================================================
setlocal
cd /d "%~dp0"
set PORT=%1
set NOM=claudy_base_roues
set SK=%TEMP%\%NOM%\%NOM%
if not exist "%SK%" mkdir "%SK%"
echo // le programme est dans main.cpp> "%SK%\%NOM%.ino"
copy /Y src\*.* "%SK%" >nul
copy /Y ..\commun\*.h "%SK%" >nul

set URL=https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core update-index --additional-urls %URL%
arduino-cli core install esp32:esp32@2.0.17 --additional-urls %URL% || exit /b 1

set FQBN=esp32:esp32:esp32
if /i "%2"=="s3" set FQBN=esp32:esp32:esp32s3

if "%PORT%"=="" (
  arduino-cli compile -b %FQBN% "%SK%"
) else (
  arduino-cli compile -b %FQBN% --upload -p %PORT% "%SK%"
)
