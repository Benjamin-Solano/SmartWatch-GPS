#!/usr/bin/env python3
"""Genera la cabecera C con la proyección de un mapa (manifest.json de generar_tiles.py).

El reloj no tiene libm a mano y solo exporta unas pocas rutinas de double, así que la esfera
trabaja con coordenadas enteras en 1e-7 grados y una proyección LINEALIZADA alrededor del
centro de cada nivel:
    x_px = X0 + (lon_e7 - LON0) * KX        (exacto: Web Mercator es lineal en longitud)
    y_px = Y0 + (lat_e7 - LAT0) * KY        (derivada de Mercator en LAT0)
x_px / y_px son píxeles dentro de la rejilla de piezas del nivel (0,0 = esquina superior izquierda).
En un mapa de ~1,5 km el error de la linealización es menor que 0,01 px.

Uso: python3 herramientas/cabecera_mapa.py mapas/<zona>/manifest.json > visor/mapa_zona.h
     python3 herramientas/cabecera_mapa.py --multi mapas/a/manifest.json mapas/b/manifest.json > visor/mapas.h
Con --multi se genera una tabla MAPAS[] (mapa_t): el mapa i usa las piezas
ezip/<letra><z>_<col>_<fila>.bin con letra = 'a' + i.
"""
import json, math, sys


def lon_de_px(px, z):
    return px / (256 * 2 ** z) * 360.0 - 180.0


def lat_de_py(py, z):
    n = math.pi - 2 * math.pi * py / (256 * 2 ** z)
    return math.degrees(math.atan(math.sinh(n)))


def py_de_lat(lat, z):
    r = math.radians(lat)
    return (1 - math.log(math.tan(r) + 1 / math.cos(r)) / math.pi) / 2 * 256 * 2 ** z


def calc_nivel(n, pieza):
    z, (ox, oy), c, f = n['z'], n['origen_px_mundo'], n['cols'], n['filas']
    w, h = c * pieza, f * pieza
    lon0_e7, lat0_e7 = round(lon_de_px(ox + w / 2, z) * 1e7), round(lat_de_py(oy + h / 2, z) * 1e7)
    x0 = (lon0_e7 / 1e7 + 180.0) / 360.0 * 256 * 2 ** z - ox
    y0 = py_de_lat(lat0_e7 / 1e7, z) - oy
    kx = 256 * 2 ** z / 360.0 / 1e7
    ky = -(256 * 2 ** z) / (2 * math.pi) * math.radians(1e-7) / math.cos(math.radians(lat0_e7 / 1e7))
    err = max(abs(y0 + (round(lat_de_py(oy + py, z) * 1e7) - lat0_e7) * ky - py) for py in (0, h))
    assert err < 0.05, err
    return '    { %d, %d, %d, %d, %d, %.4ff, %.4ff, %.9ef, %.9ef },  /* error máx. %.4f px */' % (
        z, c, f, lat0_e7, lon0_e7, x0, y0, kx, ky, err), (lat0_e7, lon0_e7)


def multi(rutas):
    import os
    print('/* Generado por herramientas/cabecera_mapa.py --multi %s. No editar. */' % ' '.join(rutas))
    filas, pieza = [], None
    for i, r in enumerate(rutas):
        m = json.load(open(r))
        assert pieza in (None, m['pieza'])
        pieza = m['pieza']
        nombre = m.get('nombre') or os.path.basename(os.path.dirname(os.path.abspath(r)))
        assert all(32 <= ord(ch) < 127 and ch not in '"\\' for ch in nombre), 'nombre: solo ASCII'
        print('static const nivel_t NIVELES_%d[] = {' % i)
        centro = None
        for n in m['niveles']:
            linea, centro = calc_nivel(n, pieza)
            print(linea)
        print('};')
        lat_c, lon_c = centro
        filas.append('    { "%s", \'%s\', NIVELES_%d, %d, %d, %d, %.9ef },' % (
            nombre, chr(ord('a') + i), i, len(m['niveles']), lat_c, lon_c,
            111319.49e-7 * math.cos(math.radians(lat_c / 1e7))))
    print('#define MAPA_PIEZA %d' % pieza)
    print('#define M_POR_E7_LAT %.9ef' % (111132.954e-7))
    print('static const mapa_t MAPAS[] = {')
    print('\n'.join(filas))
    print('};')


def main():
    if sys.argv[1] == '--multi':
        return multi(sys.argv[2:])
    m = json.load(open(sys.argv[1]))
    pieza = m['pieza']
    print('/* Generado por herramientas/cabecera_mapa.py a partir de %s. No editar. */' % sys.argv[1])
    print('#define MAPA_PIEZA %d' % pieza)
    import os
    nombre = m.get('nombre') or os.path.basename(os.path.dirname(os.path.abspath(sys.argv[1])))
    assert all(32 <= ord(ch) < 127 and ch not in '"\\' for ch in nombre), 'nombre: solo ASCII'
    print('#define MAPA_NOMBRE "%s"' % nombre)
    print('static const nivel_t NIVELES[] = {')
    centro = None
    for n in m['niveles']:
        z, (ox, oy), c, f = n['z'], n['origen_px_mundo'], n['cols'], n['filas']
        w, h = c * pieza, f * pieza
        lon0 = lon_de_px(ox + w / 2, z)
        lat0 = lat_de_py(oy + h / 2, z)
        lon0_e7, lat0_e7 = round(lon0 * 1e7), round(lat0 * 1e7)
        x0 = (lon0_e7 / 1e7 + 180.0) / 360.0 * 256 * 2 ** z - ox
        y0 = py_de_lat(lat0_e7 / 1e7, z) - oy
        kx = 256 * 2 ** z / 360.0 / 1e7
        ky = -(256 * 2 ** z) / (2 * math.pi) * math.radians(1e-7) / math.cos(math.radians(lat0))
        # comprobación: error de la linealización en las esquinas
        err = 0.0
        for py in (0, h):
            lat = lat_de_py(oy + py, z)
            err = max(err, abs(y0 + (round(lat * 1e7) - lat0_e7) * ky - py))
        assert err < 0.05, err
        print('    { %d, %d, %d, %d, %d, %.4ff, %.4ff, %.9ef, %.9ef },  /* error máx. %.4f px */'
              % (z, c, f, lat0_e7, lon0_e7, x0, y0, kx, ky, err))
        centro = (lat0_e7, lon0_e7)
    print('};')
    lat_c, lon_c = centro
    print('#define MAPA_LAT_C %d' % lat_c)
    print('#define MAPA_LON_C %d' % lon_c)
    print('#define M_POR_E7_LAT %.9ef' % (111132.954e-7))
    print('#define M_POR_E7_LON %.9ef' % (111319.49e-7 * math.cos(math.radians(lat_c / 1e7))))


if __name__ == '__main__':
    main()
