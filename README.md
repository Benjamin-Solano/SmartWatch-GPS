# Esfera de mapa para el Mibro Watch Lite3 Pro

Esfera (watch face) que muestra un mapa vectorial de la Gran Área Metropolitana de Costa Rica en el
Mibro Watch Lite3 Pro (XPAW019, firmware v1102, SiFli SF32LB551, pantalla redonda de 466×466).

- Calles con nombre, áreas y puntos de interés con íconos, dibujados en el reloj (sin internet).
- Ubicación en vivo pedida al teléfono por Bluetooth (Mibro Fit).
- El mapa gira con la brújula (rumbo hacia arriba) y la posición va a 2/3 de la pantalla.
- Hora arriba y estado de la ubicación; la flecha se atenúa si el dato es viejo.

Es un proyecto experimental: la esfera es un módulo nativo (dlmodule de RT-Thread + LVGL 7) que usa
funciones internas del firmware. Úsalo bajo tu propio riesgo.

## Estructura

```
esfera/        lo que corre en el reloj
  Makefile       compila las pruebas y arma los paquetes (make estable / make paquete-estable)
  vmapa.h        lector y dibujante del mapa vectorial (también lo usan las vistas previas)
  dlmodule.ld    enlazado con la forma de las esferas originales
  historial/     todas las pruebas p2 … p29 (la estable actual la indica ESTABLE en el Makefile)
  host/          vistas previas en la Mac con el mismo código de dibujo
mapa/          de OpenStreetMap a los archivos del mapa
  generar_vectorial.py, indice_poi.py, …
  estilo/        temas (temas.json, de Figma), flecha, íconos de puntos de interés
  salida/        mapas generados (los .bin no se suben)
firmware/      ingeniería inversa del firmware y de la app (OTA, exportaciones, referencias cruzadas)
empaquetado/   armar y revisar los zip de esferas (CRC, .dsc, importaciones)
docs/          bitacora.md (pruebas), firmware.md, mapa.md, pantallas/ (capturas de los temas)
pruebas/       paquetes generados y logs de instalación (no se suben)
```

Los archivos de `esfera/historial/` son copias fijas de cada prueba: sus comentarios pueden nombrar
rutas de antes de la reorganización (por ejemplo `NOTAS.md`, hoy `docs/`).

## Compilar

Requisitos: `arm-none-eabi-gcc`, Python 3 y un entorno con `requirements.txt` en `.venv/`
(`python3 -m venv .venv && .venv/bin/pip install -r requirements.txt`).

```sh
# 1. Mapa (una vez): extracto de Costa Rica de OSM en mapa/fuentes/osm_pbf/
.venv/bin/python mapa/generar_vectorial.py mapa/fuentes/osm_pbf/costa-rica-latest.osm.pbf \
    mapa/salida/gam_vectorial --bbox -84.26 9.83 -83.85 10.10 --sin-general

# 2. Esfera
cd esfera
make estable            # compila la versión estable
make paquete-estable    # arma pruebas/LITE3_41304_1_dial_pN.zip

# Opcional: Costa Rica en hojas del tamaño de la GAM, para Figma (mapa/salida/mosaico/blanco_azul/)
make mosaico TEMA=blanco_azul
```

El paquete se arma sobre la esfera original `41304_1_dial.zip` (en `firmware/datos/esferas/`), que no
se incluye: es material de Mibro. La instalación en el reloj (copiar el zip a la caché de Mibro Fit y
pulsar "Instalar") está descrita en `docs/bitacora.md`.

## Material que no está en el repositorio

La app de Mibro, el firmware, sus desensamblados y las esferas oficiales son de terceros y no se
redistribuyen (ver `.gitignore`). Tampoco se suben los logs del teléfono, que contienen datos personales.

## Licencias y atribución

- Datos del mapa: © colaboradores de OpenStreetMap, ODbL. Si se publica la esfera o capturas de ella,
  hay que mostrar esta atribución.
- Íconos: Maki y Temaki (CC0), ver `mapa/estilo/iconos/LEEME.md`.
