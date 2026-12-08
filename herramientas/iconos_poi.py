#!/usr/bin/env python3
"""Íconos de puntos de interés para la esfera, como imágenes LVGL 7 ARGB (cf=5) incrustadas en C.

Cada ícono: círculo de color con borde blanco y sombra, y el pictograma SVG de herramientas/iconos/<tipo>.svg
(Maki y Temaki, CC0; ver herramientas/iconos/LEEME.md) en blanco. Si existe <dir>/poi_<tipo>.png
(por ejemplo, exportado de Figma) se usa ese PNG entero, escalado a --lado.

El orden de TIPOS es el tipo del formato VMAP v4 (generar_vectorial.py) y su prioridad (menor = más importante).

Con --color (y --glifo-color, --borde-color) todos los íconos usan el estilo plano de un tema de Figma.

Uso: .venv/bin/python herramientas/iconos_poi.py [--lado 26] [--glifo 14] [--dir carpeta] [--color #RRGGBB ...] [--png muestra.png] > visor/iconos_poi.h
"""
import argparse, os
from PIL import Image, ImageDraw, ImageChops

TIPOS = [
    ('hospital', '#E53935'), ('clinica', '#00897B'), ('centro_comercial', '#AD1457'), ('museo', '#6D4C41'),
    ('escuela', '#3949AB'), ('universidad', '#3949AB'), ('parada', '#1E88E5'), ('supermercado', '#2E7D32'),
    ('pulperia', '#5E35B1'), ('panaderia', '#A1662F'), ('ferreteria', '#546E7A'), ('restaurante', '#F4511E'),
    ('comida_rapida', '#FB8C00'), ('cafe', '#8D6E63'),
]
DIR_SVG = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'iconos')
S = 16                                   # supermuestreo


def glifo_svg(ruta, px):
    """Rasteriza un SVG de un solo color (relleno par-impar) a una máscara L de px×px."""
    from svgelements import SVG, Path, Shape
    L = px * S
    svg = SVG.parse(ruta)
    vb = svg.viewbox
    esc = L / max(vb.width, vb.height)
    acc = Image.new('1', (L, L), 0)
    for el in svg.elements():
        if not isinstance(el, Shape):
            continue
        for sub in Path(el).as_subpaths():
            sp = Path(sub)
            n = max(8, int(sp.length() * esc / 2) + 2)
            pts = [((q.x - vb.x) * esc, (q.y - vb.y) * esc) for q in (sp.point(i / n) for i in range(n + 1))]
            if len(pts) > 2:
                m = Image.new('1', (L, L), 0)
                ImageDraw.Draw(m).polygon(pts, fill=1)
                acc = ImageChops.logical_xor(acc, m)
    return acc.convert('L').resize((px, px), Image.LANCZOS)


def icono(tipo, color, lado, glifo, carpeta=None, tema=None):
    """tema = (círculo, glifo, borde): estilo plano del tema de Figma (borde de 2 px, sin sombra)."""
    if carpeta:
        ruta = os.path.join(carpeta, 'poi_%s.png' % tipo)
        if os.path.exists(ruta):
            return Image.open(ruta).convert('RGBA').resize((lado, lado), Image.LANCZOS)
    L = lado * S
    im = Image.new('RGBA', (L, L), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    color_glifo = 'white'
    if tema:
        color, color_glifo, borde = tema
        d.ellipse((0, 0, L - 1, L - 1), fill=borde)                                       # borde de 2 px
        d.ellipse((S * 2, S * 2, L - 1 - S * 2, L - 1 - S * 2), fill=color)
    else:
        d.ellipse((S * 0.6, S * 1.2, L - S * 0.6, L), fill=(0, 0, 0, 70))             # sombra
        d.ellipse((S * 0.5, S * 0.5, L - S * 1.0, L - S * 1.0), fill='white')          # borde blanco
        d.ellipse((S * 2.1, S * 2.1, L - S * 2.6, L - S * 2.6), fill=color)
    im = im.resize((lado, lado), Image.LANCZOS)
    m = glifo_svg(os.path.join(DIR_SVG, tipo + '.svg'), glifo)
    blanco = Image.new('RGBA', (glifo, glifo), color_glifo)
    o = (lado - glifo) // 2
    im.alpha_composite(Image.composite(blanco, Image.new('RGBA', (glifo, glifo), (0, 0, 0, 0)), m), (o, o))
    return im


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--lado', type=int, default=26)
    ap.add_argument('--glifo', type=int, default=14)
    ap.add_argument('--dir', default=None, help='carpeta con poi_<tipo>.png (Figma) que reemplazan los generados')
    ap.add_argument('--png', help='guardar una muestra ampliada de todos los íconos')
    ap.add_argument('--color', help='tema: un solo color de círculo para todos (capa/poi fondo)')
    ap.add_argument('--glifo-color', default='#FFFFFF', help='tema: color del pictograma (capa/poi glifo)')
    ap.add_argument('--borde-color', default='#FFFFFF', help='tema: borde de 2 px (mapa/fondo)')
    a = ap.parse_args()
    tema = (a.color, a.glifo_color, a.borde_color) if a.color else None
    ims = [icono(t, c, a.lado, a.glifo, a.dir, tema) for t, c in TIPOS]
    if a.png:
        k = 4
        m = Image.new('RGBA', (len(ims) * (a.lado + 4) * k, (a.lado + 4) * k), (242, 239, 233, 255))
        for i, im in enumerate(ims):
            m.alpha_composite(im.resize((a.lado * k, a.lado * k), Image.NEAREST), (i * (a.lado + 4) * k + 2 * k, 2 * k))
        m.save(a.png)
    print('/* Generado por herramientas/iconos_poi.py. No editar. */')
    print('#define ICONO_LADO %d' % a.lado)
    print('#define N_TIPOS_POI %d' % len(TIPOS))
    for (t, _), im in zip(TIPOS, ims):
        datos = bytearray()
        for r, g, b, al in (im.get_flattened_data() if hasattr(im, 'get_flattened_data') else im.getdata()):
            if al == 0:
                r = g = b = 0
            v = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
            datos += v.to_bytes(2, 'little') + bytes((al,))
        print('static const uint8_t ICONO_%s_PX[%d] = {' % (t.upper(), len(datos)))
        for i in range(0, len(datos), 24):
            print('    ' + ', '.join('0x%02x' % x for x in datos[i:i + 24]) + ',')
        print('};')
    hdr = 5 | (a.lado << 10) | (a.lado << 21)
    print('static const lv_img_dsc_t ICONOS[N_TIPOS_POI] = {')
    for t, _ in TIPOS:
        print('    { 0x%08xu, %d, ICONO_%s_PX },' % (hdr, a.lado * a.lado * 3, t.upper()))
    print('};')


if __name__ == '__main__':
    main()
