#!/usr/bin/env python3
"""Mide cuánto ocuparía en el reloj un mapa VECTORIAL hecho desde un extracto de OSM (.osm.pbf).

Para cada zona (bbox) cuenta, por tipo de elemento, vías, nodos y km; simplifica cada línea con
Douglas-Peucker (tolerancia en metros) y estima el tamaño codificado con un formato compacto:
  - por vía: 1 B de clase + varint de n.º de puntos (+ índice de nombre opcional, 2 B);
  - primer punto: 2×int32 (1e-7°) = 8 B; los siguientes: deltas zigzag-varint en unidades de 1e-6°
    (≈ 0,11 m), normalmente 1–2 B por coordenada.
Los nombres de calle se cuentan aparte (texto único, sin repetir).

Uso: .venv/bin/python herramientas/medir_vectorial.py datos/osm_pbf/costa-rica-latest.osm.pbf
"""
import math, sys
import osmium

ZONAS = {
    'Plaza Víquez (mapa actual)': (-84.0806, 9.9193, -84.0726, 9.9273),
    'San José centro (~5×5 km)': (-84.1050, 9.9100, -84.0600, 9.9550),
    'GAM (Gran Área Metropolitana)': (-84.2600, 9.8300, -83.8500, 10.1000),
    'Costa Rica completa': (-87.2, 5.4, -82.5, 11.3),
}
CLASES = {
    'principal': {'motorway', 'trunk', 'primary', 'secondary', 'motorway_link', 'trunk_link',
                  'primary_link', 'secondary_link'},
    'calle': {'tertiary', 'tertiary_link', 'unclassified', 'residential', 'living_street', 'service',
              'road'},
    'peatonal': {'pedestrian', 'footway', 'path', 'steps', 'cycleway', 'track', 'bridleway'},
}
TOL_M = 1.5


def varint_len(v):
    v = (v << 1) ^ (v >> 63)          # zigzag
    n = 1
    while v >= 0x80:
        v >>= 7
        n += 1
    return n


def dp(pts, tol):
    """Douglas-Peucker sobre puntos en metros locales."""
    if len(pts) < 3:
        return pts
    keep = [False] * len(pts)
    keep[0] = keep[-1] = True
    pila = [(0, len(pts) - 1)]
    while pila:
        a, b = pila.pop()
        (x1, y1), (x2, y2) = pts[a], pts[b]
        dx, dy = x2 - x1, y2 - y1
        L = math.hypot(dx, dy) or 1e-9
        mejor, idx = -1.0, -1
        for i in range(a + 1, b):
            x, y = pts[i]
            d = abs(dy * (x - x1) - dx * (y - y1)) / L
            if d > mejor:
                mejor, idx = d, i
        if mejor > tol:
            keep[idx] = True
            pila += [(a, idx), (idx, b)]
    return [p for p, k in zip(pts, keep) if k]


class Medidor(osmium.SimpleHandler):
    def __init__(self):
        super().__init__()
        self.r = {z: {} for z in ZONAS}
        self.nombres = {z: set() for z in ZONAS}

    def way(self, w):
        t = w.tags
        hw = t.get('highway')
        if hw:
            clase = next((c for c, s in CLASES.items() if hw in s), None)
        elif 'building' in t:
            clase = 'edificio'
        elif 'waterway' in t or t.get('natural') == 'water':
            clase = 'agua'
        elif t.get('leisure') in ('park', 'pitch', 'stadium') or t.get('landuse') in ('grass', 'recreation_ground'):
            clase = 'parque'
        elif 'railway' in t:
            clase = 'tren'
        else:
            return
        if clase is None:
            return
        try:
            ll = [(n.location.lon, n.location.lat) for n in w.nodes]
        except osmium.InvalidLocationError:
            return
        if len(ll) < 2:
            return
        lon_c = sum(p[0] for p in ll) / len(ll)
        lat_c = sum(p[1] for p in ll) / len(ll)
        for z, (o, s, e, n) in ZONAS.items():
            if not (o <= lon_c <= e and s <= lat_c <= n):
                continue
            k = math.cos(math.radians(lat_c))
            m = [((lo - ll[0][0]) * 111320 * k, (la - ll[0][1]) * 110574) for lo, la in ll]
            largo = sum(math.hypot(m[i + 1][0] - m[i][0], m[i + 1][1] - m[i][1]) for i in range(len(m) - 1))
            if len(m) > 3 and m[0] == m[-1]:
                # anillo cerrado: partir en el punto más lejano al inicio y simplificar cada mitad
                j = max(range(len(m)), key=lambda i: math.hypot(m[i][0], m[i][1]))
                simp = dp(m[:j + 1], TOL_M)[:-1] + dp(m[j:], TOL_M)
            else:
                simp = dp(m, TOL_M)
            # índices de los puntos conservados -> deltas en 1e-6°
            conservados = [ll[m.index(p)] for p in simp]
            b = 1 + varint_len(len(conservados)) + 8
            for i in range(1, len(conservados)):
                b += varint_len(round((conservados[i][0] - conservados[i - 1][0]) * 1e6))
                b += varint_len(round((conservados[i][1] - conservados[i - 1][1]) * 1e6))
            nombre = t.get('name')
            if hw and nombre:
                b += 2
                self.nombres[z].add(nombre)
            d = self.r[z].setdefault(clase, [0, 0, 0, 0.0, 0])
            d[0] += 1
            d[1] += len(ll)
            d[2] += len(conservados)
            d[3] += largo / 1000
            d[4] += b


def main():
    h = Medidor()
    h.apply_file(sys.argv[1], locations=True)
    for z, (o, s, e, n) in ZONAS.items():
        km2 = (e - o) * 111.32 * math.cos(math.radians((s + n) / 2)) * (n - s) * 110.574
        print(f'\n== {z}  (~{km2:,.0f} km²)')
        print(f'   {"clase":10} {"vías":>8} {"nodos":>10} {"tras DP":>10} {"km":>9} {"bytes":>11}')
        tot = 0
        for c, (nw, nn, ns, km, b) in sorted(h.r[z].items(), key=lambda x: -x[1][4]):
            print(f'   {c:10} {nw:8,} {nn:10,} {ns:10,} {km:9,.0f} {b:11,}')
            tot += b
        nb = sum(len(x.encode()) + 1 for x in h.nombres[z])
        print(f'   nombres de calle únicos: {len(h.nombres[z]):,} ({nb:,} B)')
        sin_ed = tot - h.r[z].get('edificio', [0] * 5)[4]
        print(f'   TOTAL: {tot + nb:,} B ({(tot + nb) / 1e6:.2f} MB);  sin edificios: {(sin_ed + nb) / 1e6:.2f} MB')


if __name__ == '__main__':
    main()
