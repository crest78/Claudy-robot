// FICHIER FABRIQUÉ par appli/generer_appli.py (copie de l'appli iPhone de la base roulante)
#pragma once
#include <pgmspace.h>
static const char APPLI[] PROGMEM = R"appli(<!DOCTYPE html>
<html lang="fr">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no,viewport-fit=cover">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-status-bar-style" content="black-translucent">
<meta name="apple-mobile-web-app-title" content="Claudy">
<meta name="theme-color" content="#0d0b10">
<link rel="apple-touch-icon" href="/icone.png">
<link rel="manifest" href="/manifest.json">
<title>Claudy</title>
<style>
:root{
  --fond:#0d0b10; --carte:#17141d; --carte2:#211c29; --ligne:#2c2635;
  --texte:#f3eff7; --doux:#9a91a8; --rose:#ff2d6f; --cyan:#00dcff; --vert:#3ce08a; --orange:#ff9d2e;
  --rayon:18px;
}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent;-webkit-user-select:none;user-select:none;-webkit-touch-callout:none}
html,body{margin:0;height:100%;background:var(--fond);color:var(--texte);
  font:16px/1.35 -apple-system,BlinkMacSystemFont,"SF Pro Rounded","Segoe UI",Roboto,sans-serif;overscroll-behavior:none}
body{display:flex;flex-direction:column;padding-top:env(safe-area-inset-top)}
button{font:inherit;color:inherit;border:0;background:none;cursor:pointer}
input{font:inherit}

/* ---------- barre du haut ---------- */
.haut{display:flex;align-items:center;gap:10px;padding:10px 16px 8px}
.logo{font-weight:800;font-size:22px;letter-spacing:.3px}
.logo b{color:var(--rose)}
.etat{display:flex;align-items:center;gap:6px;font-size:13px;color:var(--doux);background:var(--carte);padding:5px 10px;border-radius:99px}
.point{width:8px;height:8px;border-radius:50%;background:#555}
.point.ok{background:var(--vert);box-shadow:0 0 8px var(--vert)}
.point.alerte{background:var(--orange)}
.point.ko{background:#e33}
.etat{cursor:pointer}
.qui{display:flex;align-items:center;gap:10px;padding:8px 0;border-bottom:1px solid var(--ligne);font-size:15px}
.qui:last-child{border-bottom:0}
.qui .ico{width:24px;text-align:center}
.qui b{flex:1;font-weight:500;white-space:nowrap}
.qui small{color:var(--doux);font-size:12px;text-align:right}
.qui .point{width:12px;height:12px}
.quiResume{font-size:17px;font-weight:600;margin-bottom:4px}
.bat{border:0;font:inherit;font-size:13px;font-weight:700;color:var(--vert);white-space:nowrap}
.bat[hidden]{display:none}
.bat.faible{color:var(--orange)}
.bat.vide{background:#e0102f;color:#fff}
.bat.autre{color:var(--doux)}
.stop{margin-left:auto;background:#e0102f;color:#fff;font-weight:800;letter-spacing:1px;
  padding:10px 18px;border-radius:14px;box-shadow:0 4px 18px rgba(224,16,47,.45)}
.stop:active{transform:scale(.94)}

/* ---------- pages ---------- */
main{flex:1;overflow:hidden;position:relative}
.page{position:absolute;inset:0;overflow-y:auto;-webkit-overflow-scrolling:touch;padding:6px 16px 24px;display:none}
.page.active{display:block}
h2{font-size:13px;text-transform:uppercase;letter-spacing:1.2px;color:var(--doux);margin:18px 2px 10px;font-weight:600}
.carte{background:var(--carte);border-radius:var(--rayon);padding:14px}

/* ---------- onglets ---------- */
nav{display:flex;background:rgba(23,20,29,.92);backdrop-filter:blur(12px);-webkit-backdrop-filter:blur(12px);
  border-top:1px solid var(--ligne);padding-bottom:env(safe-area-inset-bottom)}
nav button{flex:1;padding:8px 0 7px;display:flex;flex-direction:column;align-items:center;gap:2px;font-size:11px;color:var(--doux)}
nav button span{font-size:22px;filter:grayscale(1);opacity:.6}
nav button.active{color:var(--texte)}
nav button.active span{filter:none;opacity:1}
nav button.nouveau span{filter:none;opacity:1;animation:coucouBr 1.2s ease-in-out infinite}
@keyframes coucouBr{50%{transform:scale(1.25) rotate(-12deg)}}

/* ---------- joystick ---------- */
.zone-joy{display:flex;flex-direction:column;align-items:center;padding-top:8px}
.joy{position:relative;width:min(78vw,340px);aspect-ratio:1;border-radius:50%;
  background:radial-gradient(circle at 50% 50%,#231e2c 0,#18141f 62%,#120f17 100%);
  box-shadow:inset 0 0 0 2px var(--ligne),inset 0 10px 40px rgba(0,0,0,.6),0 0 0 8px rgba(255,45,111,.04);touch-action:none}
.joy::before,.joy::after{content:"";position:absolute;background:var(--ligne)}
.joy::before{left:50%;top:14%;bottom:14%;width:2px;transform:translateX(-1px)}
.joy::after{top:50%;left:14%;right:14%;height:2px;transform:translateY(-1px)}
.fleche{position:absolute;color:#4a4256;font-size:18px;font-weight:700}
.fleche.h{top:4%;left:50%;transform:translateX(-50%)} .fleche.b{bottom:4%;left:50%;transform:translateX(-50%)}
.fleche.g{left:5%;top:50%;transform:translateY(-50%)} .fleche.d{right:5%;top:50%;transform:translateY(-50%)}
.manche{position:absolute;left:50%;top:50%;width:34%;aspect-ratio:1;margin:-17% 0 0 -17%;border-radius:50%;z-index:2;
  background:radial-gradient(circle at 35% 30%,#ff6b98,var(--rose) 45%,#a0103d);
  box-shadow:0 10px 30px rgba(255,45,111,.45),inset 0 -6px 14px rgba(0,0,0,.3);transition:transform .18s cubic-bezier(.2,.9,.3,1.3)}
.joy.tenu .manche{transition:none}
.trace{position:absolute;inset:0;border-radius:50%;pointer-events:none;z-index:1}
.lecture{display:flex;gap:10px;margin:14px 0 4px;font-variant-numeric:tabular-nums}
.pastille{background:var(--carte);border-radius:12px;padding:8px 12px;text-align:center;min-width:92px}
.pastille b{display:block;font-size:20px}
.pastille small{color:var(--doux);font-size:11px}

/* ---------- curseurs ---------- */
.reglage{display:flex;align-items:center;gap:12px;padding:6px 0}
.reglage label{min-width:88px;color:var(--doux);font-size:14px}
.reglage output{min-width:58px;text-align:right;font-variant-numeric:tabular-nums;font-weight:600}
input[type=range]{flex:1;-webkit-appearance:none;appearance:none;height:30px;background:transparent}
input[type=range]::-webkit-slider-runnable-track{height:6px;border-radius:3px;background:linear-gradient(90deg,var(--rose) var(--p,50%),var(--ligne) var(--p,50%))}
input[type=range]::-webkit-slider-thumb{-webkit-appearance:none;width:26px;height:26px;border-radius:50%;background:#fff;margin-top:-10px;box-shadow:0 2px 8px rgba(0,0,0,.5)}
.reperes{display:flex;justify-content:space-between;font-size:11px;color:var(--doux);margin:-4px 0 0 100px;padding-right:70px}

/* ---------- grilles de boutons ---------- */
.grille{display:grid;grid-template-columns:repeat(auto-fill,minmax(100px,1fr));gap:10px}
.grille.petite{grid-template-columns:repeat(auto-fill,minmax(86px,1fr))}
.tuile{background:var(--carte);border-radius:16px;padding:14px 8px 12px;display:flex;flex-direction:column;align-items:center;gap:6px;
  font-size:13px;font-weight:600;text-align:center;border:1.5px solid transparent;transition:transform .1s}
.tuile i{font-style:normal;font-size:30px;line-height:1}
.tuile small{font-weight:400;color:var(--doux);font-size:11px}
.tuile:active{transform:scale(.94);background:var(--carte2)}
.tuile.choisi{border-color:var(--rose);background:var(--carte2)}
.tuile.joue{animation:joue 1s ease-in-out infinite;border-color:var(--cyan)}
@keyframes joue{50%{box-shadow:0 0 0 4px rgba(0,220,255,.25)}}
.puce{background:var(--carte);border-radius:99px;padding:9px 14px;font-size:14px;border:1.5px solid transparent}
.puce:active{background:var(--carte2)}
.puce.choisi{border-color:var(--rose)}
.puces{display:flex;flex-wrap:wrap;gap:8px}
.ligne{display:flex;gap:10px;align-items:center}
.bouton{background:var(--carte2);border-radius:14px;padding:12px 16px;font-weight:600}
.bouton:active{transform:scale(.96)}
.rgBarre{position:relative;height:14px;border-radius:99px;background:var(--carte2);margin:22px 12px 8px}
.rgBarre i{position:absolute;top:0;bottom:0;border-radius:99px;background:rgba(0,220,255,.45)}
.rgBarre b{position:absolute;top:-4px;bottom:-4px;width:2px;margin-left:-1px;background:var(--doux)}
.rgBarre span{position:absolute;top:-5px;width:24px;height:24px;margin-left:-12px;border-radius:50%;background:var(--rose);box-shadow:0 0 0 3px var(--carte)}
.rgNb{display:flex;align-items:baseline;justify-content:space-between;color:var(--doux);font-size:14px;font-variant-numeric:tabular-nums}
.rgNb span{min-width:72px}.rgNb span:last-child{text-align:right}
.rgNb output{font-size:30px;font-weight:700;color:var(--texte)}
.rgPousse{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-top:8px}
.rgPousse .bouton{height:84px;touch-action:none}.rgPousse b{display:block;font-size:28px;line-height:1.1;pointer-events:none}
.rgPousse small{font-size:13px;color:var(--doux);font-weight:500;pointer-events:none}
.rgPousse .tenu{background:var(--rose);color:#fff}.rgPousse .tenu small{color:#fff}
.rgTrois{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}.rgTrois .bouton{padding:13px 4px;font-size:14px;white-space:nowrap}
#rgCarte .bouton:disabled{opacity:.4}
#rgServos{flex-wrap:nowrap;justify-content:space-between;gap:2px}#rgServos .puce{padding:9px 10px;white-space:nowrap}
.bouton.plein{background:var(--rose);color:#fff}

/* interrupteur */
.inter{display:flex;align-items:center;justify-content:space-between;gap:12px;padding:6px 0}
.inter small{display:block;color:var(--doux);font-size:12px}
.bascule{position:relative;width:52px;height:32px;flex:none}
.bascule input{opacity:0;width:0;height:0}
.bascule span{position:absolute;inset:0;border-radius:99px;background:var(--ligne);transition:.2s}
.bascule span::before{content:"";position:absolute;width:26px;height:26px;left:3px;top:3px;border-radius:50%;background:#fff;transition:.2s}
.bascule input:checked+span{background:var(--vert)}
.bascule input:checked+span::before{transform:translateX(20px)}

/* néons */
.apercu{height:64px;border-radius:16px;margin-bottom:12px;position:relative;overflow:hidden;background:#000}
.apercu div{position:absolute;inset:0;filter:blur(14px);opacity:.9}
.nuancier{display:flex;gap:10px;flex-wrap:wrap;align-items:center}
.nuance{width:38px;height:38px;border-radius:50%;border:2px solid rgba(255,255,255,.15)}
.nuance.choisi{border-color:#fff;box-shadow:0 0 0 3px rgba(255,255,255,.2)}
.pipette{position:relative;width:38px;height:38px;border-radius:50%;
  background:conic-gradient(red,#ff0,lime,cyan,blue,#f0f,red);border:2px solid rgba(255,255,255,.15);overflow:hidden}
.pipette input{position:absolute;inset:-10px;opacity:0;width:60px;height:60px}

/* regard */
.regard{position:relative;width:100%;height:150px;border-radius:16px;background:var(--carte);touch-action:none;overflow:hidden}
.regard .oeil{position:absolute;top:50%;width:64px;height:64px;margin-top:-32px;border-radius:50%;background:#fff}
.regard .oeil.g{left:calc(50% - 80px)} .regard .oeil.d{left:calc(50% + 16px)}
.regard .iris{position:absolute;left:50%;top:50%;width:30px;height:30px;margin:-15px 0 0 -15px;border-radius:50%;
  background:radial-gradient(circle at 35% 35%,#7ff1ff,var(--cyan) 40%,#006d85);transition:transform .15s}
.regard small{position:absolute;bottom:8px;left:0;right:0;text-align:center;color:var(--doux);font-size:12px}
.champ{flex:1;background:var(--carte2);border:0;border-radius:12px;padding:12px;color:var(--texte);-webkit-user-select:text;user-select:text}
.note{color:var(--doux);font-size:13px;margin:8px 2px 0}
.map{display:flex;align-items:center;gap:10px;padding:7px 6px;border-radius:10px;transition:background .15s}
.map.vu{background:rgba(0,220,255,.15)}
.map b{flex:none;width:104px;font-size:14px}
.map select{flex:1;min-width:0;width:100%;text-overflow:ellipsis;background:var(--carte2);color:var(--texte);border:0;border-radius:10px;padding:9px;font:inherit;font-size:14px}
.toast{position:fixed;left:50%;bottom:calc(84px + env(safe-area-inset-bottom));transform:translateX(-50%) translateY(20px);
  background:#2a2433;padding:10px 16px;border-radius:12px;font-size:14px;opacity:0;transition:.25s;pointer-events:none;z-index:9;white-space:nowrap}
.toast.vu{opacity:1;transform:translateX(-50%) translateY(0)}
@media (prefers-reduced-motion:reduce){*{transition:none!important;animation:none!important}}
.niveau{height:12px;border-radius:6px;background:var(--ligne);overflow:hidden;flex:1}
.niveau div{height:100%;width:0;background:linear-gradient(90deg,var(--vert),var(--orange) 70%,#e33);transition:width .1s}
.zone{display:grid;grid-template-columns:1fr 56px 110px 44px;gap:8px;align-items:center;padding:6px 0}
.zone select,.zone input{background:var(--carte2);color:var(--texte);border:0;border-radius:10px;padding:8px;font:inherit;font-size:14px;min-width:0}
.zone input[type=color]{padding:2px;height:38px}
</style>
</head>
<body>

<header class="haut">
  <div class="logo">Claud<b>y</b></div>
  <div class="etat" id="etat"><span class="point" id="point"></span><span id="etatTexte">connexion…</span></div>
  <button class="etat bat" id="bat" aria-label="Batterie" hidden></button>
  <button class="stop" id="stop" aria-label="Arrêt immédiat">STOP</button>
</header>
<div id="batBande" role="alert" style="margin:0 16px 8px;padding:10px 14px;border-radius:12px;background:#a30d24;color:#fff;font-size:15px" hidden>🪫 <b>Batterie vide.</b> Arrête Claudy, coupe tout et recharge-la : plus bas, elle s'abîme.</div>
<div id="majBande" style="display:none;margin:0 16px 8px;padding:10px 14px;border-radius:12px;background:#123a7a;color:#fff;font-size:15px"><span id="majBandeTxt"></span> <button class="bouton" id="majReprendre" style="margin-top:8px;width:100%">▶️ Réveiller Claudy</button></div>

<main>
  <!-- ============ CONDUIRE ============ -->
  <section class="page active" id="p-conduire">
    <div class="zone-joy">
      <div class="joy" id="joy" aria-label="Joystick : glisse le doigt pour conduire">
        <canvas class="trace" id="trace"></canvas>
        <span class="fleche h">▲</span><span class="fleche b">▼</span><span class="fleche g">◀</span><span class="fleche d">▶</span>
        <div class="manche" id="manche"></div>
      </div>
      <div class="lecture">
        <div class="pastille"><b id="lVit">0</b><small>cm/s</small></div>
        <div class="pastille"><b id="lDir">—</b><small>direction</small></div>
      </div>
    </div>
    <h2>Vitesse max</h2>
    <div class="carte">
      <div class="reglage"><label for="vmax">Vitesse</label><input type="range" id="vmax" min="3" max="100" step="1" value="15"><output id="vmaxO">15 cm/s</output></div>
      <div class="reperes"><span>bureau</span><span>sol</span><span>full patate</span></div>
      <div class="reglage" style="margin-top:8px"><label for="rampe">Démarrage doux</label><input type="range" id="rampe" min="0" max="40" step="1" value="17"><output id="rampeO">17 cm</output></div>
      <div class="inter" style="margin-top:8px"><div>Claudy est posé dessus<small>Il ne tient que par 3 aimants : tout en douceur</small></div>
        <label class="bascule"><input type="checkbox" id="doux" checked><span></span></label></div>
      <div class="inter" id="gyLigne" style="margin-top:8px" hidden><div>Garde le cap (gyro)<small id="gyInfo">…</small></div>
        <label class="bascule"><input type="checkbox" id="gyOn"><span></span></label></div>
    </div>
    <div class="ligne" style="margin-top:12px">
      <button class="bouton" id="libre" style="flex:1">🫳 Roue libre</button>
      <button class="bouton" id="klaxon" style="flex:1">📣 Coucou !</button>
    </div>
    <p class="note">Lâche le joystick : Claudy freine tout seul. STOP : arrêt net.</p>
    <h2>🎮 Manette PS5 ou Xbox</h2>
    <div class="carte" style="font-size:14px;line-height:1.6">
      <div id="padEtat" style="font-weight:600;margin-bottom:6px">Aucune manette. Appaire-la dans Réglages › Bluetooth de l'iPhone, puis appuie sur un bouton.</div>
      <div style="color:var(--doux)">Stick gauche : conduire · Stick droit : regard. Les boutons se règlent dans <b>Réglages › Boutons de la manette</b>.</div>
    </div>
  </section>

  <!-- ============ FIGURES ============ -->
  <section class="page" id="p-figures">
    <h2>Les folies de Claudy</h2>
    <div class="grille" id="figures"></div>
    <p class="note">Une figure à la fois. Laisse de la place autour (≈ 60 cm), STOP en haut si ça part mal.</p>
  </section>

  <!-- ============ NÉONS ============ -->
  <section class="page" id="p-neons">
    <h2>Néons sous la base</h2>
    <div class="apercu"><div id="apercu"></div></div>
    <div class="grille petite" id="ambiances"></div>
    <h2>Couleur</h2>
    <div class="carte">
      <div class="nuancier" id="nuancier">
        <label class="pipette" aria-label="Autre couleur"><input type="color" id="pipette" value="#ff0078"></label>
      </div>
    </div>
    <h2>Réglages</h2>
    <div class="carte">
      <div class="reglage"><label for="lum">Luminosité</label><input type="range" id="lum" min="0" max="255" value="160"><output id="lumO">63 %</output></div>
      <div class="reglage"><label for="vit">Vitesse</label><input type="range" id="vit" min="1" max="10" value="5"><output id="vitO">5</output></div>
      <div class="inter"><div>Suivent la conduite<small>Clignotants, feux de recul, vague bleue</small></div>
        <label class="bascule"><input type="checkbox" id="suit" checked><span></span></label></div>
    </div>
  </section>

  <!-- ============ VISAGE ============ -->
  <section class="page" id="p-visage">
    <h2>Parle-lui</h2>
    <div class="carte">
      <form class="ligne" id="plForm">
        <input class="champ" id="plTexte" style="min-width:0" maxlength="200" enterkeyhint="send" autocomplete="off" placeholder="Pose-lui une question…" aria-label="Ta question à Claudy">
        <button class="bouton plein" id="plOk" style="white-space:nowrap">Envoyer</button>
      </form>
      <p id="plRep" style="font-size:16px;margin:12px 2px 0" aria-live="polite" hidden></p>
      <p class="note" style="margin-bottom:0">Micro 🎤 du clavier de l'iPhone = tu parles, il écrit. Claudy regarde aussi par sa caméra, et répond sur sa bouche. Il lui faut la box (Internet).</p>
    </div>
    <h2>🎮 Jeux à toucher <span style="text-transform:none;letter-spacing:0">— pour les enfants</span></h2>
    <div class="carte" id="jeuxTact">
      <div class="grille petite" id="jtJeux"></div>
      <p id="jtEtat" style="font-size:16px;font-weight:600;margin:12px 2px 0" aria-live="polite" hidden></p>
      <button class="bouton" id="jtStop" style="width:100%;margin-top:12px" hidden>⏹ Arrêter le jeu</button>
      <p class="note" style="margin-bottom:0">L'enfant touche les yeux et la bouche. Le cou, la tête et les bras ne bougent pas pendant le jeu. Sans téléphone : un doigt posé sur chaque œil, une bonne seconde.</p>
    </div>
    <h2>Humeur</h2>
    <div class="grille petite" id="humeurs"></div>
    <h2>Regard <span style="text-transform:none;letter-spacing:0">— glisse le doigt</span></h2>
    <div class="regard" id="regard">
      <div class="oeil g"><div class="iris"></div></div><div class="oeil d"><div class="iris"></div></div>
      <small>lâche : il regarde où il veut</small>
    </div>
    <div class="ligne" style="margin-top:10px">
      <button class="bouton" id="cligne" style="flex:1">😉 Cligner</button>
      <button class="bouton" id="demo" style="flex:1">🎪 Grand spectacle</button>
    </div>
    <p class="note">Grand spectacle : tout ce qu'il sait faire, jusqu'à ce que tu l'arrêtes. Trash en 😈, gentil en 😇 (onglet Bruits).</p>
    <h2>Jeux</h2>
    <div class="grille petite" id="jeux" style="grid-template-columns:repeat(2,1fr)"></div>
    <p class="note">Le résultat s'affiche dans ses yeux et sur sa bouche. « Qui ? » : posez Claudy au milieu, la flèche choisit quelqu'un. « Oracle » : pose une question à voix haute, il répond.</p>
    <h2>Animations</h2>
    <button class="bouton" id="aleaA" style="width:100%;margin-bottom:10px" aria-pressed="false">🎲 Aléatoire</button>
    <div class="puces" id="anims"></div>
    <h2>Style du visage</h2>
    <div class="ligne" style="margin-bottom:10px">
      <button class="bouton" id="stPrec">◀</button>
      <div class="carte" style="flex:1;text-align:center;padding:12px;font-weight:600" id="stNom">Claudy</div>
      <button class="bouton" id="stSuiv">▶</button>
    </div>
    <button class="bouton" id="aleaS" style="width:100%;margin-bottom:10px" aria-pressed="false">🎲 Aléatoire</button>
    <div class="puces" id="styles"></div>
    <h2>Panneau LED</h2>
    <div class="grille petite" id="scenes"></div>
    <div class="puces" id="fetes" style="margin-top:10px"></div>
    <div class="ligne" style="margin-top:12px">
      <input class="champ" id="texte" maxlength="63" placeholder="Message qui défile (panneau et bouche)…">
      <button class="bouton plein" id="envoyer">Envoyer</button>
    </div>
    <div class="carte" style="margin-top:12px">
      <div class="reglage"><label for="panlum">Luminosité</label><input type="range" id="panlum" min="5" max="255" value="128"><output id="panlumO">50 %</output></div>
    </div>
  </section>

  <!-- ============ MOTEURS (servos du cerveau) ============ -->
  <section class="page" id="p-moteurs">
    <div class="carte" style="margin-top:10px;font-size:14px">
      <div class="ligne"><span class="point" id="cvPoint"></span><span id="cvEtat" style="flex:1;color:var(--doux)">Cerveau : connexion…</span>
        <button class="bouton" id="cvTenir" style="padding:9px 12px">✋ Figer</button></div>
    </div>
    <h2>Radar</h2>
    <div class="carte">
      <canvas id="rdPlan" style="width:100%;height:190px;display:block;border-radius:12px;background:#0f0c13"></canvas>
      <div class="inter"><div>Claudy suit la personne la plus proche<small id="rdInfo">—</small></div>
        <label class="bascule"><input type="checkbox" id="rdSuivi"><span></span></label></div>
      <div class="inter" id="rdTeteL"><div>La tête aide le cou<small>elle se lève ou se baisse un peu vers ton visage, doucement ; à couper si elle grogne</small></div>
        <label class="bascule"><input type="checkbox" id="rdTete"><span></span></label></div>
      <div class="inter"><div>Sens inversé<small>s'il tourne la tête du mauvais côté</small></div>
        <label class="bascule"><input type="checkbox" id="rdInv"><span></span></label></div>
      <div class="inter"><div>La base aide le cou<small>personne trop sur le côté : la base tourne doucement, le cou revient au centre</small></div>
        <label class="bascule"><input type="checkbox" id="rdBase"><span></span></label></div>
      <div class="inter" id="rdBinvL"><div>Base : sens inversé<small>si la base tourne du mauvais côté</small></div>
        <label class="bascule"><input type="checkbox" id="rdBinv"><span></span></label></div>
      <div class="inter"><div>Les yeux suivent la personne<small>et il réagit : surprise quand quelqu'un arrive, louche de trop près, dodo quand il est seul</small></div>
        <label class="bascule"><input type="checkbox" id="rdVivant"><span></span></label></div>
      <div class="inter" id="rdVinvL"><div>Yeux : sens inversé<small>s'il regarde du mauvais côté</small></div>
        <label class="bascule"><input type="checkbox" id="rdVinv"><span></span></label></div>
    </div>
    <h2>Presets <span style="text-transform:none;letter-spacing:0">— touche pour jouer</span></h2>
    <div class="grille petite" id="presets"></div>
    <h2>Bouger</h2>
    <div class="carte" id="servos"></div>
    <div class="ligne" style="margin-top:10px">
      <button class="bouton" id="cvDroit" style="flex:1">🧍 Tout droit</button>
      <button class="bouton" id="cvRelache" style="flex:1">💤 Relâcher</button>
    </div>
    <button class="bouton" id="cvDemo" style="width:100%;margin-top:8px">🎪 Démo des moteurs (oui, non, coucou, bras levés)</button>
    <h2>Régler les moteurs</h2>
    <div class="carte" id="rgCarte">
      <div class="puces" id="rgServos"></div>
      <div class="rgBarre"><i id="rgPlage"></i><b id="rgZeroT"></b><span id="rgPos"></span></div>
      <div class="rgNb"><span id="rgMin">—</span><output id="rgAngle">0°</output><span id="rgMax">—</span></div>
      <div class="rgPousse">
        <button class="bouton" id="rgMoins" data-d="-1"><b>◀</b><small></small></button>
        <button class="bouton" id="rgPlus" data-d="1"><b>▶</b><small></small></button>
      </div>
      <p class="note" id="rgInfo" style="text-align:center"></p>
      <div class="rgTrois">
        <button class="bouton" id="rgMinIci">⇤ Butée ici</button>
        <button class="bouton" id="rgDroit">🧍 Droit ici</button>
        <button class="bouton" id="rgMaxIci">Butée ici ⇥</button>
      </div>
      <div class="ligne" style="margin-top:8px">
        <button class="bouton plein" id="rgEssai" style="flex:1">▶︎ Essayer</button>
        <button class="bouton" id="rgAnnule" style="flex:1" disabled>↩︎ Annuler</button>
      </div>
      <p class="note">Reste appuyé sur une flèche. Dès qu'il touche ou qu'il grogne, lâche, puis « Butée ici » du même côté. C'est gardé tout de suite, avec 2° de marge.</p>
      <div class="reglage"><label for="rgVit">Vitesse</label><input type="range" id="rgVit" min="20" max="120" step="5" value="40"><output id="rgVitO">40°/s</output></div>
      <div class="inter"><div>Sens inversé<small>s'il tourne à l'envers</small></div>
        <label class="bascule"><input type="checkbox" id="rgSens"><span></span></label></div>
    </div>
    <h2>Créer un preset</h2>
    <div class="carte">
      <p class="note" style="margin-top:0">Place Claudy avec les curseurs, puis « + Pose ». Recommence pour un petit mouvement (8 poses max), puis enregistre dans une case.</p>
      <div class="ligne"><select class="champ" id="psCase" style="flex:none;width:96px"></select>
        <input class="champ" id="psNom" style="min-width:0" maxlength="15" placeholder="Nom (ex. Timide)"></div>
      <div id="psPoses" class="note">Aucune pose.</div>
      <div class="ligne" style="margin-top:10px">
        <button class="bouton" id="psAjout" style="flex:1">+ Pose</button>
        <button class="bouton" id="psVider">Vider</button>
      </div>
      <div class="ligne" style="margin-top:10px">
        <button class="bouton plein" id="psSauver" style="flex:1">Enregistrer</button>
        <button class="bouton" id="psEffacer">Effacer la case</button>
      </div>
    </div>
    <h2>Adresse du cerveau</h2>
    <div class="carte">
      <div class="ligne"><input class="champ" id="cvAdr" placeholder="claudy.local ou 192.168.100.164" autocomplete="off" autocapitalize="off">
        <button class="bouton plein" id="cvAdrOk">OK</button></div>
      <p class="note">Sur la box : claudy.local. Sur le Wi-Fi « Claudy robot » : 192.168.100.164. Vide = automatique.</p>
    </div>
  </section>

  <!-- ============ PIÈCES du 19 déc. : son, LED, équilibre, obstacles, caméra ============ -->
  <section class="page" id="p-pieces">
    <div class="puces" id="pcChoix" style="margin-top:10px">
      <button class="puce choisi" data-pc="son">🔊 Son</button><button class="puce" data-pc="led">💡 LED</button>
      <button class="puce" data-pc="mpu">🧭 Équilibre</button><button class="puce" data-pc="obst">🚧 Obstacles</button>
      <button class="puce" data-pc="cam">📷 Caméra</button>
    </div>
    <div class="pc" id="pc-son">
      <h2>Son (amplis MAX98357A)</h2>
      <div class="carte">
        <p class="note" id="sonEtat" style="margin-top:0">…</p>
        <div class="reglage"><label for="sonVol">Volume</label><input type="range" id="sonVol" min="0" max="100" value="35"><output id="sonVolO">35 %</output></div>
        <div class="grille petite" id="sonTuiles"></div>
        <div class="reglage" style="margin-top:8px"><label for="sonF">Note</label><input type="range" id="sonF" min="100" max="4000" step="10" value="440"><output id="sonFO">440 Hz</output></div>
        <button class="bouton" id="sonNote" style="width:100%">▶︎ Jouer cette note 1 s</button>
      </div>
      <h2>Micros (INMP441)</h2>
      <div class="carte">
        <div class="inter"><div>Écouter<small>parle ou tape dans tes mains : les barres bougent</small></div>
          <label class="bascule"><input type="checkbox" id="micOn"><span></span></label></div>
        <div class="reglage"><label>Gauche</label><div class="niveau"><div id="micG"></div></div></div>
        <div class="reglage"><label>Droite</label><div class="niveau"><div id="micD"></div></div></div>
      </div>
    </div>
    <div class="pc" id="pc-led" hidden>
      <h2>LED par zone</h2>
      <div class="carte">
        <div id="ledZones"></div>
        <div class="reglage"><label for="ledLum">Luminosité</label><input type="range" id="ledLum" min="0" max="255" value="60"><output id="ledLumO">24 %</output></div>
        <div class="ligne" style="margin-top:6px">
          <button class="bouton" id="ledOff" style="flex:1">⚫ Tout éteindre</button>
          <button class="bouton plein" id="ledSauver" style="flex:1">Enregistrer</button>
        </div>
        <p class="note">Le chiffre = nombre de LED de la zone, dans l'ordre de la chaîne : auréole → torse → socle gauche → socle droit.</p>
      </div>
      <h2>Trouver les LED</h2>
      <div class="carte">
        <div class="reglage"><label for="ledK">LED n°</label><input type="range" id="ledK" min="0" max="94" value="0"><output id="ledKO">0</output></div>
        <div class="ligne"><button class="bouton" id="ledKm" style="flex:1">−1</button><button class="bouton" id="ledKp" style="flex:1">+1</button>
          <button class="bouton" id="ledKfin" style="flex:2">Fin du test</button></div>
        <p class="note">Une seule LED verte (n° choisi), des repères rouges toutes les 10 : sert à compter les LED de chaque zone.</p>
      </div>
    </div>
    <div class="pc" id="pc-mpu" hidden>
      <h2>Équilibre (MPU6050 du torse)</h2>
      <div class="carte">
        <canvas id="mpuBulle" style="width:100%;height:190px;display:block;border-radius:12px;background:#0f0c13"></canvas>
        <p class="note" id="mpuInfo">…</p>
        <div class="inter"><div>Réagir<small>secoué : yeux qui tournent ; couché : surpris</small></div>
          <label class="bascule"><input type="checkbox" id="mpuReagir"><span></span></label></div>
        <button class="bouton" id="mpuZero" style="width:100%;margin-top:6px">📏 Claudy est droit : zéro ici</button>
      </div>
    </div>
    <div class="pc" id="pc-obst" hidden>
      <h2>Obstacles (VL53L5CX de la base)</h2>
      <div class="carte">
        <canvas id="obGrille" style="width:100%;aspect-ratio:1;display:block;border-radius:12px;background:#0f0c13"></canvas>
        <p class="note" id="obInfo">…</p>
        <div class="inter"><div>Frein auto<small>joystick : ralentit puis s'arrête devant un obstacle, et ralentit près de quelqu'un (radar, caméra). Il ne voit pas les marches !</small></div>
          <label class="bascule"><input type="checkbox" id="obFrein"><span></span></label></div>
        <div class="reglage"><label for="obSeuil">Distance</label><input type="range" id="obSeuil" min="80" max="800" step="10" value="200"><output id="obSeuilO">20 cm</output></div>
      </div>
    </div>
    <div class="pc" id="pc-cam" hidden>
      <h2>Caméra</h2>
      <div class="carte">
        <img id="camImg" alt="" style="width:100%;min-height:120px;border-radius:12px;background:#000;display:block">
        <input class="champ" id="camQ" style="width:100%;margin-top:10px" placeholder="Question (vide = « Qu'est-ce que tu vois ? »)">
        <button class="bouton plein" id="camDecris" style="width:100%;margin-top:8px">🤔 Qu'est-ce que tu vois ?</button>
        <div class="ligne" style="margin-top:8px"><button class="bouton" id="camFlip" style="flex:1">↕︎ Retourner</button>
          <button class="bouton" id="camMiroir" style="flex:1">↔︎ Miroir</button></div>
        <p id="camRep" style="font-size:15px;margin:10px 2px 0">—</p>
        <p class="note" id="camInfo">…</p>
      </div>
      <h2>Adresse de la caméra</h2>
      <div class="carte">
        <div class="ligne"><input class="champ" id="camAdr" placeholder="claudy-cam.local ou 192.168.100.201" autocomplete="off" autocapitalize="off">
          <button class="bouton plein" id="camAdrOk">OK</button></div>
        <p class="note">Sur la box : claudy-cam.local. Sur « Claudy robot » : 192.168.100.201. Clé API et plafond par jour : page de la caméra (bouton ci-dessous).</p>
        <button class="bouton" id="camPage" style="width:100%;margin-top:6px">⚙️ Ouvrir les réglages de la caméra</button>
      </div>
    </div>
  </section>

  <!-- ============ RÉGLAGES ============ -->
  <section class="page" id="p-reglages">
    <h2>🩺 Qui est connecté ?</h2>
    <div class="carte">
      <div class="quiResume" id="quiResume">Je regarde…</div>
      <div id="quiListe"></div>
    </div>
    <div id="batCarte" hidden>
      <h2>🔋 Batterie</h2>
      <div class="carte">
        <div id="batInfo" style="font-size:15px;line-height:1.6"></div>
        <p class="note">Estimation. 0 % = 14,0 V : c'est là qu'il faut s'arrêter pour ne pas abîmer la batterie.</p>
        <div class="ligne" id="batRegle" style="margin-top:10px"><input class="champ" id="batMesure" inputmode="decimal" placeholder="Volts au multimètre" style="flex:1;min-width:0"><button class="bouton" id="batGo">Régler</button></div>
      </div>
    </div>
    <h2>💤 Éteindre</h2>
    <div class="carte">
      <div class="ligne"><button class="bouton" id="dodoOn" style="flex:1">💤 Éteindre Claudy</button><button class="bouton plein" id="dodoOff" style="flex:1">☀️ Réveiller</button></div>
      <p class="note">Claudy se met au repos : roues et bras lâchés, LED et néons éteints, yeux endormis, sons et caméra en pause. Pour couper vraiment le courant : débranche la prise.</p>
    </div>
    <h2>Connexion</h2>
    <div class="carte" id="infos" style="font-size:14px;line-height:1.7;color:var(--doux)">…</div>
    <h2>🔄 Mettre à jour une carte (sans câble)</h2>
    <div class="carte">
      <p class="note" style="margin-top:0">Choisis le fichier <b>…_0x10000.bin</b> (dans Fichiers) : l'appli devine la carte d'après son nom. Les réglages restent dans la carte. Un mauvais fichier est refusé et l'ancien programme reste.</p>
      <input type="file" id="majFichier" style="width:100%;margin:8px 0;color:var(--doux)">
      <div class="ligne"><select class="champ" id="majCarte">
        <option value="cerveau">🧠 Cerveau</option><option value="base">🛞 Base roulante</option><option value="camera">📷 Caméra</option>
        <option value="oeil_gauche">👁️ Œil gauche</option><option value="oeil_droit">👁️ Œil droit</option>
        <option value="bouche">👄 Bouche</option><option value="telecommande">🎮 Télécommande</option><option value="corps">🦾 Corps (socle)</option></select>
        <button class="bouton plein" id="majGo">Envoyer</button></div>
      <div style="height:10px;background:var(--carte2);border-radius:6px;margin-top:10px;overflow:hidden"><div id="majBarre" style="height:100%;width:0;background:var(--rose);transition:width .2s"></div></div>
      <p class="note" id="majInfo">Yeux, bouche et télécommande : allumés, ils rejoignent le Wi-Fi (box ou « Claudy robot ») tout seuls le temps de la mise à jour.</p>
    </div>
    <h2>Wi-Fi de la box</h2>
    <div class="carte">
      <p class="note" style="margin-top:0">À l'allumage, Claudy fait son Wi-Fi « Claudy robot » (claudy1234). Quand l'appli est fermée depuis 1 min et que la box est bien captée, il passe dessus tout seul : Internet pour « Parle-lui » et les réactions de la caméra. L'adresse reste <b>http://192.168.100.164</b> ; mets l'iPhone sur le même Wi-Fi que lui. Ce bouton donne la box au cerveau, à la caméra, au corps et à la base, qui redémarrent. Yeux, bouche et télécommande n'ont besoin de rien.</p>
      <input class="champ" id="ssid" placeholder="Nom de la box" style="width:100%;margin:6px 0" autocomplete="off" autocapitalize="off">
      <input class="champ" id="mdp" placeholder="Mot de passe" type="password" style="width:100%;margin:6px 0">
      <div class="ligne" style="margin-top:6px">
        <button class="bouton plein" id="wifiOk" style="flex:1">Enregistrer et redémarrer</button>
        <button class="bouton" id="wifiOff">Oublier</button>
      </div>
    </div>
    <h2>📶 Ma 5G</h2>
    <div class="carte">
      <p class="note" style="margin-top:0">Internet pour la caméra, par le partage de connexion de ton iPhone. Pas avec la base allumée. « Claudy robot » reste allumé.</p>
      <input class="champ" id="telNom" placeholder="Nom de l'iPhone (Réglages › Général › Informations)" style="width:100%;margin:6px 0" autocomplete="off" autocapitalize="off">
      <input class="champ" id="telMdp" placeholder="Mot de passe du partage de connexion" type="password" style="width:100%;margin:6px 0">
      <div class="ligne" style="margin-top:6px">
        <button class="bouton" id="telOk" style="flex:1">Enregistrer</button>
        <button class="bouton plein" id="telGo" style="flex:1">🚀 Forcer la 5G</button>
      </div>
      <div class="ligne" style="margin-top:8px"><button class="bouton" id="telSeul" style="flex:1">🤖 Tout seul</button></div>
      <p class="note" id="telInfo">…</p>
      <p class="note"><b>Forcer</b> marche même près de la box : appuie, puis ouvre Réglages › Partage de connexion et restes-y jusqu'à « 5G OK ! » sur sa bouche (3 min au plus, sinon il revient sur la box). La caméra suit environ 2 min après. Pour revenir : ce même bouton, ou coupe le partage.</p>
      <p class="note"><b>Tout seul</b> : sans box ni base, il va sur ton iPhone dès qu'il voit son partage, si personne ne joue ni ne se sert de l'appli. Mais un iPhone cache son partage, même activé : il se montre sur l'écran Réglages › Partage de connexion, ou environ 90 s après l'avoir rallumé. Active aussi « Maximiser la compatibilité ». Quand la bouche dit « 5G OK ! », ouvre <b>http://172.20.10.13</b>.</p>
    </div>
    <h2>🎮 Boutons de la manette</h2>
    <div class="carte">
      <p class="note" style="margin-top:0">Appuie sur un bouton de la manette : sa ligne s'allume. Choisis ce qu'il fait, c'est gardé sur l'iPhone.</p>
      <div id="padMap"></div>
      <button class="bouton" id="padDefaut" style="width:100%;margin-top:10px">Remettre les boutons d'origine</button>
    </div>
    <h2>Sur l'iPhone</h2>
    <p class="note">Safari → bouton Partager → « Sur l'écran d'accueil » : Claudy devient une appli, en plein écran.</p>
  </section>
  <section class="page" id="p-bruits">
    <button class="bouton plein" id="party" style="width:100%;font-size:19px;padding:18px;margin-top:4px">🎉 Mode party</button>
    <p class="note" id="partyInfo">Tous ses visages, toutes ses animations, ses bruitages et ses répliques, bras et LED compris. Vulgaire en 😈, gentil en 😇. Un tour complet (6 à 10 minutes), sans rouler.</p>
    <h2>🤪 Claudy fait des bêtises</h2>
    <div class="carte">
      <p class="note" id="brEtat" style="margin-top:0">…</p>
      <div class="reglage"><label for="brVol">Volume</label><input type="range" id="brVol" min="0" max="100" value="35"><output id="brVolO">35 %</output></div>
      <div class="inter" style="margin-top:6px"><div>Avec les animations<small>chaque animation des yeux a son bruitage, calé sur elle</small></div></div>
      <div class="puces" id="brAuto" style="margin-top:8px">
        <button class="puce" data-a="0">🤫 Muet</button><button class="puce" data-a="1">🙂 Parfois</button><button class="puce" data-a="2">🤪 Toujours</button>
      </div>
      <div class="ligne" style="margin-top:12px;gap:8px">
        <button class="bouton plein" id="brHasard" style="flex:2">🎲 Surprise !</button>
        <button class="bouton" id="brStop" style="flex:1">⏹ Chut</button>
      </div>
    </div>
    <h2>Il parle</h2>
    <div class="carte">
      <div class="puces" id="brMode">
        <button class="puce" data-m="0">😇 Normal</button><button class="puce" data-m="1">😈 Trash</button>
      </div>
      <p class="note" id="brModeInfo" style="margin-bottom:0">Il revient toujours en 😇 quand il redémarre.</p>
    </div>
    <div class="grille petite" id="brPhrases" style="margin-top:10px"></div>
    <div id="brBoulotBloc" hidden>
      <h2>😈 Au boulot</h2>
      <div class="grille petite" id="brBoulot"></div>
    </div>
    <div id="brFilmBloc" hidden>
      <h2 id="brFilmTitre">🎬 Répliques</h2>
      <button class="bouton plein" id="brFilmParty" style="width:100%;font-size:19px;padding:18px">🎉 Party</button>
      <p class="note">Toutes ses répliques à la suite, dans le désordre, avec les grosses lunettes, les LED et les bras.</p>
      <button class="bouton" id="brFilmHasard" style="width:100%">🎲 Une réplique au hasard</button>
      <p class="note" id="brFilmInfo"></p>
      <div class="puces" id="brFilm"></div>
    </div>
    <h2>Bêtises</h2>
    <div class="grille petite" id="brBetises"></div>
    <h2>Animation + bruitage</h2>
    <p class="note">Les yeux et la bouche jouent l'animation, Claudy fait le bruit au bon moment.</p>
    <div class="grille petite" id="brAnims"></div>
    <h2>Tous les sons</h2>
    <div class="puces" id="brTous"></div>
    <p class="note" style="margin-bottom:24px">Sons 100 % originaux, fabriqués pour Claudy. Tapote un œil : il glousse.</p>
  </section>
</main>

<nav id="onglets">
  <button class="active" data-p="conduire"><span>🕹️</span>Conduire</button>
  <button data-p="figures"><span>🌀</span>Figures</button>
  <button data-p="neons"><span>💡</span>Néons</button>
  <button data-p="visage"><span>🤖</span>Visage</button>
  <button data-p="bruits" id="ongletBruits"><span>🤪</span>Bruits</button>
  <button data-p="moteurs"><span>🦾</span>Moteurs</button>
  <button data-p="pieces"><span>🧩</span>Pièces</button>
  <button data-p="reglages"><span>⚙️</span>Réglages</button>
</nav>
<div class="toast" id="toast"></div>

<script>
"use strict";
const $ = id => document.getElementById(id);
let enLigne = false;
// Sur la box (20 déc.) : l'appli est ouverte par un nom claudy-….local ou une adresse de la box,
// et chaque carte se trouve par son nom (claudy.local, claudy-cam.local…). Sur « Claudy robot » : adresses fixes 192.168.100.x.
// Le cerveau a la même adresse partout (192.168.100.164) : c'est /etat qui dit sur quel Wi-Fi on est
// (base : ap = 1 ; cerveau : reseau = "claudy" ou "secours"). Sans réponse : la box.
// Sur le partage de connexion de l'iPhone (24 déc.) : il ne voit que le cerveau, qui lui fait suivre la caméra (port 8081).
let SUR_TEL = false;
const SUR_BOX = (() => {
  try { const x = new XMLHttpRequest(); x.open("GET", "/etat", false); x.send(); const e = JSON.parse(x.responseText);
    SUR_TEL = !!e.tel && !!e.tel.ip && e.tel.ip === location.hostname;
    return "reseau" in e ? e.reseau === "box" : !e.ap; } catch (_) { return true; }
})();
const CLE_ADR = SUR_BOX ? "Box" : "";
const ADR = SUR_BOX
  ? {base: "claudy-base.local", cerveau: "claudy.local", camera: "claudy-cam.local", corps: "claudy-corps.local",
     oeil_gauche: "claudy-oeil-gauche.local", oeil_droit: "claudy-oeil-droit.local", bouche: "claudy-bouche.local", telecommande: "claudy-telecommande.local"}
  : {base: "192.168.100.1", cerveau: "192.168.100.164", camera: SUR_TEL ? location.hostname + ":8081" : "192.168.100.201", corps: "192.168.100.215",
     oeil_gauche: "192.168.100.211", oeil_droit: "192.168.100.212", bouche: "192.168.100.213", telecommande: "192.168.100.214"};

// ---------- envoi ----------
// Appli ouverte sur le cerveau (même adresse partout) : ce qui concerne les roues et les néons part à la base,
// dès qu'elle répond. BASE = "" quand c'est la base qui sert l'appli.
let BASE = "";
const POUR_BASE = /^\/(j|stop|libre|figure|neons|obstacle|gyro)\b/;
function urlBase(chemin) { return (POUR_BASE.test(chemin) ? BASE : "") + chemin; }
function envoyer(chemin) {
  if (surCerveau && !BASE && POUR_BASE.test(chemin)) return Promise.resolve();   // cerveau seul : pas de roues
  return fetch(urlBase(chemin), {cache: "no-store"}).then(r => { if (!r.ok) throw 0; return r; })
    .catch(() => { marquer(false); });
}
let toastT;
function toast(t) { const e = $("toast"); e.textContent = t; e.classList.add("vu"); clearTimeout(toastT); toastT = setTimeout(() => e.classList.remove("vu"), 1600); }
function marquer(ok, skr) {
  enLigne = ok;
  const p = $("point");
  p.className = "point " + (!ok ? "ko" : skr ? "ok" : "alerte");
  $("etatTexte").textContent = !ok ? "hors ligne" : skr ? "prêt" : "SKR muette";
}

// ---------- onglets ----------
$("onglets").addEventListener("click", e => {
  const b = e.target.closest("button"); if (!b) return;
  document.querySelectorAll("nav button").forEach(x => x.classList.toggle("active", x === b));
  document.querySelectorAll(".page").forEach(x => x.classList.toggle("active", x.id === "p-" + b.dataset.p));
  if (b.dataset.p === "reglages") { etat(); quiMaj(); }
  if (b.dataset.p === "moteurs") cvEtat();
  if (b.dataset.p === "pieces") pcBoucle();
  if (b.dataset.p === "bruits") brOuvrir();
});

// ---------- STOP ----------
$("stop").addEventListener("touchstart", e => { e.preventDefault(); stopNet(); }, {passive: false});
$("stop").addEventListener("click", stopNet);
function stopNet() { joyX = joyY = 0; envoyer("/stop"); cv("stop"); toast("⛔ Stop"); document.querySelectorAll(".tuile.joue").forEach(t => t.classList.remove("joue")); }

// ---------- curseurs ----------
function curseur(id, format, change) {
  const r = $(id), o = $(id + "O");
  const maj = () => { r.style.setProperty("--p", ((r.value - r.min) / (r.max - r.min) * 100) + "%"); if (o) o.textContent = format(+r.value); };
  r.addEventListener("input", () => { maj(); change && change(+r.value, false); });
  r.addEventListener("change", () => change && change(+r.value, true));
  maj();
  return {maj};
}
const cVmax = curseur("vmax", v => v + " cm/s", () => localStorage.vmax = $("vmax").value);
if (localStorage.vmax) { $("vmax").value = localStorage.vmax; cVmax.maj(); }
const cRampe = curseur("rampe", v => v ? v + " cm" : "non", () => localStorage.rampe = $("rampe").value);
if (localStorage.rampe) { $("rampe").value = localStorage.rampe; cRampe.maj(); }
const conduiteArgs = () => `&r=${$("rampe").value * 10}&d=${$("doux").checked ? 1 : 0}`;
$("doux").checked = localStorage.doux !== "0";
$("doux").addEventListener("change", () => localStorage.doux = $("doux").checked ? "1" : "0");

// ---------- joystick ----------
const joy = $("joy"), manche = $("manche"), trace = $("trace");
let joyX = 0, joyY = 0, tenu = false, enVol = false, idDoigt = null;
function joyPos(cx, cy) {
  const r = joy.getBoundingClientRect(), R = r.width / 2 * 0.72;
  let dx = cx - (r.left + r.width / 2), dy = cy - (r.top + r.height / 2);
  const d = Math.hypot(dx, dy); if (d > R) { dx *= R / d; dy *= R / d; }
  manche.style.transform = `translate(${dx}px,${dy}px)`;
  // courbe douce : précis au centre, plein pot au bord
  const k = v => Math.sign(v) * Math.pow(Math.abs(v), 1.6);
  joyX = k(dx / R); joyY = k(-dy / R);
  dessinerTrace(dx, dy, r.width);
}
function dessinerTrace(dx, dy, w) {
  const dpr = devicePixelRatio || 1;
  if (trace.width !== w * dpr) { trace.width = trace.height = w * dpr; }
  const c = trace.getContext("2d"); c.setTransform(dpr, 0, 0, dpr, 0, 0); c.clearRect(0, 0, w, w);
  if (!tenu) return;
  const g = c.createLinearGradient(w / 2, w / 2, w / 2 + dx, w / 2 + dy);
  g.addColorStop(0, "rgba(255,45,111,0)"); g.addColorStop(1, "rgba(255,45,111,.55)");
  c.strokeStyle = g; c.lineWidth = w * 0.2; c.lineCap = "round";
  c.beginPath(); c.moveTo(w / 2, w / 2); c.lineTo(w / 2 + dx, w / 2 + dy); c.stroke();
}
function joyLache() {
  tenu = false; idDoigt = null; joy.classList.remove("tenu");
  manche.style.transform = ""; joyX = joyY = 0; dessinerTrace(0, 0, joy.getBoundingClientRect().width);
  envoyer("/j?x=0&y=0&v=" + $("vmax").value * 10 + conduiteArgs());
}
joy.addEventListener("pointerdown", e => {
  e.preventDefault(); joy.setPointerCapture(e.pointerId); idDoigt = e.pointerId;
  tenu = true; joy.classList.add("tenu"); joyPos(e.clientX, e.clientY); boucleJoy();
});
joy.addEventListener("pointermove", e => { if (tenu && e.pointerId === idDoigt) joyPos(e.clientX, e.clientY); });
["pointerup", "pointercancel", "lostpointercapture"].forEach(n => joy.addEventListener(n, e => { if (tenu && e.pointerId === idDoigt) joyLache(); }));

// un message toutes les 70 ms tant que le doigt est posé (jamais deux à la fois)
let padConduit = false;      // la manette conduit (joystick gauche)
let vitesseFacteur = 1;      // R2 turbo / L2 précision
function boucleJoy() {
  if (!tenu && !padConduit) return;
  if (surCerveau && !BASE) return;
  if (!enVol) {
    enVol = true;
    const v = Math.round(Math.min(1000, $("vmax").value * 10 * vitesseFacteur));
    fetch(BASE + `/j?x=${joyX.toFixed(2)}&y=${joyY.toFixed(2)}&v=${v}${conduiteArgs()}`, {cache: "no-store"})
      .then(() => { if (!enLigne) marquer(true, true); }).catch(() => marquer(false)).finally(() => enVol = false);
  }
  affLecture();
  setTimeout(boucleJoy, 70);
}
function affLecture() {
  const v = Math.round(Math.max(Math.abs(joyY), Math.abs(joyX) * 0.6) * $("vmax").value);
  $("lVit").textContent = v;
  const a = Math.atan2(joyX, joyY) * 180 / Math.PI;
  $("lDir").textContent = v === 0 ? "—" : Math.abs(joyY) < 0.15 ? (joyX > 0 ? "↻ droite" : "↺ gauche")
    : joyY > 0 ? (Math.abs(a) < 15 ? "↑ tout droit" : a > 0 ? "↗ droite" : "↖ gauche") : "↓ recule";
}
$("libre").onclick = () => { envoyer("/libre"); toast("Roues libres : tu peux le pousser"); };
$("klaxon").onclick = () => { envoyer("/figure?n=13&doux=" + ($("doux").checked ? 1 : 0)); toast("👋 Coucou !"); };

// ---------- figures ----------
const FIGURES = [
  [1, "🌀", "Toupie 360", "un tour, il a le tournis"],
  [2, "🚀", "Turbo 720", "deux tours, vite"],
  [3, "🕺", "Danse", "déhanché et pas chassés"],
  [4, "♾️", "Huit", "deux cercles de 20 cm"],
  [5, "⛷️", "Slalom", "entre des plots imaginaires"],
  [6, "🧦", "Moonwalk", "il recule en glissant"],
  [7, "💗", "Cœur", "il dessine un cœur"],
  [8, "🙅", "Non non non", "il secoue la tête"],
  [9, "🙆", "Oui oui", "il hoche"],
  [10, "↩️", "Demi-tour", "180°"],
  [11, "🥴", "Pompette", "un verre de trop"],
  [12, "🚓", "Patrouille", "carré de 30 cm, sirènes"],
];
FIGURES.forEach(([n, ic, nom, desc]) => {
  const b = document.createElement("button"); b.className = "tuile";
  b.innerHTML = `<i>${ic}</i>${nom}<small>${desc}</small>`;
  b.onclick = () => {
    document.querySelectorAll(".tuile.joue").forEach(t => t.classList.remove("joue"));
    b.classList.add("joue"); setTimeout(() => b.classList.remove("joue"), 4000);
    envoyer(`/figure?n=${n}&doux=${$("doux").checked ? 1 : 0}`);
  };
  $("figures").appendChild(b);
});

// ---------- néons ----------
const AMBIANCES = [
  [0, "❤️", "Claudy"], [1, "🎨", "Couleur"], [2, "🫁", "Respire"], [3, "🌈", "Arc-en-ciel"], [4, "🚨", "Police"],
  [5, "🚘", "K2000"], [6, "🔥", "Feu"], [7, "🪩", "Disco"], [8, "☄️", "Comète"], [9, "🌑", "Éteint"],
  [10, "🤖", "Comme Claudy"],      // la base copie en direct les LED de Claudy (visage, voix, gens)
];
const NUANCES = ["ff0078", "ff1a1a", "ff7a00", "ffd000", "39ff14", "00e5ff", "2060ff", "8a2be2", "ffffff"];
let neon = {a: 0, c: "ff0078", l: 160, s: 5, suit: 1};
AMBIANCES.forEach(([n, ic, nom]) => {
  const b = document.createElement("button"); b.className = "tuile"; b.dataset.a = n;
  b.innerHTML = `<i>${ic}</i>${nom}`;
  b.onclick = () => { neon.a = n; envoyerNeons(); };
  $("ambiances").appendChild(b);
});
NUANCES.forEach(c => {
  const b = document.createElement("button"); b.className = "nuance"; b.dataset.c = c; b.style.background = "#" + c;
  b.setAttribute("aria-label", "couleur " + c);
  b.onclick = () => { neon.c = c; if (neon.a === 0 || neon.a >= 3 && neon.a !== 8) neon.a = 1; envoyerNeons(); };
  $("nuancier").insertBefore(b, $("nuancier").lastElementChild);
});
$("pipette").addEventListener("input", e => { neon.c = e.target.value.slice(1); if (neon.a === 0 || neon.a >= 3 && neon.a !== 8) neon.a = 1; affNeons(); });
$("pipette").addEventListener("change", envoyerNeons);
const cLum = curseur("lum", v => Math.round(v / 2.55) + " %", (v, fin) => { neon.l = v; if (fin) envoyerNeons(); });
const cVit = curseur("vit", v => v, (v, fin) => { neon.s = v; if (fin) envoyerNeons(); });
$("suit").addEventListener("change", () => { neon.suit = $("suit").checked ? 1 : 0; envoyerNeons(); });
function envoyerNeons() {
  affNeons();
  envoyer(`/neons?a=${neon.a}&c=${neon.c}&l=${neon.l}&s=${neon.s}&suit=${neon.suit}`);
}
function affNeons() {
  document.querySelectorAll("#ambiances .tuile").forEach(t => t.classList.toggle("choisi", +t.dataset.a === neon.a));
  document.querySelectorAll(".nuance").forEach(t => t.classList.toggle("choisi", t.dataset.c === neon.c));
  const c = "#" + neon.c, ap = $("apercu"), dur = (11 - neon.s) * 0.35 + "s";
  const fonds = {
    0: "linear-gradient(90deg,#c8140a,#5a0804,#c8140a)", 1: c, 2: c,
    3: "linear-gradient(90deg,red,orange,yellow,lime,cyan,blue,violet,red)",
    4: "linear-gradient(90deg,#0030ff 50%,#ff0010 50%)", 5: "radial-gradient(circle at 50% 50%,#ff0000 0 12%,#300 30%,#000 60%)",
    6: "linear-gradient(90deg,#ff3000,#ffa000,#a01000,#ff6000)", 7: "linear-gradient(90deg,#f0f,#0ff,#ff0,#0f0)",
    8: `linear-gradient(90deg,transparent 60%,${c})`, 9: "#000", 10: "linear-gradient(90deg,#28beff,#46ebaa,#28beff)",
  };
  ap.style.background = fonds[neon.a];
  ap.style.backgroundSize = neon.a === 3 || neon.a === 8 ? "200% 100%" : "";
  ap.style.animation = neon.a === 2 || neon.a === 0 || neon.a === 10 ? `resp ${dur} ease-in-out infinite` :
    neon.a === 3 || neon.a === 8 ? `defile ${dur} linear infinite` : neon.a === 4 || neon.a === 7 ? `flash ${dur} steps(2) infinite` :
    neon.a === 5 ? `k2000 ${dur} ease-in-out infinite alternate` : "";
  ap.style.opacity = neon.a === 9 ? 0 : Math.max(.15, neon.l / 255);
  $("pipette").value = c;
}
const st = document.createElement("style");
st.textContent = "@keyframes resp{50%{opacity:.25}}@keyframes defile{to{background-position:-200% 0}}@keyframes flash{50%{filter:blur(14px) hue-rotate(180deg)}}@keyframes k2000{from{transform:translateX(-40%)}to{transform:translateX(40%)}}";
document.head.appendChild(st);

// ---------- visage ----------
const HUMEURS = [[0, "😐", "Neutre"], [1, "😊", "Content"], [2, "😢", "Triste"], [3, "😠", "Fâché"], [4, "😮", "Surpris"], [5, "😴", "Endormi"], [6, "🤔", "Curieux"]];
HUMEURS.forEach(([n, ic, nom]) => {
  const b = document.createElement("button"); b.className = "tuile"; b.innerHTML = `<i>${ic}</i>${nom}`;
  b.onclick = () => { document.querySelectorAll("#humeurs .tuile").forEach(t => t.classList.toggle("choisi", t === b)); envoyer("/humeur?n=" + n); };
  $("humeurs").appendChild(b);
});
// "" : numéro retiré, pas de bouton (les numéros suivants ne bougent pas)
const ANIMS = ["", "😉 Clin d'œil", "🤪 Louche", "🙄 Roule des yeux", "🥴 Pompette", "😵‍💫 Tournis", "😍 Amoureux", "🤩 Ébloui", "😭 Larmes",
  "😡 Colère", "💤 Dodo", "👀 Suit du regard", "😲 Sursaut", "❄️ Neige", "", "😖 Hoquet", "🌈 Arc-en-ciel", "🎆 Feu d'artifice",
  "💭 Réfléchit", "👂 Écoute", "🎃 Halloween", "😤 Boude", "🥱 Bâille", "😂 Rire", "🤧 Atchoum", "👾 Glitch",
  "⚽ Balle", "✨ Luciole", "☄️ Comète", "💋 Bisou volant", "❓ Question", "❗ Exclamation", "🕰️ Heure", "🎵 Musique",
  "📶 Chargement", "🌀 Hypnose", "📡 Radar", "🌋 Lave", "🔷 Kaléidoscope", "🌌 Galaxie", "🎯 Cible", "🏁 Damier",
  "🏃 Fugue", "🏓 Rebond", "🎰 Jackpot", "⏳ 3, 2, 1", "🌠 Étoiles filantes", "🌧️ Pluie", "📟 Morse", "🔍 Zoom",
  "🌘 Éclipse", "🕳️ Trou noir", "☯️ Yin yang", "🐠 Aquarium", "👻 Fantôme", "🦋 Papillon", "🚂 Petit train", "🚀 Fusée",
  "🛸 Soucoupe", "🐟 Poissons", "🐍 Serpent", "🐝 Abeille", "🦆 Canards", "", "🍕 Pizza", "🕷️ Araignée",
  "🔋 Batterie", "🔥 Flammes", "💫 Hyperespace", "📺 Vieille télé", "🌸 Fleur",
  "🦷 Dentier", "🫧 Chewing-gum", "🚗 Essuie-glace", "🐣 Poussin", "🔮 Boule à neige", "🏓 Ping-pong", "🎲 Dés", "🏹 Qui ?", "🧞 Oracle"];
ANIMS.forEach((nom, n) => {
  if (!nom) return;
  const b = document.createElement("button"); b.className = "puce"; b.textContent = nom; b.dataset.n = n;
  b.onclick = () => { aleaStop("A"); envoyer("/anim?n=" + n); };
  $("anims").appendChild(b);
});
const b0 = document.createElement("button"); b0.className = "puce"; b0.textContent = "✋ Arrêter"; b0.onclick = () => { aleaStop("A"); envoyer("/anim?n=0"); }; $("anims").appendChild(b0);

const STYLES = ["Claudy", "Néon", "Dessin animé", "Pixel 8 bits", "Matrice LED", "Écran vert", "Terminal ambre", "Robot", "Losange",
  "Pastel", "Bonbon", "Glacier", "Chat de nuit", "Viseur", "Éclipse", "Arc-en-ciel", "Minuit", "Fantôme", "Mosaïque", "Alarme",
  "Grands yeux", "Lumignon", "Rétro TV", "Bulle",
  "🧑 Humain bleu", "🧑 Humain vert", "🧑 Humain marron", "🧑 Humain noisette", "🧑 Humain gris", "🧑 Humain humeur",
  "🥸 Moustachu", "", "🧛 Vampire", "🐉 Dragon", "🧸 Doudou", "🧟 Zombie", "⭐ Star", "🧚 Fée", "💘 Amoureux", "🐐 Chèvre", "👽 Extraterrestre", "🥊 K.-O.",
  "🏴‍☠️ Pirate", "🤓 Premier de la classe", "😎 Frimeur", "👶 Bébé", "💄 Diva", "🦆 Canard", "🐰 Lapin", "⛄ Bonhomme de neige", "", "👴 Papy ronchon"];
let style = +(localStorage.style || 0); if (!STYLES[style]) style = 0;
function montrerStyle(n) {
  style = STYLES[n] ? n : 0; localStorage.style = style;
  $("stNom").textContent = STYLES[style];
  document.querySelectorAll("#styles .puce").forEach(p => p.classList.toggle("choisi", +p.dataset.n === style));
}
function styleVoisin(sens) { let n = style; do n = (n + sens + STYLES.length) % STYLES.length; while (!STYLES[n]); choisirStyle(n); }
function choisirStyle(n) { aleaStop("S"); montrerStyle(n); envoyer("/style?n=" + style); }
STYLES.forEach((nom, n) => {
  if (!nom) return;
  const b = document.createElement("button"); b.className = "puce"; b.textContent = nom; b.dataset.n = n; b.onclick = () => choisirStyle(n);
  $("styles").appendChild(b);
});
montrerStyle(style);
$("stPrec").onclick = () => styleVoisin(-1);
$("stSuiv").onclick = () => styleVoisin(1);
// 🎲 Aléatoire : le cerveau fait défiler les animations ou les visages, sans bruit, même si l'appli est fermée
const alea = {A: false, S: false}, ALEA_NOM = {A: "anims", S: "styles"};
function aleaMaj(e) {
  const suivait = alea.S;
  for (const k of ["A", "S"]) {
    alea[k] = !!e[ALEA_NOM[k]];
    const b = $("alea" + k); b.classList.toggle("plein", alea[k]); b.setAttribute("aria-pressed", alea[k]);
    b.textContent = alea[k] ? `⏹ Arrêter l'aléatoire (${e["fait" + k]}/${e["total" + k]})` : "🎲 Aléatoire";
  }
  document.querySelectorAll("#anims .puce").forEach(p => p.classList.toggle("choisi", alea.A && +p.dataset.n === e.anim));
  if ((alea.S || suivait) && e.style >= 0 && e.style < STYLES.length) montrerStyle(e.style);
}
function aleaCmd(k, on) {
  return pcGet(cvUrl("/alea?" + ALEA_NOM[k] + "=" + (on ? 1 : 0))).then(aleaMaj)
    .catch(() => { if (on) toast("⚠️ Cerveau injoignable, ou à mettre à jour"); });
}
function aleaStop(k) { if (alea[k]) { alea[k] = false; aleaCmd(k, false); } }       // un choix à la main reprend la main
["A", "S"].forEach(k => $("alea" + k).onclick = () => aleaCmd(k, !alea[k]));
setInterval(() => { if ($("p-visage").classList.contains("active") && !document.hidden) pcGet(cvUrl("/alea")).then(aleaMaj).catch(() => {}); }, 2000);
$("cligne").onclick = () => envoyer("/cligne");
let demo = false;
function demoMaj(on) { demo = on; $("demo").classList.toggle("plein", on); $("demo").textContent = on ? "⏹ Arrêter le spectacle" : "🎪 Grand spectacle"; }
$("demo").onclick = () => {                                // le cerveau envoie tout : visages, animations, bruitages, répliques, bras, LED
  const on = !demo; demoMaj(on);
  pcGet(cvUrl("/party?boucle=1&on=" + (on ? 1 : 0))).then(e => demoMaj(e.on)).catch(() => { demoMaj(false); toast("⚠️ Cerveau injoignable"); });
};
setInterval(() => { if ($("p-visage").classList.contains("active") && !document.hidden) pcGet(cvUrl("/party")).then(e => demoMaj(e.on)).catch(() => {}); }, 4000);

// regard : le doigt guide les yeux
const reg = $("regard"); let regTenu = false, regEnVol = false, regX = 0, regY = 0;
function regPos(e) {
  const r = reg.getBoundingClientRect();
  regX = Math.max(-100, Math.min(100, Math.round(((e.clientX - r.left) / r.width * 2 - 1) * 100)));
  regY = Math.max(-100, Math.min(100, Math.round(((e.clientY - r.top) / r.height * 2 - 1) * 100)));
  reg.querySelectorAll(".iris").forEach(i => i.style.transform = `translate(${regX * .16}px,${regY * .16}px)`);
}
function boucleRegard() {
  if (!regTenu) return;
  if (!regEnVol) { regEnVol = true; fetch(`/regard?x=${regX}&y=${regY}`).catch(() => 0).finally(() => regEnVol = false); }
  setTimeout(boucleRegard, 90);
}
reg.addEventListener("pointerdown", e => { e.preventDefault(); reg.setPointerCapture(e.pointerId); regTenu = true; regPos(e); boucleRegard(); });
reg.addEventListener("pointermove", e => { if (regTenu) regPos(e); });
["pointerup", "pointercancel"].forEach(n => reg.addEventListener(n, () => {
  regTenu = false; reg.querySelectorAll(".iris").forEach(i => i.style.transform = ""); setTimeout(() => envoyer("/regard?libre=1"), 120);
}));

// panneau LED
const SCENES = [[6, "✨", "Auto"], [0, "🙂", "Visage"], [1, "🕰️", "Horloge"], [2, "🐠", "Aquarium"], [3, "🏓", "Pong"], [5, "🎉", "Fête"]];
SCENES.forEach(([n, ic, nom]) => {
  const b = document.createElement("button"); b.className = "tuile"; b.innerHTML = `<i>${ic}</i>${nom}`;
  b.onclick = () => { document.querySelectorAll("#scenes .tuile").forEach(t => t.classList.toggle("choisi", t === b)); envoyer("/scene?n=" + n); };
  $("scenes").appendChild(b);
});
const FETES = [[2, "🍫 Saint-Nicolas"], [3, "🎆 Nouvel an"], [4, "💘 Saint-Valentin"], [5, "🦇 Halloween"], [6, "🎂 Anniversaire"]];
FETES.forEach(([n, nom]) => {
  const b = document.createElement("button"); b.className = "puce"; b.textContent = nom; b.onclick = () => envoyer(`/scene?n=5&p=${n}`);
  $("fetes").appendChild(b);
});
$("envoyer").onclick = () => { const t = $("texte").value.trim(); if (t) { envoyer("/texte?t=" + encodeURIComponent(t)); toast("Message envoyé au panneau"); } };
curseur("panlum", v => Math.round(v / 2.55) + " %", (v, fin) => { if (fin) envoyer("/panlum?l=" + v); });


// ---------- manette PS5 / Xbox (appairée à l'iPhone, lue par Safari) ----------
let padAvant = [], padRegard = false, humeurPad = 1;
const PAD_BOUTONS = {0: "✕ / A", 1: "○ / B", 2: "□ / X", 3: "△ / Y", 4: "L1 / LB", 5: "R1 / RB", 6: "L2 / LT", 7: "R2 / RT",
  8: "Share / Vue", 9: "Options / Menu", 10: "L3 (stick g.)", 11: "R3 (stick d.)", 12: "Croix ↑", 13: "Croix ↓", 14: "Croix ←", 15: "Croix →"};
const fig = n => () => envoyer(`/figure?n=${n}&doux=${$("doux").checked ? 1 : 0}`);
const ambiancePlus = d => () => { neon.a = (neon.a + d + AMBIANCES.length) % AMBIANCES.length; envoyerNeons(); toast(AMBIANCES[neon.a][1] + " " + AMBIANCES[neon.a][2]); };
const humeurPlus = d => () => { humeurPad = (humeurPad + d + HUMEURS.length) % HUMEURS.length; envoyer("/humeur?n=" + humeurPad); toast(HUMEURS[humeurPad][1] + " " + HUMEURS[humeurPad][2]); };
const ACTIONS = {
  rien: {t: "— rien —"},
  stop: {t: "⛔ STOP", f: () => stopNet()},
  turbo: {t: "🚀 Turbo (tant qu'on appuie)"},
  doux: {t: "🐢 Tout doux (tant qu'on appuie)"},
  libre: {t: "🫳 Roue libre", f: () => { envoyer("/libre"); toast("Roues libres"); }},
  ...Object.fromEntries(FIGURES.map(([n, ic, nom]) => ["f" + n, {t: ic + " " + nom, f: fig(n)}])),
  coucou: {t: "👋 Coucou", f: fig(13)},
  neonP: {t: "💡 Néons : ambiance suivante", f: ambiancePlus(1)},
  neonM: {t: "💡 Néons : ambiance précédente", f: ambiancePlus(-1)},
  neonOff: {t: "🌑 Néons éteints / allumés", f: () => { neon.a = neon.a === 9 ? 0 : 9; envoyerNeons(); }},
  humP: {t: "🙂 Humeur suivante", f: humeurPlus(1)},
  humM: {t: "🙂 Humeur précédente", f: humeurPlus(-1)},
  styP: {t: "🎭 Style du visage suivant", f: () => { choisirStyle(style + 1); toast(STYLES[style]); }},
  styM: {t: "🎭 Style du visage précédent", f: () => { choisirStyle(style - 1); toast(STYLES[style]); }},
  cligne: {t: "😉 Cligner", f: () => envoyer("/cligne")},
  demo: {t: "🎪 Grand spectacle (marche/arrêt)", f: () => $("demo").onclick()},
  animH: {t: "🎰 Animation au hasard", f: () => { const n = 1 + Math.floor(Math.random() * (ANIMS.length - 1)); envoyer("/anim?n=" + n); toast(ANIMS[n]); }},
  rire: {t: "😂 Rire", f: () => envoyer("/anim?n=23")},
  amour: {t: "😍 Amoureux", f: () => envoyer("/anim?n=6")},
  atchoum: {t: "🤧 Atchoum", f: () => envoyer("/anim?n=24")},
  ps0: {t: "🦾 Preset 1 (Oui)", f: () => cv("jouer", "p=0")},
  ps1: {t: "🦾 Preset 2 (Non)", f: () => cv("jouer", "p=1")},
  ps2: {t: "🦾 Preset 3 (Coucou)", f: () => cv("jouer", "p=2")},
  ps3: {t: "🦾 Preset 4", f: () => cv("jouer", "p=3")},
  suivi: {t: "👀 Il suit les gens (marche/arrêt)", f: () => { $("rdSuivi").checked = !$("rdSuivi").checked; $("rdSuivi").onchange(); }},
  feu: {t: "💥 Feu ! (futur Nerf)", f: () => { envoyer("/feu"); toast("💥 Pan !"); }},
  scene: {t: "🖼️ Panneau : scène suivante", f: (() => { let k = 0; return () => { k = (k + 1) % SCENES.length; envoyer("/scene?n=" + SCENES[k][0]); toast(SCENES[k][1] + " " + SCENES[k][2]); }; })()},
};
const PAD_DEFAUT = {0: "f1", 1: "stop", 2: "f3", 3: "coucou", 4: "neonM", 5: "neonP", 6: "doux", 7: "turbo",
  8: "demo", 9: "cligne", 10: "libre", 11: "animH", 12: "humP", 13: "humM", 14: "styM", 15: "styP"};
let padMap = Object.assign({}, PAD_DEFAUT, JSON.parse(localStorage.padMap || "{}"));
function dessinerPadMap() {
  const z = $("padMap"); z.innerHTML = "";
  for (const [i, nom] of Object.entries(PAD_BOUTONS)) {
    const l = document.createElement("div"); l.className = "map"; l.dataset.b = i;
    const sel = document.createElement("select");
    for (const [k, a] of Object.entries(ACTIONS)) { const o = document.createElement("option"); o.value = k; o.textContent = a.t; sel.appendChild(o); }
    sel.value = ACTIONS[padMap[i]] ? padMap[i] : "rien";
    sel.onchange = () => { padMap[i] = sel.value; localStorage.padMap = JSON.stringify(padMap); toast(nom + " → " + ACTIONS[sel.value].t); };
    l.innerHTML = `<b>${nom}</b>`; l.appendChild(sel); z.appendChild(l);
  }
}
dessinerPadMap();
$("padDefaut").onclick = () => { padMap = Object.assign({}, PAD_DEFAUT); localStorage.removeItem("padMap"); dessinerPadMap(); toast("Boutons d'origine"); };
function padBouton(b, i) { return b[i] && (b[i].pressed || b[i].value > 0.5); }
function bouclePad() {
  const pads = navigator.getGamepads ? [...navigator.getGamepads()].filter(Boolean) : [];
  const g = pads[0];
  if (!g) { if (padConduit) { padConduit = false; joyLache(); } requestAnimationFrame(bouclePad); return; }
  const b = g.buttons, ax = g.axes, zm = 0.12;
  const mort = v => Math.abs(v) < zm ? 0 : Math.sign(v) * (Math.abs(v) - zm) / (1 - zm);
  // conduite
  const lx = mort(ax[0] || 0), ly = mort(ax[1] || 0);
  const val = n => Object.keys(padMap).filter(i => padMap[i] === n).reduce((m, i) => Math.max(m, b[i] ? b[i].value || (b[i].pressed ? 1 : 0) : 0), 0);
  vitesseFacteur = Math.max(0.2, 1 + val("turbo") - val("doux") * 0.6);
  if (!tenu) {
    if (lx || ly) {
      const k = v => Math.sign(v) * Math.pow(Math.abs(v), 1.6);
      joyX = k(lx); joyY = k(-ly);
      const r = joy.getBoundingClientRect(), R = r.width / 2 * 0.72;
      manche.style.transform = `translate(${lx * R}px,${ly * R}px)`;
      if (!padConduit) { padConduit = true; boucleJoy(); }
    } else if (padConduit) { padConduit = false; joyLache(); }
  }
  // regard (stick droit)
  const rx = mort(ax[2] || 0), ry = mort(ax[3] || 0);
  if (rx || ry) {
    regX = Math.round(rx * 100); regY = Math.round(ry * 100);
    if (!regEnVol) { regEnVol = true; fetch(`/regard?x=${regX}&y=${regY}`).catch(() => 0).finally(() => setTimeout(() => regEnVol = false, 90)); }
    padRegard = true;
  } else if (padRegard) { padRegard = false; envoyer("/regard?libre=1"); }
  // boutons : actions choisies dans Réglages (à l'appui ; turbo / tout doux tant qu'on appuie)
  for (const i of Object.keys(PAD_BOUTONS)) {
    const act = ACTIONS[padMap[i]]; if (!act) continue;
    if (padBouton(b, +i) && !padAvant[i] && act.f) act.f();
    const ligne = document.querySelector(`.map[data-b="${i}"]`); if (ligne) ligne.classList.toggle("vu", padBouton(b, +i));
  }
  padAvant = b.map((x, i) => padBouton(b, i));
  requestAnimationFrame(bouclePad);
}
function nomPad(id) { return /dualsense|054c|playstation|ps5/i.test(id) ? "PS5" : /dualshock|ps4/i.test(id) ? "PS4" : /xbox|045e/i.test(id) ? "Xbox" : "manette"; }
window.addEventListener("gamepadconnected", e => {
  const n = nomPad(e.gamepad.id);
  $("padEtat").textContent = "🎮 Manette " + n + " connectée";
  toast("🎮 Manette " + n + " prête");
});
window.addEventListener("gamepaddisconnected", () => { $("padEtat").textContent = "Manette déconnectée."; toast("🎮 Manette partie"); });
requestAnimationFrame(bouclePad);

// ---------- moteurs : servos, radar et presets du cerveau (il garde tout, l'appli ne fait que demander) ----------
// cerveau : claudy.local sur la box, adresse fixe 192.168.100.164 sur le Wi-Fi « Claudy robot » de la base
["cvAdr", "camAdr"].forEach(k => { if (/^192\.168\.4\./.test(localStorage[k] || "")) localStorage.removeItem(k); });   // anciennes adresses
let cvAdr = localStorage["cvAdr" + CLE_ADR] || ADR.cerveau, cvDernier = null, cvEnVol = false;
const SERVOS = ["Cou", "Tête", "Bras droit", "Bras gauche"];
function cvUrl(q) { return "http://" + cvAdr.replace(/^https?:\/\//, "").replace(/\/+$/, "") + q; }
function cv(c, p) {
  const ctl = new AbortController(); setTimeout(() => ctl.abort(), 2500);
  return fetch(cvUrl("/cmd?c=" + c + (p ? "&" + p : "")), {cache: "no-store", signal: ctl.signal})
    .then(r => r.ok ? r.json() : Promise.reject()).then(e => { cvMaj(e); return e; })
    .catch(() => { cvMarquer(false); });
}
function cvMarquer(ok) {
  $("cvPoint").className = "point " + (ok ? "ok" : "ko");
  $("cvEtat").textContent = ok ? "Cerveau : connecté" : "Cerveau injoignable (" + cvAdr + ")";
}
// curseurs des 4 servos
const cvCurseurs = SERVOS.map((nom, i) => {
  const l = document.createElement("div"); l.className = "reglage";
  l.innerHTML = `<label for="sv${i}">${nom}</label><input type="range" id="sv${i}" min="-90" max="90" step="1" value="0"><output id="sv${i}O">0°</output>`;
  $("servos").appendChild(l);
  const r = l.querySelector("input"); let tenu = false, envie = null;
  const pousse = () => {                         // jamais deux envois à la fois, le dernier gagne
    if (envie === null || cvEnVol) return;
    const a = envie; envie = null; cvEnVol = true;
    cv("angle", `i=${i}&a=${a}`).finally(() => { cvEnVol = false; pousse(); });
  };
  const c = curseur("sv" + i, v => v + "°", (v) => { envie = v; pousse(); });
  r.addEventListener("pointerdown", () => tenu = true);
  r.addEventListener("pointerup", () => tenu = false);
  r.addEventListener("pointercancel", () => tenu = false);
  return {r, c, tenu: () => tenu || envie !== null};
});
function cvMaj(e) {
  if (!e || !e.servos) return;
  cvDernier = e; cvMarquer(true);
  e.servos.forEach((s, i) => {
    const k = cvCurseurs[i]; if (!k) return;
    k.r.min = s.mini; k.r.max = s.maxi;
    if (!k.tenu()) k.r.value = Math.round(s.cible);
    k.r.disabled = s.voie < 0; k.c.maj();
    k.r.parentNode.style.opacity = s.actif ? 1 : .55;
  });
  const rd = e.radar || {};
  if (document.activeElement !== $("rdSuivi")) $("rdSuivi").checked = !!rd.suivi;
  $("rdTeteL").style.display = rd.tete === undefined ? "none" : "";      // cerveau pas encore à jour
  if (document.activeElement !== $("rdTete")) $("rdTete").checked = !!rd.tete;
  if (document.activeElement !== $("rdInv")) $("rdInv").checked = !!rd.inv;
  if (document.activeElement !== $("rdBase")) $("rdBase").checked = !!rd.base;
  if (document.activeElement !== $("rdBinv")) $("rdBinv").checked = !!rd.binv;
  $("rdBinvL").style.display = $("rdBase").checked ? "" : "none";
  if (document.activeElement !== $("rdVivant")) $("rdVivant").checked = !!rd.vivant;
  if (document.activeElement !== $("rdVinv")) $("rdVinv").checked = !!rd.vinv;
  $("rdVinvL").style.display = $("rdVivant").checked ? "" : "none";
  const cl = (rd.cibles || []).slice().sort((a, b) => a.y - b.y);
  $("rdInfo").textContent = !rd.ok ? "radar muet" : !cl.length ? "personne en vue" :
    cl.length + (cl.length > 1 ? " personnes" : " personne") + ", la plus proche à " + (cl[0].y / 1000).toFixed(1).replace(".", ",") + " m";
  dessinerPresets();
  dessinerRadar(rd);
  rgAff();
}
// plan du radar vu de dessus : Claudy en bas, arcs tous les mètres (jusqu'à 4 m), la personne suivie en rose
function dessinerRadar(rd) {
  const c = $("rdPlan"), dpr = devicePixelRatio || 1, w = c.clientWidth, h = c.clientHeight;
  if (!w) return;
  if (c.width !== w * dpr) { c.width = w * dpr; c.height = h * dpr; }
  const g = c.getContext("2d"); g.setTransform(dpr, 0, 0, dpr, 0, 0); g.clearRect(0, 0, w, h);
  const ox = w / 2, oy = h - 10, k = (h - 20) / 4000;           // le radar donne des mm ; plan jusqu'à 4 m
  g.strokeStyle = "#2c2635"; g.fillStyle = "#6e6680"; g.font = "11px sans-serif"; g.lineWidth = 1;
  for (let m = 1; m <= 4; m++) { g.beginPath(); g.arc(ox, oy, m * 1000 * k, Math.PI * 1.17, Math.PI * 1.83); g.stroke(); g.fillText(m + " m", ox + 4, oy - m * 1000 * k + 12); }
  [-60, 60].forEach(a => { const r = a * Math.PI / 180; g.beginPath(); g.moveTo(ox, oy); g.lineTo(ox + Math.sin(r) * 4000 * k, oy - Math.cos(r) * 4000 * k); g.stroke(); });
  g.fillStyle = "#fff"; g.beginPath(); g.arc(ox, oy, 6, 0, 7); g.fill();
  (rd.cibles || []).forEach(t => {
    const suivie = rd.suivi && t.n === rd.suivie;
    g.fillStyle = suivie ? "#ff2d6f" : "#00dcff";
    g.beginPath(); g.arc(ox + t.x * k, oy - t.y * k, suivie ? 9 : 7, 0, 7); g.fill();
    g.fillStyle = "#f3eff7"; g.fillText((t.y / 1000).toFixed(1).replace(".", ",") + " m", ox + t.x * k + 11, oy - t.y * k + 4);
  });
}
// réglage des moteurs : on pousse avec les flèches, « Butée ici » / « Droit ici » enregistrent aussitôt dans le cerveau (reglage.h)
let rgI = 0, rgTenu = null;
const rgAvant = {};                              // réglages de chaque moteur avant qu'on y touche, pour « Annuler »
SERVOS.forEach((nom, i) => {
  const b = document.createElement("button"); b.className = "puce" + (i ? "" : " choisi"); b.textContent = nom;
  b.onclick = () => { rgI = i; document.querySelectorAll("#rgServos .puce").forEach((p, j) => p.classList.toggle("choisi", j === i)); rgAff(); };
  $("rgServos").appendChild(b);
});
function rgS() { return cvDernier && cvDernier.servos && cvDernier.servos[rgI]; }
function rgAff() {
  const s = rgS(); if (!s) return;
  const vieux = !s.course, [lo, hi] = s.course || [-90, 90], libre = s.voie >= 0 && !vieux;
  const x = a => Math.max(0, Math.min(100, (a - lo) / (hi - lo) * 100)) + "%";
  $("rgPlage").style.left = x(s.mini); $("rgPlage").style.right = "calc(100% - " + x(s.maxi) + ")";
  $("rgZeroT").style.left = x(0); $("rgPos").style.left = x(s.pos);
  $("rgAngle").textContent = Math.round(s.pos) + "°"; $("rgMin").textContent = "⇤ " + s.mini + "°"; $("rgMax").textContent = s.maxi + "° ⇥";
  $("rgMoins").lastChild.textContent = rgI > 1 ? "lever" : ""; $("rgPlus").lastChild.textContent = rgI > 1 ? "baisser" : "";
  const pousse = cvDernier.reglage === rgI;
  ["rgMoins", "rgPlus", "rgEssai", "rgDroit"].forEach(k => $(k).disabled = !libre);
  $("rgMinIci").disabled = !libre || !pousse || s.pos > 0; $("rgMaxIci").disabled = !libre || !pousse || s.pos < 0;
  $("rgAnnule").disabled = !rgAvant[rgI];
  if (document.activeElement !== $("rgSens")) $("rgSens").checked = s.sens < 0;
  if (document.activeElement !== $("rgVit")) { $("rgVit").value = cvDernier.vitesse; cRgVit.maj(); }
  $("rgInfo").textContent = vieux ? "Le cerveau doit être mis à jour." : s.voie < 0 ? "Pas branché" :
    s.pos >= hi - .5 || s.pos <= lo + .5 ? (rgI === 1 ? "Maximum permis pour la tête (20°)" : "Bout de course du servo") :
    s.pos < s.mini - .5 || s.pos > s.maxi + .5 ? "Au-delà de la butée enregistrée" : "\u00a0";
}
const cRgVit = curseur("rgVit", v => v + "°/s", (v, fini) => { if (fini) { cv("vitesse", "v=" + v + "&garde=1"); $("rgVit").blur(); } });
function rgNoter() { const s = rgS(); if (s && !rgAvant[rgI]) rgAvant[rgI] = {reglage: s.reglage, mini: s.mini, maxi: s.maxi, sens: s.sens}; }
// tant que le doigt reste posé, un petit ordre à la fois ; doigt levé ou cerveau muet = il s'arrête
async function rgPousser(b) {
  if (rgTenu) return;
  const moi = rgTenu = {}, i = rgI, t0 = Date.now(), d = +b.dataset.d; b.classList.add("tenu");
  do {
    const e = await cv("pousser", `i=${i}&d=${d * (Date.now() - t0 > 500 ? 2 : 1)}`);
    if (!e) break;
    await new Promise(r => setTimeout(r, Date.now() - t0 < 350 ? 300 : 70));   // appui bref = 1° seulement
  } while (rgTenu === moi && !document.hidden);
  if (rgTenu === moi) rgTenu = null;
  b.classList.remove("tenu");
}
["rgMoins", "rgPlus"].forEach(k => {
  const b = $(k);
  b.addEventListener("pointerdown", e => { e.preventDefault(); if (b.disabled) return; try { b.setPointerCapture(e.pointerId); } catch (_) {} rgPousser(b); });
  ["pointerup", "pointercancel", "lostpointercapture"].forEach(t => b.addEventListener(t, () => rgTenu = null));
  b.addEventListener("contextmenu", e => e.preventDefault());
});
function rgGarder(c, p, dire) {
  const i = rgI; rgNoter();
  cv(c, "i=" + i + p).then(e => toast(e ? "💾 " + SERVOS[i] + " : " + dire(e.servos[i]) : "Cerveau injoignable"));
}
$("rgMinIci").onclick = () => rgGarder("butee", "&cote=-1", s => "butée à " + s.mini + "°");
$("rgMaxIci").onclick = () => rgGarder("butee", "&cote=1", s => "butée à " + s.maxi + "°");
$("rgDroit").onclick = () => rgGarder("droit", "", () => "c'est droit ici");
$("rgEssai").onclick = () => cv("essai", "i=" + rgI).then(e => e && toast("▶︎ D'une butée à l'autre. ✋ Figer pour l'arrêter"));
function rgConfig(v, dire) {
  const i = rgI;
  cv("config", `i=${i}&reglage=${v.reglage}&mini=${v.mini}&maxi=${v.maxi}&sens=${v.sens}`).then(e => e && cv("sauver")).then(e => toast(e ? dire : "Cerveau injoignable"));
}
$("rgAnnule").onclick = () => { const v = rgAvant[rgI]; if (!v) return; delete rgAvant[rgI]; rgConfig(v, "↩︎ " + SERVOS[rgI] + " : réglages d'avant remis"); };
$("rgSens").onchange = () => { const s = rgS(); $("rgSens").blur(); if (!s) return; rgNoter(); rgConfig({reglage: s.reglage, mini: s.mini, maxi: s.maxi, sens: $("rgSens").checked ? -1 : 1}, "💾 Sens enregistré"); };
let cvTimer = null;
function cvEtat() {
  if (!$("p-moteurs").classList.contains("active")) { cvTimer = null; return; }
  const ctl = new AbortController(); setTimeout(() => ctl.abort(), 2500);
  fetch(cvUrl("/etat"), {cache: "no-store", signal: ctl.signal}).then(r => r.json()).then(cvMaj).catch(() => cvMarquer(false))
    .finally(() => { clearTimeout(cvTimer); cvTimer = setTimeout(cvEtat, 700); });
}
$("rdSuivi").onchange = $("rdInv").onchange = $("rdBase").onchange = $("rdBinv").onchange = () => {
  $("rdBinvL").style.display = $("rdBase").checked ? "" : "none";
  cv("suivi", `on=${$("rdSuivi").checked ? 1 : 0}&inv=${$("rdInv").checked ? 1 : 0}&b=${$("rdBase").checked ? 1 : 0}&binv=${$("rdBinv").checked ? 1 : 0}`);
  toast($("rdSuivi").checked ? "👀 Il te suit du regard" : "Suivi coupé, jusqu'au prochain démarrage");
};
$("rdTete").onchange = () => { cv("tete", `on=${$("rdTete").checked ? 1 : 0}`); toast($("rdTete").checked ? "👀 La tête aide le cou" : "La tête reste droite"); };
$("rdVivant").onchange = $("rdVinv").onchange = () => {
  $("rdVinvL").style.display = $("rdVivant").checked ? "" : "none";
  cv("vivant", `on=${$("rdVivant").checked ? 1 : 0}&inv=${$("rdVinv").checked ? 1 : 0}`);
  toast($("rdVivant").checked ? "👀 Ses yeux te suivent" : "Regard libre");
};
$("cvTenir").onclick = () => { cv("stop"); toast("✋ Servos figés"); };
$("cvDroit").onclick = () => { cv("montage"); toast("🧍 Tout droit, suivi coupé"); };
$("cvRelache").onclick = () => { cv("relacher"); toast("💤 Servos relâchés"); };
$("cvDemo").onclick = () => { cv("demo"); toast("🎪 Démo : les butées protègent les bras"); };
// presets
let psJoue = -2;
function dessinerPresets() {
  const z = $("presets"), e = cvDernier; if (!e || !e.presets) return;
  const cle = JSON.stringify(e.presets) + e.joue; if (z.dataset.cle === cle) return; z.dataset.cle = cle;
  z.innerHTML = "";
  e.presets.forEach((p, k) => {
    if (!p.poses) return;
    const b = document.createElement("button"); b.className = "tuile" + (e.joue === k ? " joue" : "");
    const n = p.poses.split(";").length;
    b.innerHTML = `<i>${["👍", "🙅", "👋", "🧐", "🧍", "⭐", "🎵", "💫"][k]}</i>${p.nom || "Case " + (k + 1)}<small>${n} pose${n > 1 ? "s" : ""}</small>`;
    b.onclick = () => { cv("jouer", "p=" + k); toast("▶︎ " + (p.nom || "Case " + (k + 1))); };
    z.appendChild(b);
  });
  if (!z.children.length) z.innerHTML = `<p class="note">Aucun preset : crée-en un plus bas.</p>`;
  const sel = $("psCase"), v = sel.value;
  sel.innerHTML = e.presets.map((p, k) => `<option value="${k}">${k + 1}${p.poses ? " · " + p.nom : " · vide"}</option>`).join("");
  sel.value = v || e.presets.findIndex(p => !p.poses) || 0; if (sel.selectedIndex < 0) sel.value = 0;
}
let psPoses = [];
function psAff() {
  $("psPoses").textContent = psPoses.length ? psPoses.map((p, j) => (j + 1) + ". " + p.map((a, i) => a === "x" ? "" : SERVOS[i].split(" ")[0].toLowerCase() + " " + a + "°").filter(Boolean).join(", ")).join("\n") : "Aucune pose.";
  $("psPoses").style.whiteSpace = "pre-line";
}
$("psAjout").onclick = () => {
  const e = cvDernier; if (!e) return toast("Cerveau injoignable");
  if (psPoses.length >= 8) return toast("8 poses maximum");
  psPoses.push(e.servos.map(s => s.actif ? Math.round(s.cible) : "x")); psAff();
};
$("psVider").onclick = () => { psPoses = []; psAff(); };
$("psSauver").onclick = () => {
  const k = +$("psCase").value, nom = $("psNom").value.trim() || "Preset " + (k + 1);
  if (!psPoses.length) return toast("Ajoute au moins une pose");
  cv("preset", `p=${k}&nom=${encodeURIComponent(nom)}&poses=${encodeURIComponent(psPoses.map(p => p.join(",")).join(";"))}`)
    .then(e => { if (e) { toast("⭐ « " + nom + " » enregistré"); psPoses = []; psAff(); $("psNom").value = ""; } });
};
$("psEffacer").onclick = () => { const k = +$("psCase").value; cv("preset", `p=${k}&nom=&poses=`).then(e => e && toast("Case " + (k + 1) + " vidée")); };
$("psCase").onchange = () => { const p = cvDernier && cvDernier.presets[+$("psCase").value]; if (p && p.poses) $("psNom").value = p.nom; };
$("cvAdr").value = cvAdr;
$("cvAdrOk").onclick = () => { const v = $("cvAdr").value.trim(); cvAdr = v || ADR.cerveau; if (v) localStorage["cvAdr" + CLE_ADR] = v; else localStorage.removeItem("cvAdr" + CLE_ADR); $("cvAdr").value = cvAdr; cvEtat(); toast("Adresse du cerveau : " + cvAdr); };

// ---------- Wi-Fi ----------
// La box est envoyée à TOUTES les cartes Wi-Fi (cerveau, caméra, corps, puis la base en dernier) ; chacune redémarre dessus.
// Yeux, bouche, télécommande la reçoivent du cerveau / de la base au moment d'une mise à jour.
function boxPartout(s, m) {
  const q = `ssid=${encodeURIComponent(s)}&mdp=${encodeURIComponent(m)}`, fois = [];
  const go = url => { const a = new AbortController(); setTimeout(() => a.abort(), 3000);
    return fetch(url, {cache: "no-store", mode: "no-cors", signal: a.signal}).then(() => true, () => false); };
  const nom = {cerveau: "cerveau", camera: "caméra", corps: "corps", base: "base"};
  return Promise.all([
    go(cvUrl("/cmd?c=" + (s ? "wifi&" + q : "oublierwifi"))).then(ok => ok || fois.push(nom.cerveau)),
    go(camUrl("/reglages?" + q)).then(ok => ok || fois.push(nom.camera)),
    go(majUrl("corps", "/wifi?" + q)).then(ok => ok || fois.push(nom.corps)),
  ]).then(() => surCerveau ? go("http://" + ADR.base + "/wifi?" + q).then(ok => ok || fois.push(nom.base))
                           : go("/wifi?" + q).then(ok => ok || fois.push(nom.base)))
    .then(() => fois);
}
$("wifiOk").onclick = () => {
  const s = $("ssid").value.trim(); if (!s) return toast("Mets le nom de la box");
  toast("Envoi de la box à toutes les cartes…");
  boxPartout(s, $("mdp").value).then(ko => {
    $("mdp").value = "";
    toast(ko.length ? "Pas joint : " + ko.join(", ") + " (allumé ?)" : "✅ Box envoyée : mets l'iPhone sur la box puis ouvre claudy-base.local");
  });
};
$("wifiOff").onclick = () => {
  boxPartout("", "").then(ko => toast(ko.length ? "Pas joint : " + ko.join(", ") : "Box oubliée partout : Wi-Fi « Claudy robot »"));
};

// ---------- « Ma 5G » : le cerveau entre sur le partage de connexion de l'iPhone (tel5g.h) ----------
const TEL_URL = "http://172.20.10.13";
let telSuivre = 0;                               // jusqu'à quand on guette le cerveau de l'autre côté
function telAffiche(j) {
  $("telInfo").textContent = (j.nom ? "iPhone : " + j.nom + (j.msg ? " · " + j.msg : "") : "Aucun iPhone enregistré.") + (j.ip ? " · http://" + j.ip : "");
  $("telGo").textContent = j.etat ? "↩️ Revenir au Wi-Fi normal" : "🚀 Forcer la 5G";
  $("telGo").dataset.go = j.etat ? "0" : "1";
  $("telSeul").hidden = !("seul" in j);          // cerveau pas encore à jour
  $("telSeul").dataset.on = j.seul && !j.pause ? "1" : "0";
  $("telSeul").textContent = "🤖 Tout seul : " + (!j.seul ? "non" : j.pause ? "en pause" : "oui");
  if (j.ko) $("telInfo").textContent += " · caméra : " + (j.ko / 1024).toFixed(1).replace(".", ",") + " Mo de 5G depuis l'allumage";
  if (!$("telNom").value && j.nom) $("telNom").value = j.nom;
}
function telDemande(q) { return pcGet(cvUrl("/tel" + (q || ""))).then(j => { telAffiche(j); return j; }); }
const telMuet = () => { $("telInfo").textContent = "Cerveau injoignable, ou pas encore à jour."; };
$("telOk").onclick = () => {
  const n = $("telNom").value.trim();
  if (n && !$("telMdp").value) return toast("Mets aussi le mot de passe");
  telDemande("?nom=" + encodeURIComponent(n) + "&mdp=" + encodeURIComponent($("telMdp").value))
    .then(() => { $("telMdp").value = ""; toast(n ? "✅ iPhone enregistré" : "iPhone oublié"); }).catch(telMuet);
};
$("telSeul").onclick = () => telDemande("?seul=" + ($("telSeul").dataset.on === "1" ? "0" : "1")).catch(telMuet);
$("telGo").onclick = () => {
  const go = $("telGo").dataset.go || "1";
  telDemande("?go=" + go).then(j => {
    if (go === "1" && j.etat) { telSuivre = Date.now() + 300000; toast("Ouvre Réglages › Partage de connexion et restes-y"); }
    else if (go === "1") toast(j.msg);
  }).catch(telMuet);
};
// L'iPhone change de Wi-Fi : l'appli restée ouverte retrouve le cerveau de l'autre côté toute seule
let telPerdu = 0, cvPerdu = 0;                    // cvPerdu : il est peut-être passé sur l'iPhone tout seul
setInterval(() => {
  if (document.hidden) return;
  if ($("p-reglages").classList.contains("active")) telDemande().catch(telMuet);
  if (!SUR_TEL && surCerveau) pcGet("/tel").then(() => cvPerdu = 0).catch(() => cvPerdu++);
  if (!SUR_TEL && (Date.now() < telSuivre || cvPerdu >= 2)) pcGet(TEL_URL + "/etat").then(e => { if (e.tel && e.tel.etat === 3) location.href = TEL_URL; }).catch(() => {});
  if (SUR_TEL) pcGet("/tel").then(() => telPerdu = 0).catch(() => {
    if (++telPerdu >= 3) pcGet("http://192.168.100.164/etat").then(e => { if ("pca" in e) location.href = "http://192.168.100.164"; }).catch(() => {});
  });
}, 4000);

// ---------- pièces du 19 déc. : son, micros, LED, MPU6050 (cerveau), obstacles (base), caméra ----------
let pcVue = "son", pcT = null, pcD = null;
function pcGet(url) { const c = new AbortController(); setTimeout(() => c.abort(), 2500); return fetch(url, {cache: "no-store", signal: c.signal}).then(r => r.ok ? r.json() : Promise.reject()); }
// ---------- la base garde son cap avec le gyro de Claudy (/gyro de la base ; ligne cachée si elle ne le connaît pas) ----------
function gyMaj(g) {
  $("gyLigne").hidden = false;
  $("gyOn").checked = g.actif;
  $("gyInfo").textContent = !g.present ? "Gyro pas entendu : Claudy est-il allumé ?" : !g.ok ? "Réglage du gyro : ne bouge plus 2 secondes" :
    !g.actif ? "Coupé : la base roule sans correction" : g.tient ? `Tout droit, écart ${g.ecart.toFixed(1)}°` :
    "Prêt" + (g.demande ? ` · dernier ordre ${g.demande.toFixed(0)}°, fait ${g.final.toFixed(0)}°` : "");
}
function gy(q = "") { return (surCerveau && !BASE) ? Promise.resolve() : pcGet(BASE + "/gyro" + q).then(gyMaj).catch(() => { $("gyLigne").hidden = true; }); }
$("gyOn").addEventListener("change", () => gy("?on=" + ($("gyOn").checked ? 1 : 0)));
setInterval(() => { if (!document.hidden && $("p-conduire").classList.contains("active")) gy(); }, 1000);
function pc(chemin) { return pcGet(cvUrl(chemin)).then(e => { pcMaj(e); return e; }).catch(() => { $("sonEtat").textContent = $("mpuInfo").textContent = "Cerveau injoignable (" + cvAdr + ") : adresse dans l'onglet Moteurs"; }); }
document.querySelectorAll("#pcChoix .puce").forEach(b => b.onclick = () => {
  pcVue = b.dataset.pc;
  document.querySelectorAll("#pcChoix .puce").forEach(x => x.classList.toggle("choisi", x === b));
  document.querySelectorAll("#p-pieces .pc").forEach(x => x.hidden = x.id !== "pc-" + pcVue);
  pcBoucle();
});
function pcBoucle() {
  clearTimeout(pcT);
  if (!$("p-pieces").classList.contains("active")) return;
  let p;
  if (pcVue === "obst") p = surCerveau && !BASE ? Promise.resolve($("obInfo").textContent = "Base absente : le capteur est sur la base roulante.") : pcGet(BASE + "/obstacle").then(obMaj).catch(() => $("obInfo").textContent = "Base injoignable");
  else if (pcVue === "cam") p = camEtat();
  else p = pc("/pieces");
  Promise.resolve(p).finally(() => { pcT = setTimeout(pcBoucle, pcVue === "mpu" || (pcVue === "son" && $("micOn").checked) ? 150 : pcVue === "cam" ? 1200 : 700); });
}
function pcMaj(e) {
  if (!e || !e.son) return;
  pcD = e;
  $("sonEtat").textContent = e.son.ok ? (e.son.joue ? "🔊 ça joue…" : "Prêt. Rien ? Vérifie VIN 5 V, GND, BCLK 15, LRC 16, DIN 17.") : "Son : I2S pas démarré";
  if (document.activeElement !== $("sonVol")) { $("sonVol").value = e.son.vol; cSonVol.maj(); }
  if (document.activeElement !== $("micOn")) $("micOn").checked = e.micro.on;
  $("micG").style.width = e.micro.g + "%"; $("micD").style.width = e.micro.d + "%";
  ledMaj(e.led);
  mpuMaj(e.mpu);
}
// son
const cSonVol = curseur("sonVol", v => v + " %", (v, fin) => fin && pc("/son?c=vol&v=" + v));
const cSonF = curseur("sonF", v => v + " Hz");
[["bip", "🔔", "Bip"], ["court", "🎯", "2 bips"], ["gamme", "🎵", "Gamme"], ["coucou", "👋", "Tadaa"], ["balayage", "📈", "Grave → aigu"], ["alarme", "🚨", "Alarme"], ["stop", "⏹", "Stop"]]
  .forEach(([c, i, n]) => { const b = document.createElement("button"); b.className = "tuile"; b.innerHTML = `<i>${i}</i>${n}`; b.onclick = () => pc("/son?c=" + c); $("sonTuiles").appendChild(b); });
$("sonNote").onclick = () => pc(`/son?c=note&f=${$("sonF").value}&ms=1000`);
$("micOn").onchange = () => pc("/micro?on=" + ($("micOn").checked ? 1 : 0)).then(pcBoucle);
// ---------- bruitages (cerveau, 20 déc.) : cris, bêtises, et un son pour chaque animation ----------
const BETISES = [["prout", "💨", "Prout"], ["prout2", "💨", "Prout ×3"], ["prout3", "🎈", "Petit siffleur"], ["rot", "🫧", "Rot"],
  ["pouet", "📯", "Pouet"], ["boing", "🪀", "Boing"], ["sifflet", "🎺", "Sifflet"], ["cri", "😱", "Aaaah !"],
  ["charabia", "🤖", "Charabia"], ["charabia2", "❔", "Charabia ?"], ["charabia3", "🗣️", "Grand discours"], ["chatouille", "🤭", "Chatouilles"],
  ["rire2", "😆", "Ha ha ha"], ["hihi", "🙊", "Hihi"], ["ouille", "🤕", "Ouille"], ["wouhou", "🥳", "Wouhou"],
  ["youpi", "🙌", "Youpi"], ["miam", "😋", "Miam"], ["beurk", "🤢", "Beurk"], ["gloups", "😳", "Gloups"],
  ["ohoh", "😬", "Oh-oh"], ["oups", "🙈", "Oups"], ["hein", "🤨", "Hein ?"], ["bof", "😑", "Bof"],
  ["coucou", "👋", "Coucou"], ["tadaa", "🎉", "Tadaa"], ["tambour", "🥁", "Roulement"], ["bravo", "👏", "Bravo"],
  ["sirene", "🤡", "Sirène"], ["pop", "🍾", "Pop"], ["zip", "🤐", "Zip"], ["rot", "🫧", "Re-rot"]].filter((x, i, a) => a.findIndex(y => y[0] === x[0]) === i);
const ANIMS_BR = [[23, "😂", "Rire"], [24, "🤧", "Atchoum"], [15, "😖", "Hoquet"], [4, "🥴", "Pompette"], [10, "💤", "Ronfle"],
  [26, "⚽", "Balle"], [27, "✨", "Luciole"], [29, "💋", "Bisou"], [40, "🎯", "Fléchette"], [44, "🎰", "Jackpot"],
  [45, "⏳", "3, 2, 1…"], [34, "📶", "Chargement"], [42, "🏃", "Fugue"], [48, "📡", "Morse"], [17, "🎆", "Feu d'artifice"],
  [8, "😭", "Larmes"], [9, "😡", "Colère"], [20, "🎃", "Halloween"], [22, "🥱", "Bâille"], [12, "😲", "Sursaut"],
  [33, "🎵", "Chantonne"], [47, "🌧️", "Pluie"], [53, "🐠", "Aquarium"], [51, "🕳️", "Trou noir"],
  [54, "👻", "Fantôme"], [55, "🦋", "Papillon"], [56, "🚂", "Petit train"], [57, "🚀", "Fusée"], [58, "🛸", "Soucoupe"],
  [59, "🐟", "Poissons"], [60, "🐍", "Serpent"], [61, "🐝", "Abeille"], [62, "🦆", "Canards"],
  [64, "🍕", "Pizza"], [65, "🕷️", "Araignée"], [66, "🔋", "Batterie"], [67, "🔥", "Flammes"], [68, "💫", "Hyperespace"],
  [69, "📺", "Vieille télé"], [70, "🌸", "Fleur"],
  [71, "🦷", "Dentier"], [72, "🫧", "Chewing-gum"], [73, "🚗", "Essuie-glace"], [74, "🐣", "Poussin"], [75, "🔮", "Boule à neige"],
  [76, "🏓", "Ping-pong"], [77, "🎲", "Dés"], [78, "🏹", "Qui ?"], [79, "🧞", "Oracle"]];
// ses 20 phrases : le cerveau joue v_xxx en 😇 et la réplique t_xxx en 😈
const PHRASES = [["coucou", "👋", "Coucou"], ["revoila", "🔁", "Te revoilà"], ["vu", "👀", "Je t'ai vu"], ["aurevoir", "🚪", "Au revoir"],
  ["sourire", "😁", "Sourire"], ["rire", "😂", "Rire"], ["bisou", "💋", "Bisou"], ["langue", "😛", "Langue"],
  ["grimace", "😝", "Grimace"], ["chatouille", "🤭", "Chatouille"], ["bravo", "👏", "Bravo"], ["super", "🤩", "Super"],
  ["waouh", "😮", "Waouh"], ["peur", "😱", "Peur"], ["ouille", "🤕", "Ouille"], ["tournis", "😵", "Tournis"],
  ["debout", "🧍", "Debout"], ["hein", "🤨", "Hein ?"], ["ennui", "🥱", "Ennui"], ["triste", "🫂", "Ça va pas ?"]];
// répliques sans version 😇 : boutons cachés en 😇, et le cerveau refuse de les jouer
const BOULOT = [["t_cafe", "☕", "Café"], ["t_lundi", "📅", "Lundi"], ["t_reunion", "👥", "Réunion"], ["t_chef", "👔", "Le chef"],
  ["t_retard", "⏰", "En retard"], ["t_pause", "🛋️", "Pause"], ["t_midi", "🍔", "Midi"], ["t_bug", "💻", "Ça bugue"],
  ["t_urgent", "🚨", "Urgent"], ["t_bosse", "🔨", "Bosse !"], ["t_collegue", "🧍", "Collègue"], ["t_weekend", "🎉", "Week-end"]];
// Jeux tactiles : le cerveau passe l'ordre à l'œil gauche (route /jeu)
const JEUX_TACT = [[1, "🐭", "Attrape la souris"], [2, "🌈", "Refais la suite"], [3, "🎈", "Éclate les ballons"]];
let jtDemande = 0;
function jtMaj(e) {
  const j = JEUX_TACT.find(x => x[0] === e.jeu);
  $("jtStop").hidden = $("jtEtat").hidden = !e.ouvert;
  if (e.ouvert) jtDemande = 0;
  else if (jtDemande && Date.now() - jtDemande > 3000) { jtDemande = 0; toast("⚠️ Les yeux ne répondent pas : il faut d'abord les mettre à jour"); }
  $("jtEtat").textContent = !j ? "L'enfant choisit son jeu sur le visage" : `${j[1]} ${j[2]} · ${e.score}` + (e.record ? ` (record ${e.record})` : "");
}
function jt(q) { return pcGet(cvUrl("/jeu" + q)).then(jtMaj); }
JEUX_TACT.forEach(([n, ic, nom]) => { const b = document.createElement("button"); b.className = "tuile"; b.innerHTML = `<i>${ic}</i>${nom}`;
  b.onclick = () => { jtDemande = Date.now(); jt("?n=" + n).catch(() => { jtDemande = 0; toast("⚠️ Cerveau injoignable, ou à mettre à jour"); }); }; $("jtJeux").appendChild(b); });
$("jtStop").onclick = () => jt("?n=0").catch(() => toast("⚠️ Cerveau injoignable"));
setInterval(() => { if ($("p-visage").classList.contains("active") && !document.hidden) jt("").catch(() => {}); }, 1500);
let brD = null, brPret = false;
function br(q) { return pcGet(cvUrl("/bruit" + q)).then(e => { brMaj(e); return e; }).catch(() => { $("brEtat").textContent = "Cerveau injoignable (" + cvAdr + ") : adresse dans l'onglet Moteurs"; }); }
function brMaj(e) {
  if (!e || e.nb === undefined) return;
  brD = e;
  const p = e.party; $("party").disabled = !p;
  if (p) $("party").textContent = p.on && !p.film ? `⏹ Arrêter la party (${p.fait}/${p.total})` : "🎉 Mode party";
  else $("partyInfo").textContent = "Le cerveau doit d'abord être mis à jour.";
  $("brEtat").textContent = !e.ok ? "Son pas démarré (ampli ?)" : !e.nb ? "Pas encore de sons dans le cerveau : il faut lui envoyer claudy_sons.pak."
    : `${e.nb} sons dans le cerveau (${e.ko} Ko)` + (e.joue && e.dernier ? ` · 🔊 ${e.dernier}` : "");
  if (document.activeElement !== $("brVol")) { $("brVol").value = e.vol; cBrVol.maj(); }
  document.querySelectorAll("#brAuto .puce").forEach(x => x.classList.toggle("choisi", +x.dataset.a === e.auto));
  $("brBoulotBloc").hidden = !(e.mode && e.trash > PHRASES.length);
  filmMaj(e);
  if (e.mode !== undefined) {
    document.querySelectorAll("#brMode .puce").forEach(x => x.classList.toggle("choisi", +x.dataset.m === e.mode));
    $("brModeInfo").textContent = e.mode && !e.trash ? "Ses répliques 😈 ne sont pas encore dans sa mémoire : il garde ses phrases normales."
      : e.mode ? "😈 Tout devient trash : visage, animations, répliques et bruitages. Il revient en 😇 quand il redémarre." : "😇 Tout est gentil : visage, animations et répliques. Il redémarre toujours en 😇.";
  }
  if (e.sons && !$("brTous").children.length) e.sons.forEach(([n, ms]) => {
    const b = document.createElement("button"); b.className = "puce"; b.textContent = n; b.title = (ms / 1000).toFixed(1) + " s";
    b.onclick = () => br("?n=" + encodeURIComponent(n)); $("brTous").appendChild(b);
  });
}
// extraits de film rangés dans le cerveau : il donne la liste (nom, texte, durée, grossier). Les grossiers ne se voient qu'en 😈
let film = null, filmMode = -1, filmLu = 0;
function filmMaj(e) {
  $("brFilmBloc").hidden = !e.repliques;
  const p = e.party || {};
  $("brFilmParty").textContent = p.on && p.film ? `⏹ Arrêter (${p.fait}/${p.total})` : "🎉 Party" + (film ? " " + film.titre : "");
  if (!e.repliques) return;
  if (!film) { if (Date.now() - filmLu > 5000) { filmLu = Date.now(); pcGet(cvUrl("/bruit/repliques")).then(f => { film = f; filmMode = -1; if (brD) filmMaj(brD); }).catch(() => {}); } return; }
  if (filmMode === e.mode) return;
  filmMode = e.mode;
  const vues = film.liste.filter(x => e.mode || !x[3]);
  $("brFilmTitre").textContent = "🎬 " + film.titre;
  $("brFilmInfo").textContent = vues.length + " répliques" + (e.mode ? ", les grossières comprises." : " sages. Les " + (film.liste.length - vues.length) + " autres sortent en 😈.");
  $("brFilm").replaceChildren(...vues.map(([n, texte, ms]) => {
    const b = document.createElement("button"); b.className = "puce"; b.textContent = texte; b.title = (ms / 1000).toFixed(1) + " s";
    b.onclick = () => br("/replique?n=" + encodeURIComponent(n)); return b;
  }));
}
$("brFilmHasard").onclick = () => br("/replique?hasard=1");
const cBrVol = curseur("brVol", v => v + " %", (v, fin) => fin && br("?vol=" + v));
function brTuile(ou, ic, nom, f) {
  const b = document.createElement("button"); b.className = "tuile"; b.innerHTML = `<i>${ic}</i>${nom}`;
  b.onclick = () => { b.classList.add("joue"); setTimeout(() => b.classList.remove("joue"), 900); f(); }; $(ou).appendChild(b);
}
BETISES.forEach(([n, ic, nom]) => brTuile("brBetises", ic, nom, () => br("?n=" + n)));
function animBruit(k) {
  aleaStop("A");
  pcGet(cvUrl("/anim?n=" + k)).catch(() => {});                       // le visage joue l'animation...
  if (brD && brD.auto === 0) br("?anim=" + k);                         // ...et si les bruitages auto sont coupés, on le demande
}
ANIMS_BR.forEach(([k, ic, nom]) => brTuile("brAnims", ic, nom, () => animBruit(k)));
[[77, "🎲", "Dés"], [78, "🏹", "Qui ?"], [79, "🧞", "Oracle"], [76, "🏓", "Ping-pong"]].forEach(([k, ic, nom]) => brTuile("jeux", ic, nom, () => animBruit(k)));
PHRASES.forEach(([n, ic, nom]) => brTuile("brPhrases", ic, nom, () => br("?n=v_" + n)));
BOULOT.forEach(([n, ic, nom]) => brTuile("brBoulot", ic, nom, () => br("?n=" + n)));
document.querySelectorAll("#brMode .puce").forEach(b => b.onclick = () => br("?mode=" + b.dataset.m + "&n=v_coucou").then(e => {
  if (e && e.mode === undefined) toast("Le cerveau doit d'abord être mis à jour");
}));
document.querySelectorAll("#brAuto .puce").forEach(b => b.onclick = () => br("?auto=" + b.dataset.a));
function partyBouton(duFilm) { const p = brD && brD.party, on = !(p && p.on && !!p.film === duFilm); pcGet(cvUrl("/party?on=" + (on ? 1 : 0) + (duFilm ? "&film=1" : ""))).then(() => { if (on) toast("🎉 C'est parti !"); br("?etat=1"); }).catch(() => toast("⚠️ Cerveau injoignable")); }
$("party").onclick = () => partyBouton(false);
$("brFilmParty").onclick = () => partyBouton(true);
$("brStop").onclick = () => br("?c=stop");
$("brHasard").onclick = () => {
  if (Math.random() < .5) { const [n, ic, nom] = BETISES[Math.floor(Math.random() * BETISES.length)]; br("?n=" + n); toast(ic + " " + nom); }
  else { const [k, ic, nom] = ANIMS_BR[Math.floor(Math.random() * ANIMS_BR.length)]; pcGet(cvUrl("/anim?n=" + k)).catch(() => {}); if (brD && brD.auto === 0) br("?anim=" + k); toast(ic + " " + nom); }
};
let brT = null;
function brOuvrir() {
  if (!brPret) { brPret = true; localStorage.bruitsVus = 1; $("ongletBruits").classList.remove("nouveau"); br("?liste=1").then(e => { if (e && e.nb) br("?n=coucou"); }); }
  clearTimeout(brT);
  (function boucle() { if (!$("p-bruits").classList.contains("active")) return; br("?etat=1").finally(() => brT = setTimeout(boucle, 1000)); })();
}
if (!localStorage.bruitsVus) $("ongletBruits").classList.add("nouveau");
// LED
const EFFETS = ["Éteint", "Fixe", "Respire", "Arc-en-ciel", "Chenillard", "Scintille", "✨ Vivant (visage, voix, gens)", "🔥 Flammes", "🌊 Océan", "🌌 Aurore", "☄️ Comètes", "⭐ Étoiles", "❤️ Cœur battant"];
const cLedLum = curseur("ledLum", v => Math.round(v / 2.55) + " %", (v, fin) => fin && pc("/led?lum=" + v));
const cLedK = curseur("ledK", v => v, (v, fin) => fin && pc("/led?compte=" + v));
function ledMaj(l) {
  const z = $("ledZones");
  if (!z.children.length) l.zones.forEach((zo, k) => {
    const d = document.createElement("div"); d.className = "zone";
    d.innerHTML = `<b style="font-size:14px">${zo.nom}</b><input type="number" min="0" max="144" inputmode="numeric"><select>${EFFETS.map((e, i) => `<option value="${i}">${e}</option>`).join("")}</select><input type="color">`;
    const [n, s, c] = d.querySelectorAll("input[type=number],select,input[type=color]");
    s.onchange = () => pc(`/led?z=${k}&e=${s.value}`);
    c.onchange = () => pc(`/led?z=${k}&c=${c.value.slice(1)}${s.value === "0" ? "&e=1" : ""}`);
    n.onchange = () => pc("/led?n=" + [...z.querySelectorAll("input[type=number]")].map(x => x.value || 0).join(","));
    z.appendChild(d);
  });
  [...z.children].forEach((d, k) => {
    const zo = l.zones[k], [n, s, c] = d.querySelectorAll("input[type=number],select,input[type=color]");
    if (document.activeElement !== n) n.value = zo.n;
    if (document.activeElement !== s) s.value = zo.e;
    if (document.activeElement !== c) c.value = "#" + zo.c;
  });
  if (document.activeElement !== $("ledLum")) { $("ledLum").value = l.lum; cLedLum.maj(); }
  $("ledK").max = Math.max(0, l.total - 1); cLedK.maj();
}
$("ledOff").onclick = () => pc("/led?z=-1&e=0");
$("ledSauver").onclick = () => pc("/led?sauver=1").then(e => e && toast("💾 LED enregistrées dans le cerveau"));
$("ledKm").onclick = () => { $("ledK").value = Math.max(0, $("ledK").value - 1); cLedK.maj(); pc("/led?compte=" + $("ledK").value); };
$("ledKp").onclick = () => { $("ledK").value = +$("ledK").value + 1; cLedK.maj(); pc("/led?compte=" + $("ledK").value); };
$("ledKfin").onclick = () => pc("/led?compte=-1");
// MPU6050 : niveau à bulle
function mpuMaj(m) {
  const fr = v => v.toFixed(1).replace(".", ",");
  $("mpuInfo").textContent = !m.ok ? "MPU6050 muet : vérifie l'ESP du corps (SDA 21, SCL 22, 3,3 V)" :
    `Penché avant/arrière ${fr(m.t)}° · côté ${fr(m.r)}° · secousses ${m.sec}` + (m.couche ? " · COUCHÉ !" : "");
  if (document.activeElement !== $("mpuReagir")) $("mpuReagir").checked = m.reagir;
  const c = $("mpuBulle"), dpr = devicePixelRatio || 1, w = c.clientWidth, h = c.clientHeight; if (!w) return;
  if (c.width !== w * dpr) { c.width = w * dpr; c.height = h * dpr; }
  const g = c.getContext("2d"); g.setTransform(dpr, 0, 0, dpr, 0, 0); g.clearRect(0, 0, w, h);
  const ox = w / 2, oy = h / 2, R = h / 2 - 10, k = R / 45;
  g.strokeStyle = "#2c2635"; [15, 30, 45].forEach(a => { g.beginPath(); g.arc(ox, oy, a * k, 0, 7); g.stroke(); });
  g.beginPath(); g.moveTo(ox - R, oy); g.lineTo(ox + R, oy); g.moveTo(ox, oy - R); g.lineTo(ox, oy + R); g.stroke();
  if (!m.ok) return;
  const x = Math.max(-45, Math.min(45, m.r)) * k, y = Math.max(-45, Math.min(45, m.t)) * k;
  g.fillStyle = m.couche ? "#e33" : Math.hypot(m.t, m.r) < 3 ? "#3ce08a" : "#00dcff";
  g.beginPath(); g.arc(ox + x, oy - y, 13, 0, 7); g.fill();
}
$("mpuZero").onclick = () => pc("/mpu?c=zero").then(e => e && toast("📏 Zéro enregistré"));
$("mpuReagir").onchange = () => pc("/mpu?c=reagir&on=" + ($("mpuReagir").checked ? 1 : 0));
// VL53L5CX : grille 8 × 8 (proche = rouge, loin = bleu)
const cObSeuil = curseur("obSeuil", v => v / 10 + " cm", (v, fin) => fin && obRegle("seuil=" + v));
function obMaj(o) {
  $("obInfo").textContent = !o.ok ? "Capteur : " + o.etat : (o.bloque ? "⛔ Obstacle devant : la base n'avance plus. " : "") +
    "Le plus proche sur la route : " + (o.milieu < 9999 ? (o.milieu / 10).toFixed(0) + " cm" : "rien") +
    (o.radar == null ? "" : ` · radar ${o.radar ? "OK" : "muet"} · caméra ${o.camera ? "OK" : "muette"}${o.quelquun ? " · quelqu'un devant : doucement" : ""}`);
  if (document.activeElement !== $("obFrein")) $("obFrein").checked = o.frein;
  if (document.activeElement !== $("obSeuil")) { $("obSeuil").value = o.seuil; cObSeuil.maj(); }
  const c = $("obGrille"), dpr = devicePixelRatio || 1, w = c.clientWidth; if (!w) return;
  if (c.width !== w * dpr) { c.width = w * dpr; c.height = w * dpr; }
  const g = c.getContext("2d"); g.setTransform(dpr, 0, 0, dpr, 0, 0); g.clearRect(0, 0, w, w);
  const t = w / 8; g.font = Math.round(t / 3.6) + "px sans-serif"; g.textAlign = "center"; g.textBaseline = "middle";
  (o.d || []).forEach((v, i) => {
    const x = (i % 8) * t, y = Math.floor(i / 8) * t;
    const p = v < 0 ? -1 : Math.min(1, v / 2000);
    g.fillStyle = p < 0 ? "#1a1620" : `hsl(${p * 220},85%,${50 - p * 15}%)`;
    g.fillRect(x + 1, y + 1, t - 2, t - 2);
    if (v >= 0) { g.fillStyle = "#fff"; g.fillText((v / 10).toFixed(0), x + t / 2, y + t / 2); }
  });
}
// le capteur est sur la base : le réglage part chez elle, même quand l'appli est ouverte sur le cerveau
function obRegle(q) {
  return (surCerveau && !BASE ? Promise.reject() : pcGet(BASE + "/obstacle?" + q)).then(o => { obMaj(o); return true; })
    .catch(() => { toast("⚠️ Base injoignable : pas enregistré"); return false; });
}
$("obFrein").onchange = () => { const on = $("obFrein").checked; obRegle("frein=" + (on ? 1 : 0)).then(ok => { if (ok) toast(on ? "🚧 Frein auto en marche" : "Frein auto coupé"); else $("obFrein").checked = !on; }); };
// caméra
let camAdr = localStorage["camAdr" + CLE_ADR] || ADR.camera, camOcc = false, camE = null;
function camUrl(q) { return "http://" + camAdr.replace(/^https?:\/\//, "").replace(/\/+$/, "") + q; }

// ---------- 💤 éteindre / réveiller (repos complet, le courant reste branché) ----------
async function dodo(on) {
  const ok = () => {}, get = u => fetch(u, {cache: "no-store"}).then(r => r.ok ? r.json() : null).catch(ok);
  if (on) {
    const p = await get(cvUrl("/pieces")), b = await get(cvUrl("/bruit"));
    localStorage.dodoAvant = JSON.stringify({led: p && p.led ? p.led.zones : null, auto: b ? b.auto : 2});
    envoyer("/stop"); envoyer("/libre");
    envoyer(`/neons?a=9&c=${neon.c}&l=${neon.l}&s=${neon.s}&suit=0`);       // 9 = éteint
    get(cvUrl("/cmd?c=relacher")); get(cvUrl("/led?z=-1&e=0"));
    get(cvUrl("/bruit?c=stop")).then(() => get(cvUrl("/bruit?auto=0")));
    get(cvUrl("/humeur?n=5")).then(() => get(cvUrl("/anim?n=10")));          // endormi + dodo
    fetch(camUrl("/reaction?on=0"), {cache: "no-store"}).catch(ok);
    toast("💤 Claudy dort");
  } else {
    let a = {}; try { a = JSON.parse(localStorage.dodoAvant || "{}"); } catch (e) {}
    envoyerNeons();
    (a.led || []).forEach((z, k) => get(cvUrl(`/led?z=${k}&e=${z.e}&c=${z.c}`)));
    get(cvUrl("/bruit?auto=" + (a.auto ?? 2))).then(() => get(cvUrl("/bruit?n=coucou")));
    get(cvUrl("/humeur?n=1")).then(() => get(cvUrl("/anim?n=0")));           // content, réveillé
    toast("☀️ Claudy se réveille");
  }
}
$("dodoOn").onclick = () => dodo(true);
$("dodoOff").onclick = () => dodo(false);
function camEtat() {
  if (!camOcc) $("camImg").src = camUrl("/photo?" + Date.now());
  return pcGet(camUrl("/etat")).then(e => {
    camE = e;
    $("camInfo").textContent = (e.cam ? "Caméra OK" : "Caméra muette (nappe ?)") + ` · ${e.reseau} · Internet ${e.internet ? "oui" : "non (Claude ne peut pas voir)"}` +
      ` · clé ${e.cle ? "OK" : "manquante"} · ${e.appels}/${e.max} photos aujourd'hui`;
  }).catch(() => $("camInfo").textContent = "Caméra injoignable (" + camAdr + ")");
}
$("camDecris").onclick = () => {
  if (camOcc) return; camOcc = true; $("camRep").textContent = "🤔 Claudy regarde…";
  const q = $("camQ").value.trim();
  fetch(camUrl("/decris" + (q ? "?q=" + encodeURIComponent(q) : "")), {cache: "no-store"}).then(r => r.json())
    .then(j => { $("camRep").textContent = j.texte; }).catch(() => $("camRep").textContent = "Caméra injoignable")
    .finally(() => { camOcc = false; camEtat(); });
};
// ---------- parle-lui : question tapée ou dictée, réponse de l'IA de la caméra, qui défile sur la bouche ----------
const PL_CONSIGNE = " (Réponds en français, avec humour, en 10 mots maximum, sans emoji. Ne parle de l'image que si la question la concerne.)";
let plT;
// La bouche prend 63 octets par message : on coupe entre deux mots
function plMorceaux(texte) {
  const taille = t => new TextEncoder().encode(t).length, r = [];
  const t = texte.replace(/[’‘]/g, "'").replace(/[«»“”]/g, '"').replace(/[–—]/g, "-").replace(/…/g, "...").replace(/œ/g, "oe").replace(/Œ/g, "Oe")
    .replace(/[^\x20-\x7E\u00C0-\u00FF]+/g, " ").trim();
  let m = "";
  for (let mot of t.split(/\s+/)) {
    while (taille(mot) > 63) {                            // mot trop long pour un message : on le coupe
      if (m) { r.push(m); m = ""; }
      let k = 63; while (taille(mot.slice(0, k)) > 63) k--;
      r.push(mot.slice(0, k)); mot = mot.slice(k);
    }
    if (taille(m ? m + " " + mot : mot) > 63) { r.push(m); m = mot; } else m = m ? m + " " + mot : mot;
  }
  if (m) r.push(m);
  return r;
}
function plBouche(morceaux) {
  clearTimeout(plT);
  if (!morceaux.length) return;
  envoyer("/texte?t=" + encodeURIComponent(morceaux[0]));
  // un passage dans la bouche : 54 px par lettre + l'écran (320 px), à 120 px/s
  if (morceaux.length > 1) plT = setTimeout(() => plBouche(morceaux.slice(1)), (morceaux[0].length * 54 + 320) / 120 * 1000);
}
$("plForm").onsubmit = ev => {
  ev.preventDefault();
  const q = $("plTexte").value.trim(), rep = $("plRep");
  if (!q || camOcc) return;
  camOcc = true; clearTimeout(plT); $("plOk").disabled = true; $("plTexte").blur();
  rep.hidden = false; rep.textContent = "💭 Il réfléchit…";
  envoyer("/anim?n=18");
  fetch(camUrl("/decris?q=" + encodeURIComponent(q + PL_CONSIGNE)), {cache: "no-store"}).then(r => r.json()).then(j => {
    rep.textContent = (j.ok ? "💬 " : "⚠️ ") + j.texte;
    envoyer("/anim?n=0");
    if (j.ok) { plBouche(plMorceaux(j.texte)); $("plTexte").value = ""; }
  }).catch(() => { rep.textContent = "⚠️ Caméra injoignable : c'est elle qui parle à Internet."; envoyer("/anim?n=0"); })
    .finally(() => { camOcc = false; $("plOk").disabled = false; });
};
$("camAdr").value = camAdr;
$("camAdrOk").onclick = () => { const v = $("camAdr").value.trim(); camAdr = v || ADR.camera; if (v) localStorage["camAdr" + CLE_ADR] = v; else localStorage.removeItem("camAdr" + CLE_ADR); $("camAdr").value = camAdr; camEtat(); toast("Adresse de la caméra : " + camAdr); };
$("camPage").onclick = () => window.open(camUrl("/"), "_blank");
function camBascule(k) {
  if (!camE) return toast("Caméra injoignable");
  pcGet(camUrl(`/reglages?${k}=${camE[k] ? 0 : 1}`)).then(e => { camE = e; camEtat(); toast("📷 Image " + (k === "vflip" ? "retournée" : "en miroir") + " (gardé dans la caméra)"); })
    .catch(() => toast("Caméra injoignable"));
}
$("camFlip").onclick = () => camBascule("vflip");
$("camMiroir").onclick = () => camBascule("miroir");

// ---------- mise à jour par Wi-Fi des cartes (firmware/commun/claudy_maj.h) ----------
// yeux, bouche, télécommande : réveillés par ESP-NOW, ils vont sur la box (claudy-<carte>.local) ou sur « Claudy robot » (.211 à .214)
const MAJ_ESPNOW = {oeil_gauche: 1, oeil_droit: 1, bouche: 1, telecommande: 1};
let majOcc = false;
function majAdr(c) {
  if (MAJ_ESPNOW[c]) return ADR[c];
  if (c === "cerveau") return cvAdr;
  if (c === "camera") return camAdr;
  if (c === "corps") return ADR.corps;                             // ESP du corps : claudy-corps.local ou 192.168.100.215
  return surCerveau ? ADR.base : location.host;                    // la base
}
function majUrl(c, q) { return "http://" + majAdr(c).replace(/^https?:\/\//, "").replace(/\/+$/, "") + q; }
function majTxt(t) { $("majInfo").textContent = t; }
function majGet(url, ms) { const a = new AbortController(); setTimeout(() => a.abort(), ms || 2500); return fetch(url, {cache: "no-store", signal: a.signal}).then(r => r.json()); }
const attendre = ms => new Promise(r => setTimeout(r, ms));
$("majFichier").onchange = () => {
  const f = $("majFichier").files[0]; if (!f) return;
  const n = f.name.toLowerCase();
  const c = ["oeil_gauche", "oeil_droit", "bouche", "telecommande", "camera", "base", "cerveau", "corps"].find(k => n.includes(k));
  if (c) $("majCarte").value = c;
  if (/complet|0x0\b|0x0\./.test(n)) majTxt("⚠️ Ce fichier est un « COMPLET 0x0 » (pour le câble USB). Prends le fichier …_0x10000.bin.");
  else majTxt(`${f.name} (${Math.round(f.size / 1024)} Ko) → ${$("majCarte").selectedOptions[0].text}`);
};
$("majGo").onclick = async () => {
  const f = $("majFichier").files[0], c = $("majCarte").value, nom = $("majCarte").selectedOptions[0].text;
  if (!f) return majTxt("Choisis d'abord un fichier .bin");
  if (majOcc) return;
  majOcc = true; $("majBarre").style.width = "0"; $("majBarre").style.background = "var(--rose)";
  try {
    let info = null;
    if (MAJ_ESPNOW[c]) {
      majTxt(`Réveil de ${nom}…`);
      try { await majGet("/maj/reveil?carte=" + c); } catch (e) { throw new Error("le cerveau / la base n'a pas pu la réveiller (ancien programme sans mise à jour Wi-Fi ?)"); }
      for (let i = 0; i < 30 && !info; i++) {
        majTxt(`${nom} rejoint le Wi-Fi… ${i + 1}`);
        try { const r = await majGet(majUrl(c, "/maj"), 1500); if (r.carte === c) info = r; } catch (e) { await attendre(800); }
      }
      if (!info) throw new Error(`${nom} ne répond pas (allumée ? programme avec la mise à jour Wi-Fi ? un dernier flash USB est peut-être nécessaire)`);
    } else {
      try { info = await majGet(majUrl(c, "/maj")); } catch (e) { throw new Error(`${nom} injoignable en ${majAdr(c)}, ou programme sans la mise à jour Wi-Fi (un dernier flash USB est nécessaire)`); }
      if (info.carte !== c) throw new Error(`à l'adresse ${majAdr(c)} il y a « ${info.carte} », pas ${nom}`);
    }
    if (f.size > info.libre) throw new Error(`fichier trop gros pour cette carte (${f.size} > ${info.libre} octets)`);
    majTxt(`Envoi à ${nom} (programme actuel du ${info.compile})…`);
    const rep = await new Promise((ok, ko) => {
      const x = new XMLHttpRequest(), fd = new FormData();
      fd.append("bin", f, f.name);
      x.open("POST", majUrl(c, "/maj?taille=" + f.size));
      x.timeout = 180000;
      x.upload.onprogress = e => { if (e.lengthComputable) { const p = Math.round(e.loaded * 100 / e.total); $("majBarre").style.width = p + "%"; majTxt(`Envoi à ${nom} : ${p} %`); } };
      x.onload = () => { try { ok(JSON.parse(x.responseText)); } catch (e) { ko(new Error("réponse illisible")); } };
      x.onerror = () => ko(new Error("connexion coupée pendant l'envoi : l'ancien programme reste"));
      x.ontimeout = () => ko(new Error("trop long : l'ancien programme reste"));
      x.send(fd);
    });
    if (!rep.ok) throw new Error(rep.erreur || "refusé");
    $("majBarre").style.width = "100%"; $("majBarre").style.background = "var(--vert)";
    majTxt(`✅ ${nom} mise à jour (${Math.round(rep.octets / 1024)} Ko) : elle redémarre.`);
    toast("✅ " + nom + " à jour");
  } catch (e) {
    $("majBarre").style.background = "var(--orange)";
    majTxt("❌ " + e.message);
  }
  majOcc = false;
};

// Mode mise à jour : le cerveau a mis Claudy en pause (/maj/mode, mode_maj.h)
function majBande() {
  if (document.hidden) return;
  majGet(cvUrl("/maj/mode")).then(m => {
    $("majBande").style.display = m.on ? "" : "none";
    if (m.on) $("majBandeTxt").textContent = "🔄 Mise à jour en cours" + (m.carte ? " (" + m.carte.replace("oeil_", "œil ") + (m.pct >= 0 ? ", " + m.pct + " %" : "") + ")" : "") + " : Claudy est en pause, il reprendra tout seul.";
  }).catch(() => { $("majBande").style.display = "none"; });
}
setInterval(majBande, 5000);
$("majReprendre").onclick = () => majGet(cvUrl("/maj/mode?on=0")).then(m => { majBande(); toast("▶️ Il reprend"); }).catch(() => toast("⚠️ Cerveau injoignable"));

// ---------- état ----------
let premier = true;
// Même appli servie par la base OU par le cerveau seul (Claudy sans sa base) :
// le cerveau répond à /etat avec "pca". Alors : onglets Moteurs et Visage (le cerveau envoie lui-même
// les visages en ESP-NOW), cerveau = cette adresse. Si la base s'allume ensuite, le cerveau la rejoint
// et l'iPhone retombe sur la base : l'appli se recharge toute seule en version complète.
let surCerveau = false;
function infosCerveau(e) {                    // onglet Réglages quand le cerveau sert l'appli (base éteinte)
  const v = (ok, oui, non) => `<b style="color:${ok ? "var(--vert)" : "var(--orange)"}">${ok ? oui : non}</b>`;
  const c = e.corps || {}, r = e.radar || {};
  $("infos").innerHTML = `Cerveau : <b style="color:var(--texte)">${e.ip || location.host}</b> ${BASE ? "" : "(base éteinte ou injoignable)"}` +
    `<br>ESP du corps (socle) : ${v(c.ok, "répond", "muet (5 V du socle ? GPIO 23 / 25 / 32 / 33)")}` +
    (c.ok ? ` · ${c.ordres_s} ordres/s` : "") +
    `<br>Radar : ${v(r.ok, r.trames_s + " mesures/s", "muet")}`;
  camAdr && pcGet(camUrl("/etat")).then(k => { $("infos").innerHTML += `<br>Caméra : ${v(k.cam, "OK", "muette")} · Internet ${k.internet ? "oui" : "non"} · clé ${k.cle ? "OK" : "manquante"}`; })
    .catch(() => { $("infos").innerHTML += `<br>Caméra : ${v(false, "", "injoignable (" + camAdr + ")")}`; });
}
function modeCerveau() {
  if (surCerveau) return;
  surCerveau = true; cvAdr = location.host;
  $("cvAdr").value = cvAdr;
  $("point").className = "point alerte"; $("etatTexte").textContent = "je cherche la base…";
}
function ongletsBase(oui) {                   // conduire, figures, néons : seulement si la base répond
  ["conduire", "figures", "neons"].forEach(n => {
    const b = document.querySelector(`nav button[data-p="${n}"]`);
    b.style.display = oui ? "" : "none";
    if (!oui && b.classList.contains("active")) document.querySelector('nav button[data-p="moteurs"]').click();
  });
}
let baseOcc = false, baseRates = 0;
function chercherBase() {                     // le cerveau sert l'appli : la base est-elle là ?
  if (baseOcc) return; baseOcc = true;
  pcGet((BASE || "http://" + ADR.base) + "/etat").then(b => {
    if (!("skr" in b)) throw 0;
    baseRates = 0;
    if (!BASE) { BASE = "http://" + b.ip; ongletsBase(true); }
    marquer(true, !!b.skr); batMaj(b); neonsDeLaBase(b);
    if (!b.fig) document.querySelectorAll(".tuile.joue").forEach(t => t.classList.remove("joue"));
  }).catch(() => {
    if (BASE && ++baseRates < 3) return;       // un raté isolé ne compte pas
    BASE = ""; premier = true; ongletsBase(false); enLigne = false;
    $("point").className = "point alerte"; $("etatTexte").textContent = "cerveau seul"; batMaj(null);
  }).finally(() => baseOcc = false);
}
// ---------- batterie de la base (tout en haut ; rien si elle n'est pas câblée) ----------
let batAvant = 0;
function batMaj(e) {                          // batE : 0 absente, 1 ok, 2 faible, 3 stop, 4 alim 24 V, 5 muette
  const n = (e && e.batE) || 0, b = $("bat"), v = n && n < 5 ? e.batV.toFixed(1).replace(".", ",") + " V" : "";
  b.hidden = $("batCarte").hidden = !n;
  $("batBande").hidden = n !== 3;
  $("batRegle").style.display = n && n < 4 ? "" : "none";
  b.className = "etat bat" + (n === 2 ? " faible" : n === 3 ? " vide" : n > 3 ? " autre" : "");
  b.textContent = n === 4 ? "🔌 24 V" : n === 5 ? "🔋 ?" : n === 3 ? "🪫 " + e.bat + " %" : "🔋 " + (e && e.bat) + " %";
  $("batInfo").textContent = n === 4 ? `Sur l'alim (${v}), pas sur la batterie.` : n === 5 ? "Je ne lis plus la batterie : un fil de la mesure est décroché, ou la base est sur l'USB." :
    n === 3 ? `Vide (${v}) : arrête Claudy et recharge.` : n ? `${e.bat >= 95 ? "Chargée" : "Il reste environ " + e.bat + " %"} (${v})` : "";
  if (n === 2 && batAvant === 1) toast(`🔋 Plus que ${e.bat} % : pense à recharger`);
  batAvant = n;
}
$("bat").addEventListener("click", () => { document.querySelector('nav button[data-p="reglages"]').click(); $("batCarte").scrollIntoView({block: "center"}); });
$("batGo").addEventListener("click", () => {
  const v = parseFloat($("batMesure").value.replace(",", "."));
  if (!(v > 9 && v < 18)) return toast("Écris la tension lue, par exemple 15,3");
  fetch(BASE + "/batterie?mesure=" + v, {cache: "no-store"}).then(r => { if (!r.ok) throw 0; $("batMesure").value = ""; toast("Réglé ✔"); })
    .catch(() => toast("Refusé : trop loin de ce que je mesure"));
});
function neonsDeLaBase(e) {
  if (!premier) return;
  premier = false;
  neon = {a: e.amb, c: e.coul, l: e.lum, s: e.vit, suit: e.suit};
  $("lum").value = e.lum; cLum.maj(); $("vit").value = e.vit; cVit.maj(); $("suit").checked = !!e.suit; affNeons();
}
function etat() {
  fetch("/etat", {cache: "no-store"}).then(r => r.json()).then(e => {
    if ("pca" in e) { modeCerveau(); chercherBase(); return infosCerveau(e); }
    if (surCerveau) return location.reload();          // la base a pris le relais : appli complète
    marquer(true, !!e.skr); batMaj(e);
    neonsDeLaBase(e);
    $("infos").innerHTML = (e.ap ? `Wi-Fi de Claudy : <b style="color:var(--texte)">Claudy robot</b>` : `Box : <b style="color:var(--texte)">${e.box}</b> (signal ${e.rssi} dBm)`) +
      `<br>Adresse : <b style="color:var(--texte)">${e.ip}</b> · canal ${e.canal}` +
      `<br>Cartes Mini E3 (SKR) : <b style="color:${e.skr ? "var(--vert)" : "var(--orange)"}">${e.skr ? "répond" : "muette (24 V branché ?)"}</b>` +
      `<br>Messages ESP-NOW rév. ${e.rev}`;
    if (!e.ap && !$("ssid").value) $("ssid").value = e.box;
    if (!e.fig) document.querySelectorAll(".tuile.joue").forEach(t => t.classList.remove("joue"));
  }).catch(() => marquer(false));
}
// ---------- « Qui est connecté ? » (haut de l'onglet Réglages ; la pastille d'état en haut y mène) ----------
// Le cerveau dit depuis combien de secondes il a entendu chaque carte en ESP-NOW (/qui) ;
// caméra et base sont interrogées directement.
const QUI = [["cerveau", "🧠", "Cerveau"], ["oeil_gauche", "👁️", "Œil gauche"], ["oeil_droit", "👁️", "Œil droit"],
  ["bouche", "👄", "Bouche"], ["corps", "🦾", "Corps (socle)"], ["camera", "📷", "Caméra"], ["base", "🛞", "Base roulante"],
  ["telecommande", "🎮", "Télécommande"], ["manette", "🕹️", "Console manette"]];
const QUI_DELAI = {corps: 4, manette: 20};       // secondes sans nouvelles avant de dire « perdu » (sinon 5)
let quiOcc = false;
function quiAge(a, k) {
  if (a === undefined) return [null, "?"];
  if (a >= 0 && a <= (QUI_DELAI[k] || 5)) return [true, "OK"];
  if (a < 0) return [false, "pas entendu"];
  return [false, "perdu depuis " + (a < 120 ? a + " s" : Math.round(a / 60) + " min")];
}
function quiAffiche(r) {
  let n = 0;
  $("quiListe").innerHTML = QUI.map(([k, ico, nom]) => {
    const [ok, txt] = r[k] || [null, "…"];
    if (ok) n++;
    return `<div class="qui"><span class="ico">${ico}</span><b>${nom}</b><small>${txt}</small><span class="point ${ok ? "ok" : ok === false ? "ko" : "alerte"}"></span></div>`;
  }).join("");
  $("quiResume").textContent = n === QUI.length ? "✅ Tout le monde est là" : `${n} sur ${QUI.length} connectés`;
}
function quiMaj() {
  if (quiOcc) return; quiOcc = true;
  const r = {};                                   // (l'affichage précédent reste jusqu'à la réponse : pas de clignotement)
  if (!$("quiListe").innerHTML) quiAffiche(r);
  const cerveau = pcGet(cvUrl("/qui")).then(q => {
    r.cerveau = [true, q.ip || cvAdr];
    ["oeil_gauche", "oeil_droit", "bouche", "corps", "telecommande", "manette"].forEach(k => r[k] = quiAge(q[k], k));
    ["oeil_gauche", "oeil_droit", "bouche"].forEach((k, i) => { const v = q.ips && q.ips[i]; if (r[k][0] && v && v[0]) r[k][1] = "OK · " + Math.round(v[0]) + " images/s"; });
    if (r.manette[0] && q.manette_ip) r.manette[1] = q.manette_ip;
    if (q.base >= 0 && q.base <= 5) r.base = [true, "OK"];
    if (r.telecommande[0] === false && q.telecommande < 0) r.telecommande[1] = "éteinte";
    if (r.manette[0] === false && q.manette < 0) r.manette[1] = "éteinte";
  }).catch(() => {
    r.cerveau = [false, "injoignable (" + cvAdr + ")"];
    ["oeil_gauche", "oeil_droit", "bouche", "corps", "telecommande", "manette"].forEach(k => r[k] = [null, "? (il faut le cerveau)"]);
  });
  const camera = pcGet(camUrl("/etat")).then(k => r.camera = [true, k.internet ? "OK · Internet" : "OK · sans Internet"])
    .catch(() => r.camera = [false, "injoignable"]);
  const base = (surCerveau ? pcGet((BASE || "http://" + ADR.base) + "/etat") : Promise.resolve(enLigne ? {} : Promise.reject()))
    .then(e => r.base = [true, e && "skr" in e && !e.skr ? "OK · moteurs muets (24 V ?)" : "OK"])
    .catch(() => { if (!r.base || !r.base[0]) r.base = [false, "éteinte ou injoignable"]; });
  Promise.all([cerveau, camera]).then(() => base).finally(() => { quiOcc = false; quiAffiche(r); });
}
$("etat").addEventListener("click", () => document.querySelector('nav button[data-p="reglages"]').click());
setInterval(() => { if ($("p-reglages").classList.contains("active")) quiMaj(); }, 3000);

etat(); setInterval(etat, 2000);
affNeons();
document.addEventListener("gesturestart", e => e.preventDefault());
</script>
</body>
</html>
)appli";

static const uint8_t ICONE_PNG[] PROGMEM = {
137,80,78,71,13,10,26,10,0,0,0,13,73,72,68,82,0,0,0,180,0,0,0,180,
8,3,0,0,0,10,19,246,0,0,0,0,192,80,76,84,69,255,255,255,251,254,255,246,
250,254,242,249,252,239,245,248,236,240,244,233,239,243,232,236,240,232,236,239,232,231,236,231,
247,248,231,235,239,230,235,238,230,234,238,229,233,237,223,227,231,218,221,225,92,228,251,0,
229,255,1,220,255,0,220,255,0,220,254,0,219,254,180,186,194,1,211,245,198,90,126,54,
92,104,255,41,92,255,40,91,255,40,90,255,40,89,253,45,95,138,51,84,235,35,82,45,
31,43,28,26,32,23,21,30,20,22,33,21,19,29,43,18,31,20,18,29,20,18,28,20,
18,25,18,18,27,55,14,30,16,14,22,14,12,18,8,15,22,51,11,25,16,11,17,14,
11,16,13,11,19,13,11,16,10,11,15,7,11,15,125,10,41,120,10,40,118,10,40,114,
0,29,48,7,21,12,9,16,10,8,15,1,9,12,3,2,7,234,98,16,189,0,0,12,
36,73,68,65,84,120,218,237,157,13,119,162,58,19,128,17,164,190,87,94,168,109,109,177,
116,235,7,34,187,126,32,27,42,86,170,212,255,255,175,238,36,160,2,34,9,136,220,221,
115,152,115,118,183,167,142,240,56,78,38,147,48,147,229,86,127,161,112,53,116,13,93,67,
215,208,53,116,13,93,67,215,208,53,116,13,93,67,215,208,53,116,13,93,67,215,208,53,
116,13,93,67,215,208,53,116,73,208,203,171,164,122,232,165,101,45,151,254,85,178,36,215,
168,10,26,110,182,219,99,153,141,175,17,114,9,31,192,43,128,94,90,254,126,239,232,218,
171,170,118,174,18,85,85,53,125,70,184,111,12,189,180,246,123,83,83,213,255,241,188,32,
136,87,137,32,240,188,216,81,53,48,249,210,186,33,52,70,214,95,59,2,223,108,41,32,
210,85,66,174,32,242,252,189,170,229,197,206,3,13,200,154,170,52,68,69,145,91,37,9,
160,223,241,77,140,157,199,183,185,28,1,110,175,171,77,190,165,72,173,82,69,82,100,129,
7,108,223,42,31,26,198,159,166,240,178,210,186,129,200,138,208,84,103,123,171,108,104,107,
63,86,249,187,155,32,99,81,228,70,71,223,179,134,109,142,149,89,235,240,101,59,70,28,
187,41,106,251,213,178,68,104,96,22,68,165,117,83,145,165,134,202,72,205,177,50,183,228,
214,141,69,82,88,169,185,63,134,25,187,8,35,53,247,7,49,7,212,165,64,87,200,12,
212,156,198,16,249,168,208,75,127,220,17,47,50,23,158,196,47,93,79,110,50,80,211,161,
247,42,175,92,152,129,101,169,104,182,4,243,73,122,46,32,139,157,177,191,188,18,26,156,
163,161,164,17,227,92,71,16,139,230,165,48,115,227,172,43,133,91,225,233,110,205,209,236,
172,43,119,210,57,178,72,178,74,77,31,235,133,100,172,107,144,223,182,248,102,10,182,194,
83,29,132,163,25,58,197,57,0,25,231,193,254,222,223,89,5,229,3,222,108,66,150,11,
216,73,147,200,205,206,106,183,188,2,26,156,163,41,159,205,92,124,231,85,223,251,115,3,
196,44,40,248,189,211,15,188,158,56,79,104,232,166,230,242,26,90,17,155,234,120,111,1,
239,148,136,57,153,152,51,16,252,239,52,67,82,244,12,99,238,207,53,69,72,220,65,18,
59,179,236,177,200,209,60,58,105,6,161,3,118,56,16,3,202,20,33,52,1,129,127,102,
151,177,47,233,25,83,72,210,147,153,152,34,80,76,205,101,27,250,53,17,58,96,108,235,
254,17,121,58,153,33,83,211,122,68,52,109,130,172,73,58,115,134,158,241,97,169,124,60,
110,43,2,37,128,112,153,243,138,217,17,165,196,52,251,97,25,39,22,52,209,122,143,32,
221,110,23,254,238,105,99,100,166,25,59,83,15,140,13,83,174,20,119,16,61,211,212,28,
101,2,87,18,118,134,241,119,252,202,77,132,81,94,136,60,193,159,46,224,160,217,25,53,
77,207,52,224,62,255,143,223,231,245,10,232,248,48,132,175,237,35,194,60,69,26,70,1,
235,117,159,128,5,255,1,156,137,149,160,102,208,51,18,55,146,155,234,106,87,16,122,183,
82,163,1,15,102,88,61,226,27,96,191,16,165,11,24,15,109,65,104,63,60,189,0,77,
194,214,12,122,166,225,171,241,239,84,210,179,188,154,203,140,29,113,79,107,106,126,212,159,
181,199,94,200,242,244,212,230,136,180,31,122,143,61,100,198,253,153,65,207,176,244,88,86,
70,9,213,92,166,75,71,191,52,156,20,196,153,95,158,187,33,76,155,107,52,128,165,193,
181,193,134,26,154,76,243,234,97,183,150,227,247,42,10,29,13,120,16,242,199,39,55,52,
103,147,222,227,75,200,242,242,192,53,2,11,54,184,206,203,211,179,142,114,235,77,227,14,
66,9,122,153,238,17,187,14,140,232,132,161,187,7,152,246,1,134,227,4,236,174,39,24,
86,61,128,142,38,12,82,118,130,202,10,45,225,81,120,188,199,175,105,212,128,79,2,119,
146,135,168,9,89,245,200,36,19,191,91,49,232,165,63,139,12,142,184,71,155,49,3,38,
96,34,222,202,170,23,152,58,58,130,196,172,240,193,101,175,179,164,211,103,79,134,142,3,
76,48,190,14,44,60,132,181,199,222,44,167,30,254,124,243,232,237,228,204,244,227,2,180,
227,56,49,104,252,125,205,205,136,165,123,17,152,232,0,107,195,220,209,61,198,96,86,189,
112,40,158,76,77,160,1,34,7,52,66,46,72,20,26,79,224,17,239,136,196,132,48,252,
54,2,22,236,170,221,151,131,179,178,234,29,162,94,28,122,9,12,14,98,133,70,223,223,
56,243,253,158,71,161,181,125,28,186,123,132,193,38,12,39,141,6,102,233,98,103,53,243,
232,29,227,199,201,61,96,81,142,25,214,223,105,214,230,210,152,23,195,17,22,239,254,8,
13,159,220,191,8,141,199,216,3,12,50,190,77,88,46,66,95,212,11,46,106,233,209,251,
13,63,3,134,245,202,97,128,70,223,222,219,219,219,143,31,63,6,253,215,211,154,86,212,
119,151,161,113,82,241,244,240,128,255,238,102,65,95,210,59,141,196,48,90,73,109,245,7,
97,120,27,12,215,12,208,96,231,183,247,254,59,72,255,173,255,218,150,83,166,195,196,0,
59,164,111,56,129,35,44,221,99,10,199,170,151,152,20,165,118,167,79,16,222,251,253,193,
231,55,98,128,30,189,5,111,120,127,235,15,254,9,108,29,159,90,112,40,75,192,144,97,
246,20,252,4,161,204,204,169,119,6,253,218,127,11,24,222,127,140,102,174,67,129,118,220,
217,232,71,168,15,212,157,246,5,104,45,9,115,146,200,164,193,170,23,135,150,238,254,25,
28,161,251,111,139,51,83,23,131,198,206,250,252,146,1,99,230,211,171,4,58,203,132,177,
137,142,85,175,18,104,211,26,95,50,97,204,128,172,122,149,64,95,54,97,60,227,100,214,
171,4,250,60,154,29,89,226,139,68,86,189,106,160,73,94,241,114,206,162,199,66,2,179,
94,37,208,224,174,64,19,247,215,151,52,22,86,189,74,160,193,134,72,123,38,123,48,1,
8,160,192,119,126,198,194,172,87,9,52,222,58,210,123,207,143,143,221,103,178,109,244,72,
54,142,82,118,243,24,245,170,129,198,177,1,233,90,175,71,64,122,154,54,75,223,202,99,
212,171,10,26,27,17,140,166,107,154,54,129,159,166,147,139,91,189,12,122,149,65,227,157,
231,95,51,132,55,157,167,180,77,117,154,94,133,208,196,140,88,126,77,105,66,209,171,22,
186,36,169,161,107,232,26,186,134,254,99,160,199,127,29,116,171,37,235,31,6,195,236,145,
255,149,200,102,141,17,62,151,42,11,58,190,45,118,201,84,182,109,94,2,178,169,216,38,
126,88,36,149,9,29,223,128,76,71,158,219,186,103,27,233,159,6,94,177,105,239,255,208,
197,112,83,172,52,104,149,102,105,123,60,28,12,126,166,88,212,52,108,107,52,24,234,54,
205,165,15,91,189,210,221,125,62,104,160,142,110,139,117,194,45,72,185,169,154,243,204,123,
206,189,1,22,221,182,167,198,9,220,52,13,211,182,245,17,126,105,72,29,135,199,253,233,
187,19,244,123,255,231,218,161,239,229,121,131,35,244,97,3,18,75,246,72,52,237,33,129,
30,140,244,185,109,219,115,146,210,77,231,248,103,253,240,74,246,167,158,206,143,207,135,255,
105,171,7,232,254,96,200,176,1,185,114,214,195,193,91,31,228,180,255,120,246,68,46,213,
61,66,182,193,104,232,233,99,176,47,160,143,127,234,195,209,225,215,198,220,204,246,142,211,
51,57,233,238,181,79,24,222,7,35,116,182,255,152,6,237,174,63,71,111,32,163,225,49,
224,145,202,34,138,127,156,168,9,34,145,232,47,12,59,51,126,196,30,234,75,173,54,124,
88,194,128,214,136,229,73,128,227,124,207,22,32,219,73,180,218,3,226,71,246,80,52,227,
212,9,25,102,219,25,199,14,41,81,92,131,25,126,126,187,136,245,65,145,251,141,37,250,
140,12,15,197,57,45,210,30,221,55,41,35,221,206,102,78,86,79,224,7,69,107,64,88,
35,135,249,145,156,131,87,115,177,231,136,108,161,218,178,79,62,28,177,178,110,219,38,45,
116,232,119,177,146,52,252,72,14,24,156,171,30,126,226,193,161,80,167,114,19,198,223,84,
31,70,192,97,84,142,109,234,116,104,154,86,188,224,163,208,195,79,2,109,196,43,152,20,
65,181,166,212,201,216,152,66,216,48,113,101,228,66,215,199,99,28,67,232,137,71,178,180,
166,149,93,39,203,92,133,112,246,124,60,131,27,2,180,77,100,62,55,13,134,228,48,81,
237,81,90,21,194,201,173,217,50,212,96,187,128,53,39,213,101,177,36,232,243,242,71,73,
2,87,51,140,114,211,104,211,216,235,247,137,46,9,8,85,126,177,194,171,68,57,80,16,
244,5,213,183,74,165,54,204,189,38,39,59,59,138,151,3,45,247,186,40,157,85,166,243,
170,94,162,177,13,195,135,184,113,86,9,95,188,240,138,84,169,156,213,78,227,98,83,223,
55,12,179,20,228,15,92,106,42,159,21,81,75,98,209,18,183,244,226,233,150,34,10,170,
182,35,149,200,102,97,114,82,140,60,245,1,249,78,56,191,5,173,174,151,82,182,153,214,
14,32,201,66,51,168,249,182,72,13,117,17,153,91,31,190,63,215,84,137,111,41,233,37,
246,69,203,54,97,78,188,191,147,82,219,195,4,62,168,174,247,119,69,122,130,63,124,67,
215,53,149,52,10,166,54,142,80,106,145,185,220,197,245,193,101,21,145,231,155,247,184,81,
182,152,116,238,224,253,23,26,5,33,13,182,50,11,236,185,188,213,245,145,142,17,9,55,
202,22,147,166,216,186,220,63,74,173,175,231,104,77,46,66,70,115,92,208,40,91,68,228,
140,46,65,88,215,142,175,40,175,191,52,20,111,220,10,69,25,134,12,125,46,153,166,190,
73,135,31,189,167,136,218,231,114,217,171,111,214,41,119,109,115,14,14,32,141,74,77,13,
89,187,75,235,73,164,65,47,125,171,211,172,144,90,106,81,154,24,152,186,228,44,156,54,
73,127,146,115,48,54,81,86,231,32,247,76,173,159,12,237,170,203,234,220,26,162,221,204,
47,7,122,85,21,53,102,102,233,211,103,233,102,14,168,111,239,215,247,140,204,108,125,227,
152,154,147,111,28,175,113,219,56,227,121,8,108,29,250,64,173,53,111,219,162,175,180,152,
153,89,207,66,88,46,201,97,8,242,237,204,44,136,236,167,101,176,31,149,129,143,157,104,
222,198,179,37,69,108,168,236,135,78,228,56,148,4,31,240,209,225,197,242,173,45,43,119,
60,44,150,247,55,56,148,132,156,88,179,3,108,65,42,147,27,50,242,38,127,175,142,247,
171,28,167,214,228,58,104,199,218,237,103,154,42,146,115,118,228,107,231,118,73,146,201,73,
59,66,71,27,231,57,251,37,47,116,112,8,147,254,74,78,52,18,69,73,142,8,62,43,
64,206,146,228,235,162,216,12,206,52,178,0,57,223,9,82,121,15,143,90,90,75,114,118,
20,62,58,42,92,33,54,137,180,219,237,102,166,156,20,130,119,225,227,163,200,233,81,187,
220,135,94,21,58,166,107,133,79,216,50,12,92,177,22,200,144,93,142,239,25,143,225,91,
3,226,2,231,116,229,133,118,112,155,143,235,218,182,187,67,8,109,183,139,197,87,110,89,
44,182,219,45,66,59,184,140,235,186,171,139,141,67,165,64,19,222,245,218,69,51,204,234,
121,159,71,217,176,203,241,61,158,7,244,191,183,104,181,94,175,115,130,115,236,196,248,234,
104,246,251,136,187,241,2,217,120,57,152,65,249,240,182,77,112,17,108,120,228,230,2,231,
216,137,157,45,240,110,136,93,195,187,94,39,39,116,76,190,69,240,29,50,98,179,64,99,
98,180,93,120,71,243,110,202,148,3,185,247,245,27,17,123,151,1,13,200,171,128,184,116,
222,152,209,55,33,183,235,92,15,237,172,87,191,189,192,194,155,155,74,200,189,64,105,45,
102,185,160,193,204,91,143,216,120,83,133,96,110,111,225,210,140,77,179,180,187,192,200,155,
202,4,99,127,33,10,53,13,250,171,82,228,0,251,211,163,80,115,217,254,188,248,172,24,
153,96,127,126,93,1,189,66,255,1,50,161,222,174,157,162,208,238,223,8,253,159,185,135,
119,205,64,4,83,87,79,13,241,35,219,208,20,104,199,69,95,159,27,175,234,224,177,189,
46,228,57,107,180,216,224,233,176,42,98,152,201,96,78,188,114,114,129,41,113,182,216,84,
50,39,6,243,248,215,150,158,125,48,36,76,46,88,219,251,188,113,250,65,108,12,83,248,
214,93,211,243,60,142,37,153,118,73,158,183,185,17,120,152,226,97,98,200,77,203,73,77,
15,107,128,213,236,176,6,240,202,202,81,189,3,239,103,184,10,88,177,173,2,88,151,91,
193,242,16,109,241,106,43,92,22,122,133,225,15,11,174,227,90,17,3,179,18,231,91,216,
58,193,50,209,13,200,195,91,30,225,105,31,32,166,21,89,218,6,43,91,55,215,202,54,
231,22,66,184,32,7,215,11,183,15,188,243,69,185,151,144,196,42,28,7,162,175,96,33,
142,237,187,46,176,135,80,96,179,198,113,142,232,224,48,120,243,227,247,34,216,254,8,32,
63,19,18,178,147,13,15,188,229,49,67,40,120,179,27,94,234,230,155,53,9,118,188,113,
179,62,136,139,136,108,19,66,218,16,145,115,82,115,93,199,41,136,123,45,116,28,62,252,
0,88,214,9,9,126,27,213,187,86,202,255,31,25,156,51,41,253,22,245,255,125,81,67,
215,208,53,116,13,93,67,215,208,127,45,244,191,107,77,25,246,21,3,36,199,0,0,0,
0,73,69,78,68,174,66,96,130,
};
