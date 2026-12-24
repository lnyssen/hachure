# Fabrique hachure/police.h depuis Inter Tight (licence OFL). Usage : python3 police.py
from PIL import Image, ImageDraw, ImageFont; import os
# é et û prennent la place des caractères 127 et 128
d = os.path.dirname(os.path.abspath(__file__)); f = ImageFont.truetype(d + '/InterTight.ttf', 26); f.set_variation_by_axes([500]); H, encre, gl = 26, [], []
for c in list(map(chr, range(32, 127))) + ["é", "û"]:
    im = Image.new('L', (60, 60)); ImageDraw.Draw(im).text((20, 22), c, 255, f, anchor='ls'); b = im.getbbox() or (20, 0, 20, 0); q = im.crop((b[0], 0, b[2], H))
    gl.append((len(encre), b[2] - b[0], b[0] - 20, round(f.getlength(c)))); encre += q.tobytes()
with open(d + '/../hachure/police.h', 'w') as o:
    o.write('// Fait par polices/police.py depuis Inter Tight, 26 px, graisse 500 (licence OFL, voir polices/OFL-InterTight.txt).\n#pragma once\n#include <stdint.h>\n')
    o.write(f'constexpr int POLICE_H = {H};\nstruct Glyphe {{ uint16_t o; uint8_t l; int8_t dx; uint8_t av; }};\nstatic const Glyphe GLYPHES[] = {{' + ','.join('{%d,%d,%d,%d}' % g for g in gl) + '};\n')
    o.write('static const uint8_t ENCRE[] = {' + ','.join(map(str, encre)) + '};\n')
