import matplotlib; matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch, Rectangle
C={'rouge':'#d62728','noir':'#111','blanc':'#f4f4f4','jaune':'#f0c000','vert':'#2ca02c','bleu':'#1f5fd6','orange':'#ff8c1a','gris':'#999'}
fig,ax=plt.subplots(figsize=(17,22)); ax.set_xlim(0,170); ax.set_ylim(0,220); ax.axis('off')
ax.text(85,216,"CLAUDY — plan de câblage GÉNÉRAL (14 déc.)",ha='center',fontsize=24,weight='bold')
ax.text(85,211,"Trait épais = alimentation 5 V (rouge) et masse (noir), fils doublés.  Le reste = signaux, listés dans chaque boîte.",ha='center',fontsize=12,color='#444')
def zone(y0,y1,t,fc):
    ax.add_patch(Rectangle((2,y0),112,y1-y0,fc=fc,ec='#bbb',lw=1)); ax.text(4,y1-3,t,fontsize=15,weight='bold',color='#555')
zone(140,206,'TÊTE','#f3f6fb'); zone(128,140,'COU','#eeeeee'); zone(70,128,'TORSE','#f7f7f2'); zone(4,70,'SOCLE','#ececec')
def blk(x,y,w,h,title,lines,fc):
    ax.add_patch(FancyBboxPatch((x,y),w,h,boxstyle='round,pad=0.5',fc=fc,ec='#333',lw=1.1))
    ax.text(x+w/2,y+h-2.2,title,ha='center',va='center',fontsize=11,weight='bold')
    for k,(c,t) in enumerate(lines):
        yy=y+h-6-k*3.3
        if c: ax.add_patch(Rectangle((x+1,yy-0.8),3.2,1.6,fc=C[c],ec='k',lw=.5))
        ax.text(x+5,yy,t,va='center',fontsize=9)
def pw(pts,lw=4):
    xs,ys=zip(*pts); ax.plot(xs,ys,color=C['rouge'],lw=lw,solid_capstyle='round')
    ax.plot([x+0.9 for x in xs],[y-0.9 for y in ys],color=C['noir'],lw=lw,solid_capstyle='round')
# --- SOCLE
blk(6,10,26,22,'powerCON + 2 Wago',[('rouge','Wago + : 5 V alim'),('noir','Wago − : GND'),(None,'tout le 5 V part'),(None,'des Wago')],'#fff')
blk(40,6,36,36,'PCA9685',[('rouge','V+ : picot du connecteur 6 br.'),('noir','GND ← Wago −'),('orange','voie 0 = servo S0 (cou)'),('orange','voie 1 = servo S1 (tête)'),('orange','voie 2 = servo S2 (bras droit)'),('orange','voie 3 = servo S3 (bras gauche)'),(None,'bornier vert : NE PAS utiliser'),(None,'VCC/GND/SDA/SCL : vers le cou')],'#dfeedd')
blk(82,40,30,22,'Bouton « parle-moi »',[('jaune','inter : GPIO 7 ↔ GND'),('vert','LED + : GPIO 6'),('noir','LED − : GND'),(None,'(fils par le cou)')],'#fbe1e1')
blk(82,12,30,22,'LED socle 2 × 14',[('rouge','5 V (Wago +)'),('noir','GND (Wago −)'),('vert','DIN ← DOUT du torse'),(None,'fin de la chaîne')],'#fff6d0')
# --- TORSE
blk(6,96,26,26,'Servo S0 (cou)',[('orange','→ PCA voie 0'),(None,'câble rallongé'),(None,'(3 fils 26 AWG)')],'#e6ecf5')
blk(6,74,26,18,'Servos S2 / S3',[('orange','→ PCA voies 2 / 3'),(None,'câbles rallongés')],'#e6ecf5')
blk(40,96,32,26,'Capteur du torse (radar)',[('rouge','5 V'),('noir','GND'),('bleu','TX radar → GPIO 10'),('jaune','RX radar ← GPIO 11')],'#f0e6f7')
blk(40,74,32,18,'LED torse 50',[('rouge','5 V (Wago +)'),('noir','GND (Wago −)'),('vert','DIN ← DOUT oreille G')],'#fff6d0')
blk(78,74,34,48,'Option : 2ᵉ ampli + HP 2',[('rouge','VIN 5 V'),('noir','GND'),('jaune','BCLK = GPIO 15'),('vert','LRC = GPIO 16'),('bleu','DIN = GPIO 17'),(None,'(en parallèle sur l\'ampli 1)'),(None,'bornier → HP 2'),(None,'GAIN, SD : rien')],'#f7f0e0')
# --- COU
ax.text(40,135.5,"Faisceau du cou (boucle de 6 cm) : 5 V ×2, GND ×2, 3V3 (→ VCC PCA), SDA, SCL,\ndata LED, bouton, LED bouton, radar TX, radar RX  (+ 3 fils si 2ᵉ ampli)",fontsize=9.8,va='center')
ax.text(40,130,"Repère chaque fil avec un bout de scotch numéroté aux 2 bouts.",fontsize=9.5,color='#a00',va='center')
# --- TÊTE
blk(40,145,30,15,'Domino 5 V / GND',[(None,'yeux, bouche, ampli,'),(None,'cerveau (USB coupé) : d\'ici')],'#fff3c4')
blk(6,182,26,20,'Yeux × 2',[('rouge','VBUS'),('noir','GND (jamais BAT)'),(None,'sans fil : ESP-NOW')],'#e6ecf5')
blk(6,160,26,18,'Bouche',[('rouge','VBUS'),('noir','GND'),(None,'sans fil : ESP-NOW')],'#e6ecf5')
blk(6,142,26,14,'Servo S1 (tête)',[('orange','→ PCA voie 1'),(None,'câble rallongé par le cou')],'#e6ecf5')
blk(74,182,38,20,'CERVEAU DevKitC-1',[('rouge','5 V : câble USB coupé'),('noir','   (rouge → Wago +, noir → Wago −)'),(None,'toutes les broches : tableau →')],'#d6efdc')
blk(74,160,38,18,'Ampli 1 + HP 1 (dos)',[('jaune','BCLK 15'),('vert','LRC 16  · '+'DIN 17 (bleu)'),('rouge','VIN 5 V, GND domino')],'#f4dcdc')
blk(74,142,38,14,'Micros G + D',[('blanc','3V3 · SCK 12 · WS 13 · SD 14'),(None,'L/R : G → GND, D → 3V3')],'#dde8f6')
blk(38,166,33,14,'LED auréole 17 + oreilles 2 × 14',[('vert','DIN ← GPIO 18'),(None,'aur. → oreille D → oreille G → cou')],'#fff6d0')
pw([(30,18),(40,18)])
pw([(40,30),(35,30),(35,152),(40,152)],5)
ax.text(33.5,100,'5 V + GND  (tronc, fils doublés)',rotation=90,fontsize=10,weight='bold',color=C['rouge'],va='center',ha='center')
# --- tableau broches cerveau
tx=118
ax.add_patch(FancyBboxPatch((tx,40),49,166,boxstyle='round,pad=0.5',fc='#fff',ec='#333'))
ax.text(tx+24.5,203,'BROCHES DU CERVEAU',ha='center',fontsize=14,weight='bold')
ax.text(tx+24.5,199,'(rangée de gauche, n° depuis le haut,\nUSB en bas ; * = rangée de droite)',ha='center',fontsize=9,color='#555',va='top')
rows=[('n°1','3V3','micros + VCC PCA','blanc'),('n°4','GPIO 4','libre (S1 → PCA)','gris'),('n°6','GPIO 6','LED du bouton','vert'),('n°7','GPIO 7','bouton (pull-up)','jaune'),
('n°8','GPIO 15','BCLK ampli(s)','jaune'),('n°9','GPIO 16','LRC ampli(s)','vert'),('n°10','GPIO 17','DIN ampli(s)','bleu'),('n°11','GPIO 18','data LED','vert'),
('n°12','GPIO 8','SDA (PCA)','bleu'),('n°15','GPIO 9','SCL (PCA)','jaune'),('n°16','GPIO 10','← TX radar','bleu'),('n°17','GPIO 11','→ RX radar','jaune'),
('n°18','GPIO 12','SCK micros','jaune'),('n°19','GPIO 13','WS micros','vert'),('n°20','GPIO 14','SD micros','bleu'),('USB','5V/GND','câble USB coupé','rouge'),('n°22','GND','+ fil vers Wago −','noir'),
('*','GPIO 0','BOOT = démo','gris')]
for k,(n,g,f,c) in enumerate(rows):
    yy=190-k*8.2
    ax.add_patch(Rectangle((tx+1.5,yy-1.1),3,2.2,fc=C[c],ec='k',lw=.5))
    ax.text(tx+6,yy,n,va='center',fontsize=9,color='#666'); ax.text(tx+14,yy,g,va='center',fontsize=10.5,weight='bold'); ax.text(tx+28,yy,f,va='center',fontsize=9.5)
ax.add_patch(FancyBboxPatch((118,4),49,32,boxstyle='round,pad=0.5',fc='#fff4d6',ec='#cc9'))
ax.text(120,33,"⚠ À retenir",fontsize=12,weight='bold',va='top')
ax.text(120,28,"• Masse commune : alim, PCA, cerveau.\n• Micros et VCC PCA en 3,3 V,\n  jamais 5 V.\n• Alim 40 A : fusible 5 A.\n• Cerveau : par le câble USB\n  coupé (sa broche 5V ne démarre pas).\n• PCA : V+ sur le picot, pas le\n  bornier vert (chute à 3,7 V).\n• Ne pas utiliser GPIO 3, 46, 19, 20.",fontsize=9.8,va='top')
plt.savefig('../../docs/plan_cablage_general.png',dpi=110,bbox_inches='tight',pad_inches=0.3)
