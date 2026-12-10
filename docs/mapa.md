# Mapa: datos, formato, diseño e investigación

> Las rutas se actualizaron a la estructura de carpetas del 8 de diciembre de 2026 (esfera/, mapa/, firmware/, empaquetado/, docs/).

## Diseño en Figma (8 de diciembre de 2026)
- Archivo de Figma "Mapa reloj – temas" (en los borradores del usuario). Copia en el repositorio: `mapa/estilo/` (`temas.json` con los valores de las variables, `docs/pantallas/*.png` con las 22 pantallas, una por tema; "Café oscuro" se hizo a mano a partir de "Claro café" y luego se pasó a Figma).
- Colección de variables "Mapa", un modo por tema (10, el máximo del plan Pro): Claro, Oscuro (rojo), Plano claro, Plano azul, Oscuro amarillo, morado, verde y gris, Póster rojo y Póster turquesa.
  - `mapa/*` = colores 0–13 de la paleta del búfer del mapa (`mapa/textura` = 13, rayado de las cuadras; igual al fondo = sin rayado).
  - `capa/*` = colores de las capas LVGL (rótulos, flecha, íconos); `ancho/*` = ancho de línea a z17.
- Geometría real para Figma: `make svg-viquez` (`esfera/host/host_svg.c`) exporta la vista de Plaza Víquez z17 como trazados SVG en px de pantalla, con rótulos e íconos tal como los coloca la esfera.
- Del diseño al código: `mapa/estilo/temas_figma.py --tema <tema>` genera `esfera/tema_<tema>.h` (VM_COLORES, VM_ETAPAS, TEMA_*). Los anchos de z15/z16/z18 se escalan desde z17 (×0,4, ×0,65, ×1,5). Si el borde de una vía es del mismo color que el relleno, su etapa se omite.
- Para actualizar: cambiar en Figma, volver a exportar las variables a `mapa/estilo/temas.json` y recompilar.

### Mosaico de Costa Rica para Figma (9 de diciembre de 2026)
- `cd esfera && make mosaico TEMA=blanco_azul` dibuja Costa Rica en hojas del tamaño de la GAM y las deja en `mapa/salida/mosaico/<tema>/` (ignorado en git). Son las de la sección "Mapa del reloj (GAM) y resto de Costa Rica" en Figma.
- **Hojas:** 0,41° × 0,27° (unos 45 × 30 km), alineadas con la GAM (oeste -84,26, sur 9,83); la GAM es la hoja `h_+0_+0`. Costa Rica cabe en 10 columnas × 13 filas (`i` = -5…4, `j` = -7…5); 69 hojas tienen datos y el resto es mar u otros países.
- **Pasos** (`mapa/mosaico.py`):
  1. Lee el `.pbf` una vez y escribe los datos VMAP de cada hoja (mismo formato que el reloj, sin rejilla general) con `generar_vectorial.escribir`. La hoja de la GAM sale idéntica byte a byte a `mapa/salida/gam_vectorial`.
  2. Extrae la costa (`natural=coastline`), la frontera terrestre (relación `admin_level=2` sin tramos `maritime=yes`) y las rutas principales (`motorway`/`trunk`, `primary`, `secondary`).
  3. `esfera/host/host_mosaico.c` dibuja cada hoja con `vmapa.h` en z17, reducida 10× y con el contraste reforzado 3×. Encima se trazan, con grosor fijo, la costa (4 px), las rutas (7/5/3 px, con los colores calle/primaria/autopista del tema) y la frontera discontinua (6 px).
- Todas las hojas miden 3821 × 2555 px (la GAM reducida 10×); además queda `vista_general.png` con todas juntas.
- **Solo es una vista:** las rutas gruesas, la costa y la frontera no existen en el reloj, que solo lleva la GAM (unos 4 MB de los 13,5 MiB libres).
- Opciones: `--reduccion`, `--refuerzo`, `--autopista/--primaria/--secundaria/--costa/--frontera` (px; 0 = no trazar), `--columnas`, `--filas`, `--rehacer` (repite los pasos 1 y 2).

### Íconos minimalistas: búsqueda (8 de diciembre de 2026)
- **Maki** (Mapbox, CC0, sin atribución): pictogramas sólidos diseñados para mapas a 15 px, con casi todas las categorías de OSM. **Elegido.**
- **Temaki** (rapideditor, CC0): complemento de Maki; de ahí salen `shopping_mall` y `bread`.
- Tabler (MIT): de contorno, demasiado fino a 14 px. Descartado.
- Paquetes npm descargados en `mapa/estilo/iconos_terceros/` (ignorado en git). Los 14 SVG elegidos están copiados en `mapa/estilo/iconos/`, con `LEEME.md` (origen y licencia).

## Investigación: mapa completo sin descargar zonas (8 de diciembre de 2026)
**Problema del ráster.**
- Con paleta de 256 colores, 1 pieza de 466 px pesa 218 KB y en z17 cubre unos 0,3 km². Eso da unos 730 KB/km² en z17 y unos 2,9 MB/km² en z18; Plaza Víquez (1 km²) en z17+z18 ya ocupa 5,7 MB.
- El reloj tiene unos 11,6 MB libres. Solo la GAM (~1 300 km²) en z17 necesitaría ~1 GB.
- Ni con ezip (≈4× más compacto) cabe una ciudad en z16–z18. El ráster sirve solo para zonas pequeñas.

**Alternativa: mapa vectorial dibujado en el reloj.**
- Extracto de OSM de Geofabrik: `mapa/fuentes/osm_pbf/costa-rica-latest.osm.pbf` (39 MB, 7 de diciembre de 2026). Medido con `mapa/medir_vectorial.py` (pyosmium).
  - Douglas-Peucker a 1,5 m.
  - Formato compacto: clase + n.º de puntos varint; primer punto en 2×int32; deltas zigzag-varint en 1e-6° (≈0,11 m).

| Zona | km² | Todo | Sin edificios |
|---|---|---|---|
| Plaza Víquez | 1 | 38 KB | 4 KB |
| San José centro (5×5 km) | 25 | 0,41 MB | 0,13 MB |
| GAM | ~1 340 | 3,2 MB | 1,8 MB |
| Costa Rica completa | ~338 000 | 13,6 MB | 8,9 MB |

  - Incluye calles, vías principales, senderos, agua, parques y tren, con los nombres de calle (GAM: 6 142 nombres, 102 KB).
  - El vectorial es **unas 150 veces más compacto** que el ráster de z17+z18. **Toda la GAM con edificios (3,2 MB) cabe**, y Costa Rica entera sin edificios casi cabe (8,9 MB).
- **El firmware lo permite** (funciones exportadas):
  - `lv_canvas_*`: `draw_line`, `draw_polygon`, `draw_text`, `set_palette`, `fill_bg`;
  - `lv_line_*` y `lv_draw_rect/triangle/px`;
  - archivos POSIX: `open/read/lseek/close/stat`, y `statfs` para ver el espacio libre;
  - memoria: `malloc/rt_malloc/app_cache_alloc`.
  - Por lo que se ve en los exports, `lv_draw_line` no está exportada.
- **Cómo sería:**
  - Un archivo binario con rejilla espacial (celdas de ~500 m con índice) en `wf_30220/`.
  - La esfera carga solo las celdas visibles y dibuja en un canvas (con paleta de 4 u 8 bits para ahorrar RAM: 466² × 1 B = 217 KB, o 4 bits = 109 KB).
  - Zoom continuo (no solo z17/z18), nombres de calle horizontales, con la flecha y el cono encima.
- **Riesgos y por medir:**
  - RAM disponible para el canvas.
  - Tiempo de dibujo (cientos de líneas por pantalla en un Cortex-M33).
  - Velocidad de lectura de `/dyn`.
  - El estilo será más simple que el de OSM.
- **Otra opción descartada por ahora:** que el teléfono descargue piezas alrededor de la posición y las mande al reloj con el SDK de SiFli desde una app propia. Seguiría siendo "descargar zonas", depende de la conexión y exige escribir una app de Android.

### Investigación: usar una API de mapas (que el teléfono haga el trabajo)
- El reloj no tiene internet. Cualquier API la tendría que llamar **una app propia en el teléfono**, con este flujo:
  1. la app lee la ubicación;
  2. pide una imagen de 466×466 a una API de mapas estáticos (Mapbox Static Images, MapTiler, Geoapify, Google Static) o la dibuja ella misma con MapLibre;
  3. la convierte al formato del reloj;
  4. la **manda por Bluetooth**.
- **Cuello de botella, el paso 4:**
  - El único canal de archivos conocido es el SDK de SiFli (`com.sifli.watchfacesdk.SFWatchfaceFilePushManager`, v2.1.4). Va incluido en Mibro Fit; no se encontró publicado (búsqueda web sin resultados), y jadx no generó sus clases.
  - Usarlo en otra app implica extraerlo del APK de Mibro Fit, o reimplementar su protocolo a partir de los logs (inicio con versión 3 y bloques de 2048, `SPACE_RSP`, trozos de 4096 B, `EntireEnd`).
  - El SDK abre su propia conexión BLE para cada envío y la cierra al terminar (visto en los logs), así que en principio convive con la conexión de Mibro Fit.
  - Sin probar: si el reloj acepta archivos sin el `sendDialReq` previo de Mibro, y si un envío reinicia o cambia la esfera.
- **Costo por imagen:**
  - 218 KB con paleta de 256 colores, unos 5 s a ~40 KB/s. En ezip quizá 40–80 KB (1–2 s).
  - Mibro Fit ya convierte PNG→ezip en el teléfono con `com.sifli.ezip.sifliEzipUtil.pngToEzip(png, "rgb565", 0, 1, tipoPlaca)`, una librería nativa del APK que usa para la esfera de foto (`CustomDialPushBiz3`).
- **APIs:**
  - Mapbox Static Images: según un resumen externo, gratis hasta 50 000 peticiones/mes; imágenes de hasta 1280 px.
  - MapTiler: tiene plan gratis con mapas estáticos, para uso personal o no comercial, con su logo visible.
  - Geoapify: 3 000 créditos/día gratis; no se confirmó cuánto cuesta un mapa estático.
  - Todas piden clave de API e internet en el teléfono.
- **Comparación con el vectorial en el reloj:** el vectorial no necesita internet ni clave, cubre toda la GAM con 3,2 MB y no transmite nada al moverse. A cambio, dibuja en el reloj y su estilo es más simple.

## Mapa
- Tiles: `mapa/salida/una_omar_dengo/` (campus Omar Dengo, Heredia), z16 de 2×2 y z17 de 3×3 piezas de 466 px. bbox -84.1140, 9.9960, -84.1060, 10.0040. Caché de OSM en `mapa/fuentes/osm_cache`.
- OSM bloqueó el primer User-Agent con una imagen "Access blocked" servida con HTTP 200. Revisa visualmente los tiles nuevos.
