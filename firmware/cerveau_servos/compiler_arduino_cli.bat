@echo off
rem ====================================================================
rem  Claudy : compile (et envoie) le test des servos sur le cerveau
rem    compiler_arduino_cli.bat COM5   -> compile et envoie sur COM5
rem    compiler_arduino_cli.bat        -> compile seulement
rem  Installe au besoin le coeur ESP32 2.0.17 et les 2 bibliotheques.
rem ====================================================================
setlocal
cd /d "%~dp0"
set PORT=%1
set URL=https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core update-index --additional-urls %URL%
arduino-cli core install esp32:esp32@2.0.17 --additional-urls %URL% || exit /b 1
arduino-cli lib install "Adafruit PWM Servo Driver Library" "ESP32Servo" || exit /b 1
set FQBN=esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi
if "%PORT%"=="" (
  arduino-cli compile -b %FQBN% .
) else (
  arduino-cli compile -b %FQBN% --upload -p %PORT% .
  arduino-cli monitor -p %PORT% -c baudrate=115200
)
