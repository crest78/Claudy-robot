@echo off
rem ====================================================================
rem  Claudy : compile (et envoie) le firmware de la BOUCHE avec arduino-cli
rem    compiler_arduino_cli.bat COM7   -> compile et envoie sur COM7
rem    compiler_arduino_cli.bat        -> compile seulement
rem  Installe au besoin le coeur ESP32 2.0.17 et GFX Library 1.4.9.
rem ====================================================================
setlocal
cd /d "%~dp0"
set PORT=%1
set NOM=claudy_bouche
set SK=%TEMP%\%NOM%\%NOM%
if not exist "%SK%" mkdir "%SK%"
echo // le programme est dans main.cpp> "%SK%\%NOM%.ino"
copy /Y src\*.* "%SK%" >nul
copy /Y include\*.h "%SK%" >nul
copy /Y ..\commun\*.h "%SK%" >nul

set URL=https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core update-index --additional-urls %URL%
arduino-cli core install esp32:esp32@2.0.17 --additional-urls %URL% || exit /b 1
arduino-cli lib install "GFX Library for Arduino@1.4.9" || exit /b 1

set FQBN=esp32:esp32:esp32s3:PSRAM=disabled,FlashSize=4M,PartitionScheme=default,CDCOnBoot=cdc,FlashMode=qio,CPUFreq=240

if "%PORT%"=="" (
  arduino-cli compile -b %FQBN% "%SK%"
) else (
  arduino-cli compile -b %FQBN% --upload -p %PORT% "%SK%"
)
