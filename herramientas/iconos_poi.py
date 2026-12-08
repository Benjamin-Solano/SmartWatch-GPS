#!/usr/bin/env python3
"""Íconos de puntos de interés para la esfera, como imágenes LVGL 7 ARGB (cf=5) incrustadas en C.

Orden = tipo del formato VMAP v3 (ver generar_vectorial.py):
    0 hospital, 1 centro_comercial, 2 museo, 3 escuela, 4 clinica, 5 parada, 6 restaurante, 7 tienda

Si existe <dir>/poi_<tipo>.png (por ejemplo, exportado de Figma) se usa ese PNG, escalado a --lado;
si no, se dibuja el ícono por defecto: círculo de color con borde blanco y pictograma blanco.

Uso: .venv/bin/python herramientas/iconos_poi.py [--lado 26] [--dir iconos] [--png muestra.png] > visor/iconos_poi.h
"""
import argparse, os
from PIL import Image, ImageDraw

TIPOS = ['hospital', 'centro_comercial', 'museo', 'escuela', 'clinica', 'parada', 'restaurante', 'tienda']
COLORES = {
    'hospital': '#E53935', 'centro_comercial': '#AD1457', 'museo': '#6D4C41', 'escuela': '#E69500',
    'clinica': '#00897B', 'parada': '#1E88E5', 'restaurante': '#F4511E', 'tienda': '#3949AB',
}
S = 16                                   # supermuestreo


def pictograma(d, tipo, c, u):
    """Dibuja el pictograma blanco centrado en c (px del lienzo grande); u = unidad (1/24 del ícono)."""
    B = 'white'
    x, y = c

    def r(x0, y0, x1, y1, **k):
        d.rectangle((x + x0 * u, y + y0 * u, x + x1 * u, y + y1 * u), fill=B, **k)

    def rr(x0, y0, x1, y1, rad):
        d.rounded_rectangle((x + x0 * u, y + y0 * u, x + x1 * u, y + y1 * u), rad * u, fill=B)

    def poli(pts, fill=B):
        d.polygon([(x + a * u, y + b * u) for a, b in pts], fill=fill)

    def circ(cx, cy, rad, fill=B):
        d.ellipse((x + (cx - rad) * u, y + (cy - rad) * u, x + (cx + rad) * u, y + (cy + rad) * u), fill=fill)

    if tipo == 'hospital':                        # H
        r(-5, -6, -2.4, 6); r(2.4, -6, 5, 6); r(-3, -1.3, 3, 1.3)
    elif tipo == 'clinica':                       # cruz
        r(-1.6, -6, 1.6, 6); r(-6, -1.6, 6, 1.6)
    elif tipo == 'parada':                        # bus de frente
        rr(-5, -6.5, 5, 5, 1.6)
        d.rectangle((x - 3.6 * u, y - 4.6 * u, x + 3.6 * u, y - 0.6 * u), fill=COLORES['parada'])
        circ(-2.8, 2.6, 0.9, COLORES['parada']); circ(2.8, 2.6, 0.9, COLORES['parada'])
        r(-4.2, 5, -2.4, 6.8); r(2.4, 5, 4.2, 6.8)
    elif tipo == 'restaurante':                   # tenedor y cuchillo
        for dx in (-5.2, -3.8, -2.4):
            r(dx - 0.5, -6.5, dx + 0.5, -2)
        rr(-5.7, -2.6, -1.9, -0.6, 0.8); r(-4.4, -1, -3.2, 6.5)
        poli([(2, -6.5), (4.6, -4), (4.6, 0.6), (3.6, 0.6), (3.6, 6.5), (2.4, 6.5), (2.4, -6.5)])
    elif tipo == 'escuela':                       # birrete
        poli([(0, -5.5), (7, -2.2), (0, 1.1), (-7, -2.2)])
        poli([(-4, -0.6), (4, -0.6), (4, 3), (0, 4.8), (-4, 3)])
        r(5.6, -2.2, 6.4, 3.4)
    elif tipo == 'museo':                         # frontón y columnas
        poli([(0, -7), (7, -3), (-7, -3)])
        for dx in (-4.6, -1.5, 1.5, 4.6):
            r(dx - 0.9, -2, dx + 0.9, 3.8)
        r(-6.5, 4.4, 6.5, 6.2)
    elif tipo == 'centro_comercial':              # bolsa
        rr(-5, -2.5, 5, 6.5, 1)
        d.arc((x - 2.8 * u, y - 7 * u, x + 2.8 * u, y + 0 * u), 180, 360, fill=B, width=int(1.3 * u))
    elif tipo == 'tienda':                        # carrito
        d.line([(x - 6.5 * u, y - 5.5 * u), (x - 4.5 * u, y - 5.5 * u), (x - 2.8 * u, y + 2.2 * u),
                (x + 4.8 * u, y + 2.2 * u)], fill=B, width=int(1.3 * u), joint='curve')
        poli([(-4.2, -3.6), (6.4, -3.6), (5, 1.2), (-3, 1.2)])
        circ(-1.8, 4.8, 1.4); circ(4, 4.8, 1.4)


def icono(tipo, lado, carpeta):
    if carpeta:
        ruta = os.path.join(carpeta, 'poi_%s.png' % tipo)
        if os.path.exists(ruta):
            return Image.open(ruta).convert('RGBA').resize((lado, lado), Image.LANCZOS)
    L = lado * S
    im = Image.new('RGBA', (L, L), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    m = L / 2
    d.ellipse((S * 0.6, S * 1.2, L - S * 0.6, L), fill=(0, 0, 0, 70))                 # sombra
    d.ellipse((S * 0.5, S * 0.5, L - S * 1.0, L - S * 1.0), fill='white')              # borde blanco
    d.ellipse((S * 2.1, S * 2.1, L - S * 2.6, L - S * 2.6), fill=COLORES[tipo])
    u = (L - S * 4.7) / 24                                                             # 1/24 del círculo
    pictograma(d, tipo, (m - S * 0.25, m - S * 0.25), u)
    return im.resize((lado, lado), Image.LANCZOS)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--lado', type=int, default=26)
    ap.add_argument('--dir', default=None, help='carpeta con poi_<tipo>.png (Figma) que reemplazan los de por defecto')
    ap.add_argument('--png', help='guardar una muestra ampliada de todos los íconos')
    a = ap.parse_args()
    ims = [icono(t, a.lado, a.dir) for t in TIPOS]
    if a.png:
        m = Image.new('RGBA', (len(ims) * (a.lado + 6) * 4, (a.lado + 6) * 4), (242, 239, 233, 255))
        for i, im in enumerate(ims):
            m.alpha_composite(im.resize((a.lado * 4, a.lado * 4), Image.NEAREST), (i * (a.lado + 6) * 4 + 12, 12))
        m.save(a.png)
    print('/* Generado por herramientas/iconos_poi.py. No editar. */')
    print('#define ICONO_LADO %d' % a.lado)
    for t, im in zip(TIPOS, ims):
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
    print('static const lv_img_dsc_t ICONOS[%d] = {' % len(TIPOS))
    for t in TIPOS:
        print('    { 0x%08xu, %d, ICONO_%s_PX },' % (hdr, a.lado * a.lado * 3, t.upper()))
    print('};')


if __name__ == '__main__':
    main()
