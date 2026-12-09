#!/usr/bin/env python3
"""Extrae la tabla de símbolos que el firmware exporta a los dlmodule (RTM_EXPORT).

RT-Thread guarda cada símbolo exportado como {void *addr; const char *name;} en la
sección RTMSymTab. Un dlmodule (esfera .so) solo puede llamar a esos símbolos.

Uso:
    python3 firmware/extraer_exports.py firmware/datos/ota_v1102/*_hcpu.bin -o firmware/datos/v1102/exports_hcpu.tsv

Acepta el .bin del OTA (lo desempaqueta, ver desempaquetar_ota.py) o una imagen lineal.
"""
import argparse, collections, os, re, struct, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import desempaquetar_ota  # noqa: E402

CATEGORIAS = [
    ('GPS', re.compile(r'gps|gnss|nmea|latitud|longitud|location|locate|position|ephem|track|sport', re.I)),
    ('SENSOR', re.compile(r'sensor|accel|gyro|baro|compass|magnet|_hr_|heart|step_target|imu|altitude', re.I)),
    ('FS', re.compile(r'^(open|close|read|write|lseek|stat|statfs|mkdir|unlink|rename|opendir|readdir|'
                      r'telldir|seekdir|rewinddir|closedir|dfs_\w+|fopen|fread|fwrite|fclose|fseek|ftell)$')),
    ('DEVICE', re.compile(r'^rt_device_')),
    ('IPC', re.compile(r'^(rt_(mq|mb|sem|event|mutex)_|datac_|ui_datac|service_|lv_obj_data_)')),
    ('BLE', re.compile(r'(^|_)ble_|^bt_|gatt|bluetooth|notif', re.I)),
    ('APP', re.compile(r'^(gui_app|app_|dlmodule)')),
]
NAME_RE = re.compile(rb'[A-Za-z_][A-Za-z0-9_]{0,100}\x00')


def cargar(path):
    d = open(path, 'rb').read()
    if len(d) > 36 + 0x800 + 36 and struct.unpack_from('<I', d, 32)[0] == 0 and \
            struct.unpack_from('<I', d, 36 + 0x800 + 32)[0] == 0x800:
        d, _, _ = desempaquetar_ota.unpack(d)
    return d


def en_flash(x):
    return 0x10000000 <= x < 0x10800000


def es_addr(x):
    return en_flash(x) or 0x20000000 <= x < 0x20200000


def buscar_tabla(W):
    """La serie más larga de pares (addr, ptr_nombre) con nombres crecientes."""
    mejor, i = (0, 0), 0
    while i < len(W) - 3:
        j = i
        while j < len(W) - 3 and es_addr(W[j]) and en_flash(W[j + 1]) and 0 < W[j + 3] - W[j + 1] < 256:
            j += 2
        if (j - i) // 2 + 1 > mejor[1]:
            mejor = (i, (j - i) // 2 + 1)
        i = max(j, i + 1)
    return mejor


def calcular_base(d, ptrs):
    starts = [m.start() for m in re.finditer(rb'(?<=\x00)[A-Za-z_][A-Za-z0-9_]{2,100}\x00', d)]
    c = collections.Counter(p - o for p in ptrs[::10] for o in starts)
    return c.most_common(1)[0][0]


def categoria(n):
    for tag, rx in CATEGORIAS:
        if rx.search(n):
            return tag
    return ''


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('firmware')
    ap.add_argument('-o', '--out')
    a = ap.parse_args()
    d = cargar(a.firmware)
    W = struct.unpack_from('<%dI' % (len(d) // 4), d, 0)
    i0, n = buscar_tabla(W)
    ptrs = [W[i0 + 2 * k + 1] for k in range(n)]
    base = calcular_base(d, ptrs)
    rows = []
    for k in range(n):
        addr, o = W[i0 + 2 * k], ptrs[k] - base
        m = NAME_RE.match(d, o) if 0 <= o < len(d) else None
        nombre = m.group()[:-1].decode() if m else '?'
        rows.append((f'0x{addr:08x}', nombre, categoria(nombre)))
    out = open(a.out, 'w') if a.out else sys.stdout
    out.write('direccion\tnombre\tcategoria\n')
    for r in rows:
        out.write('\t'.join(r) + '\n')
    malos = sum(r[1] == '?' for r in rows)
    print(f'tabla en 0x{i0*4:x} (base 0x{base:08x}): {n} símbolos, {malos} sin resolver', file=sys.stderr)


if __name__ == '__main__':
    main()
