#!/usr/bin/env python3
"""Genera la flecha de posición (estilo minimapa) como imagen LVGL 7 incrustada en C.

Formato LV_IMG_CF_TRUE_COLOR_ALPHA (cf=5) con LV_COLOR_DEPTH 16 y sin swap: por píxel 2 bytes
RGB565 little-endian + 1 byte de alfa. Va en el .so como lv_img_dsc_t (fuente "variable"), porque
LVGL 7 solo rota imágenes que tiene enteras en memoria (las de archivo se leen línea a línea).
Punta hacia ARRIBA (norte); la esfera la gira con lv_img_set_angle según la brújula.

Con --cono GRADOS se añade debajo un cono semitransparente (campo de visión) de --radio px que se
desvanece hacia afuera; la imagen pasa a medir 2×radio y la flecha queda en el centro (pivote).

Uso: .venv/bin/python herramientas/flecha.py [--lado 44] [--cono 70 --radio 70] [--png vista.png] > visor/flecha.h
"""
import argparse, sys
from PIL import Image, ImageDraw


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--lado', type=int, default=44)
    ap.add_argument('--relleno', default='#1565FF')
    ap.add_argument('--borde', default='#FFFFFF')
    ap.add_argument('--cono', type=float, default=0, help='apertura del cono en grados (0 = sin cono)')
    ap.add_argument('--radio', type=int, default=70, help='largo del cono en px')
    ap.add_argument('--cono-color', default='#3D8BFF')
    ap.add_argument("--cono-alfa", type=int, default=190, help='alfa del cono junto a la flecha (0..255)')
    ap.add_argument('--png')
    a = ap.parse_args()
    L, S = a.lado, 8                                    # supermuestreo para bordes suaves
    big = Image.new('RGBA', (L * S, L * S), (0, 0, 0, 0))
    d = ImageDraw.Draw(big)
    c = L * S / 2

    def punta(escala):
        # chevron de navegación: punta arriba, muesca atrás (coordenadas relativas al centro)
        pts = [(0, -0.46), (0.36, 0.40), (0, 0.22), (-0.36, 0.40)]
        return [(c + x * escala * L * S, c + y * escala * L * S) for x, y in pts]

    sombra = Image.new('RGBA', big.size, (0, 0, 0, 0))
    ImageDraw.Draw(sombra).polygon([(x + 0.03 * L * S, y + 0.04 * L * S) for x, y in punta(1.0)], fill=(0, 0, 0, 90))
    big = Image.alpha_composite(big, sombra)
    d = ImageDraw.Draw(big)
    d.polygon(punta(1.0), fill=a.borde)                 # contorno blanco
    d.polygon(punta(0.78), fill=a.relleno)              # cuerpo azul
    img = big.resize((L, L), Image.LANCZOS)
    if a.cono:
        import math
        T = max(L, 2 * a.radio)
        T += T % 2
        lienzo = Image.new('RGBA', (T, T), (0, 0, 0, 0))
        cr, cg, cb = Image.new('RGB', (1, 1), a.cono_color).getpixel((0, 0))
        mitad = math.radians(a.cono / 2)
        k = 4                                           # supermuestreo del borde del cono
        px = []
        for y in range(T):
            for x in range(T):
                acum = 0.0
                for sy in range(k):
                    for sx in range(k):
                        dx = x + (sx + 0.5) / k - T / 2
                        dy = T / 2 - (y + (sy + 0.5) / k)     # hacia arriba = norte
                        r = math.hypot(dx, dy)
                        if 0 < r < a.radio and abs(math.atan2(dx, dy)) < mitad:
                            acum += (1 - r / a.radio) ** 0.6   # se desvanece hacia afuera
                al = int(a.cono_alfa * acum / (k * k) + 0.5)
                px.append((cr, cg, cb, al))
        lienzo.putdata(px)
        lienzo.alpha_composite(img, ((T - L) // 2, (T - L) // 2))
        img, L = lienzo, T
    if a.png:
        img.resize((L * 6, L * 6), Image.NEAREST).save(a.png)

    datos = bytearray()
    for r, g, b, al in (img.get_flattened_data() if hasattr(img, "get_flattened_data") else img.getdata()):
        if al == 0:
            r = g = b = 0
        v = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
        datos += v.to_bytes(2, 'little') + bytes((al,))
    print('/* Generado por herramientas/flecha.py. No editar. */')
    print('#define FLECHA_LADO %d' % L)
    print('static const uint8_t FLECHA_PX[%d] = {' % len(datos))
    for i in range(0, len(datos), 24):
        print('    ' + ', '.join('0x%02x' % x for x in datos[i:i + 24]) + ',')
    print('};')
    hdr = 5 | (L << 10) | (L << 21)                    # cf=5, w, h (lv_img_header_t de LVGL 7)
    print('static const lv_img_dsc_t FLECHA = { 0x%08xu, %d, FLECHA_PX };' % (hdr, len(datos)))


if __name__ == '__main__':
    main()
