import sys, os
sys.path.insert(0, '/home/user/claudy-robot/cad'); os.chdir('/home/user/claudy-robot/cad')
import v1_18_bras as b
what = sys.argv[1]
f = {'plug': b.plug, 'servo': lambda: b.servo_body(True), 'disc': b.disc, 'arm': b.arm, 'hand': b.hand}[what]
b.to_tm(f()).export(f'/tmp/notice/{what}.stl')
print(what, 'ok')
