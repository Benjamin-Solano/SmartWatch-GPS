#!/usr/bin/env python3
"""Desempaqueta / empaqueta el contenedor de esferas de la tienda Mibro (packageType 2, "<id>_2_dial.bin").

Formato (verificado con 4608_2_dial.bin = wf_10076, Lite3 Pro):
    [u32 tam_dsc][u32 tam_so][u32 tam_res_so]   little-endian
    [dsc][wf_N.so][wf_N_res.so]
Las piezas NO llevan CRC dentro de este contenedor.

dsc: registros [tipo u8][longitud u8][cadena C terminada en 0]:
    06 = id, 0a = id (otra vez), 08 = <id>.so, 09 = <id>_tn.bin, 07 = <id>_res.so

Uso:
    python3 herramientas/empaquetar_dial.py separar 4608_2_dial.bin carpeta/
    python3 herramientas/empaquetar_dial.py unir carpeta/ salida_dial.bin      (usa el id del .dsc)
    python3 herramientas/empaquetar_dial.py dsc carpeta/wf_N.dsc               (muestra los registros)
    python3 herramientas/empaquetar_dial.py nuevo_dsc wf_90001 carpeta/wf_90001.dsc
"""
import os, struct, sys


def leer_dsc(b):
    regs, i = [], 0
    while i + 2 <= len(b):
        t, n = b[i], b[i + 1]
        regs.append((t, b[i + 2:i + 2 + n].rstrip(b'\0').decode()))
        i += 2 + n
    return regs


def crear_dsc(wf):
    out = b''
    for t, s in ((6, wf), (0x0A, wf), (8, wf + '.so'), (9, wf + '_tn.bin'), (7, wf + '_res.so')):
        v = s.encode() + b'\0'
        out += bytes([t, len(v)]) + v
    return out


def separar(src, dst):
    d = open(src, 'rb').read()
    a, b, c = struct.unpack_from('<III', d, 0)
    if 12 + a + b + c != len(d):
        sys.exit(f'Tamaños no cuadran: 12+{a}+{b}+{c} != {len(d)}')
    dsc = d[12:12 + a]
    wf = dict(leer_dsc(dsc))[6]
    os.makedirs(dst, exist_ok=True)
    p = 12
    for nombre, n in ((f'{wf}.dsc', a), (f'{wf}.so', b), (f'{wf}_res.so', c)):
        open(os.path.join(dst, nombre), 'wb').write(d[p:p + n])
        p += n
    print(f'{wf}: dsc {a} B, so {b} B, res.so {c} B -> {dst}')


def unir(carpeta, salida):
    dscs = [f for f in os.listdir(carpeta) if f.endswith('.dsc')]
    if len(dscs) != 1:
        sys.exit('La carpeta debe tener exactamente un .dsc')
    dsc = open(os.path.join(carpeta, dscs[0]), 'rb').read()
    wf = dict(leer_dsc(dsc))[6]
    so = open(os.path.join(carpeta, f'{wf}.so'), 'rb').read()
    res = open(os.path.join(carpeta, f'{wf}_res.so'), 'rb').read()
    for nombre, blob in ((f'{wf}.so', so), (f'{wf}_res.so', res)):
        if blob[:4] != b'\x7fELF':
            sys.exit(f'{nombre} no es ELF')
    open(salida, 'wb').write(struct.pack('<III', len(dsc), len(so), len(res)) + dsc + so + res)
    print(f'{salida}: {12 + len(dsc) + len(so) + len(res)} B ({wf})')


if __name__ == '__main__':
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    acc = sys.argv[1]
    if acc == 'separar':
        separar(sys.argv[2], sys.argv[3])
    elif acc == 'unir':
        unir(sys.argv[2], sys.argv[3])
    elif acc == 'dsc':
        for t, s in leer_dsc(open(sys.argv[2], 'rb').read()):
            print(f'0x{t:02x}  {s}')
    elif acc == 'nuevo_dsc':
        open(sys.argv[3], 'wb').write(crear_dsc(sys.argv[2]))
    else:
        sys.exit(__doc__)
