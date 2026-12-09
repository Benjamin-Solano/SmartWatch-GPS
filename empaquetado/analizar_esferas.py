#!/usr/bin/env python3
"""Analiza esferas (.zip) de Mibro: descomprime, verifica ELF ARM y cruza los símbolos
importados por cada .so con la tabla exportada por el firmware.

Uso:
    python3 empaquetado/analizar_esferas.py firmware/datos/esferas/*.zip \
        --exports firmware/datos/v1102/exports_hcpu.tsv -o firmware/datos/importaciones.tsv
    python3 empaquetado/analizar_esferas.py esfera/build/wf_mapa.so --exports firmware/datos/v1102/exports_hcpu.tsv

También acepta .so sueltos (por ejemplo, el visor compilado) para comprobar que
solo importa símbolos que el firmware exporta. Si falta alguno, el módulo no cargará.

Los .zip descargados son datos no confiables: se extraen en directorios nuevos bajo
--work (por defecto firmware/datos/esferas_extraidas) y nunca se ejecuta nada de su interior.
"""
import argparse, collections, os, shutil, subprocess, sys, zipfile


def cargar_exports(path):
    ex = {}
    if path and os.path.exists(path):
        for line in open(path).read().splitlines()[1:]:
            _, nombre, cat = (line.split('\t') + ['', '', ''])[:3]
            ex[nombre] = cat
    return ex


def es_elf_arm32(path):
    h = open(path, 'rb').read(20)
    return h[:4] == b'\x7fELF' and h[4] == 1 and int.from_bytes(h[18:20], 'little') == 40  # EM_ARM


def importados(so):
    out = subprocess.run(['arm-none-eabi-readelf', '--dyn-syms', '-W', so],
                         capture_output=True, text=True).stdout
    imp, exp = [], []
    for line in out.splitlines():
        p = line.split()
        if len(p) >= 8 and p[0].endswith(':') and p[0] != 'Num:' and p[4] != 'LOCAL' and p[3] != 'SECTION':
            (imp if p[6] == 'UND' else exp).append(p[7].split('@')[0])
    return [s for s in imp if s], exp


def extraer(zip_path, work):
    dest = os.path.join(work, os.path.splitext(os.path.basename(zip_path))[0])
    if os.path.exists(dest):
        shutil.rmtree(dest)
    os.makedirs(dest)
    with zipfile.ZipFile(zip_path) as z:
        for info in z.infolist():
            destino = os.path.realpath(os.path.join(dest, info.filename))
            if not destino.startswith(os.path.realpath(dest) + os.sep):
                print(f'  ! ruta sospechosa ignorada: {info.filename}', file=sys.stderr)
                continue
            z.extract(info, dest)
    return dest


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('entradas', nargs='+')
    ap.add_argument('--exports', default='firmware/datos/v1102/exports_hcpu.tsv')
    ap.add_argument('--work', default='firmware/datos/esferas_extraidas')
    ap.add_argument('-o', '--out', default=None)
    a = ap.parse_args()
    ex = cargar_exports(a.exports)
    uso = collections.defaultdict(set)
    for ent in a.entradas:
        sos = []
        if ent.endswith('.zip'):
            d = extraer(ent, a.work)
            for raiz, _, fs in os.walk(d):
                sos += [os.path.join(raiz, f) for f in fs if f.endswith('.so')]
        else:
            sos = [ent]
        validos = [so for so in sos if es_elf_arm32(so)]
        # símbolos que aportan los .so de la misma esfera (p. ej. lv_i18n_lang_pack en *_res.so)
        hermanos = {s for so in validos for s in importados(so)[1]}
        for so in sos:
            nombre = os.path.relpath(so)
            if so not in validos:
                print(f'{nombre}: NO es ELF ARM de 32 bits (¿cifrado o con cabecera extra?)')
                continue
            imp, exp = importados(so)
            faltan = [s for s in imp if ex and s not in ex and s not in hermanos]
            print(f'{nombre}: ELF ARM OK, {len(imp)} importados, exporta {exp[:6]}')
            for s in faltan:
                print(f'  ! {s} NO lo exporta el firmware')
            for s in imp:
                uso[s].add(os.path.basename(so))
    filas = sorted(uso.items(), key=lambda kv: (-len(kv[1]), kv[0]))
    out = open(a.out, 'w') if a.out else None
    if out:
        out.write('simbolo\tcategoria\tn_esferas\tesferas\n')
        for s, fs in filas:
            out.write(f'{s}\t{ex.get(s, "NO_EXPORTADO" if ex else "")}\t{len(fs)}\t{",".join(sorted(fs))}\n')
    interesantes = [(s, ex.get(s)) for s, _ in filas if ex.get(s) in ('GPS', 'SENSOR', 'FS', 'DEVICE', 'IPC', 'BLE')]
    if interesantes:
        print('\nImportaciones relevantes (GPS/sensores/almacenamiento/dispositivos/IPC):')
        for s, c in interesantes:
            print(f'  [{c}] {s}  ({len(uso[s])} esferas)')


if __name__ == '__main__':
    main()
