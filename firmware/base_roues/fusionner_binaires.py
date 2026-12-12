"""Assemble bootloader + partitions + programme en UN fichier par carte, à flasher à l'adresse 0x0
(même méthode que les yeux : https://espressif.github.io/esptool-js/ ou esptool).
Lancer après « pio run » : python3 fusionner_binaires.py → binaires/claudy_base_roues_esp32.bin et _esp32s3.bin"""
import os, subprocess, sys, glob
ICI = os.path.dirname(os.path.abspath(__file__))
PIO = os.path.expanduser('~/.platformio/packages')
ESPTOOL = os.path.join(PIO, 'tool-esptoolpy', 'esptool.py')
BOOT_APP0 = os.path.join(PIO, 'framework-arduinoespressif32', 'tools', 'partitions', 'boot_app0.bin')
os.makedirs(os.path.join(ICI, 'binaires'), exist_ok=True)
for env, puce, adr_boot in (('esp32dev', 'esp32', '0x1000'), ('esp32s3', 'esp32s3', '0x0')):
    b = os.path.join(ICI, '.pio', 'build', env)
    sortie = os.path.join(ICI, 'binaires', f'claudy_base_roues_{puce}.bin')
    subprocess.check_call([sys.executable, ESPTOOL, '--chip', puce, 'merge_bin', '-o', sortie,
                           '--flash_mode', 'keep', '--flash_freq', 'keep', '--flash_size', 'keep',
                           adr_boot, os.path.join(b, 'bootloader.bin'), '0x8000', os.path.join(b, 'partitions.bin'),
                           '0xe000', BOOT_APP0, '0x10000', os.path.join(b, 'firmware.bin')])
    print('→', os.path.relpath(sortie, ICI))
