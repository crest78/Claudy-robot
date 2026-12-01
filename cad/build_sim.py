"""Construit claude_simulation_cablage.html (GLB intégré + électronique et câblage) après gen_claude.py."""
import runpy, io, contextlib, base64, json, os
HERE = os.path.dirname(os.path.abspath(__file__)); os.chdir(HERE)
with contextlib.redirect_stdout(io.StringIO()):
    g = runpy.run_path('gen_claude.py')
k = {n: g[n] for n in ('PIV_Z', 'ZS', 'DISC_Z', 'HEAD_Z', 'YP')}
b64 = base64.b64encode(open('assemblage_claude.glb', 'rb').read()).decode()
tpl = open('sim_template.html').read()
open('../docs/claude_simulation_cablage.html', 'w').write(tpl.replace('__PIV__', json.dumps(k)).replace('__GLB__', b64))
print('ok')
