#!/usr/bin/env python3
"""Genera un mapa VECTORIAL compacto para la esfera (formato VMAP v1) desde un extracto .osm.pbf.

Coordenadas: píxeles de mundo Web Mercator en zoom 20 (enteros sin signo, 2^28 por vuelta;
1 unidad ≈ 0,147 m en Costa Rica). Así el reloj pasa a pantalla con un desplazamiento de bits:
    px = (X - centro) >> (20 - z)          (z = 15..18)

Dos rejillas ("capas de detalle"):
    rejilla 0 "detalle":  celdas de 2^11 u (≈300 m), simplificación 1 m, todo     -> z17, z18
    rejilla 1 "general":  celdas de 2^13 u (≈1,2 km), simplificación 4 m, sin edificios,
                          sendas ni servicio, áreas verdes > 5000 m²            -> z15, z16

Archivos (todos little-endian):
  v_idx.bin   cabecera (64 B) + tabla de celdas de cada rejilla (8 B por celda:
              u32 = archivo<<24 | desplazamiento, u32 = largo en bytes; largo 0 = celda vacía)
  v_NNN.bin   bloques de celdas concatenados (cada archivo <= --max-archivo bytes)

Cabecera v_idx.bin:
  0  'VMAP'  u16 versión=1  u16 n_archivos
  8  int32 lat0_e7, int32 lon0_e7          punto de referencia de la proyección
  16 uint32 X0c, Y0c                       X,Y (z20) de ese punto
  24 float kx                              unidades por 1e-7° de longitud
  28 float ky1, ky2                        Y - Y0c = ky1*d + ky2*d²   (d = lat_e7 - lat0_e7)
  36 2 × rejilla (12 B): u32 X0, u32 Y0 (esquina sup. izq.), u16 cols, u16 filas   -> 36..59
  60 u8 shift0, u8 shift1, u16 reservado
  64 tabla rejilla 0 (filas×cols×8), luego tabla rejilla 1

Puntos de interés (VMAP v4): clase 32 + tipo (ver TIPOS_POI: 0 hospital, 1 clínica, 2 centro comercial,
  3 museo, 4 escuela, 5 universidad, 6 parada, 7 supermercado, 8 pulpería, 9 panadería, 10 ferretería,
  11 restaurante, 12 comida rápida, 13 café), bit 0x80 = con nombre (varint id), y un solo punto:
  zigzag-varint (x, y) relativo a la esquina de la celda. Con --sin-general la rejilla 1 queda vacía.

Bloque de una celda: secuencia de elementos ordenados por clase (VMAP v2: bit 0x80 de la clase de una
  LÍNEA = tiene nombre, y tras ese byte va un varint con su índice en v_nom.bin):
  u8 clase; si clase < 16 es ÁREA: varint n_anillos, y por anillo: varint n, puntos
            si clase >= 16 es LÍNEA: varint n, puntos
  puntos: el primero zigzag-varint (x, y) relativo a la esquina de la celda; los siguientes,
          zigzag-varint de la diferencia con el anterior.

Uso: .venv/bin/python mapa/generar_vectorial.py mapa/fuentes/osm_pbf/costa-rica-latest.osm.pbf \
        mapa/salida/gam_vectorial --bbox -84.26 9.83 -83.85 10.10 [--png vista.png --centro LAT LON --z 17]
"""
import argparse, json, math, os, struct, sys
import osmium
from shapely.geometry import LineString, Polygon, MultiPolygon, Point, box
from shapely import clip_by_rect

MUNDO = 1 << 28

# ---- clases (orden = orden de dibujo) ----
A_AGUA, A_VERDE, A_EDIF = 0, 1, 2
L_RIO, L_TREN, L_SENDA, L_SERV, L_CALLE, L_TERC, L_PRIM, L_AUTO = 16, 17, 18, 19, 20, 21, 22, 23
# Puntos de interés (clase = P_BASE + tipo; el tipo también es la prioridad: menor = más importante)
P_BASE = 32
TIPOS_POI = ['hospital', 'clinica', 'centro_comercial', 'museo', 'escuela', 'universidad', 'parada',
             'supermercado', 'pulperia', 'panaderia', 'ferreteria', 'restaurante', 'comida_rapida', 'cafe']
TIPO_GENERAL_MAX = 5          # en la rejilla general (z15/z16) solo hasta universidades
PULPERIA = ('pulper', 'abastecedor', 'minisuper', 'mini super', 'mini-super')


def tipo_poi(t):
    a, s = t.get('amenity'), t.get('shop')
    nombre = (t.get('name') or '').lower()
    if a == 'hospital':
        return 0
    if a in ('clinic', 'doctors'):
        return 1
    if s == 'mall':
        return 2
    if t.get('tourism') == 'museum':
        return 3
    if a in ('school', 'kindergarten'):
        return 4
    if a in ('college', 'university'):
        return 5
    if t.get('highway') == 'bus_stop' or (t.get('public_transport') == 'platform' and t.get('bus') == 'yes'):
        return 6
    if s == 'supermarket' and not any(k in nombre for k in PULPERIA):
        return 7
    if s in ('convenience', 'general', 'supermarket') or (s == 'grocery'):
        return 8                                   # pulperías, minisúper, abastecedores
    if s in ('bakery', 'pastry'):
        return 9
    if s in ('hardware', 'doityourself'):
        return 10
    if a in ('restaurant', 'food_court'):
        return 11
    if a == 'fast_food':
        return 12
    if a == 'cafe':
        return 13
    return None


def corto(n):
    if not n:
        return None
    n = ' '.join(n.split())
    return recortar(n)


NOMBRES = {A_AGUA: 'agua', A_VERDE: 'verde', A_EDIF: 'edificio', L_RIO: 'rio', L_TREN: 'tren',
           L_SENDA: 'senda', L_SERV: 'servicio', L_CALLE: 'calle', L_TERC: 'terciaria',
           L_PRIM: 'primaria', L_AUTO: 'autopista'}
HW = {
    'motorway': L_AUTO, 'trunk': L_AUTO, 'motorway_link': L_AUTO, 'trunk_link': L_AUTO,
    'primary': L_PRIM, 'secondary': L_PRIM, 'primary_link': L_PRIM, 'secondary_link': L_PRIM,
    'tertiary': L_TERC, 'tertiary_link': L_TERC,
    'residential': L_CALLE, 'unclassified': L_CALLE, 'living_street': L_CALLE, 'road': L_CALLE,
    'service': L_SERV,
    'pedestrian': L_SENDA, 'footway': L_SENDA, 'path': L_SENDA, 'steps': L_SENDA, 'cycleway': L_SENDA,
    'track': L_SENDA, 'bridleway': L_SENDA,
}
VERDE_LEISURE = {'park', 'garden', 'pitch', 'playground', 'golf_course', 'nature_reserve', 'recreation_ground'}
VERDE_LANDUSE = {'grass', 'recreation_ground', 'forest', 'meadow', 'cemetery', 'village_green', 'orchard'}
VERDE_NATURAL = {'wood', 'scrub', 'grassland'}

REJILLAS = [
    dict(nombre='detalle', shift=11, tol_m=1.0, clases=None, verde_min_m2=0),
    dict(nombre='general', shift=13, tol_m=4.0,
         clases={A_AGUA, A_VERDE, L_RIO, L_TREN, L_CALLE, L_TERC, L_PRIM, L_AUTO} | {32 + t for t in range(TIPO_GENERAL_MAX + 1)},
         verde_min_m2=5000),
]


def X(lon):
    return (lon + 180.0) / 360.0 * MUNDO


def Y(lat):
    r = math.radians(lat)
    return (1 - math.log(math.tan(r) + 1 / math.cos(r)) / math.pi) / 2 * MUNDO


ABREV = [('Avenida ', 'Av. '), ('Boulevard ', 'Blvd. '), ('Bulevar ', 'Blvd. '), ('Carretera ', 'Ctra. '),
         ('Autopista ', 'Autop. '), ('Calle ', 'C. '), ('Paseo ', 'P. '), ('Diagonal ', 'Diag. ')]


def recortar(n, maximo=28):
    """Corta a 'maximo' bytes UTF-8, en el último espacio si lo hay (sin dejar palabras partidas)."""
    if len(n.encode()) > maximo:
        while len(n.encode()) > maximo:
            n = n[:-1]
        if ' ' in n[6:]:
            n = n[:n.rindex(' ')]
    return n.rstrip(' .,-') or None


def abreviar(n):
    """Nombre de calle corto para la pantalla del reloj (máx. 28 bytes UTF-8)."""
    if not n:
        return None
    n = ' '.join(n.split())
    for a, b in ABREV:
        if n.startswith(a):
            n = b + n[len(a):]
            break
    return recortar(n)


def clase_area(t):
    if t.get('natural') == 'water' or t.get('waterway') == 'riverbank' or t.get('landuse') in ('reservoir', 'basin'):
        return A_AGUA
    if t.get('leisure') in VERDE_LEISURE or t.get('landuse') in VERDE_LANDUSE or t.get('natural') in VERDE_NATURAL:
        return A_VERDE
    if t.get('building') and t.get('building') != 'no':
        return A_EDIF
    return None


def clase_linea(t):
    hw = t.get('highway')
    if hw:
        if t.get('area') == 'yes':
            return None
        return HW.get(hw)
    if t.get('railway') in ('rail', 'light_rail', 'tram', 'narrow_gauge'):
        return L_TREN
    if t.get('waterway') in ('river', 'stream', 'canal'):
        return L_RIO
    return None


class Lector(osmium.SimpleHandler):
    def __init__(self, bbox):
        super().__init__()
        self.o, self.s, self.e, self.n = bbox
        self.elems = []          # (clase, geometría shapely en unidades z20, m2 aprox)
        self.nombres = 0
        self.vistos_poi = set()

    def poi(self, tipo, lon, lat, nombre):
        if not (self.o <= lon <= self.e and self.s <= lat <= self.n):
            return
        clave = (tipo, round(lon, 5), round(lat, 5))      # parada en nodo y plataforma iguales: una vez
        if clave in self.vistos_poi:
            return
        self.vistos_poi.add(clave)
        self.elems.append((P_BASE + tipo, Point(X(lon), Y(lat)), 0, corto(nombre)))

    def node(self, n):
        if not n.tags:
            return
        t = tipo_poi(n.tags)
        if t is not None:
            self.poi(t, n.location.lon, n.location.lat, n.tags.get('name'))

    def dentro(self, lons, lats):
        return not (max(lons) < self.o or min(lons) > self.e or max(lats) < self.s or min(lats) > self.n)

    def way(self, w):
        c = clase_linea(w.tags)
        if c is None:
            return
        try:
            ll = [(n.location.lon, n.location.lat) for n in w.nodes]
        except osmium.InvalidLocationError:
            return
        if len(ll) < 2 or not self.dentro([p[0] for p in ll], [p[1] for p in ll]):
            return
        nombre = abreviar(w.tags.get('name')) if w.tags.get('highway') else None
        self.elems.append((c, LineString([(X(a), Y(b)) for a, b in ll]), 0, nombre))

    def area(self, a):
        tp = tipo_poi(a.tags)
        if tp is not None:                          # POI dibujado como área: su centro
            try:
                for ext in a.outer_rings():
                    anillo = [(n.lon, n.lat) for n in ext]
                    if len(anillo) >= 4:
                        c_ = Polygon(anillo).representative_point()
                        self.poi(tp, c_.x, c_.y, a.tags.get('name'))
                    break
            except (osmium.InvalidLocationError, ValueError):
                pass
        c = clase_area(a.tags)
        if c is None:
            return
        polis = []
        try:
            for ext in a.outer_rings():
                anillo = [(n.lon, n.lat) for n in ext]
                if len(anillo) < 4 or not self.dentro([p[0] for p in anillo], [p[1] for p in anillo]):
                    continue
                huecos = [[(X(n.lon), Y(n.lat)) for n in inn] for inn in a.inner_rings(ext)]
                p = Polygon([(X(x), Y(y)) for x, y in anillo], [h for h in huecos if len(h) >= 4])
                if not p.is_valid:
                    p = p.buffer(0)
                if not p.is_empty:
                    polis.append(p)
        except osmium.InvalidLocationError:
            return
        for p in polis:
            lat = (self.s + self.n) / 2
            m_por_u = 2 * math.pi * 6378137 * math.cos(math.radians(lat)) / MUNDO
            self.elems.append((c, p, p.area * m_por_u * m_por_u, None))


def zz(v):
    return (v << 1) ^ (v >> 63)


def varint(v, out):
    while v >= 0x80:
        out.append((v & 0x7F) | 0x80)
        v >>= 7
    out.append(v)


def puntos(coords, ox, oy, out):
    pts = [(int(round(x)) - ox, int(round(y)) - oy) for x, y in coords]
    # quitar repetidos consecutivos que dejó el redondeo
    lim = [pts[0]]
    for p in pts[1:]:
        if p != lim[-1]:
            lim.append(p)
    varint(len(lim), out)
    px = py = 0
    for x, y in lim:
        varint(zz(x - px), out)
        varint(zz(y - py), out)
        px, py = x, y
    return len(lim)


def partes(g):
    if g.is_empty:
        return []
    if g.geom_type in ('LineString', 'Polygon'):
        return [g]
    if hasattr(g, 'geoms'):
        r = []
        for h in g.geoms:
            r += partes(h)
        return r
    return []


def construir_rejilla(elems, rj, bbox_u, m_por_u, ids):
    sh = rj['shift']
    t = 1 << sh
    x0 = (int(bbox_u[0]) >> sh) << sh
    y0 = (int(bbox_u[1]) >> sh) << sh
    cols = (int(bbox_u[2]) - x0) // t + 1
    filas = (int(bbox_u[3]) - y0) // t + 1
    tol = rj['tol_m'] / m_por_u
    celdas = {}                                   # (c, f) -> lista de (clase, geom)
    for clase, g, m2, nombre in elems:
        if rj['clases'] is not None and clase not in rj['clases']:
            continue
        if clase == A_VERDE and m2 < rj['verde_min_m2']:
            continue
        if clase >= P_BASE:                        # punto: sin simplificar ni recortar
            c, f = (int(g.x) - x0) >> sh, (int(g.y) - y0) >> sh
            if 0 <= c < cols and 0 <= f < filas:
                celdas.setdefault((c, f), []).append((clase, g, nombre))
            continue
        gs = g.simplify(tol, preserve_topology=(clase < 16))
        if gs.is_empty:
            continue
        a, b, c2, d = gs.bounds
        for f in range(max(0, (int(b) - y0) >> sh), min(filas - 1, (int(d) - y0) >> sh) + 1):
            for c in range(max(0, (int(a) - x0) >> sh), min(cols - 1, (int(c2) - x0) >> sh) + 1):
                cx, cy = x0 + c * t, y0 + f * t
                if a >= cx and c2 <= cx + t and b >= cy and d <= cy + t:
                    rec = gs
                else:
                    rec = clip_by_rect(gs, cx, cy, cx + t, cy + t)
                for p in partes(rec):
                    if clase < 16 and p.geom_type != 'Polygon':
                        continue
                    if clase >= 16 and p.geom_type != 'LineString':
                        continue
                    celdas.setdefault((c, f), []).append((clase, p, nombre))
    bloques = {}
    stats = {}
    for (c, f), lst in celdas.items():
        ox, oy = x0 + c * t, y0 + f * t
        out = bytearray()
        for clase, p, nombre in sorted(lst, key=lambda e: e[0]):
            ini = len(out)
            if clase >= P_BASE:
                if nombre:
                    out.append(clase | 0x80)
                    varint(ids.setdefault(nombre, len(ids)), out)
                else:
                    out.append(clase)
                varint(zz(int(round(p.x)) - ox), out)
                varint(zz(int(round(p.y)) - oy), out)
                s_ = stats.setdefault('poi_' + TIPOS_POI[clase - P_BASE], [0, 0])
                s_[0] += 1
                s_[1] += len(out) - ini
                continue
            if clase >= 16 and nombre:
                out.append(clase | 0x80)                  # con nombre: sigue varint id en v_nom.bin
                varint(ids.setdefault(nombre, len(ids)), out)
            else:
                out.append(clase)
            if clase < 16:
                anillos = [p.exterior] + list(p.interiors)
                anillos = [r for r in anillos if len(r.coords) >= 4]
                varint(len(anillos), out)
                for r in anillos:
                    puntos(list(r.coords)[:-1], ox, oy, out)
            else:
                puntos(list(p.coords), ox, oy, out)
            s = stats.setdefault(NOMBRES[clase], [0, 0])
            s[0] += 1
            s[1] += len(out) - ini
        bloques[(c, f)] = bytes(out)
    return dict(x0=x0, y0=y0, cols=cols, filas=filas, shift=sh, bloques=bloques, stats=stats)


def escribir(elems, bbox, salida, max_archivo=200 * 1024, max_celda=48 * 1024, sin_general=False, imprimir=True):
    """Escribe v_idx.bin, v_NNN.bin, v_nom.bin y manifest.json en SALIDA con los elementos de Lector."""
    o, s, e, n = bbox
    lat_c, lon_c = (s + n) / 2, (o + e) / 2
    m_por_u = 2 * math.pi * 6378137 * math.cos(math.radians(lat_c)) / MUNDO
    bbox_u = (X(o), Y(n), X(e), Y(s))
    ids = {}
    cfg = [REJILLAS[0], dict(REJILLAS[1], clases=set()) if sin_general else REJILLAS[1]]
    rejillas = [construir_rejilla(elems, rj, bbox_u, m_por_u, ids) for rj in cfg]

    # proyección para el reloj: X exacta (lineal); Y cuadrática ajustada en el rango de latitudes
    lat0_e7, lon0_e7 = round(lat_c * 1e7), round(lon_c * 1e7)
    X0c, Y0c = round(X(lon0_e7 / 1e7)), round(Y(lat0_e7 / 1e7))
    kx = MUNDO / 360.0 / 1e7
    ds = [(k / 200.0) * (n - s) * 1e7 * 0.6 for k in range(-200, 201)]   # ±60 % más allá del borde
    import itertools
    sxx = sum(d * d for d in ds); sx3 = sum(d ** 3 for d in ds); sx4 = sum(d ** 4 for d in ds)
    ys = [Y(lat0_e7 / 1e7 + d / 1e7) - Y0c for d in ds]
    sxy = sum(d * y for d, y in zip(ds, ys)); sx2y = sum(d * d * y for d, y in zip(ds, ys))
    det = sxx * sx4 - sx3 * sx3
    ky1 = (sxy * sx4 - sx3 * sx2y) / det
    ky2 = (sxx * sx2y - sx3 * sxy) / det
    err_y = max(abs(Y0c + ky1 * d + ky2 * d * d - Y(lat0_e7 / 1e7 + d / 1e7)) for d in ds)
    print('error de proyección Y: %.3f u (%.3f m)' % (err_y, err_y * m_por_u), file=sys.stderr)
    assert err_y < 2

    # repartir bloques en archivos
    os.makedirs(salida, exist_ok=True)
    archivos = [bytearray()]
    tablas = []
    grandes = []
    for r in rejillas:
        tab = bytearray()
        for f in range(r['filas']):
            for c in range(r['cols']):
                b = r['bloques'].get((c, f), b'')
                if len(b) > max_celda:
                    grandes.append((r['shift'], c, f, len(b)))
                if not b:
                    tab += struct.pack('<II', 0, 0)
                    continue
                if len(archivos[-1]) + len(b) > max_archivo:
                    archivos.append(bytearray())
                tab += struct.pack('<II', (len(archivos) - 1) << 24 | len(archivos[-1]), len(b))
                archivos[-1] += b
        tablas.append(tab)
    assert len(archivos) < 256
    # tamaños múltiplos de 4: el reloj rechaza los demás (error 21). Con el CRC (4 B) siguen alineados.
    for b in archivos:
        b += bytes(-len(b) % 4)
    cab =b'VMAP' + struct.pack('<HHiiIIfff', 4, len(archivos), lat0_e7, lon0_e7, X0c, Y0c, kx, ky1, ky2)
    for r in rejillas:
        cab += struct.pack('<IIHH', r['x0'], r['y0'], r['cols'], r['filas'])
    cab += struct.pack('<BBH', rejillas[0]['shift'], rejillas[1]['shift'], 0)
    assert len(cab) == 64, len(cab)
    with open(os.path.join(salida, 'v_idx.bin'), 'wb') as fh:
        fh.write(cab + b''.join(tablas))          # 64 + 8·n: ya es múltiplo de 4
    for i, b in enumerate(archivos):
        with open(os.path.join(salida, 'v_%03d.bin' % i), 'wb') as fh:
            fh.write(b)
    i = len(archivos)                             # quitar archivos de datos sobrantes de una generación anterior
    while os.path.exists(os.path.join(salida, 'v_%03d.bin' % i)):
        os.remove(os.path.join(salida, 'v_%03d.bin' % i))
        i += 1

    # nombres: u32 n, u32 desp[n+1] (desde el inicio del archivo), textos UTF-8 sin terminador
    nombres = sorted(ids, key=ids.get)
    textos = [n.encode() for n in nombres]
    base = 4 + 4 * (len(textos) + 1)
    desp, d = [], base
    for t_ in textos:
        desp.append(d)
        d += len(t_)
    desp.append(d)
    nom = struct.pack('<I', len(textos)) + struct.pack('<%dI' % len(desp), *desp) + b''.join(textos)
    nom += bytes(-len(nom) % 4)
    with open(os.path.join(salida, 'v_nom.bin'), 'wb') as fh:
        fh.write(nom)
    man = dict(formato='VMAP4', nombres=len(textos), bytes_nombres=len(nom), bbox=list(bbox), archivos=len(archivos),
               bytes_datos=sum(len(b) for b in archivos), bytes_indice=64 + sum(len(t) for t in tablas),
               rejillas=[])
    for rj, r in zip(cfg, rejillas):
        tam = sorted(len(b) for b in r['bloques'].values())
        man['rejillas'].append(dict(nombre=rj['nombre'], shift=r['shift'], cols=r['cols'], filas=r['filas'],
                                    celdas_con_datos=len(tam), celda_max=tam[-1] if tam else 0,
                                    celda_p95=tam[int(len(tam) * 0.95)] if tam else 0,
                                    por_clase={k: dict(elementos=v[0], bytes=v[1]) for k, v in sorted(r['stats'].items())}))
    man['celdas_grandes'] = grandes[:20]
    with open(os.path.join(salida, 'manifest.json'), 'w') as fh:
        json.dump(man, fh, indent=1, ensure_ascii=False)
    if imprimir:
        print(json.dumps(man, indent=1, ensure_ascii=False))
    return man


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('pbf')
    ap.add_argument('salida')
    ap.add_argument('--bbox', nargs=4, type=float, required=True, metavar=('OESTE', 'SUR', 'ESTE', 'NORTE'))
    ap.add_argument('--max-archivo', type=int, default=200 * 1024)
    ap.add_argument('--max-celda', type=int, default=48 * 1024)
    ap.add_argument('--sin-general', action='store_true', help='no generar la rejilla general (z15/z16)')
    a = ap.parse_args()
    lector = Lector(a.bbox)
    lector.apply_file(a.pbf, locations=True)
    print('elementos leídos:', len(lector.elems), file=sys.stderr)
    escribir(lector.elems, a.bbox, a.salida, a.max_archivo, a.max_celda, a.sin_general)


if __name__ == '__main__':
    main()
