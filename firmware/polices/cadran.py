# Fabrique hachure/chiffres.h : les dix chiffres du cadran, depuis Inter Tight (licence OFL). Usage : python3 cadran.py
from PIL import Image, ImageDraw, ImageFont; import os
d = os.path.dirname(os.path.abspath(__file__)); f = ImageFont.truetype(d + '/InterTight.ttf', 236); f.set_variation_by_axes([600])
b = [f.getbbox(c, anchor='ls') for c in '0123456789']; h0, h1 = min(q[1] for q in b), max(q[3] for q in b); H, encre, gl = h1 - h0, [], []
for c, q in zip('0123456789', b):
    im = Image.new('L', (q[2] - q[0], H)); ImageDraw.Draw(im).text((-q[0], -h0), c, 255, f, anchor='ls'); gl.append((len(encre), im.width)); encre += im.tobytes()
with open(d + '/../hachure/chiffres.h', 'w') as o:
    o.write('// Fait par polices/cadran.py depuis Inter Tight, 236 px, graisse 600 (licence OFL, voir polices/OFL-InterTight.txt).\n#pragma once\n#include <stdint.h>\n')
    o.write(f'constexpr int CHIFFRE_H = {H};\nstruct Chiffre {{ uint32_t o; uint16_t l; }};\nstatic const Chiffre CHIFFRES[] = {{' + ','.join('{%d,%d}' % g for g in gl) + '};\nstatic const uint8_t ENCRE_CHIFFRES[] = {' + ','.join(map(str, encre)) + '};\n')
print(H, [g[1] for g in gl], len(encre))
