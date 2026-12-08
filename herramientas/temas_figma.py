#!/usr/bin/env python3
"""Convierte un tema de diseno/temas.json (variables de Figma, colección "Mapa") en un encabezado C para vmapa.h.

El encabezado define la paleta del búfer del mapa (VM_COLORES, 16 colores, mismos índices que la
versión por defecto de vmapa.h), las etapas de dibujo (VM_ETAPAS) con los anchos de línea por zoom y
los colores de las capas LVGL (rótulos, flecha, punto) en RGB565.

Figma solo tiene anchos a z17; los demás zooms se escalan: z15 ×0,4, z16 ×0,65, z18 ×1,5
(servicio y sendas no se dibujan en z15/z16, edificios solo en z17/z18 como antes).
Si el borde de una vía tiene el mismo color que su relleno y no es más ancho, la etapa del borde se
omite (ahorra tiempo) y la búsqueda de rótulos pasa a la etapa del relleno.
Si mapa/textura difiere de mapa/fondo, se añade la etapa de rayado diagonal de las cuadras
(color 13, un píxel cada VM_RAYADO_PASO en diagonal) entre los edificios y las áreas, igual que en Figma.

Uso:
  temas_figma.py --tema poster_turquesa > visor/tema_poster_turquesa.h
  temas_figma.py --tema poster_turquesa --valor capa/acento      -> #F1F6D8
  temas_figma.py --lista
"""
import argparse, json, os, sys, unicodedata

JSON = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'diseno', 'temas.json')
PALETA = ['mapa/fondo', 'mapa/agua', 'mapa/verde', 'mapa/edificio', 'mapa/tren', 'mapa/senda', 'mapa/calle',
          'mapa/calle borde', 'mapa/primaria', 'mapa/primaria borde', 'mapa/autopista', 'mapa/autopista borde',
          'mapa/río', 'mapa/textura']
IDX = {n: i for i, n in enumerate(PALETA)}
RAYADO_PASO = 6


def slug(s):
    s = unicodedata.normalize('NFKD', s).encode('ascii', 'ignore').decode().lower()
    return ''.join(c if c.isalnum() else '_' for c in s).strip('_')


def buscar(temas, nombre):
    for k in temas:
        if k == nombre or slug(k) == slug(nombre):
            return k
    sys.exit('tema desconocido: %s (hay: %s)' % (nombre, ', '.join(slug(k) for k in temas)))


def rgb(h):
    return int(h[1:], 16)


def rgb565(h):
    v = rgb(h)
    r, g, b = v >> 16, (v >> 8) & 255, v & 255
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)


def por_zoom(w, sin_lejos=False):
    z15 = 0 if sin_lejos else int(w * 0.4 + 0.5)
    z16 = 0 if sin_lejos else max(1, int(w * 0.65 + 0.5)) if w else 0
    return [z15, z16, w, int(w * 1.5 + 0.5)]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--json', default=JSON)
    ap.add_argument('--tema')
    ap.add_argument('--valor', help='imprime solo este valor (por ejemplo capa/acento)')
    ap.add_argument('--lista', action='store_true')
    a = ap.parse_args()
    temas = json.load(open(a.json, encoding='utf-8'))['temas']
    if a.lista:
        for k in temas:
            print(slug(k), '\t', k)
        return
    if not a.tema:
        ap.error('falta --tema')
    nombre = buscar(temas, a.tema)
    t = temas[nombre]
    if a.valor:
        print(t[a.valor])
        return

    def W(n):
        return t['ancho/' + n]

    etapas = []                                              # (comentario, clase, color, anchos, rango)
    etapas.append(('edificios', 'A_EDIF', IDX['mapa/edificio'], [0, 0, 1, 1], 0))
    rayado = t['mapa/textura'].upper() != t['mapa/fondo'].upper()
    if rayado:
        etapas.append(('rayado de las cuadras', 'VM_RAYADO', IDX['mapa/textura'], [RAYADO_PASO] * 4, 0))
    etapas.append(('agua', 'A_AGUA', IDX['mapa/agua'], [1, 1, 1, 1], 0))
    etapas.append(('verde', 'A_VERDE', IDX['mapa/verde'], [1, 1, 1, 1], 0))
    etapas.append(('río', 'L_RIO', IDX['mapa/río'], por_zoom(W('río')), 0))
    etapas.append(('tren', 'L_TREN', IDX['mapa/tren'], por_zoom(W('tren')), 0))
    etapas.append(('senda', 'L_SENDA', IDX['mapa/senda'], por_zoom(W('senda'), True), 1))
    vias = [('servicio', 'L_SERV', 'calle', 1), ('calle', 'L_CALLE', 'calle', 2), ('terciaria', 'L_TERC', 'calle', 3),
            ('primaria', 'L_PRIM', 'primaria', 4), ('autopista', 'L_AUTO', 'autopista', 5)]
    bordes, rellenos = [], []
    for n, clase, c, rango in vias:
        lejos = n == 'servicio'
        wb, wr = W(n + ' borde'), W(n)
        mismo = t['mapa/%s borde' % c].upper() == t['mapa/' + c].upper() and wb <= wr
        if mismo:
            rellenos.append((n, clase, IDX['mapa/' + c], por_zoom(wr, lejos), rango))
        else:
            bordes.append((n + ' (borde)', clase, IDX['mapa/%s borde' % c], por_zoom(wb, lejos), rango))
            rellenos.append((n, clase, IDX['mapa/' + c], por_zoom(wr, lejos), 0))
    etapas += bordes + rellenos
    etapas.append(('recoge los puntos de interés', 'VM_P_BASE', 0, [1, 1, 1, 1], 0))

    colores = [rgb(t[n]) for n in PALETA] + [0xFFFFFF, 0x000000]
    print('/* Generado por herramientas/temas_figma.py desde diseno/temas.json. No editar. */')
    print('/* Tema "%s" */' % nombre)
    print('#define VM_TEMA_NOMBRE "%s"' % slug(nombre))
    print('static const uint32_t VM_COLORES[16] = {')
    for i, (n, v) in enumerate(zip(PALETA + ['libre', 'libre'], colores)):
        print('    0x%06X, /* %d %s */' % (v, i, n))
    print('};')
    print('#define VM_RAYADO_PASO %d' % (RAYADO_PASO if rayado else 0))
    print('static const vm_etapa_t VM_ETAPAS[] = {')
    for com, clase, col, an, rango in etapas:
        print('    { %-9s %2d, { %s }, %d },   /* %s */' % (clase + ',', col, ', '.join(map(str, an)), rango, com))
    print('};')
    print('/* Capas LVGL, RGB565 */')
    print('#define TEMA_FONDO      0x%04Xu' % rgb565(t['mapa/fondo']))
    print('#define TEMA_TEXTO      0x%04Xu' % rgb565(t['capa/texto']))
    print('#define TEMA_ACENTO     0x%04Xu' % rgb565(t['capa/acento']))
    print('#define TEMA_ROTULO_OPA 217   /* fondo de los rótulos al 85 % */')


if __name__ == '__main__':
    main()
