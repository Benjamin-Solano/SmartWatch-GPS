#!/usr/bin/env python3
"""Mosaico de Costa Rica en hojas del tamaño de la GAM, dibujadas con el código de la esfera (vista para Figma).

Cada hoja mide 0,41° × 0,27° (unos 45 × 30 km) y está alineada con la GAM (oeste -84,26, sur 9,83): la hoja (i, j)
va de -84,26 + 0,41·i a -84,26 + 0,41·(i+1) de longitud y de 9,83 + 0,27·j a 9,83 + 0,27·(j+1) de latitud.
La GAM es la hoja (0, 0); Costa Rica cabe en i = -5…4, j = -7…5 (10 × 13 hojas).

Pasos (cada uno se salta si ya está hecho; --rehacer los repite):
  1. hojas:    datos VMAP de cada hoja (mismo formato que el reloj, sin rejilla general) en SALIDA/hojas/h_<i>_<j>/,
               con una sola lectura del .pbf. Las hojas sin datos (mar, otros países) no se escriben.
  2. líneas:   costa (natural=coastline), frontera terrestre (vías de la relación admin_level=2 de Costa Rica sin
               maritime=yes) y rutas principales (motorway/trunk, primary, secondary) en SALIDA/lineas.json.
  3. imágenes: SALIDA/<tema>/h_<i>_<j>.png. El fondo lo dibuja esfera/host/host_mosaico.c en z17, reducido
               --reduccion veces y con el contraste reforzado --refuerzo veces; encima se trazan con grosor fijo
               (px de la imagen final) la costa, las rutas (colores del tema: calle, primaria, autopista) y la frontera
               discontinua. Además SALIDA/<tema>/vista_general.png con todas las hojas juntas, y hojas.json.
               Todas las hojas tienen el tamaño de la GAM (3821 × 2555 px con la reducción 10).

Uso (desde la raíz del repositorio; mejor con make, que compila el dibujante con el tema):
  cd esfera && make mosaico TEMA=blanco_azul
  .venv/bin/python -I mapa/mosaico.py --host esfera/build/host_mosaico_blanco_azul --tema blanco_azul

Datos: © colaboradores de OpenStreetMap (ODbL).
"""
import argparse, contextlib, io, json, math, os, subprocess, sys, time

AQUI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, AQUI)
sys.path.insert(0, os.path.join(AQUI, 'estilo'))
import generar_vectorial as gv
import temas_figma

O0, S0, DX, DY = -84.26, 9.83, 0.41, 0.27        # hoja (0, 0) = la GAM del reloj
Z = 17
COSTA = (0x6f, 0x87, 0x99)
FRONTERA = (0x3a, 0x3a, 0x3a)
GUION, HUECO = 450.0, 280.0                      # metros de la frontera discontinua
RUTAS_OSM = {'motorway': 'autopista', 'trunk': 'autopista', 'primary': 'primaria', 'secondary': 'secundaria'}


def bbox_hoja(i, j):
    o, s = round(O0 + DX * i, 2), round(S0 + DY * j, 2)
    return [o, s, round(o + DX, 2), round(s + DY, 2)]


def nombre_hoja(i, j):
    return 'h_%+d_%+d' % (i, j)


def paso_hojas(pbf, dir_hojas, columnas, filas):
    """Lee el .pbf una vez y escribe los datos VMAP de cada hoja con datos. Devuelve {nombre: elementos}."""
    from shapely import STRtree, box
    o, s = bbox_hoja(columnas[0], filas[0])[:2]
    e, n = bbox_hoja(columnas[-1], filas[-1])[2:]
    t0 = time.time()
    lector = gv.Lector((o, s, e, n))
    lector.apply_file(pbf, locations=True)
    elems = lector.elems
    print('hojas: %d elementos leídos en %.0f s' % (len(elems), time.time() - t0), flush=True)
    arbol = STRtree([el[1] for el in elems])
    cuenta = {}
    for j in filas:
        for i in columnas:
            b = bbox_hoja(i, j)
            idx = arbol.query(box(gv.X(b[0]), gv.Y(b[3]), gv.X(b[2]), gv.Y(b[1])))
            sel = [elems[k] for k in sorted(idx)]
            cuenta[nombre_hoja(i, j)] = len(sel)
            if not sel:
                continue
            with contextlib.redirect_stderr(io.StringIO()):
                gv.escribir(sel, b, os.path.join(dir_hojas, nombre_hoja(i, j)), sin_general=True, imprimir=False)
    print('hojas: %d con datos de %d (%.0f s)' % (sum(1 for v in cuenta.values() if v), len(cuenta),
                                                   time.time() - t0), flush=True)
    return cuenta


def paso_lineas(pbf, salida):
    import osmium

    class Relacion(osmium.SimpleHandler):
        def __init__(self):
            super().__init__()
            self.miembros = set()

        def relation(self, r):
            t = r.tags
            if t.get('boundary') == 'administrative' and t.get('admin_level') == '2' and \
                    (t.get('ISO3166-1') == 'CR' or t.get('name') == 'Costa Rica'):
                self.miembros.update(m.ref for m in r.members if m.type == 'w')

    class Vias(osmium.SimpleHandler):
        def __init__(self, miembros):
            super().__init__()
            self.miembros = miembros
            self.r = {'costa': [], 'frontera': [], 'autopista': [], 'primaria': [], 'secundaria': []}

        def way(self, w):
            t = w.tags
            if t.get('natural') == 'coastline':
                clase = 'costa'
            elif w.id in self.miembros and t.get('maritime') != 'yes':
                clase = 'frontera'
            else:
                clase = RUTAS_OSM.get(t.get('highway'))
            if not clase:
                return
            try:
                ll = [[round(nd.location.lon, 6), round(nd.location.lat, 6)] for nd in w.nodes]
            except osmium.InvalidLocationError:
                return
            if len(ll) >= 2:
                self.r[clase].append(ll)

    rel = Relacion()
    rel.apply_file(pbf)
    v = Vias(rel.miembros)
    v.apply_file(pbf, locations=True)
    print('líneas:', {k: len(x) for k, x in v.r.items()}, flush=True)
    with open(salida, 'w') as fh:
        json.dump(v.r, fh)


def metros(p, q):
    lat = math.radians((p[1] + q[1]) / 2)
    return math.hypot((q[0] - p[0]) * 111320 * math.cos(lat), (q[1] - p[1]) * 110540)


def guiones(linea):
    """Parte una polilínea en tramos de GUION m separados por HUECO m, con la fase continua en toda la línea
    (así los guiones no se cortan en el borde entre hojas)."""
    out, cur, pos, on, limite = [], [linea[0]], 0.0, True, GUION
    for p, q in zip(linea, linea[1:]):
        d, t0 = metros(p, q), 0.0
        while d > 0 and pos + (d - t0) >= limite:
            t = t0 + (limite - pos)
            m = [p[0] + (q[0] - p[0]) * t / d, p[1] + (q[1] - p[1]) * t / d]
            if on:
                cur.append(m)
                out.append(cur)
            cur, on, t0, pos = [m], not on, t, 0.0
            limite = GUION if on else HUECO
        pos += d - t0
        cur = cur + [q] if on else [q]
    if on and len(cur) > 1:
        out.append(cur)
    return out


def color(h):
    v = int(h[1:], 16)
    return (v >> 16, (v >> 8) & 255, v & 255)


def paso_imagenes(a, cuenta, lineas, dir_hojas, dir_png):
    from PIL import Image, ImageDraw
    tema = temas_figma.buscar(json.load(open(temas_figma.JSON, encoding='utf-8'))['temas'], a.tema)
    valores = json.load(open(temas_figma.JSON, encoding='utf-8'))['temas'][tema]
    rutas = [('secundaria', color(valores['mapa/calle']), a.secundaria),
             ('primaria', color(valores['mapa/primaria']), a.primaria),
             ('autopista', color(valores['mapa/autopista']), a.autopista)]
    fondo = color(valores['mapa/fondo'])
    escala = (1 << 20 - Z) * a.reduccion                  # unidades z20 por px de la imagen final
    TW = int((gv.X(O0 + DX) - gv.X(O0)) / escala)         # tamaño de la GAM: lo toman todas las hojas
    TH = int((gv.Y(S0) - gv.Y(S0 + DY)) / escala)
    SS = 2                                                # supermuestreo de las líneas trazadas encima
    frontera = [g for l in lineas['frontera'] for g in guiones(l)]
    capas = [(lineas['costa'], COSTA, a.costa)] + [(lineas[k], c, w) for k, c, w in rutas if w > 0] + \
            [(frontera, FRONTERA, a.frontera)]
    os.makedirs(dir_png, exist_ok=True)
    ppm = os.path.join(dir_png, '.hoja.ppm')
    hechas = {}
    for nombre in sorted(k for k, v in cuenta.items() if v):
        i, j = (int(x) for x in nombre[2:].split('_'))
        o, s, e, n = b = bbox_hoja(i, j)
        subprocess.run([a.host, os.path.join(dir_hojas, nombre), str(Z), str(o), str(s), str(e), str(n), ppm,
                        str(a.reduccion), str(a.refuerzo)], check=True, capture_output=True)
        im = Image.open(ppm).convert('RGB').resize((TW * SS, TH * SS), Image.LANCZOS)
        dr = ImageDraw.Draw(im)
        x0, x1, y0, y1 = gv.X(o), gv.X(e), gv.Y(n), gv.Y(s)

        def px(p):
            return ((gv.X(p[0]) - x0) / (x1 - x0) * TW * SS, (gv.Y(p[1]) - y0) / (y1 - y0) * TH * SS)

        for lista, c, w in capas:
            for l in lista:
                lons, lats = [p[0] for p in l], [p[1] for p in l]
                if max(lons) < o - .02 or min(lons) > e + .02 or max(lats) < s - .02 or min(lats) > n + .02:
                    continue
                dr.line([px(p) for p in l], fill=c, width=w * SS, joint='curve')
        im.resize((TW, TH), Image.LANCZOS).save(os.path.join(dir_png, nombre + '.png'), optimize=True)
        hechas[nombre] = dict(bbox=b, columna=i, fila=j)
        print(nombre, flush=True)
    os.remove(ppm)
    # vista general: todas las hojas juntas, reducidas 20 veces
    cols, fils = a.columnas, a.filas
    w, h = TW // 20, TH // 20
    general = Image.new('RGB', (w * (cols[1] - cols[0] + 1), h * (fils[1] - fils[0] + 1)), fondo)
    for nombre, d in hechas.items():
        t = Image.open(os.path.join(dir_png, nombre + '.png')).resize((w, h), Image.LANCZOS)
        general.paste(t, ((d['columna'] - cols[0]) * w, (fils[1] - d['fila']) * h))
    general.save(os.path.join(dir_png, 'vista_general.png'), optimize=True)
    with open(os.path.join(dir_png, 'hojas.json'), 'w') as fh:
        json.dump(dict(tema=tema, tamano=[TW, TH], reduccion=a.reduccion, refuerzo=a.refuerzo, hojas=hechas), fh, indent=1)
    print('imágenes: %d hojas de %d × %d px en %s' % (len(hechas), TW, TH, dir_png))


def main():
    raiz = os.path.dirname(AQUI)
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--host', required=True, help='dibujante compilado con el tema (esfera/build/host_mosaico_<tema>)')
    ap.add_argument('--tema', required=True, help='tema de mapa/estilo/temas.json (colores de las rutas)')
    ap.add_argument('--pbf', default=os.path.join(raiz, 'mapa/fuentes/osm_pbf/costa-rica-latest.osm.pbf'))
    ap.add_argument('--salida', default=os.path.join(raiz, 'mapa/salida/mosaico'))
    ap.add_argument('--columnas', nargs=2, type=int, default=[-5, 4], metavar=('DESDE', 'HASTA'))
    ap.add_argument('--filas', nargs=2, type=int, default=[-7, 5], metavar=('DESDE', 'HASTA'))
    ap.add_argument('--reduccion', type=int, default=10)
    ap.add_argument('--refuerzo', type=float, default=3.0)
    ap.add_argument('--autopista', type=int, default=7, help='grosor en px finales (0 = no trazar)')
    ap.add_argument('--primaria', type=int, default=5)
    ap.add_argument('--secundaria', type=int, default=3)
    ap.add_argument('--costa', type=int, default=4)
    ap.add_argument('--frontera', type=int, default=6)
    ap.add_argument('--rehacer', action='store_true', help='repetir los pasos 1 y 2 aunque ya estén hechos')
    a = ap.parse_args()
    columnas = range(a.columnas[0], a.columnas[1] + 1)
    filas = range(a.filas[0], a.filas[1] + 1)
    dir_hojas = os.path.join(a.salida, 'hojas')
    f_cuenta = os.path.join(dir_hojas, 'cuenta.json')
    if a.rehacer or not os.path.exists(f_cuenta):
        os.makedirs(dir_hojas, exist_ok=True)
        cuenta = paso_hojas(a.pbf, dir_hojas, columnas, filas)
        with open(f_cuenta, 'w') as fh:
            json.dump(cuenta, fh, indent=1)
    cuenta = json.load(open(f_cuenta))
    f_lineas = os.path.join(a.salida, 'lineas.json')
    if a.rehacer or not os.path.exists(f_lineas):
        paso_lineas(a.pbf, f_lineas)
    lineas = json.load(open(f_lineas))
    paso_imagenes(a, cuenta, lineas, dir_hojas, os.path.join(a.salida, temas_figma.slug(
        temas_figma.buscar(json.load(open(temas_figma.JSON, encoding='utf-8'))['temas'], a.tema))))


if __name__ == '__main__':
    main()
