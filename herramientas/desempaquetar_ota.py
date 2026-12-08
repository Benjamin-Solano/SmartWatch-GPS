#!/usr/bin/env python3
"""Convierte un .bin de OTA de Mibro (hcpu/lcpu) en una imagen lineal de flash.

Formato observado en el OTA del Mibro Watch GS (Mibro Fit, carpeta Download/ota):
    repetido:  [32 bytes hash/firma][uint32 LE offset destino][hasta 0x800 bytes de datos]
El primer paquete tiene offset 0 y empieza con la tabla de vectores Cortex-M.

Uso:  python3 herramientas/desempaquetar_ota.py entrada_hcpu.bin salida_lineal.bin
"""
import hashlib, struct, sys

HDR, PAYLOAD = 36, 0x800


def unpack(d):
    out = bytearray()
    pos, k, hashes_ok = 0, 0, 0
    while pos + HDR <= len(d):
        h = d[pos:pos + 32]
        off = struct.unpack_from('<I', d, pos + 32)[0]
        data = d[pos + HDR:pos + HDR + PAYLOAD]
        if off != k * PAYLOAD:
            raise SystemExit(f'paquete {k} en 0x{pos:x}: offset 0x{off:x} inesperado')
        if hashlib.sha256(data).digest() == h:
            hashes_ok += 1
        out += data
        pos += HDR + PAYLOAD
        k += 1
    return bytes(out), k, hashes_ok


if __name__ == '__main__':
    src, dst = sys.argv[1], sys.argv[2]
    img, n, ok = unpack(open(src, 'rb').read())
    open(dst, 'wb').write(img)
    sp, reset = struct.unpack_from('<II', img, 0)
    print(f'{n} paquetes -> {len(img)} bytes; SP=0x{sp:08x} reset=0x{reset:08x}; '
          f'hash SHA-256 de los datos coincide en {ok}/{n} paquetes')
