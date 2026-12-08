#!/usr/bin/env python3
"""Rearma un zip de esfera (packageType 1, "<id>_1_dial.zip") reemplazando archivos.

Las entradas que no cambian se copian EN CRUDO (cabecera local, campo extra, datos
comprimidos), así que quedan idénticas byte a byte al original. Solo las reemplazadas se
recomprimen (deflate) y se actualizan sus CRC32 y tamaños en la cabecera local y en el
directorio central. Sin reemplazos, la salida es idéntica al original.

Uso:
    python3 herramientas/rearmar_zip.py original.zip salida.zip [RUTA_EN_ZIP=archivo_local ...] [+RUTA_NUEVA=archivo_local ...]

Con "+" delante, la ruta se AÑADE como entrada nueva al final (deflate, sin campo extra, misma
versión, flags y fecha que la última entrada original). Debe ir en una carpeta que ya exista en
la esfera (p. ej. .../wf_N/ezip/), porque el zip no lleva entradas de directorio.

No toca los CRC internos de Mibro (los 4 bytes finales de cada archivo): aplica antes
`crc_mpeg2.py corregir` a los archivos reemplazados.
"""
import struct, sys, zlib

LFH, CDH, EOCD = b'PK\x03\x04', b'PK\x01\x02', b'PK\x05\x06'


def deflate(data):
    c = zlib.compressobj(9, zlib.DEFLATED, -15)
    return c.compress(data) + c.flush()


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    src, dst = sys.argv[1], sys.argv[2]
    pares = [a.split('=', 1) for a in sys.argv[3:]]
    reemplazos = {k: open(v, 'rb').read() for k, v in pares if not k.startswith('+')}
    nuevas = [(k[1:], open(v, 'rb').read()) for k, v in pares if k.startswith('+')]
    # El reloj rechaza con "Device Reponse Error Code:21" los archivos cuyo tamaño no es múltiplo
    # de 4 (p11, 8 de diciembre de 2026): todos los aceptados hasta entonces lo eran.
    for k, v in list(reemplazos.items()) + nuevas:
        if len(v) % 4:
            sys.exit(f'{k}: {len(v)} B no es múltiplo de 4 (el reloj lo rechaza con el error 21)')
    d = open(src, 'rb').read()
    e = d.rindex(EOCD)
    n_total, cd_size, cd_off = struct.unpack_from('<HII', d, e + 10)
    if d[e + 20:e + 22] != b'\0\0':
        sys.exit('El zip tiene comentario: no soportado')

    out, central, p, usados = bytearray(), bytearray(), cd_off, set()
    for _ in range(n_total):
        if d[p:p + 4] != CDH:
            sys.exit('Directorio central inesperado')
        (ver_m, ver_n, flags, metodo, t, fch, crc, csz, usz, ln, lx, lc, disk, iattr, eattr,
         loff) = struct.unpack_from('<HHHHHHIIIHHHHHII', d, p + 4)
        nombre = d[p + 46:p + 46 + ln].decode()
        extra_c = d[p + 46 + ln:p + 46 + ln + lx]
        coment = d[p + 46 + ln + lx:p + 46 + ln + lx + lc]
        if flags & 0x8:
            sys.exit(f'{nombre}: usa data descriptor, no soportado')
        if 0xFFFFFFFF in (csz, usz, loff):
            sys.exit(f'{nombre}: zip en formato ZIP64, no soportado')
        # cabecera local original
        if d[loff:loff + 4] != LFH:
            sys.exit('Cabecera local inesperada')
        l_ln, l_lx = struct.unpack_from('<HH', d, loff + 26)
        l_extra = d[loff + 30 + l_ln:loff + 30 + l_ln + l_lx]
        ini_datos = loff + 30 + l_ln + l_lx
        datos = d[ini_datos:ini_datos + csz]

        if nombre in reemplazos:
            plano = reemplazos[nombre]
            usados.add(nombre)
            crc = zlib.crc32(plano) & 0xFFFFFFFF
            datos = deflate(plano) if metodo == 8 else plano
            csz, usz = len(datos), len(plano)
            print(f'reemplazado: {nombre} ({usz} B, crc32 0x{crc:08x})')

        nuevo_off = len(out)
        out += LFH + struct.pack('<HHHHHIIIHH', ver_n, flags, metodo, t, fch, crc, csz, usz, l_ln, l_lx)
        out += d[loff + 30:loff + 30 + l_ln] + l_extra + datos
        central += CDH + struct.pack('<HHHHHHIIIHHHHHII', ver_m, ver_n, flags, metodo, t, fch, crc, csz,
                                     usz, ln, lx, lc, disk, iattr, eattr, nuevo_off)
        central += nombre.encode() + extra_c + coment
        p += 46 + ln + lx + lc

    nombres = set()
    q = cd_off
    for _ in range(n_total):
        ln_, lx_, lc_ = struct.unpack_from('<HHH', d, q + 28)
        nombres.add(d[q + 46:q + 46 + ln_].decode())
        q += 46 + ln_ + lx_ + lc_
    for nombre, plano in nuevas:
        if nombre in nombres or nombre.startswith('/') or '..' in nombre.split('/'):
            sys.exit(f'Entrada nueva no válida o repetida: {nombre}')
        nombres.add(nombre)
        crc = zlib.crc32(plano) & 0xFFFFFFFF
        datos = deflate(plano)
        bn = nombre.encode()
        nuevo_off = len(out)
        out += LFH + struct.pack('<HHHHHIIIHH', ver_n, flags & ~0x8, 8, t, fch, crc, len(datos), len(plano), len(bn), 0)
        out += bn + datos
        central += CDH + struct.pack('<HHHHHHIIIHHHHHII', ver_m, ver_n, flags & ~0x8, 8, t, fch, crc, len(datos),
                                     len(plano), len(bn), 0, 0, 0, 0, 0x20, nuevo_off)
        central += bn
        print(f'añadido: {nombre} ({len(plano)} B -> {len(datos)} B, crc32 0x{crc:08x})')
        if len(out) >= 0xFFFFFFFF:
            sys.exit('Demasiado grande para zip sin ZIP64')
    n_total += len(nuevas)
    faltan = set(reemplazos) - usados
    if faltan:
        sys.exit(f'No están en el zip: {sorted(faltan)}')
    cd_nuevo = len(out)
    out += central
    out += EOCD + struct.pack('<HHHHIIH', 0, 0, n_total, n_total, len(central), cd_nuevo, 0)
    open(dst, 'wb').write(out)
    print(f'{dst}: {len(out)} B')


if __name__ == '__main__':
    main()
