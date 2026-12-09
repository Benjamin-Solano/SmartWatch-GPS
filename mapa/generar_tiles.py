#!/usr/bin/env python3
"""Genera un mapa en piezas para el reloj a partir de tiles de OpenStreetMap.

Para una zona (bbox) y unos niveles de zoom:
  1. descarga los tiles 256×256 de OSM necesarios (con caché local y límite de velocidad),
  2. los une en un mosaico y lo corta en piezas de --pieza px (por defecto 466),
  3. guarda cada pieza como PNG y como .bin con cabecera lv_img_header_t (LVGL 7): RGB565 (cf=4)
     o, en los niveles de --indexado, paleta de 256 colores (cf=10, LV_IMG_CF_INDEXED_8BIT:
     256 × lv_color32_t BGRA + 1 byte por píxel, la mitad de tamaño),
  4. opcionalmente las pasa por el conversor ezip de SiFli (--ezip-cmd),
  5. escribe manifest.json con la georreferencia (para dibujar la posición GPS).

Uso (requiere Pillow y certifi:  python3 -m venv .venv && .venv/bin/pip install pillow certifi):
    .venv/bin/python mapa/generar_tiles.py --bbox OESTE SUR ESTE NORTE --zoom 16 17 \
        --salida mapa/salida/campus

Licencia: los datos son © colaboradores de OpenStreetMap, ODbL. El visor debe mostrar
"© OpenStreetMap" de forma visible. La política de uso de tile.openstreetmap.org prohíbe la
descarga masiva: este script se limita a zonas pequeñas (--max-tiles) y va a 1 tile/s.
Para zonas grandes, renderiza tus propios tiles (por ejemplo, desde un extracto .pbf).
"""
import argparse, json, math, os, ssl, subprocess, sys, time, urllib.error, urllib.request

try:  # el Python de python.org en macOS no trae certificados raíz
    import certifi
    _SSL = ssl.create_default_context(cafile=certifi.where())
except ImportError:
    _SSL = None

try:
    from PIL import Image
except ImportError:
    sys.exit('Falta Pillow:  python3 -m venv .venv && .venv/bin/pip install pillow')

URL = 'https://tile.openstreetmap.org/{z}/{x}/{y}.png'
UA = 'watch-map-tile-prep/0.1'  # OSM exige identificar la app con un contacto: usar --ua
T = 256


def lonlat_a_px(lon, lat, z):
    n = T * 2 ** z
    x = (lon + 180.0) / 360.0 * n
    lr = math.radians(lat)
    y = (1 - math.log(math.tan(lr) + 1 / math.cos(lr)) / math.pi) / 2 * n
    return x, y


def bajar(z, x, y, cache, url, ua):
    p = os.path.join(cache, str(z), str(x), f'{y}.png')
    if not os.path.exists(p):
        os.makedirs(os.path.dirname(p), exist_ok=True)
        req = urllib.request.Request(url.format(z=z, x=x, y=y), headers={'User-Agent': ua})
        try:
            with urllib.request.urlopen(req, timeout=30, context=_SSL) as r:
                tipo = r.headers.get('Content-Type', '')
                datos = r.read()
        except urllib.error.HTTPError as e:
            sys.exit(f'HTTP {e.code} en {req.full_url}: el servidor rechazó la descarga '
                     '(¿falta un User-Agent con contacto o una API key?). No se guardó nada.')
        if not tipo.startswith('image/'):
            sys.exit(f'Respuesta no es imagen ({tipo}) en {req.full_url}')
        open(p, 'wb').write(datos)
        time.sleep(1.0)
    return Image.open(p).convert('RGB')


def rgb565_lvgl(img, swap):
    w, h = img.size
    # lv_img_header_t (LVGL 7): cf:5 always_zero:3 reserved:2 w:11 h:11, little endian
    cf_true_color = 4
    hdr = (cf_true_color | (w << 10) | (h << 21)).to_bytes(4, 'little')
    out = bytearray(hdr)
    for r, g, b in img.get_flattened_data() if hasattr(img, 'get_flattened_data') else img.getdata():
        v = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
        out += v.to_bytes(2, 'big' if swap else 'little')
    return bytes(out)


def indexado8_lvgl(img):
    """LV_IMG_CF_INDEXED_8BIT: cabecera, paleta de 256 lv_color32_t (B, G, R, A) y un índice por píxel."""
    w, h = img.size
    q = img.quantize(colors=256, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    pal = (q.getpalette() or [])[:768]
    pal += [0] * (768 - len(pal))
    out = bytearray((10 | (w << 10) | (h << 21)).to_bytes(4, 'little'))
    for i in range(256):
        r, g, b = pal[3 * i:3 * i + 3]
        out += bytes((b, g, r, 0xFF))
    out += q.tobytes()
    return bytes(out)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--bbox', nargs=4, type=float, required=True, metavar=('OESTE', 'SUR', 'ESTE', 'NORTE'))
    ap.add_argument('--zoom', nargs='+', type=int, default=[16])
    ap.add_argument('--pieza', type=int, default=466)
    ap.add_argument('--salida', required=True)
    ap.add_argument('--cache', default='mapa/fuentes/osm_cache')
    ap.add_argument('--max-tiles', type=int, default=250)
    ap.add_argument('--url', default=URL, help='plantilla {z}/{x}/{y}; p. ej. un proveedor con API key')
    ap.add_argument('--ua', default=UA, help='User-Agent; para tile.openstreetmap.org incluir un contacto')
    ap.add_argument('--atribucion', default='© OpenStreetMap contributors (ODbL)')
    ap.add_argument('--nombre', help='nombre corto de la zona para el visor (sin tildes)')
    ap.add_argument('--indexado', nargs='*', type=int, default=[], metavar='Z',
                    help='niveles que se guardan con paleta de 256 colores en vez de RGB565')
    ap.add_argument('--swap', action='store_true', help='RGB565 con bytes intercambiados (LV_COLOR_16_SWAP)')
    ap.add_argument('--ezip-cmd', help='plantilla, p. ej. "ezip -convert {png} -rgb565 -outdir {dir}"')
    a = ap.parse_args()
    o, s, e, n = a.bbox
    man = {'atribucion': a.atribucion, 'pieza': a.pieza, 'niveles': []}
    if a.nombre:
        man['nombre'] = a.nombre

    total = 0
    for z in a.zoom:
        x0, y0 = lonlat_a_px(o, n, z)
        x1, y1 = lonlat_a_px(e, s, z)
        total += (int(x1 // T) - int(x0 // T) + 1) * (int(y1 // T) - int(y0 // T) + 1)
    if total > a.max_tiles:
        sys.exit(f'Serían {total} tiles (> --max-tiles {a.max_tiles}). Reduce la zona o los niveles.')

    for z in a.zoom:
        x0, y0 = lonlat_a_px(o, n, z)
        x1, y1 = lonlat_a_px(e, s, z)
        # alinear el origen a la cuadrícula de piezas para que sea estable entre ejecuciones
        px0, py0 = int(x0 // a.pieza) * a.pieza, int(y0 // a.pieza) * a.pieza
        cols, filas = math.ceil((x1 - px0) / a.pieza), math.ceil((y1 - py0) / a.pieza)
        W, H = cols * a.pieza, filas * a.pieza
        mosaico = Image.new('RGB', (W, H), (242, 239, 233))
        for ty in range(py0 // T, (py0 + H - 1) // T + 1):
            for tx in range(px0 // T, (px0 + W - 1) // T + 1):
                if 0 <= ty < 2 ** z:
                    mosaico.paste(bajar(z, tx % 2 ** z, ty, a.cache, a.url, a.ua), (tx * T - px0, ty * T - py0))
        d = os.path.join(a.salida, str(z))
        os.makedirs(d, exist_ok=True)
        for fy in range(filas):
            for fx in range(cols):
                pz = mosaico.crop((fx * a.pieza, fy * a.pieza, (fx + 1) * a.pieza, (fy + 1) * a.pieza))
                base = os.path.join(d, f'{fx}_{fy}')
                pz.save(base + '.png')
                datos = indexado8_lvgl(pz) if z in a.indexado else rgb565_lvgl(pz, a.swap)
                open(base + '.bin', 'wb').write(datos)
                if a.ezip_cmd:
                    subprocess.run(a.ezip_cmd.format(png=base + '.png', dir=d), shell=True, check=True)
        man['niveles'].append({'z': z, 'formato': 'i8' if z in a.indexado else 'rgb565',
                               'origen_px_mundo': [px0, py0], 'cols': cols, 'filas': filas,
                               'metros_por_px_ecuador': 156543.03392 / 2 ** z * 256 / T})
        print(f'z{z}: {cols}×{filas} piezas de {a.pieza}px en {d}')
    json.dump(man, open(os.path.join(a.salida, 'manifest.json'), 'w'), indent=2, ensure_ascii=False)


if __name__ == '__main__':
    main()
