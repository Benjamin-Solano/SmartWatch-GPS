#!/usr/bin/env python3
"""Busca referencias en el código a una cadena del firmware (imagen lineal, base 0x10000000).

Detecta cargas literales (ldr rX,[pc,#n] -> palabra con la dirección) y adr/add rX,pc,
usando el desensamblado de objdump (firmware/datos/v1102/hcpu.dis). Indica la función que la contiene
(el push más cercano hacia atrás).

Uso:  python3 firmware/xref.py "mbr_gps_open" [--dis firmware/datos/v1102/hcpu.dis] [--img firmware/datos/v1102/hcpu_lineal.bin]
"""
import argparse, bisect, re, struct

B = 0x10000000
PAT = re.compile(r'^\s*([0-9a-f]+):\s+[0-9a-f]{4}(?: [0-9a-f]{4})?\s+\t(\S+)\s*(.*)$')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('cadena')
    ap.add_argument('--dis', default='firmware/datos/v1102/hcpu.dis')
    ap.add_argument('--img', default='firmware/datos/v1102/hcpu_lineal.bin')
    ap.add_argument('--contexto', type=int, default=0)
    a = ap.parse_args()
    d = open(a.img, 'rb').read()
    objetivos = set()
    for m in re.finditer(re.escape(a.cadena.encode()) + b'\x00', d):
        if m.start() == 0 or d[m.start() - 1] in (0, 0x20) or True:
            objetivos.add(B + m.start())
    print('cadena en', [hex(x) for x in sorted(objetivos)])
    lines = open(a.dis).read().splitlines()
    parsed = [PAT.match(l) for l in lines]
    pushes = [i for i, m in enumerate(parsed) if m and m.group(2).startswith(('push', 'stmdb')) and 'lr' in m.group(3)]
    for i, m in enumerate(parsed):
        if not m:
            continue
        addr, op, arg = int(m.group(1), 16), m.group(2), m.group(3)
        val = None
        ld = re.match(r'r\d+, \[pc, #(\d+)\]', arg)
        if op.startswith('ldr') and ld:
            lit = ((addr + 4) & ~3) + int(ld.group(1))
            if 0 <= lit - B < len(d) - 3:
                val = struct.unpack_from('<I', d, lit - B)[0]
        ad = re.search(r'\(adr r\d+, 0x([0-9a-f]+)\)', arg)
        if ad:
            val = int(ad.group(1), 16)
        if val in objetivos:
            j = pushes[bisect.bisect_right(pushes, i) - 1] if pushes and pushes[0] <= i else None
            f = parsed[j].group(1) if j is not None else '?'
            print(f'{addr:08x}  en función ~0x{f}')
            for k in range(max(0, i - a.contexto), min(len(lines), i + a.contexto + 1)) if a.contexto else []:
                print('    ' + lines[k])


if __name__ == '__main__':
    main()
