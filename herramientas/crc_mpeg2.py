#!/usr/bin/env python3
"""CRC-32/MPEG-2 de los archivos de esferas Mibro (.so, imágenes ezip, miniatura _tn.bin).

Formato (verificado con la esfera wf_50231 del repo de m0tral, todos sus archivos):
    archivo = [contenido][CRC de 4 bytes, little-endian]
    CRC     = CRC-32/MPEG-2(contenido)  poly 0x04C11DB7, init 0xFFFFFFFF, sin reflejar, sin xorout

Uso:
    python3 herramientas/crc_mpeg2.py verificar  archivo...
    python3 herramientas/crc_mpeg2.py corregir   archivo...   # reescribe los 4 últimos bytes
    python3 herramientas/crc_mpeg2.py anadir     archivo...   # añade el CRC a un archivo nuevo (p. ej. un .so recién compilado)
"""
import sys

_T = []
for i in range(256):
    c = i << 24
    for _ in range(8):
        c = ((c << 1) ^ 0x04C11DB7) if c & 0x80000000 else (c << 1)
    _T.append(c & 0xFFFFFFFF)


def crc32_mpeg2(data, crc=0xFFFFFFFF):
    t = _T
    for b in data:
        crc = ((crc << 8) & 0xFFFFFFFF) ^ t[(crc >> 24) ^ b]
    return crc


assert crc32_mpeg2(b'123456789') == 0x0376E6E7


def main():
    if len(sys.argv) < 3 or sys.argv[1] not in ('verificar', 'corregir', 'anadir'):
        sys.exit(__doc__)
    accion, malos = sys.argv[1], 0
    for f in sys.argv[2:]:
        d = open(f, 'rb').read()
        if accion == 'anadir':
            open(f, 'wb').write(d + crc32_mpeg2(d).to_bytes(4, 'little'))
            print(f'{f}: CRC añadido')
            continue
        guardado, calc = int.from_bytes(d[-4:], 'little'), crc32_mpeg2(d[:-4])
        if accion == 'verificar':
            ok = guardado == calc
            malos += not ok
            print(f'{f}: {"OK" if ok else "MAL"} (guardado 0x{guardado:08X}, calculado 0x{calc:08X})')
        elif guardado != calc:
            open(f, 'wb').write(d[:-4] + calc.to_bytes(4, 'little'))
            print(f'{f}: corregido 0x{guardado:08X} -> 0x{calc:08X}')
        else:
            print(f'{f}: ya estaba bien')
    sys.exit(1 if malos else 0)


if __name__ == '__main__':
    main()
