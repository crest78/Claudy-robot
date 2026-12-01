"""Construit claude_assemblage_3d.html (visualiseur autonome, GLB intégré) après gen_claude.py."""
import runpy, io, contextlib, base64, json, os
HERE = os.path.dirname(os.path.abspath(__file__)); os.chdir(HERE)
with contextlib.redirect_stdout(io.StringIO()):
    g = runpy.run_path('gen_claude.py')
piv = dict(PIV_Z=g['PIV_Z'], ZS=g['ZS'], DISC_Z=g['DISC_Z'])
b64 = base64.b64encode(open('assemblage_claude.glb', 'rb').read()).decode()
tpl = open('viewer_template.html').read()
open('../docs/claude_assemblage_3d.html', 'w').write(tpl.replace('__PIV__', json.dumps(piv)).replace('__GLB__', b64))
print('ok')
