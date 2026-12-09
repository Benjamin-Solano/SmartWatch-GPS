# Firmware y app: lo que se sabe del Mibro Watch Lite3 Pro

> Las rutas se actualizaron a la estructura de carpetas del 8 de diciembre de 2026 (esfera/, mapa/, firmware/, empaquetado/, docs/).

> **Actualización (7 de diciembre de 2026, 23:06):** el Lite3 Pro se está actualizando de **v1099 a v1102**. El OTA nuevo está en `firmware/datos/ota_v1102/` (XPAW019, la función de versión devuelve 1102/1101) y el de la v1099 en `firmware/datos/ota_v1099/`. `firmware/datos/v1102/exports_hcpu.tsv` es ahora el de la v1102 (1299 símbolos; frente a la v1099 solo añade `mbr_data_share_get_current_sunrise_info` y `mbr_data_share_get_weather_current_min_max_temp`). Las imágenes desensambladas están en `firmware/datos/v1099/` y `firmware/datos/v1102/`.
> **Corrección:** la esfera retro 4608 / wf_10076 se descargó **para el GS**, no para el Lite3 Pro. Por eso importa símbolos (`gui_lib_dl_watch_register`…) que no existen en el firmware del Lite3 Pro: es otra plataforma. "Mibro Watch GS" a secas no está en `appCfg.cfg` de Mibro Fit, así que la app usa el valor por defecto `dial_type 1` (`DialPushBiz`, otro protocolo). La prueba p0 se renombró a `pruebas/GS_4608_2_dial_p0.bin` y **no debe enviarse al Lite3 Pro**.

> **Anterior (7 de diciembre de 2026):** el reloj emparejado con el teléfono es el **Mibro Watch Lite3 Pro XXXX**. El OTA en caché (con las cadenas `AW044` y "Mibro Watch Lite3 Pro") y la esfera retro son de ese modelo, **no del GS**. Todo lo de abajo corresponde al Lite3 Pro (466×466, ARMv8-M, el mismo compilador que la esfera de m0tral).

Hallazgos del 7 de diciembre de 2026. Todo sale del OTA que Mibro Fit dejó en caché en el teléfono y de la esfera de ejemplo de m0tral.

## Conexión con el teléfono
- `adb devices` muestra el Redmi (modelo 24117RN76L). La conexión por USB funciona.
- Paquete de Mibro Fit: `com.xiaoxun.xunoversea.mibrofit`.
- Caché del firmware: `/sdcard/Android/data/com.xiaoxun.xunoversea.mibrofit/files/Download/ota/` (`hcpu.bin`, `lcpu.bin`, `lcpu_patch.bin`, `init.bin`, `res.zip`, `eph.txt`). Copia local en `firmware/datos/ota/`.
- **Todavía no hay esferas en caché.** Hay que descargar al menos una esfera de la tienda en Mibro Fit y volver a buscar con `find` dentro de la carpeta del paquete.

## Formato del OTA (`*_hcpu.bin`, `*_lcpu.bin`)
- Es una secuencia de paquetes `[SHA-256 de los datos, 32 B][offset destino, uint32 LE][0x800 B de datos]`. Los 1400 hashes del hcpu se comprobaron y todos coinciden.
- Para obtener la imagen lineal: `firmware/desempaquetar_ota.py` genera `firmware/datos/hcpu_lineal.bin`.
- hcpu: base **0x10000000**, SP inicial 0x20046D70, reset 0x100055BD. Desensamblado en `firmware/datos/hcpu.dis`.
- La imagen lineal del lcpu no empieza con una tabla de vectores válida (SP=0x8010F3EF), así que su formato es otro y queda pendiente.

## API disponible para un dlmodule
- La tabla `RTMSymTab` está en el offset 0x2B11D8 de la imagen lineal: **1297 símbolos**, todos resueltos. Están en `firmware/datos/v1102/exports_hcpu.tsv`.
- **No se exporta ninguna función de GPS.** Las vías candidatas son estas:
  1. **Servicio de datos.** Se exportan `datac_open`, `ui_datac_subscribe`, `datac_unsubscribe_ex`, `lv_obj_data_subscribe` y `lv_obj_data_unsubscribe`. La esfera original se suscribe a los IDs 0xA201, 0xA202 y 0xA203 (hora y fecha). Falta averiguar si algún ID o servicio publica la ubicación.
  2. **Dispositivo.** Se exportan `rt_device_find`, `rt_device_open`, `rt_device_read`, `rt_device_set_rx_indicate` y `rt_device_control`. El firmware registra un dispositivo `gps_device` (con `gps_hal_start` y `uart1`). Leerlo desde la esfera podría chocar con el driver del sistema.
  3. **Sensores.** Se exportan `app_open_sensors`, `app_send_msg_to_sensor` y `app_db_get_rt_data`.
  - Internamente existen `s_mbr_gps_env`, `GPSLOC` y `mbr_sport_gps_map_draw_file_save`, con rutas `/music/GPS/track/`. `offline_map.bin` son efemérides, no un mapa.
- Funciones de archivos exportadas: `open`, `read`, `write`, `close`, `lseek`, `stat`, `mkdir`, `opendir`/`readdir`, `unlink`.

## Paquete de la tienda en el teléfono (`files/DCIM/dial/<id>_<n>_dial.bin`)
- Ejemplo: esfera retro `4608_2_dial.bin` = wf_10076. **No es un zip.**
- Estructura: `[u32 tam_dsc][u32 tam_so][u32 tam_res_so][dsc][wf_N.so][wf_N_res.so]`, todo en little-endian. Los tamaños suman exactamente el total del archivo.
- Las piezas **no llevan CRC**: se lo añade la app o el reloj en algún paso posterior.
- Las imágenes van **dentro de `_res.so`** como `lv_img_dsc_t` (cf=2, comprimidas; el fondo de 466×466 ocupa 177 KB), no como archivos ezip.
- Esta esfera se registra con `gui_lib_dl_watch_register` y además usa `share_get_setting_time` y `HAL_GetTick`. **Ninguno de los tres aparece en el hcpu del OTA en caché.** Puede que el OTA en caché sea de otra versión que la del reloj, o que haya otra tabla de exportaciones. Pendiente.

## Versión del firmware
- El reloj muestra **v1099, modelo XPAW019**. El hcpu en caché contiene `XPAW019`, y la función 0x101110F4 devuelve 1099 (o 1098 según el hardware). **El OTA en caché es exactamente el firmware que tiene el reloj**, así que `exports_hcpu.tsv` es válido.
- Los símbolos que importa la esfera retro y que no exporta el firmware (`gui_lib_dl_watch_register`, `HAL_GetTick`, `share_get_setting_time`) los resuelve `dlmodule_symbol_find`. Primero busca en RTMSymTab y, si no encuentra el nombre, llama a un resolvedor externo registrado (`dlmodule_ex_sym_resolver`). Lo más probable es que ese resolvedor sea la librería que vive en `/dyn/gui_tool/tool_wf/`, dentro del almacenamiento del reloj. El visor no la necesita.
- Las rutas `qjs_app`/`qjs_wf` son restos: QuickJS no está compilado en el firmware.

## Ubicación (firmware v1099)
- **Direcciones por versión** (los offsets +0xB4/+0xB8/+0xC0 son iguales en ambas):
  | versión | tabla de comandos BLE | handler 0x30 | getter | estructura |
  |---|---|---|---|---|
  | v1099 | 0x10273D38 | 0x1016C094 | 0x10112FF0 | 0x20054368 |
  | v1102 | 0x102753CC | 0x1016D1A0 | 0x10113EA8 | 0x200543F8 |
  El visor reconoce las dos versiones; con cualquier otra no muestra posición.
- **Ubicación del teléfono (ya utilizable), detalle con direcciones de la v1099:** la tabla de comandos BLE en 0x10273D38 está formada por pares `{handler, id}`. El comando **0x30** lo atiende 0x1016C094, que guarda la lat/lon recibida (texto `%d.%06d` convertido a `double`) en la estructura global **0x20054368**: `+0xB8` latitud, `+0xC0` longitud y `+0xB4` marca de tiempo. El getter 0x10112FF0 se reduce a `ldr r0,=0x20054368; bx lr`, y el visor comprueba esos bytes antes de leer. Falta saber cuándo envía Mibro Fit el comando 0x30 (¿al sincronizar el clima?).
- **GPS propio (por confirmar):** el lector NMEA (0x101A7BA8) reserva un contexto de 0x34B0 B y guarda el puntero en `*(0x20049768)`. En `+0x3C` hay una máscara de bits; el bit 4 corresponde a la velocidad (`+0x58`, float) y el bit 8 al rumbo (`+0x5C`, float). El diseño es el del `GpsLocation` del lector NMEA de Android, lo que sugiere lat y lon como `double` en +0x40/+0x48 (bit 1). **No está verificado.** Hay que comprobarlo con una esfera de diagnóstico durante un deporte al aire libre.
- El chip GNSS usa un protocolo propietario (`COM1`, `FWVer`, frases `GNR`/`BDR`). El driver está alrededor de 0x101E0300.
- Herramienta: `firmware/xref.py "cadena"` lista el código que usa una cadena.

## Instalación (Mibro Fit 1.6.19, decompilado con jadx en `firmware/datos/apk/jadx`)
- Para "Mibro Watch Lite3 Pro", `assets/appCfg.cfg` define `dial_type 3`, por lo que el envío lo hace `DialPushBiz3`, que usa el SDK oficial de SiFli (`SFWatchfaceFilePushManager.pushWatchfaceFile`). Antes se manda `sendDialReq(platformId, nombre, versión, tamaño_KB*1024)`.
- `DialDetailActivity` decide al pulsar **Instalar**:
  - si la esfera ya está en el reloj (`isStep != 0`), solo cambia a ella (`switchDial`) y no transfiere nada;
  - si no, y `files/DCIM/dial/<id>_2_dial.bin` existe, lo envía **sin descargar ni verificar ningún hash**;
  - si la transferencia falla, **borra el archivo de la caché**.
- Herramienta: `empaquetado/empaquetar_dial.py` (separar, unir, crear `.dsc`). Con la esfera retro, la ida y vuelta da un archivo idéntico byte a byte.

### Cómo y cuándo manda el teléfono su ubicación (8 de diciembre de 2026)
- **App (Mibro Fit 1.6.19):** `DeviceOrderBiz2.sendPhoneLocation(lat, lon)` manda la orden 78 (0x4E) con 22 bytes:
  - `88 01 | 4E 00 | u32 tiempo UTC | lon (i16 grados + u32 |fracción|×1e6) | lat (ídem) | signo lon | signo lat`;
  - el tiempo y el orden lon/lat coinciden con la struct (+0xB4, +0xB8 lon, +0xC0 lat).
- **Cuándo la manda:** solo la llama `DeviceTraceAssistUtils`, cuando el reloj envía la orden 78 con el byte `[4]` a 1. Entonces la app arranca su localización (`LOCATION_TYPE_SPORT_DEVICE_ASSIST`) y reenvía **cada fijación** hasta recibir un 0, perder la conexión BLE o apagarse el Bluetooth.
- **Firmware v1102:**
  - `mbr_ble_gps_send_phone_loc_req(on)` está en **0x1016D888** (no exportada). Si hay conexión, arma `05 88 01 4E 00 <on>` (literal 0x4E018805 en +0x6C) y devuelve 1; si no, devuelve 0.
  - Solo la llama el envoltorio 0x100DE574 (estado en 0x200541F8, bit 0x2000 = pedido), y a este solo lo llama el módulo de deportes (0x1017AB4A…0x1017BAF0).
  - Es decir, **el reloj pide la ubicación del teléfono únicamente durante un deporte con GPS**. Por eso TEL tenía un dato anterior.
  - No se encontró la función equivalente en la v1099 (sus `bl` relativos cambian).

### Brújula del reloj (v1102, funciones EXPORTADAS)
- `mbr_app_sensor_open_mag_from_wface(on)` está en 0x1015FA41 y está pensada para esferas: enciende o apaga el magnetómetro (sensor 5, con 0x100FA2F0 / 0x100F9E94).
- `int mbr_app_sensor_get_compass_data(c[16])` está en 0x1015F9B9. Si el dato es válido (byte +0x1C de 0x2004AAE4), copia 16 B desde 0x2004AAE4+0x20 y devuelve 1:
  - `+0` float azimut en grados;
  - `+0xC` int precisión 0..3.
  - Así lo imprime el propio firmware: `"azimuth: %d\naccuracy: %d"` en 0x10040530, y usa otro color si la precisión es ≤ 2.
- Existe también `mbr_app_sensor_open_baro_from_wface` (barómetro).

### Fuentes del sistema: `lv_ext_set_local_font(obj, tam, color)` (exportada, 0x10124719)
- Se descompone así: `fuente = f_10017e68(tam & 0xFF)`, luego se fija esa fuente de texto y `color` (RGB565).
- `0x10017e68`: si `tam` va de 0 a 11 es un **índice**: 0→16 px, 1→22, 2→26, 3→32, 4→40, 5→56, 6→64, 7→72, 8→18, 9→80, 10→48, 11→32. Si es mayor que 11, se pasa tal cual como tamaño en px.
- `0x1011f3c8(px)` busca en la lista de fuentes FreeType registradas la que tiene ese tamaño. Si no la encuentra, avisa por consola y devuelve la primera. **Solo sirven los tamaños de la tabla; el más chico es 16 px.**

### Por qué siempre sale "dato viejo" (8 de diciembre de 2026, análisis del firmware v1102)
- Después de calibrar la brújula, la esfera muestra "GPS · dato viejo". El log `instalacion_p17.log` muestra que el teléfono **sí atiende** las peticiones: de 14:38 a 14:45, Mibro Fit abre la localización fused 15 veces, pero la cierra entre 0,1 y 20 s después.
- **Tabla de órdenes BLE** en 0x102752F0 (pares id → manejador; hay más entradas cerca, por ejemplo 0x4D → 0x10170591):
  - **0x26 → 0x1016D1A0:** escribe la struct que lee la esfera (`0x200543F8`: lon +0xB8, lat +0xC0, tiempo +0xB4). El tiempo +0xB4 lo pone el propio reloj con `0x1011C2C4()` al recibir la orden. Esa orden no la manda la petición de ubicación: es otra sincronización del teléfono (quizá clima o ciudad). **Por eso el dato es viejo.**
  - **0x4E → 0x1016D4D0** (la ubicación que manda el teléfono tras nuestra petición): arma en la pila `{u32 tiempo, double lon, double lat}` (24 B) y llama `0x1017BC78`.
- **`0x1017BC78`** usa el estado del módulo de deportes `S = 0x200541F8` (u16 banderas F en +0, byte +4, byte +7):
  - **Solo acepta la fijación** si `(F & 0x1003) == 0x1001` (deporte con GPS en curso) y el bit 0 de S+4 es 0.
  - **Si no, la descarta, pone F |= 0x2000 y llama `0x100DE574(0)`, que manda al teléfono la orden de PARAR** (`0x1016D888(0)`). Esto explica las sesiones de localización tan cortas: cada fijación que llega fuera de un deporte corta el envío.
  - **Si la acepta,** y S+7 ≥ 4, guarda el tiempo en S+0x12C. Cuando han pasado ≥ 2 s (bit 0x4000), copia la fijación a **S+0x130** (`0x20054328`: u32 tiempo, double lon, double lat) y avisa al módulo de deportes con `0x1011CC00(5, 13, 0)`.
- `0x1010DD64` devuelve `F & 1` ("¿hay deporte en curso?") y la llaman 4 sitios: 0x100DECDA, 0x100E2AE0, 0x10116676 y 0x1011F6A2.
- **Conclusión:** fuera de un deporte, el reloj no guarda la ubicación que llega del teléfono, sino que corta el envío. Para recibirla, la esfera tendría que hacer que el módulo de deportes crea que hay un deporte con GPS en curso, poniendo las banderas de S mientras está visible, y leer la fijación en S+0x130. Es un experimento con riesgo, porque cambia el estado del firmware en RAM; se deshace al reiniciar.

## Almacenamiento del reloj (8 de diciembre de 2026)
- **Medido con la p10 (8 de diciembre de 2026, 10:10):** `blockLeft` **SÍ es el espacio libre de `/dyn`** en bloques de 2 KiB, medido con la esfera anterior ya borrada.
  - En la p10 dio `blockLeft=7368` = 14,39 MiB. Cuadra con statfs: 14,6 MiB de total menos los 210 KiB de `/dyn/mibro`, lo único que había.
  - En p0–p9 salía siempre 5654 (11,04 MiB) porque se instalaba siempre sobre un reloj sin otra esfera. La "corrección" anterior, que decía que no era el espacio libre, estaba equivocada.
  - Hasta la p9 había unos 3,35 MiB ocupados que ya no están. No se sabe qué eran: quizá un archivo de `ota_res_diff`/`debug` que el sistema borró, o restos de una esfera.
- **Flash NAND con FAT** (elm FatFs sobre "FAL MTD NAND"), dividida en **particiones fijas**. Rutas en el firmware:
  - `/dyn`: esferas (`dynamic_app/watchface`), `gui_tool`, `mibro`, `ota_res_diff`, `debug`;
  - `/images`, `/images_fs/dynamic_bg`, `/fonts`, `/language`;
  - `/music`, `/ring/long`, `/ring/short`;
  - `/nvm`: historial de actividad, pulso, sueño y deportes;
  - `/sys`, `/app_config`, `/ramfs`.
- Desactivar funciones del sistema no agranda `/dyn`: cada partición tiene un tamaño fijo, y cambiarlo exige reflashear el firmware (prohibido sin un volcado de respaldo).
- Dentro de `/dyn`, lo único liberable de forma segura son las **otras esferas instaladas** (borrándolas desde Mibro Fit). `ota_res_diff` y `debug` podrían ocupar espacio, pero borrarlos a mano es arriesgado.
- **Particiones medidas (p10, statfs; libre / total; bloque de 2048 B):**

  | Montaje | Libre / total | Notas |
  |---|---|---|
  | `/` | ?,4 MiB / 24,4 MiB | Comparte FS con `/images`, `/images_fs`, `/fonts`, `/language`, `/ring` y `/app_config`. El primer dígito del libre quedó fuera de pantalla. |
  | `/dyn` | 14,0 MiB / 14,6 MiB | Con la p10 instalada. **Presupuesto real para mapas: unos 13,5 MiB** (la p9 usaba 6,05 MB). |
  | `/music` | 4,2 MiB / 4,4 MiB | |
  | `/nvm` | 332 KiB / 2,6 MiB | |
  | `/sys` | 258 KiB / 304 KiB | |
  | `/ramfs` | 3,0 MiB / 3,4 MiB | En RAM: no persiste, pero hay unos 3 MiB de RAM libres ahí. |

- **Contenido de `/dyn` (p10):** 494 KiB en 9 archivos y 13 carpetas.
  - `mibro`: 210 KiB (1 archivo).
  - `watchface/installer`: 52 KiB (4 archivos).
  - `watchface/wf_30220`: 230 KiB (4 archivos).
  - `gui_tool`, `ota_res_diff` y `debug` están vacías o no existen.

## Formato de las esferas (verificado con wf_50231)
- Estructura del zip: `dyn/dynamic_app/watchface/installer/{wf_N.so, wf_N_res.so, wf_N_tn.bin, wf_N.dsc}` y `dyn/dynamic_app/watchface/wf_N/ezip/*.bin`.
- **CRC:** en todos los archivos (incluido el `.dsc`), los últimos 4 bytes son el CRC-32/MPEG-2 (little-endian) de todo lo anterior. La herramienta es `empaquetado/crc_mpeg2.py`; los 6 archivos de la esfera dan OK.
- Los `.so` son ELF DYN compilados con GCC 8.2.1, ARMv8-M Mainline, FPv5 SP y hard-float.
- **Contrato de entrada** (sacado del desensamblado):
  - `module_init` reserva el gestor de recursos (44 B), carga el idioma y llama a `<registro>()`.
  - `<registro>` llama a `app_clock_register("wf_N", titulo, &ops, 0)`, donde `ops = {create, pause, resume, destroy}`.
  - `create` arma la UI con LVGL 7. `pause` y `resume` paran y relanzan el `lv_task`. `destroy` se desuscribe y libera los datos del usuario.
- `lv_i18n_lang_pack` no lo da el firmware sino `wf_N_res.so`.
- Las imágenes se cargan con `lv_img_set_src(img, "/dyn/dynamic_app/watchface/wf_N/ezip/xxx.bin")`. Cabecera ezip: lv_img_header (4 B) + tamaño (BE).
- El `.dsc` (76 B) contiene los nombres de los archivos y un CRC. El resto de su formato no se ha estudiado.
