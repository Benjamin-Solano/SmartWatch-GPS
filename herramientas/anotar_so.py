#!/usr/bin/env python3
"""Desensambla funciones de un .so de esfera resolviendo las llamadas vía GOT y las cadenas.

Las esferas (GCC 8, -fPIC) llaman así:  ldr r4,=GOT-pc; add r4,pc; ldr r3,=off; ldr r3,[r4,r3]; blx r3
Este script sigue r4/r5 como base de GOT y anota cada carga con el símbolo de la relocación
GLOB_DAT correspondiente; también resuelve las cadenas cargadas con "ldr rX,=off; add rX,pc".

Uso:  python3 herramientas/anotar_so.py esfera.so [funcion|0xDIRECCION ...]   (sin argumentos: todas las exportadas;
      con una dirección se desensamblan 0x400 B a partir de ella)
Si el .so lleva el CRC Mibro al final no importa: se ignoran los bytes fuera de las secciones.
"""
import re, struct, subprocess, sys


def run(*a):
    return subprocess.run(a, capture_output=True, text=True).stdout


def main():
    so = sys.argv[1]
    d = open(so, 'rb').read()
    secs = []
    for l in run('arm-none-eabi-readelf', '-S', '-W', so).splitlines():
        m = re.match(r'\s*\[\s*\d+\]\s+(\S+)\s+\S+\s+([0-9a-f]+)\s+([0-9a-f]+)\s+([0-9a-f]+)', l)
        if m and int(m.group(2), 16):
            secs.append((m.group(1), int(m.group(2), 16), int(m.group(3), 16), int(m.group(4), 16)))

    def v2o(a):
        for _, va, off, sz in secs:
            if va <= a < va + sz:
                return a - va + off
        return None

    def w(a):
        o = v2o(a)
        return struct.unpack_from('<I', d, o)[0] if o is not None else None

    def cstr(a):
        o = v2o(a)
        if o is None:
            return None
        e = d.find(b'\0', o)
        s = d[o:e]
        return s.decode('latin1') if 0 < len(s) < 80 and all(32 <= c < 127 for c in s) else None

    rel = {}
    for l in run('arm-none-eabi-readelf', '-r', '-W', so).splitlines():
        p = l.split()
        if len(p) >= 5 and p[2].startswith('R_ARM'):
            rel[int(p[0], 16)] = p[4]
        elif len(p) >= 3 and p[2] == 'R_ARM_RELATIVE':
            rel[int(p[0], 16)] = 'RELATIVE->0x%x' % (w(int(p[0], 16)) or 0)
    syms = {}
    for l in run('arm-none-eabi-readelf', '--dyn-syms', '-W', so).splitlines():
        p = l.split()
        if len(p) >= 8 and p[6] != 'UND' and p[3] in ('FUNC', 'OBJECT'):
            syms[p[7]] = (int(p[1], 16), int(p[2]))
    objetivos = sys.argv[2:] or [n for n, (a, _) in syms.items() if a & 1]
    dis = run('arm-none-eabi-objdump', '-d', '-Mforce-thumb', so).splitlines()
    ins = {}
    for l in dis:
        m = re.match(r'\s+([0-9a-f]+):\s+[0-9a-f ]+?\t(\S+)\s*(.*)', l)
        if m:
            ins[int(m.group(1), 16)] = (m.group(2), m.group(3))
    for f in objetivos:
        a0, sz = (int(f, 16), 0x400) if f.startswith('0x') else syms[f]
        a0 &= ~1
        print(f'===== {f} @0x{a0:x} ({sz} B)')
        regs = {}  # registro -> valor conocido (base GOT o dirección)
        for a in sorted(x for x in ins if a0 <= x < a0 + sz):
            op, arg = ins[a]
            nota = ''
            m = re.match(r'(r\d+|ip|lr), \[pc, #(\d+)\]', arg)
            if op.startswith('ldr') and m:
                lit = w(((a + 4) & ~3) + int(m.group(2)))
                regs[m.group(1)] = ('lit', lit)
                nota = f'=0x{lit:x}' if lit is not None else ''
            m = re.match(r'(r\d+), pc$', arg)
            if op == 'add' and m and regs.get(m.group(1), ('',))[0] == 'lit':
                v = (regs[m.group(1)][1] + a + 4) & 0xFFFFFFFF
                regs[m.group(1)] = ('addr', v)
                s = cstr(v)
                nota = f'-> 0x{v:x}' + (f' "{s}"' if s else '')
            m = re.match(r'(r\d+), \[(r\d+), (r\d+)\]', arg)
            if op.startswith('ldr') and m:
                b, o = regs.get(m.group(2)), regs.get(m.group(3))
                if b and o and b[0] == 'addr' and o[0] == 'lit':
                    slot = (b[1] + o[1]) & 0xFFFFFFFF
                    nota = f'GOT[{rel.get(slot, hex(slot))}]'
                    regs[m.group(1)] = ('got', rel.get(slot))
            if op.startswith('blx') or op.startswith('bx') and arg in ('r3', 'ip'):
                r = regs.get(arg)
                if r and r[0] == 'got':
                    nota = f'CALL {r[1]}'
            print(f'  {a:5x}: {op:8} {arg:32} {nota}')
    return rel, syms, w, cstr


if __name__ == '__main__':
    main()
