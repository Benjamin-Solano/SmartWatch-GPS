"""Vista previa en la Mac del mapa vectorial con nombres de calles e íconos, usando esfera/host/host_vista.c
(el mismo código de dibujo y colocación que la esfera). La fuente de los nombres es aproximada.

Uso: .venv/bin/python mapa/vista_previa.py esfera/build/host_vista mapa/salida/gam_vectorial LAT LON Z salida.png
"""
import sys, subprocess, os
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), 'estilo'))
import iconos_poi
from PIL import Image, ImageDraw, ImageFont
host, d, lat, lon, z, out = sys.argv[1:7]
r = subprocess.run([host, d, lat, lon, z, out + '.ppm'], capture_output=True, text=True, check=True).stdout
print('\n'.join(l for l in r.strip().splitlines() if not l.startswith(('ROT', 'POI'))))
im = Image.open(out + '.ppm').convert('RGB'); dr = ImageDraw.Draw(im, 'RGBA')
f = ImageFont.truetype('/System/Library/Fonts/Supplemental/Arial.ttf', 14)
for l in r.splitlines():
    if l.startswith('ROT '):
        _, x0, y0, x1, y1, t = l.split(' ', 5); x0, y0, x1, y1 = map(int, (x0, y0, x1, y1))
        dr.rounded_rectangle((x0, y0, x1, y1), 5, fill=(255, 255, 255, 190))
        dr.text(((x0 + x1) / 2, (y0 + y1) / 2), t, fill=(40, 40, 40), font=f, anchor='mm')
ic = {}
for l in r.splitlines():
    if l.startswith('POI '):
        _, t, x0, y0 = l.split(); t = int(t)
        if t not in ic: ic[t] = iconos_poi.icono(*iconos_poi.TIPOS[t], 26, 14)
        im.paste(ic[t], (int(x0), int(y0)), ic[t])
dr.rectangle((140, 28, 326, 100), outline=(255, 0, 0, 120))
m = Image.new('L', im.size, 0); ImageDraw.Draw(m).ellipse((0, 0, 465, 465), fill=255)
bg = Image.new('RGB', im.size, 'black'); bg.paste(im, (0, 0), m); bg.save(out)
