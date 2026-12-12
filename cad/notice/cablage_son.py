import matplotlib; matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch, Rectangle, Circle
C={'rouge':'#d62728','noir':'#111','blanc':'#f2f2f2','jaune':'#f0c000','vert':'#2ca02c','bleu':'#1f5fd6'}
fig,ax=plt.subplots(figsize=(15,19)); ax.set_xlim(0,150); ax.set_ylim(-5,190); ax.axis('off')
ax.text(75,186,"CLAUDY — câblage du SON",ha='center',fontsize=22,weight='bold')
ax.text(75,181.5,"1 fil = 1 ligne.  Cerveau = ESP32-S3 DevKitC-1 (dans la tête).  Rien d'autre à brancher.",ha='center',fontsize=12,color='#444')
# ---- carte : rangée de gauche, USB en bas
X0,YT=6,170
ax.add_patch(FancyBboxPatch((X0,YT-96),22,98,boxstyle='round,pad=0.6',fc='#1d5e2f',ec='k'))
ax.text(X0+11,YT+4.5,"CERVEAU\n(vu de dessus, puce en haut)",ha='center',fontsize=10,weight='bold')
ax.add_patch(Rectangle((X0+6,YT-100),10,6,fc='#aaa',ec='k')); ax.text(X0+11,YT-97,'USB',ha='center',va='center',fontsize=10)
J1=['3V3','3V3','RST','4','5','6','7','15','16','17','18','8','3','46','9','10','11','12','13','14','5V','GND']
mark={'3V3':'blanc','15':'jaune','16':'vert','17':'bleu','12':'jaune','13':'vert','14':'bleu','GND':'noir'}
seen=set()
for i,p in enumerate(J1):
    y=YT-2-i*4.3
    lab=p if not p.isdigit() else 'GPIO '+p
    on = p in mark and not (p=='3V3' and '3V3' in seen)
    seen.add(p)
    ax.add_patch(Circle((X0+19.5,y),1.1,fc=(C[mark[p]] if on else '#d4b000'),ec='k',lw=1.2 if on else .6))
    ax.text(X0+17,y,lab,ha='right',va='center',fontsize=10.5,color='w',weight='bold' if on else 'normal')
    ax.text(X0+1.5,y,f"{i+1}",va='center',fontsize=8,color='#9c9')
    if on: ax.plot([X0+21,X0+26],[y,y],color=C[mark[p]] if p!='3V3' else '#999',lw=4)
ax.text(X0+11,YT-106,"Rangée de GAUCHE\n(n° = position depuis le haut)",ha='center',fontsize=9.5,color='#333')
# ---- tableaux
def table(y,title,rows,fc,note=None):
    x=40; w=106; h=6.2*len(rows)+9
    ax.add_patch(FancyBboxPatch((x,y-h),w,h,boxstyle='round,pad=0.4',fc=fc,ec='#888'))
    ax.text(x+2,y-3.5,title,fontsize=13.5,weight='bold',va='center')
    ax.text(x+40,y-8,'Cerveau',fontsize=9.5,color='#555'); ax.text(x+77,y-8,'Module',fontsize=9.5,color='#555'); ax.text(x+4,y-8,'Fil',fontsize=9.5,color='#555')
    for k,(c,a,b) in enumerate(rows):
        yy=y-13-k*6.2
        if c: ax.add_patch(Rectangle((x+2,yy-1.3),20,2.6,fc=C[c],ec='k',lw=.8)); ax.text(x+24,yy,c,va='center',fontsize=10)
        else: ax.text(x+4,yy,'—',va='center',fontsize=11,color='#888')
        ax.text(x+40,yy,a,va='center',fontsize=12,weight='bold')
        ax.text(x+70,yy,'→',va='center',fontsize=14)
        ax.text(x+77,yy,b,va='center',fontsize=12,weight='bold')
    if note: ax.text(x+2,y-h-2.8,note,fontsize=10,color='#a00',va='center')
    return y-h-(7 if note else 4)
y=172
y=table(y,"① AMPLI MAX98357A  (dos de la tête)",[
 ('jaune','GPIO 15  (n°8)','BCLK'),('vert','GPIO 16  (n°9)','LRC'),('bleu','GPIO 17  (n°10)','DIN'),
 ('rouge','5 V du domino tête','VIN'),('noir','GND du domino tête','GND'),(None,'rien','GAIN'),(None,'rien','SD')],'#fbe7e7',
 "Noms des broches : sur la face avec la puce. Bornier vert : + → + du HP,  − → − du HP.")
y=table(y,"② MICRO INMP441 GAUCHE",[
 ('jaune','GPIO 12  (n°18)','SCK'),('vert','GPIO 13  (n°19)','WS'),('bleu','GPIO 14  (n°20)','SD'),
 ('blanc','3V3  (n°1)','VDD'),('noir','GND  (n°22)','GND'),('noir','GND du même micro','L/R')],'#e3ecf8')
y=table(y,"③ MICRO INMP441 DROIT  (mêmes broches que le gauche, sauf L/R)",[
 ('jaune','GPIO 12  (n°18)','SCK'),('vert','GPIO 13  (n°19)','WS'),('bleu','GPIO 14  (n°20)','SD'),
 ('blanc','3V3  (n°1)','VDD'),('noir','GND  (n°22)','GND'),('blanc','VDD du même micro','L/R')],'#e3ecf8',
 "Pour les 2 micros : 2 fils sur la même broche du cerveau (épissure ou Dupont en Y).")
ax.add_patch(FancyBboxPatch((6,y-14),140,13,boxstyle='round,pad=0.4',fc='#fff4d6',ec='#cc9'))
ax.text(8,y-3.5,"⚠  Micros en 3,3 V : JAMAIS sur le 5 V.     Ampli en 5 V (domino), pas sur 3V3.",fontsize=11.5,weight='bold',va='center')
ax.text(8,y-9,"Option 2ᵉ ampli (torse) : mêmes 5 fils que l'ampli ① (BCLK, LRC, DIN, VIN, GND), branchés en parallèle sur l'ampli ①, par le cou.",fontsize=10,va='center')
plt.savefig('../../docs/plan_cablage_son.png',dpi=120,bbox_inches='tight',pad_inches=0.4)
