// Page web servie par le cerveau (http://192.168.100.164). Tout est dans ce fichier.
#pragma once
const char PAGE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="fr"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Claudy - test servos et radar</title>
<style>
*{box-sizing:border-box}
body{margin:0;font-family:system-ui,Segoe UI,Arial,sans-serif;background:#16181d;color:#e8e8ea}
header{display:flex;flex-wrap:wrap;align-items:center;gap:10px;padding:12px 16px;background:#20232b;border-bottom:1px solid #333}
h1{font-size:19px;margin:0 auto 0 0}
h2{font-size:16px;margin:0 0 10px}
main{max-width:1100px;margin:auto;padding:14px;display:grid;gap:14px}
.carte{background:#20232b;border:1px solid #333;border-radius:10px;padding:14px}
.grille{display:grid;grid-template-columns:repeat(auto-fit,minmax(250px,1fr));gap:14px}
button{background:#3a3f4b;color:#fff;border:0;border-radius:7px;padding:9px 13px;font-size:14px;cursor:pointer}
button:hover{background:#4a5060}
.rouge{background:#c62828}.rouge:hover{background:#e53935}
.vert{background:#2e7d32}.vert:hover{background:#388e3c}
.stop{font-size:17px;padding:11px 20px}
.pastille{padding:4px 10px;border-radius:20px;font-size:13px;background:#444}
.ok{background:#2e7d32}.ko{background:#c62828}
input[type=range]{width:100%;height:30px}
input,select,textarea{background:#111318;color:#e8e8ea;border:1px solid #444;border-radius:6px;padding:6px;font-size:14px}
input[type=number]{width:72px}
.ligne{display:flex;flex-wrap:wrap;gap:8px;align-items:center;margin:6px 0}
.grand{font-size:28px;font-weight:600}
.gris{color:#9aa0aa;font-size:13px}
.etat{font-size:12px;padding:2px 8px;border-radius:10px}
details summary{cursor:pointer;color:#9ab;margin-top:8px}
textarea{width:100%;height:170px;font-family:Consolas,monospace;font-size:12px}
#journal{font-family:Consolas,monospace;font-size:12px;white-space:pre-wrap;max-height:220px;overflow:auto;background:#111318;padding:8px;border-radius:6px}
table{border-collapse:collapse;font-size:13px;width:100%}td,th{border-bottom:1px solid #333;padding:4px;text-align:left}
</style></head><body>
<header>
  <h1>🤖 Claudy &ndash; test des servos (ESP du corps)</h1>
  <span id="pca" class="pastille">Corps ?</span>
  <span id="cnx" class="pastille">connexion…</span>
  <button class="rouge stop" onclick="cmd('relacher')">STOP &ndash; tout relâcher</button>
</header>
<main>
<div class="carte">
  <div class="ligne">
    <button class="vert" onclick="cmd('activer')">Activer les 4 servos</button>
    <button onclick="cmd('montage')">Position de montage (tout à 0)</button>
    <button onclick="cmd('demo')">Démo</button>
    <button onclick="cmd('scan')">Vérifier le corps</button>
  </div>
  <div class="ligne">Vitesse <input type="range" id="vit" min="5" max="240" style="max-width:300px"
     oninput="vitTxt.textContent=this.value" onchange="cmd('vitesse','v='+this.value)"> <b id="vitTxt">40</b>&nbsp;°/s</div>
  <div class="gris">Au démarrage tout est relâché : rien ne bouge avant un clic ou un curseur. Un servo inactif prend directement la position du curseur quand on l'active. Le bouton BOOT de la carte = STOP.</div>
</div>

<div class="grille" id="servos"></div>

<div class="carte">
  <h2>📡 Radar LD2450 (façade du torse) <span id="rdOk" class="pastille">?</span></h2>
  <div class="ligne" style="align-items:flex-start">
    <canvas id="rdc" width="460" height="260" style="background:#111318;border-radius:8px;max-width:100%"></canvas>
    <div style="flex:1;min-width:220px">
      <table id="rdt"></table>
      <div class="gris" id="rdInfo" style="margin-top:8px"></div>
      <div class="ligne" style="margin-top:10px">
        <label><input type="checkbox" id="rdSuivi" onchange="suivi()"> Le cou suit une personne</label>
        <label><input type="checkbox" id="rdInv" onchange="suivi()"> sens inversé</label>
      </div>
      <div class="ligne">Zone morte <input type="range" id="rdZ" min="2" max="30" value="4" style="max-width:180px"
        oninput="rdZt.textContent=this.value" onchange="suivi()"> <b id="rdZt">4</b>° <span class="gris">(plus grand = plus calme)</span></div>
      <div class="gris">Vue de dessus : Claudy en bas, arcs tous les mètres. x = gauche/droite, y = distance devant, en cm. Le suivi s'arrête avec STOP.</div>
    </div>
  </div>
</div>

<div class="carte">
  <div class="ligne">
    <button class="vert" onclick="cmd('sauver')">💾 Enregistrer les réglages dans la carte</button>
    <button onclick="if(confirm('Remettre les réglages d\'usine ?'))cmd('defaut')">Réglages d'usine</button>
  </div>
  <div class="gris">« Appliquer » essaie un réglage tout de suite ; « Enregistrer » le garde après un redémarrage.</div>
</div>

<div class="carte">
  <h2>Voie libre (0 à 7 = ESP du corps, 8 = GPIO 6 du cerveau)</h2>
  <div class="ligne">Voie <select id="bv"></select>
    <input type="range" id="bus" min="500" max="2500" value="1500" step="10" style="max-width:360px"
      oninput="busTxt.value=this.value;brut()"> <input type="number" id="busTxt" min="500" max="2500" step="10" value="1500" onchange="bus.value=this.value;brut()"> µs
    <button onclick="cmd('brutoff','voie='+bv.value)">Relâcher cette voie</button></div>
  <div class="gris">1500 µs = milieu. 500 et 2500 = les extrêmes du MG90S : approche doucement, un servo qui grogne est en butée. Pratique pour tester un autre servo (crawler…) sans toucher aux 4 servos de Claudy.</div>
</div>

<div class="carte">
  <h2>📋 Pour Claude : noter et exporter</h2>
  <div class="ligne"><input id="note" placeholder="nom de la position (ex : tête droite, bras levé max)" style="flex:1;min-width:220px">
    <button class="vert" onclick="noter()">Noter la position actuelle</button>
    <button onclick="positions=[];sauvePos();majExport()">Vider la liste</button></div>
  <table id="tpos"></table>
  <div class="ligne" style="margin-top:10px">
    <button class="vert" onclick="copier()">Copier pour Claude</button>
    <button onclick="telecharger()">Télécharger (claudy_reglages.json)</button>
    <span id="copie" class="gris"></span></div>
  <textarea id="export" readonly></textarea>
  <div class="gris">Colle ce texte dans la discussion avec Claude : il contient les voies, sens, zéros, butées, vitesse, les positions notées et le journal.</div>
</div>

<div class="carte"><h2>Journal</h2><div id="journal"></div></div>

<div class="carte"><details><summary>Wi-Fi de la maison (optionnel)</summary>
  <div class="gris">Pour garder Internet sur le PC : la carte se connecte aussi à ta box. Après redémarrage : http://claudy.local (ou l'adresse affichée dans le journal). Le Wi-Fi « Claudy robot » reste toujours là en secours.</div>
  <div class="ligne"><input id="ssid" placeholder="nom du Wi-Fi"><input id="mdp" type="password" placeholder="mot de passe">
  <button onclick="cmd('wifi','ssid='+encodeURIComponent(ssid.value)+'&mdp='+encodeURIComponent(mdp.value))">Enregistrer</button>
  <button onclick="if(confirm('Oublier le Wi-Fi maison et redémarrer ?'))cmd('oublierwifi')">Oublier le Wi-Fi maison</button></div>
  <div class="gris">Perdu ? Tiens le bouton BOOT de la carte 5 secondes : le Wi-Fi maison est oublié et le Wi-Fi « Claudy robot » revient.</div>
</details></div>
</main>
<script>
let E=null,glisse=-1,dernierEnvoi=0,attente=null,positions=[];
try{positions=JSON.parse(localStorage.getItem('claudyPos')||'[]')}catch(e){}
const $=id=>document.getElementById(id);
for(let v=0;v<9;v++)bv.add(new Option(v==8?'8 (cerveau GPIO 6)':v,v));
function sauvePos(){localStorage.setItem('claudyPos',JSON.stringify(positions))}

async function cmd(c,p){
  try{const r=await fetch('/cmd?c='+c+(p?'&'+p:''));if(r.ok)maj(await r.json())}catch(e){cnx.textContent='hors ligne';cnx.className='pastille ko'}
}
// curseurs : envoi limité à ~12 par seconde pendant qu'on glisse
function envoiLimite(f){
  const t=Date.now();clearTimeout(attente);
  if(t-dernierEnvoi>80){dernierEnvoi=t;f()}else attente=setTimeout(()=>{dernierEnvoi=Date.now();f()},80);
}
function brut(){envoiLimite(()=>cmd('brut','voie='+bv.value+'&us='+bus.value))}

function construire(){
  let h='';
  E.servos.forEach((s,i)=>{h+=`<div class="carte"><div class="ligne"><h2 style="margin:0">S${i} ${s.nom}</h2>
   <span class="etat" id="et${i}"></span></div>
   <div class="ligne"><span class="grand" id="ang${i}"></span>° <span class="gris" id="det${i}"></span></div>
   <input type="range" id="cur${i}" step="1" onpointerdown="glisse=${i}" onpointerup="glisse=-1" onblur="glisse=-1"
     oninput="ang${i}.textContent=this.value;envoiLimite(()=>cmd('angle','i=${i}&a='+this.value))">
   <div class="ligne"><button onclick="pas(${i},-5)">−5</button><button onclick="pas(${i},-1)">−1</button>
   <button onclick="pas(${i},1)">+1</button><button onclick="pas(${i},5)">+5</button>
   <button onclick="cmd('angle','i=${i}&a=0')">0</button>
   <button class="vert" onclick="cmd('activer','i=${i}')">Activer</button>
   <button class="rouge" onclick="cmd('relacher','i=${i}')">Relâcher</button></div>
   <details><summary>Réglages de S${i}</summary>
   <div class="ligne">Voie <select id="vo${i}">${[...Array(10).keys()].map(v=>`<option value="${v-1}">${v-1<0?'aucune':v-1==8?'8 (cerveau GPIO 6)':v-1+' (corps)'}</option>`).join('')}</select>
    Sens <select id="se${i}"><option value="1">normal</option><option value="-1">inversé</option></select></div>
   <div class="ligne">Zéro (réglage fin) <input type="number" step="0.5" id="re${i}"> °</div>
   <div class="ligne">Butées <input type="number" id="mi${i}"> à <input type="number" id="ma${i}"> °</div>
   <div class="ligne"><button onclick="appliquer(${i})">Appliquer</button>
    <button onclick="butee(${i},'mi')">Butée basse = ici</button><button onclick="butee(${i},'ma')">Butée haute = ici</button></div>
   <div class="gris">Zéro : décale le servo pour que « 0 » soit vraiment droit. Butées : le servo ne dépassera jamais ces angles.</div>
   </details></div>`});
  servos.innerHTML=h;
  E.servos.forEach((s,i)=>remplirReglages(i));
}
function remplirReglages(i){const s=E.servos[i];$('vo'+i).value=s.voie;$('se'+i).value=s.sens;$('re'+i).value=s.reglage;$('mi'+i).value=s.mini;$('ma'+i).value=s.maxi}
function appliquer(i){cmd('config',`i=${i}&voie=${$('vo'+i).value}&sens=${$('se'+i).value}&reglage=${$('re'+i).value}&mini=${$('mi'+i).value}&maxi=${$('ma'+i).value}`).then(()=>remplirReglages(i))}
function butee(i,q){$(q+i).value=Math.round(E.servos[i].pos);appliquer(i)}
function pas(i,d){cmd('angle',`i=${i}&a=${Math.round(E.servos[i].cible)+d}`)}

function suivi(){cmd('suivi',`on=${rdSuivi.checked?1:0}&inv=${rdInv.checked?1:0}&z=${rdZ.value}`)}
function majRadar(r){
  if(!r)return;
  rdOk.textContent=r.ok?'radar OK':'radar muet';rdOk.className='pastille '+(r.ok?'ok':'ko');
  if(document.activeElement!==rdSuivi)rdSuivi.checked=r.suivi;
  if(document.activeElement!==rdInv)rdInv.checked=r.inv;
  if(document.activeElement!==rdZ){rdZ.value=r.zone;rdZt.textContent=r.zone}
  rdInfo.innerHTML=`RX GPIO ${r.rx} · TX GPIO ${r.tx} · ${r.baud} bauds · ${r.octets_s} octets/s · ${r.trames_s} trames/s<br>`+
    (r.ok?'Le radar parle. Bouge devant Claudy !':r.octets_s>0?'Des octets arrivent mais pas de trame : la carte essaie une autre vitesse.':
     'Aucun octet : la carte essaie les broches inversées toutes les 2,5 s. Si ça reste à 0 : vérifie 5 V / GND du radar et le fil TX du radar.');
  let h='';r.cibles.forEach(c=>{const d=Math.hypot(c.x,c.y)/10,a=Math.atan2(c.x,c.y)*57.3;
    h+=`<tr><td>${c.n}</td><td>${(c.x/10).toFixed(0)}</td><td>${(c.y/10).toFixed(0)}</td><td>${d.toFixed(0)} cm</td><td>${a.toFixed(0)}°</td><td>${c.v} cm/s</td></tr>`});
  rdt.innerHTML='<tr><th>#</th><th>x</th><th>y</th><th>distance</th><th>angle</th><th>vitesse</th></tr>'+(h||'<tr><td colspan="6" class="gris">personne</td></tr>');
  const g=rdc.getContext('2d'),W=rdc.width,H=rdc.height,ox=W/2,oy=H-8,k=(H-16)/6000;
  g.clearRect(0,0,W,H);g.strokeStyle='#333';g.fillStyle='#777';g.font='11px sans-serif';
  for(let m=1;m<=6;m++){g.beginPath();g.arc(ox,oy,m*1000*k,-Math.PI/2-1.05,-Math.PI/2+1.05);g.stroke();g.fillText(m+' m',ox+3,oy-m*1000*k+12)}
  [-60,60].forEach(a=>{g.beginPath();g.moveTo(ox,oy);g.lineTo(ox+Math.sin(a/57.3)*6000*k,oy-Math.cos(a/57.3)*6000*k);g.stroke()});
  g.fillStyle='#e8e8ea';g.fillRect(ox-6,oy-4,12,8);
  const col=['#ef5350','#42a5f5','#66bb6a'];
  r.cibles.forEach(c=>{g.fillStyle=col[c.n-1];g.beginPath();g.arc(ox+c.x*k,oy-c.y*k,8,0,7);g.fill();if(r.suivi&&c.n==r.suivie){g.strokeStyle='#fff';g.lineWidth=2;g.stroke();g.lineWidth=1}g.fillStyle='#fff';g.fillText(c.n,ox+c.x*k-3,oy-c.y*k+4)});
}
let ancienne='';
function maj(e){
  const forme=e.servos.map(s=>s.voie+','+s.sens+','+s.reglage+','+s.mini+','+s.maxi).join('|');
  const premier=!E;E=e;
  if(premier)construire();else if(forme!==ancienne)E.servos.forEach((s,i)=>remplirReglages(i));
  ancienne=forme;
  cnx.textContent='connecté'+(e.ip?' · '+e.ip:'');cnx.className='pastille ok';
  pca.textContent=e.pca?'Corps OK':'ESP du corps absent !';pca.className='pastille '+(e.pca?'ok':'ko');
  if(document.activeElement!==vit){vit.value=e.vitesse;vitTxt.textContent=e.vitesse}
  e.servos.forEach((s,i)=>{
    const c=$('cur'+i);c.min=s.mini;c.max=s.maxi;
    if(glisse!==i){c.value=s.cible;$('ang'+i).textContent=Math.round(s.cible)}
    $('det'+i).textContent=`réel ${s.pos.toFixed(0)}° · ${s.us} µs · voie ${s.voie}`;
    const et=$('et'+i);et.textContent=s.actif?'actif':'relâché';et.style.background=s.actif?'#2e7d32':'#555';
  });
  journal.textContent=e.log.join('\n');journal.scrollTop=1e6;
  majRadar(e.radar);
  majExport();
}
function noter(){
  if(!E)return;
  positions.push({nom:note.value||('position '+(positions.length+1)),
    angles:Object.fromEntries(E.servos.map((s,i)=>['S'+i+' '+s.nom,Math.round(s.pos)])),
    us:Object.fromEntries(E.servos.map((s,i)=>['S'+i,s.us]))});
  note.value='';sauvePos();majExport();
}
function texteExport(){
  if(!E)return'';
  return 'Réglages Claudy (page de test PCA9685) :\n'+JSON.stringify({
    date:new Date().toLocaleString('fr-BE'),pca_ok:E.pca,corps:E.corps,sorties:'voies 0-7 ESP du corps, 8 = tête GPIO 6 du cerveau',vitesse_deg_s:E.vitesse,
    servos:E.servos.map((s,i)=>({servo:'S'+i,nom:s.nom,voie:s.voie,sens:s.sens,zero_reglage:s.reglage,butee_min:s.mini,butee_max:s.maxi,
      angle_actuel:Math.round(s.pos),us_actuel:s.us,actif:s.actif})),
    radar:E.radar,
    voies_libres:E.brut.map((u,v)=>u?{voie:v,us:u}:null).filter(x=>x),
    positions_notees:positions,journal:E.log.slice(-15)},null,1);
}
function majExport(){
  let h='';positions.forEach((p,k)=>{h+=`<tr><td>${p.nom}</td><td>${Object.values(p.angles).join(' / ')}</td><td><button onclick="positions.splice(${k},1);sauvePos();majExport()">✕</button></td></tr>`});
  tpos.innerHTML=h?'<tr><th>Position</th><th>cou / tête / bras D / bras G (°)</th><th></th></tr>'+h:'';
  if(document.activeElement!==$('export'))$('export').value=texteExport();
}
function copier(){
  const t=$('export');t.value=texteExport();t.focus();t.select();
  let ok=false;try{ok=document.execCommand('copy')}catch(e){}
  copie.textContent=ok?'✔ copié ! colle-le dans la discussion':'sélectionné : fais Ctrl+C';
}
function telecharger(){
  const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([texteExport()],{type:'application/json'}));
  a.download='claudy_reglages.json';a.click();
}
async function boucle(){
  try{const r=await fetch('/etat');maj(await r.json())}catch(e){cnx.textContent='hors ligne';cnx.className='pastille ko'}
  setTimeout(boucle,400);
}
boucle();
</script></body></html>)HTML";
