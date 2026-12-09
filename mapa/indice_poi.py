#!/usr/bin/env python3
"""Índice de puntos de interés para buscar el más cercano en el reloj (p28: "lo más cercano").

Lee las celdas de la rejilla de detalle de un mapa VMAP (v_idx.bin + v_NNN.bin), saca todos los
puntos de interés (clase 32 + tipo) y escribe v_poi.bin:

  0   "VPOI"
  4   u16 versión (1), u16 número de tipos (T)
  8   f32 metros por unidad z20 (en la latitud del centro del mapa)
  12  T × { u32 desplazamiento, u32 cantidad }
  ... registros { u32 X, u32 Y, i32 nombre (-1 = sin nombre) } en unidades z20 absolutas,
      agrupados por tipo y ordenados por X dentro de cada tipo (búsqueda binaria en el reloj).

Uso: indice_poi.py DIR_MAPA [salida]   (por defecto DIR_MAPA/v_poi.bin)
"""
import math
import os
import struct
import sys

P_BASE = 32
N_TIPOS = 14


def varint(d, i, fin):
    v = s = 0
    while i < fin:
        b = d[i]
        i += 1
        v |= (b & 0x7F) << s
        if not b & 0x80:
            break
        s += 7
        if s > 28:
            break
    return v, i


def zz(v):
    return (v >> 1) ^ -(v & 1)


def puntos_de_celda(d, ox, oy):
    """Devuelve [(tipo, X, Y, nombre)] de los puntos de interés de una celda."""
    out = []
    i, fin = 0, len(d)
    while i < fin:
        clase = d[i]
        i += 1
        nombre = -1
        if clase & 0x80:
            clase &= 0x7F
            nombre, i = varint(d, i, fin)
        if clase >= P_BASE:
            x, i = varint(d, i, fin)
            y, i = varint(d, i, fin)
            out.append((clase - P_BASE, ox + zz(x), oy + zz(y), nombre))
            continue
        nan = 1
        if clase < 16:
            nan, i = varint(d, i, fin)
        for _ in range(nan):
            n, i = varint(d, i, fin)
            for _ in range(2 * n):
                _, i = varint(d, i, fin)
    return out


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    base = sys.argv[1]
    salida = sys.argv[2] if len(sys.argv) > 2 else os.path.join(base, 'v_poi.bin')
    idx = open(os.path.join(base, 'v_idx.bin'), 'rb').read()
    if idx[:4] != b'VMAP':
        sys.exit('v_idx.bin no es VMAP')
    lat0 = struct.unpack_from('<i', idx, 8)[0] / 1e7
    kx = struct.unpack_from('<f', idx, 24)[0]
    x0, y0, cols, filas = struct.unpack_from('<IIHH', idx, 36)   # rejilla 0 (detalle)
    cs = idx[60]
    archivos = {}
    vistos = set()
    por_tipo = [[] for _ in range(N_TIPOS)]
    for f in range(filas):
        for c in range(cols):
            ref, n = struct.unpack_from('<II', idx, 64 + 8 * (f * cols + c))
            if n == 0:
                continue
            k = ref >> 24
            if k not in archivos:
                archivos[k] = open(os.path.join(base, 'v_%03d.bin' % k), 'rb').read()
            d = archivos[k][ref & 0xFFFFFF:(ref & 0xFFFFFF) + n]
            for t, X, Y, nom in puntos_de_celda(d, x0 + (c << cs), y0 + (f << cs)):
                if t >= N_TIPOS or (t, X, Y) in vistos:
                    continue
                vistos.add((t, X, Y))
                por_tipo[t].append((X, Y, nom))
    # unidades z20 por 1e-7° de longitud = kx; metros por 1e-7° de longitud = 0.0111319491·cos(lat)
    mpu = 0.0111319491 * math.cos(math.radians(lat0)) / kx
    cab = bytearray(b'VPOI' + struct.pack('<HHf', 1, N_TIPOS, mpu))
    desp = 12 + 8 * N_TIPOS
    cuerpo = bytearray()
    for t in range(N_TIPOS):
        lista = sorted(por_tipo[t])
        cab += struct.pack('<II', desp + len(cuerpo), len(lista))
        for X, Y, nom in lista:
            cuerpo += struct.pack('<IIi', X & 0xFFFFFFFF, Y & 0xFFFFFFFF, nom)
    open(salida, 'wb').write(cab + cuerpo)
    print('%s: %d puntos, %d B, %.4f m por unidad' % (salida, sum(len(l) for l in por_tipo), len(cab) + len(cuerpo), mpu))
    print('por tipo:', ' '.join(str(len(l)) for l in por_tipo))


if __name__ == '__main__':
    main()
