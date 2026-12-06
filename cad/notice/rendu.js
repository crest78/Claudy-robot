// node notice/rendu.js <dossier three> → notice/png/etape_*.png (rendu three.js des scènes GLB, sans réseau)
const {chromium}=require('playwright'); const fs=require('fs'), path=require('path');
const HERE=__dirname, THREE_DIR=process.argv[2]; const steps=JSON.parse(fs.readFileSync(path.join(HERE,'etapes.json')));
(async()=>{ const b=await chromium.launch({args:['--use-gl=swiftshader','--enable-unsafe-swiftshader']}); const p=await b.newPage({viewport:{width:1200,height:900}});
 await p.route('http://local/**',async rt=>{ const u=new URL(rt.request().url()).pathname; let f;
   if(u.startsWith('/three/')) f=path.join(THREE_DIR,u.slice(7)); else f=path.join(HERE,u.slice(1));
   const ct=f.endsWith('.js')?'text/javascript':f.endsWith('.html')?'text/html':'model/gltf-binary';
   await rt.fulfill({status:200,body:fs.readFileSync(f),headers:{'content-type':ct}}); });
 p.on('console',m=>{ if(m.type()==='error') console.log('JS',m.text()); });
 await p.goto('http://local/rendu.html'); await p.waitForFunction('window.ready===true');
 fs.mkdirSync(path.join(HERE,'png'),{recursive:true});
 for(const s of steps){ await p.evaluate(([f,c,t])=>window.render(f,c,t),['/glb/'+s.name+'.glb',s.cam,s.target]);
   await p.locator('canvas').screenshot({path:path.join(HERE,'png',s.name+'.png')}); console.log(s.name); }
 await b.close(); })();
