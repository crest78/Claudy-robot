@echo off
rem ====================================================================
rem  Claudy : compile (et envoie) le firmware d'un oeil avec arduino-cli
rem    compiler_arduino_cli.bat gauche COM5   -> oeil GAUCHE sur COM5
rem    compiler_arduino_cli.bat droit  COM6   -> oeil DROIT sur COM6
rem    compiler_arduino_cli.bat gauche        -> compile seulement
rem  Installe au besoin le coeur ESP32 2.0.17 et GFX Library 1.4.9.
rem ====================================================================
setlocal
cd /d "%~dp0"
set COTE=%1
set PORT=%2
if /I "%COTE%"=="droit" (set DROIT=1) else if /I "%COTE%"=="gauche" (set DROIT=0) else (
  echo Usage : compiler_arduino_cli.bat gauche^|droit [COMx]
  exit /b 1
)
set NOM=claudy_oeil_%COTE%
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

set FQBN=esp32:esp32:esp32s3:PSRAM=opi,FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,CDCOnBoot=cdc,FlashMode=qio,CPUFreq=240
set FLAGS=--build-property "compiler.cpp.extra_flags=-DOEIL_DROIT=%DROIT% -O2"

if "%PORT%"=="" (
  arduino-cli compile -b %FQBN% %FLAGS% "%SK%"
) else (
  arduino-cli compile -b %FQBN% %FLAGS% --upload -p %PORT% "%SK%"
)
