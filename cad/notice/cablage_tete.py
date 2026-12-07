"""Schéma de câblage de la tête (v1.12) : alimentation en étoile, aucune fiche USB-C dans le visage."""
import os, matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch
HERE = os.path.dirname(os.path.abspath(__file__))
fig, ax = plt.subplots(figsize=(12, 9)); ax.set_xlim(0, 120); ax.set_ylim(0, 90); ax.axis('off')
def blk(x, y, w, h, t, c):
    ax.add_patch(FancyBboxPatch((x, y), w, h, boxstyle='round,pad=0.6', fc=c, ec='#333', lw=1.2)); ax.text(x + w / 2, y + h / 2, t, ha='center', va='center', fontsize=11)
def wire(p, q, c, lw=2.5): ax.plot([p[0], q[0]], [p[1], q[1]], color=c, lw=lw, solid_capstyle='round')
blk(2, 38, 20, 12, 'Cou\n5 V ×2 (rouge)\nmasse ×2 (noir)', '#e7e9ec')
blk(38, 38, 16, 12, 'Domino / point\nde soudure\n5 V et masse', '#fff3c4')
blk(74, 70, 22, 10, 'Œil gauche\nfils enfichés dans le\nconnecteur du dos\nVBUS + GND (pas BAT)', '#d9e2f0')
blk(74, 54, 22, 10, 'Œil droit\nfils enfichés dans le\nconnecteur du dos\nVBUS + GND (pas BAT)', '#d9e2f0')
blk(74, 38, 22, 10, 'Bouche\nbroches VBUS + GND', '#d9e2f0')
blk(74, 22, 22, 10, 'Cerveau ESP32-S3\nbroches 5V + GND', '#d6efdc')
blk(74, 6, 22, 10, 'Ampli MAX98357A\nVIN + GND', '#f1dede')
wire((24, 45), (38, 45), '#d22'); wire((24, 42), (38, 42), '#111')
for y in (75, 59, 43, 27, 11):
    wire((56, 45), (74, y + 1.5), '#d22', 1.8); wire((56, 42), (74, y - 1.5), '#111', 1.8)
blk(100, 22, 18, 10, 'Servo S1\nsignal → GPIO\n+ 5 V / masse', '#d9e2f0')
wire((96, 27), (100, 27), '#e08a1e', 2)
ax.text(60, 86, 'Tête : alimentation en étoile, aucune fiche dans le visage', ha='center', fontsize=15, weight='bold')
ax.text(2, 2, "Les écrans se parlent sans fil (ESP-NOW). Yeux : fil 26 AWG étamé enfiché dans les trous VBUS et GND du connecteur 2×7 du dos (sans souder sur l'œil, jamais BAT).\n"
        "Bouche : 2 fils 26 AWG sur ses broches VBUS + GND. Pour reprogrammer un écran : robot débranché, puis branche le PC sur son USB-C.", fontsize=10)
plt.savefig(os.path.join(HERE, 'png', 'cablage_tete.png'), dpi=110, bbox_inches='tight')
