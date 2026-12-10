import matplotlib; matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch, Circle
C={'rouge':'#d62728','noir':'#222','jaune':'#e6b800','vert':'#2ca02c','bleu':'#1f5fd6','blanc':'#bbbbbb'}
fig,ax=plt.subplots(figsize=(16,11)); ax.set_xlim(0,160); ax.set_ylim(0,110); ax.axis('off')
ax.text(80,106,"Claudy — câblage du son vers le cerveau (ESP32-S3 DevKitC-1, rangée de gauche, USB en bas)",ha='center',fontsize=15,weight='bold')
# carte
ax.add_patch(FancyBboxPatch((8,8),26,90,boxstyle='round,pad=0.5',fc='#1d5e2f',ec='k'))
ax.text(21,95,"CERVEAU\nDevKitC-1",ha='center',va='top',color='w',fontsize=11,weight='bold')
ax.add_patch(FancyBboxPatch((15,4),12,6,boxstyle='round,pad=0.3',fc='#999',ec='k')); ax.text(21,7,'USB',ha='center',va='center',fontsize=9)
J1=['3V3','3V3','RST','4','5','6','7','15','16','17','18','8','3','46','9','10','11','12','13','14','5V','GND']
used={'3V3':('blanc','3,3 V micros'),'15':('jaune','BCLK ampli'),'16':('vert','LRC ampli'),'17':('bleu','DIN ampli'),
      '12':('jaune','SCK micros'),'13':('vert','WS micros'),'14':('bleu','SD micros'),'GND':('noir','GND micros')}
busy={'4':'servo S1 (déjà pris)','8':'SDA I2C (déjà pris)','9':'SCL I2C (déjà pris)','3':'ne pas utiliser','46':'ne pas utiliser'}
Y={}
for i,p in enumerate(J1):
    y=88-i*3.7; Y.setdefault(p,y)
    lab=p if not p.isdigit() else 'GPIO '+p
    fc='#ffd' if (p in used and (p!='3V3' or i==0) and (p!='GND')) or p=='GND' else '#ddd'
    ax.add_patch(Circle((32,y),0.9,fc='gold',ec='k'))
    ax.text(30.5,y,lab,ha='right',va='center',fontsize=9,color='w',weight='bold' if p in used else 'normal')
    if p in busy: ax.text(10,y,'✗',va='center',fontsize=10,color='#f88',weight='bold')
def wire(y1,x2,y2,c,lane,lw=2.6):
    ax.plot([32.9,lane,lane,x2],[y1,y1,y2,y2],color=C[c],lw=lw,solid_capstyle='round')
def box(x,y,w,h,title,pins,fc):
    ax.add_patch(FancyBboxPatch((x,y),w,h,boxstyle='round,pad=0.5',fc=fc,ec='k'))
    ax.text(x+w/2,y+h+2.2,title,ha='center',fontsize=11,weight='bold')
    P={}
    for k,p in enumerate(pins):
        py=y+h-2.5-k*(h-3)/max(1,len(pins)-1) if len(pins)>1 else y+h/2
        ax.add_patch(Circle((x,py),0.8,fc='gold',ec='k')); ax.text(x+1.6 if p!='L/R' else x+1.6,py,p,va='center',fontsize=9,weight='bold'); P[p]=py
    return P
# ampli 1
A=box(70,62,22,26,"Ampli MAX98357A\n(dos de la tête)",['LRC','BCLK','DIN','GAIN','SD','GND','VIN'],'#f4dcdc')
wire(Y['16'],70,A['LRC'],'vert',62); wire(Y['15'],70,A['BCLK'],'jaune',60); wire(Y['17'],70,A['DIN'],'bleu',58)
ax.text(78,A['GAIN'],'← rien',va='center',fontsize=8,color='#777'); ax.text(78,A['SD'],'← rien',va='center',fontsize=8,color='#777')
# 5V domino
ax.add_patch(FancyBboxPatch((52,95),16,5,boxstyle='round,pad=0.4',fc='#eee',ec='k')); ax.text(60,97.5,'domino tête\n5 V  |  GND',ha='center',va='center',fontsize=8.5)
ax.plot([68.5,66,66,70],[98.5,98.5,A['VIN'],A['VIN']],color=C['rouge'],lw=2.6)
ax.plot([68.5,64.5,64.5,70],[96.5,96.5,A['GND'],A['GND']],color=C['noir'],lw=2.6)
# HP
ax.add_patch(Circle((110,75),6,fc='#555',ec='k')); ax.add_patch(Circle((110,75),2.5,fc='#999',ec='k'))
ax.plot([92.5,104.2],[76,76],color=C['rouge'],lw=2); ax.plot([92.5,104.2],[74,74],color=C['noir'],lw=2)
ax.text(110,84,'HP 1 (Ø40)',ha='center',fontsize=10,weight='bold')
ax.text(110,64,"bornier vert de l'ampli :\n+ → + du HP,  − → − du HP",ha='center',fontsize=8.5,color='#333')
# micros
for n,(yb,lr,lrc,txt) in enumerate([(33,'L/R','noir','relier à GND (fil noir)'),(6,'L/R','blanc','relier à VDD (fil blanc)')]):
    M=box(70,yb,22,17,f"Micro INMP441 n°{n+1}\n(côté {'gauche' if n==0 else 'droit'} de la tête)" ,['SCK','WS','SD','L/R','VDD','GND'],'#dde8f6')
    off=n*1.2
    wire(Y['12'],70,M['SCK'],'jaune',52-off,2.2); wire(Y['13'],70,M['WS'],'vert',54-off,2.2); wire(Y['14'],70,M['SD'],'bleu',56-off,2.2)
    wire(Y['3V3'],70,M['VDD'],'blanc',66-off,2.2); wire(Y['GND'],70,M['GND'],'noir',48-off,2.2)
    ax.text(75,M['L/R'],'→ '+txt,va='center',fontsize=8.5,weight='bold',color='#b00')
# ampli 2 optionnel
ax.add_patch(FancyBboxPatch((118,30),36,26,boxstyle='round,pad=0.5',fc='#f7f0e0',ec='#aa8',ls='--'))
ax.text(136,54,"Option : 2ᵉ ampli + HP 2 (torse)",ha='center',fontsize=10.5,weight='bold')
ax.text(120,50,"5 fils par le cou, branchés EN PARALLÈLE\nsur l'ampli 1 (mêmes broches) :\n  LRC (vert), BCLK (jaune), DIN (bleu)\n  VIN (rouge, 5 V), GND (noir)\nGAIN et SD : rien\nBornier → HP 2 (+ et −)",va='top',fontsize=9)
# légende
ax.add_patch(FancyBboxPatch((106,92),50,13,boxstyle='round,pad=0.4',fc='w',ec='#aaa'))
ax.text(108,103,'Couleurs (kit Fermerry 26 AWG) :',fontsize=9.5,weight='bold')
for k,(c,t) in enumerate([('rouge','5 V'),('noir','GND'),('blanc','3,3 V'),('jaune','horloge BCLK / SCK'),('vert','LRC / WS'),('bleu','données DIN / SD')]):
    xx=108+(k%2)*24; yy=100-(k//2)*3
    ax.plot([xx,xx+4],[yy,yy],color=C[c],lw=3); ax.text(xx+5,yy,t,va='center',fontsize=8.5)
ax.text(118,22,"À retenir :\n• micros en 3,3 V, JAMAIS 5 V\n• ampli en 5 V (domino), pas en 3,3 V\n• les 2 micros partagent SCK, WS, SD\n• ✗ = broche déjà prise ou interdite\n  (4 servo S1, 8-9 I2C, 3 et 46)",va='top',fontsize=9.5,
        bbox=dict(fc='#fff4d6',ec='#cc9',boxstyle='round,pad=0.5'))
plt.savefig('../../docs/plan_cablage_son.png',dpi=130,bbox_inches='tight')
