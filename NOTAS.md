# Notas técnicas: relojes Mibro

> **Actualización (7 de diciembre de 2026, 23:06):** el Lite3 Pro se está actualizando de **v1099 a v1102**. El OTA nuevo está en `datos/ota_v1102/` (XPAW019, la función de versión devuelve 1102/1101) y el de la v1099 en `datos/ota_v1099/`. `datos/exports_hcpu.tsv` es ahora el de la v1102 (1299 símbolos; frente a la v1099 solo añade `mbr_data_share_get_current_sunrise_info` y `mbr_data_share_get_weather_current_min_max_temp`). Las imágenes desensambladas están en `datos/v1099/` y `datos/v1102/`.
> **Corrección:** la esfera retro 4608 / wf_10076 se descargó **para el GS**, no para el Lite3 Pro. Por eso importa símbolos (`gui_lib_dl_watch_register`…) que no existen en el firmware del Lite3 Pro: es otra plataforma. "Mibro Watch GS" a secas no está en `appCfg.cfg` de Mibro Fit, así que la app usa el valor por defecto `dial_type 1` (`DialPushBiz`, otro protocolo). La prueba p0 se renombró a `pruebas/GS_4608_2_dial_p0.bin` y **no debe enviarse al Lite3 Pro**.

> **Anterior (7 de diciembre de 2026):** el reloj emparejado con el teléfono es el **Mibro Watch Lite3 Pro XXXX**. El OTA en caché (con las cadenas `AW044` y "Mibro Watch Lite3 Pro") y la esfera retro son de ese modelo, **no del GS**. Todo lo de abajo corresponde al Lite3 Pro (466×466, ARMv8-M, el mismo compilador que la esfera de m0tral).

Hallazgos del 7 de diciembre de 2026. Todo sale del OTA que Mibro Fit dejó en caché en el teléfono y de la esfera de ejemplo de m0tral.

## Conexión con el teléfono
- `adb devices` muestra el Redmi (modelo 24117RN76L). La conexión por USB funciona.
- Paquete de Mibro Fit: `com.xiaoxun.xunoversea.mibrofit`.
- Caché del firmware: `/sdcard/Android/data/com.xiaoxun.xunoversea.mibrofit/files/Download/ota/` (`hcpu.bin`, `lcpu.bin`, `lcpu_patch.bin`, `init.bin`, `res.zip`, `eph.txt`). Copia local en `datos/ota/`.
- **Todavía no hay esferas en caché.** Hay que descargar al menos una esfera de la tienda en Mibro Fit y volver a buscar con `find` dentro de la carpeta del paquete.

## Formato del OTA (`*_hcpu.bin`, `*_lcpu.bin`)
- Es una secuencia de paquetes `[SHA-256 de los datos, 32 B][offset destino, uint32 LE][0x800 B de datos]`. Los 1400 hashes del hcpu se comprobaron y todos coinciden.
- Para obtener la imagen lineal: `herramientas/desempaquetar_ota.py` genera `datos/hcpu_lineal.bin`.
- hcpu: base **0x10000000**, SP inicial 0x20046D70, reset 0x100055BD. Desensamblado en `datos/hcpu.dis`.
- La imagen lineal del lcpu no empieza con una tabla de vectores válida (SP=0x8010F3EF), así que su formato es otro y queda pendiente.

## API disponible para un dlmodule
- La tabla `RTMSymTab` está en el offset 0x2B11D8 de la imagen lineal: **1297 símbolos**, todos resueltos. Están en `datos/exports_hcpu.tsv`.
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
- Herramienta: `herramientas/xref.py "cadena"` lista el código que usa una cadena.

## Instalación (Mibro Fit 1.6.19, decompilado con jadx en `datos/apk/jadx`)
- Para "Mibro Watch Lite3 Pro", `assets/appCfg.cfg` define `dial_type 3`, por lo que el envío lo hace `DialPushBiz3`, que usa el SDK oficial de SiFli (`SFWatchfaceFilePushManager.pushWatchfaceFile`). Antes se manda `sendDialReq(platformId, nombre, versión, tamaño_KB*1024)`.
- `DialDetailActivity` decide al pulsar **Instalar**:
  - si la esfera ya está en el reloj (`isStep != 0`), solo cambia a ella (`switchDial`) y no transfiere nada;
  - si no, y `files/DCIM/dial/<id>_2_dial.bin` existe, lo envía **sin descargar ni verificar ningún hash**;
  - si la transferencia falla, **borra el archivo de la caché**.
- Herramienta: `herramientas/empaquetar_dial.py` (separar, unir, crear `.dsc`). Con la esfera retro, la ida y vuelta da un archivo idéntico byte a byte.

### Procedimiento de prueba (antes con la esfera retro 4608, que resultó ser del GS: repetirlo con una esfera descargada para el Lite3 Pro)
1. En Mibro Fit, **borrar la esfera retro del reloj**, para que `isStep` vuelva a 0 y la app transfiera de nuevo.
2. Comprobar que `4608_2_dial.bin` sigue en la caché (si no, volver a descargarlo).
3. `adb push pruebas/4608_2_dial_p0.bin /sdcard/Android/data/com.xiaoxun.xunoversea.mibrofit/files/DCIM/dial/4608_2_dial.bin`
4. Pulsar **Instalar** en la ficha de la esfera retro.
- Copia del original: `datos/esferas/4608_2_dial.bin`.

### Esferas del Lite3 Pro descargadas (7 de diciembre de 2026, 23:08–23:11)
- **41304_1_dial.zip = Step Rhythm Core, `wf_30220`**. Estructura clásica (como la de m0tral): `installer/{dsc, so, _res.so, _tn.bin}` + `wf_30220/ezip/{bg 466×466, hour, min, sec}`. Se registra con `wf_clk_step_rhythm_core_register` → `app_clock_register`. Sus 45 importaciones están todas en la v1102 y sus 8 archivos pasan el CRC. **Es la base para las pruebas.**
- **46141_1_dial.zip = Wild Data, `wf_30432`**. Esfera declarativa: un solo `wf_30432.bin` de 3,4 MB más un `ResId.py` con IDs de recursos, sin `.so`. Usa ZIP64. No sirve como base de código.
- El zip original va en deflate y cada entrada lleva un campo extra de 36 B (NTFS). `herramientas/rearmar_zip.py` copia en crudo las entradas que no cambian (la ida y vuelta es idéntica) y solo recomprime las reemplazadas. ZIP64 no está soportado.
- **Regla de tamaño:** `sendDialReq` anuncia `fileSize_KB_del_servidor * 1024`. Conviene que el zip modificado **no supere** ese tamaño (para 41304: unos 146 KB, es decir 149 504 B).

### Prueba p0 para el Lite3 Pro (lista)
- `pruebas/LITE3_41304_1_dial_p0.zip`: solo cambia `.comment` de `wf_30220.so` (offset 0x3476, fuera de los LOAD que terminan en 0x3470), con su CRC final recalculado. 149 469 B.
1. Que la esfera Step Rhythm Core **no** esté instalada en el reloj (si lo está, borrarla desde Mibro Fit).
2. `adb push pruebas/LITE3_41304_1_dial_p0.zip /sdcard/Android/data/com.xiaoxun.xunoversea.mibrofit/files/DCIM/dial/41304_1_dial.zip`
3. Pulsar Instalar en la ficha de Step Rhythm Core.
4. Si se instala y funciona, el reloj acepta archivos modificados (con CRC correcto). Si falla, la app borra el archivo de la caché: volver a copiar el original desde `datos/esferas/41304_1_dial.zip`.

### Resultado p0 (7 de diciembre de 2026, 23:15) ✅
- Se instaló y funciona normal. Log: `datos/logs/instalacion_p0.log`.
- Se envió nuestro archivo (149 469 B, MD5 de p0), sin volver a descargarlo. **El reloj acepta archivos modificados con el CRC correcto: no hay firma.**
- **Cómo funciona el SDK de SiFli (v2.1.4):** descomprime el zip en `/data/data/<app>/cache/wf` y **escribe cada archivo en el reloj en la ruta que tiene dentro del zip** (`/dyn/...`), en trozos de 4096 B: primero las imágenes y al final el `.so`, el `_res.so` y el `.dsc`. Le pregunta al reloj el espacio libre (`SPACE_RSP`) con las longitudes reales de los archivos y termina con `EntireEndRsp`.
  - Por eso los tiles del mapa pueden ir como archivos sueltos en `/dyn/dynamic_app/watchface/wf_N/...` y cargarse por ruta.
  - ⚠️ Una ruta fuera de la carpeta de la esfera **podría sobrescribir archivos del sistema**. Usar solo `/dyn/dynamic_app/watchface/<nuestro wf>/`.

### p1 (preparada): una pieza del mapa como fondo
- `pruebas/LITE3_41304_1_dial_p1.zip`: el `..._bg.bin` (ezip, cf=1) se reemplaza por la pieza z17 `1_1` del mapa de la UNA, en **RGB565 sin comprimir con la cabecera de LVGL (cf=4)**, de 466×466 (434 320 B con CRC). El zip ocupa 149 504 B, justo el límite anunciado.
- La esfera carga el fondo con `lv_img_set_src(ruta)` y el firmware tiene `lv_img_decoder_built_in_*`, que en principio lee cf=4 desde un archivo.
- Qué se aprende:
  1. si el decodificador lee RGB565 sin comprimir (así no hace falta ezip);
  2. el orden de bytes: si los colores salen raros, regenerar con `--swap`.
- Riesgo esperado: si el decodificador no lo soporta, el fondo debería quedar vacío o negro, no colgarse. El caso de un cuelgue al arrancar no se puede descartar del todo.

### Resultado p1 (7 de diciembre de 2026, 23:22) ✅
- Se instaló y el reloj muestra **el mapa de la UNA de fondo, con colores correctos** (RGB565 little-endian, **sin** `--swap`), y las agujas funcionan. Log: `datos/logs/instalacion_p1.log`.
- **No hace falta ezip:** el decodificador del firmware lee imágenes LVGL cf=4 (RGB565 sin comprimir) desde archivo con `lv_img_set_src(ruta)`.
- El reloj aceptó un archivo de 434 320 B donde el original tenía 75 448 B: el `SPACE_RSP` usa las longitudes reales. El zip seguía en 149 504 B, así que no se ha probado un zip mayor que el tamaño anunciado.
- Transferencia: unos 23 s para 655 KB en total (≈28 KB/s). Las 13 piezas del mapa en RGB565 ocuparían unos 5,6 MB (≈3,5 min). Para el visor convendrá reducirlo (menos piezas, menor resolución o compresión) y averiguar el espacio libre del reloj.
- En la foto no se ven los textos digitales de la esfera (hora y pasos en blanco sobre el mapa claro). Es normal.

### p2 (compilada, 7 de diciembre de 2026): código propio
- Fuente `visor/p2_hola.c`, compilación `make -C visor p2` (Arm GNU Toolchain 15.3), linker script `visor/dlmodule.ld`.
- Contrato copiado de Step Rhythm Core (desensamblado con `herramientas/anotar_so.py`):
  - `create(lv_obj_t **raiz)`: el padre es `*raiz`. Se crea una imagen de fondo con `lv_obj_set_click`, `lv_page_glue_obj` y `lv_obj_set_parent_event` a 1, para que los deslizamientos lleguen al sistema. Devuelve 0.
  - `OPS = {create, pause, resume, destroy}`, 16 B en `.data.rel.ro`.
- La p2 dibuja el fondo con la pieza del mapa de p1 y encima una etiqueta "UNA - p2 / codigo propio OK". Sin `.bss`, sin tareas y sin lectura de memoria fija.
- Forma del `.so` (2 940 B con CRC), igual que el original:
  - solo relocaciones `R_ARM_GLOB_DAT` (23) y `R_ARM_RELATIVE` (4);
  - HASH SysV;
  - 3 encabezados de programa (LOAD RX, LOAD RW, DYNAMIC);
  - entry 0, flags `0x5000400` (hard-float), exporta `module_init`, `module_cleanup` y `_stack`.
  Se comprobó el desensamblado de todas las llamadas.
- Paquete: `pruebas/LITE3_41304_1_dial_p2.zip` (144 420 B), con el `wf_30220_res.so` original (aporta `lv_i18n_lang_pack`).
- ⚠️ Es la primera vez que se ejecuta código nuestro. Tras instalarla, la app activa la esfera (`switchDial`). Si `create` fallara, el reloj podría reiniciarse con esa esfera activa.

### Resultado p2 (7 de diciembre de 2026) ✅
- Se instaló y se ejecutó: aparece el mapa con la etiqueta, y las manecillas desaparecieron (era lo esperado). El texto se ve tenue porque la etiqueta usa el estilo por defecto.
- Después se añadió `SUBALIGN(4)` a `.text`/`.rodata` en `dlmodule.ld`, para que `p_align` sea 4 como en los originales. Por eso la p2 que se compila ahora ya no es idéntica byte a byte a la probada. La probada sigue en `pruebas/LITE3_41304_1_dial_p2.zip` (MD5 744bbf2f8cc53826399a116de5aad89d).

### p3 (compilada, 7 de diciembre de 2026): diagnóstico de ubicación
- Fuente `visor/p3_diag.c`, compilación `make -C visor p3`. `.so` de 4 920 B: 34 GLOB_DAT y 6 RELATIVE, 3 phdrs, `p_align` 4. Se comprobaron en el desensamblado el orden de OPS y todas las llamadas.
- Estado en `dlmodule_get_user_data` (sin `.bss`). `resume` crea un `lv_task` de 1 s, `pause` lo borra y `destroy` libera los datos del usuario.
- Identifica el firmware leyendo los bytes del getter de ubicación (`0x4800 0x4770` y el literal de la struct) y el prólogo de la función init NMEA (`b5b0 4d10` y el literal `0x20049764` en +0x44). Si el firmware no coincide, solo muestra "fw desconocido".
- Lecturas protegidas: un puntero solo se usa si está alineado a 4 y cae en SRAM (0x2000_0000–0x2010_0000) o en PSRAM (0x6000_0000–0x6100_0000). Solo lee, nunca escribe.
- Pantalla: etiqueta amarilla sobre fondo negro semiopaco que muestra:
  - firmware y contador;
  - TEL lat/lon/timestamp (struct+0xC0/+0xB8/+0xB4; ver la corrección en el resultado);
  - contexto NMEA (`*(0x20049764+4)`) con sus flags (+0x3C);
  - GPS lat/lon (+0x40/+0x48) y alt, velocidad, rumbo y precisión;
  - volcado hex de ctx+0x38..+0x67.
- Paquete: `pruebas/LITE3_41304_1_dial_p3.zip` (145 726 B ≤ 149 504; MD5 de1d064505129e2a3813fd3e517005c8). Todos los CRC dan OK.
- Uso: primero con el reloj en reposo, para ver si TEL tiene datos del teléfono. Luego al aire libre, con un deporte con GPS activo, para validar los offsets NMEA.

### Resultado p3 (7 de diciembre de 2026, 23:52) ✅
- Se instaló y se ejecutó. Detectó **fw v1102**, el contador avanza y no hubo reinicios. Log: `datos/logs/instalacion_p3.log`.
  - Transferencia: 8 archivos en unos 16 s (de `SPACE_RSP` a `EntireEndRsp`), con `blockLength=2048` y `maxDataLen=10240`. Es más rápido que los 28 KB/s estimados antes.
- **Ubicación del teléfono: funciona sin GPS ni deporte.** El teléfono ya le había mandado al reloj una ubicación válida de Costa Rica.
  - **Corrección:** `+0xB8` es la **longitud** y `+0xC0` la **latitud**; antes estaban al revés. Ya se corrigió en `wf_mapa.c` y `p3_diag.c`.
  - `+0xB4` es tiempo Unix en UTC. Mostraba 23:46 hora local, unos minutos antes de mirar la esfera: el teléfono la actualiza solo.
- **NMEA ctx = 0** en reposo: el GPS propio no está encendido (lo esperado). Falta probarlo durante un deporte al aire libre.
- La p3 que se compila ahora (con lat/lon en su orden) ya no es idéntica a la probada (MD5 de1d064505129e2a3813fd3e517005c8). Solo cambia el orden en que se muestran.

### p4 (compilada, 8 de diciembre de 2026): visor de mapa
- Fuente `visor/p4_mapa.c` (sustituye al esqueleto `visor/wf_mapa.c`, que queda obsoleto). Se compila con `make -C visor p4` y se empaqueta con `make -C visor paquete-p4`.
- **Proyección:** `herramientas/cabecera_mapa.py` genera `visor/mapa_una.h` a partir de `manifest.json`. Es Web Mercator linealizada alrededor del centro de cada nivel, con coordenadas enteras en 1e-7°.
  - Error de la linealización: menor que 0,012 px. Coincide con la fórmula exacta en las pruebas hechas en el Mac.
  - Solo usa `__aeabi_dmul`/`__aeabi_d2iz`. La raíz se hace con `vsqrt` (compilado con `-fno-math-errno`).
- **Pantalla:**
  - Con la posición del teléfono dentro del mapa: el mapa se centra en ella (limitado a los bordes) y se dibuja un punto azul. Arriba aparece el nivel y "hace N min" (calculado con `time()`).
  - Sin posición, o con la posición fuera del mapa: el mapa se centra en el campus y se muestra "UNA a X km al <rumbo>".
  - Un toque corto alterna entre z17 y z16 (`LV_EVENT_SHORT_CLICKED`). Las piezas siguen con glue/parent_event, así que los deslizamientos van al sistema.
  - Abajo va la atribución "© OpenStreetMap".
- **Dibujo:** 4 objetos imagen (2×2) que se reposicionan. Una pieza solo se recarga cuando cambia su ruta, y no se redibuja nada si la posición, el nivel y los minutos no cambian. La tarea se ejecuta cada 2 s.
- **Paquete:** `pruebas/LITE3_41304_1_dial_p4.zip`, 1 010 254 B, MD5 fc5960190e3e87f51bac11fc972949aa.
  - Contiene la esfera original con su fondo original y nuestro `.so` (6 616 B: 45 GLOB_DAT y 4 RELATIVE).
  - Añade 13 piezas `ezip/m<z>_<col>_<fila>.bin` (RGB565 cf=4 con CRC). `rearmar_zip.py` ahora acepta `+RUTA=archivo` para añadir entradas.
  - En el reloj ocupa unos 5,9 MB descomprimido.
- **Espacio:** la respuesta de inicio del SDK dice `blockLength=2048, blockLeft=5654`, unos 11,6 MB libres con la p3 instalada. El reloj comprueba el espacio (`SPACE_RSP`) antes de recibir.
- ⚠️ **Lo nuevo y no probado:**
  - Un zip unas 7 veces mayor que el tamaño anunciado por `sendDialReq`. Si se rechaza, la transferencia falla y la app borra la caché.
  - Unos 2,5 min de transferencia.
  - Archivos nuevos dentro de `ezip/`.
  - `lv_obj_create` como marcador, eventos de toque y `time()`.

### Resultado p4 (8 de diciembre de 2026, 00:09) ✅
- Se instaló y funciona. Log: `datos/logs/instalacion_p4.log`.
- **Transferencia:** el zip de 1 MB, unas 7 veces el tamaño anunciado, se aceptó sin problemas.
  - Pasaron 21 archivos (5,9 MB) en 118 s (de `SPACE_RSP` a `EntireEndRsp`), unos 50 KB/s.
  - El aviso "蓝牙断开了" que aparece después es el cierre normal de la conexión del SDK (status=0).
  - `blockLeft=5654` salió igual que en la p3, también con la esfera borrada antes, así que es coherente con que sea el espacio libre.
- **Funciona en el reloj:**
  - las piezas sueltas por ruta y la composición 2×2 sin costuras visibles (en z17 la ventana cruza 4 piezas);
  - las etiquetas con estilo;
  - el toque corto para cambiar de nivel (se vieron z16 y z17);
  - el aviso "fuera del mapa / UNA a 9.1 km al NO", que coincide con el cálculo del Mac.
- **Falta probar:** el punto azul dentro del campus y "hace N min" (`time()`), que solo se ven con la posición dentro del mapa.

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

### p5 (compilada, 8 de diciembre de 2026): mapa de Plaza Víquez + petición de ubicación
- **Mapa** `mapas/plaza_viquez` ("Plaza Viquez"): bbox -84.0806 9.9193 -84.0726 9.9273.
  - z16: 2×2 piezas en RGB565.
  - z17: 2×3 piezas con **paleta de 256 colores** (`LV_IMG_CF_INDEXED_8BIT`, cf=10: 256 × BGRA y luego un índice por píxel; 218 188 B por pieza, la mitad). Esto **no está probado**: si z17 sale en blanco, el decodificador no lo acepta desde archivo.
  - `generar_tiles.py` acepta ahora `--indexado Z...` y `--nombre`. `cabecera_mapa.py` emite `MAPA_NOMBRE`.
- **Fuente** `visor/p5_mapa.c` (derivada de p4):
  - En `resume` llama `pedir(1)`, y cada 60 s mientras no lleguen datos de menos de 20 s. En `pause` llama `pedir(0)`.
  - Solo hace la llamada si la struct es la de la v1102 y si coinciden los bytes 0xB570/0x4605 en +0/+2, 0x2006 en +0x14 y el literal en +0x6C. Si no, muestra "fw sin peticion".
  - Si la función devuelve 0, muestra "BLE sin conexion".
  - La antigüedad se muestra en segundos cuando es menor que 2 min.
- **Paquete:** `pruebas/LITE3_41304_1_dial_p5.zip`, 1 082 819 B, MD5 aefade0e2815a6c1778d3971d859cd6f. Son 18 archivos y 3,3 MB descomprimido; todos los CRC dan OK.
- ⚠️ Primera vez que se **llama a una función interna** del firmware. Efecto secundario: mientras la esfera está visible, el teléfono usa su GPS (consume batería). Falta comprobar en logcat que `pause` corta la petición al apagarse la pantalla ("App停止记录手表轨迹").

### Resultado p5 (8 de diciembre de 2026, 00:23) ✅ (con un fallo menor)
- Se instaló en unos 81 s. Log: `datos/logs/instalacion_p5.log`.
- **Mapa de Plaza Víquez:** se ve el punto azul en la posición del teléfono, en z16 y en z17.
- **La paleta de 256 colores (cf=10) funciona leída desde archivo.** Se ve igual que RGB565 y ocupa la mitad. Se puede usar para todas las piezas.
- **La petición de ubicación funciona.** Cada vez que la esfera se hace visible, la app registra una petición de ubicación "fused" (BALANCED, cada 3 s) y escribe al reloj un paquete de 22 B (`onWriteCharacteristic ... length=22`). Cuando la esfera se pausa, la app la quita.
  - Escrituras de 22 B: 00:23:37, 00:24:07, 00:26:01, 00:26:37, 00:28:58, 00:29:28 y 00:30:40, en ventanas de 0,1 a 10 s que coinciden con la pantalla encendida.
  - Es decir: `pause` corta la petición al apagarse la pantalla, así que el teléfono no queda con el GPS encendido. Normalmente llega una fijación por cada vez que se enciende la pantalla.
  - La app no deja nada en logcat para esto (`XunLogUtil` no escribe ahí). Se vio por `LocationManagerService` y `BtGatt`.
- ❌ **Nunca apareció "hace N s"**, porque `time()` no es comparable con el tiempo UTC del teléfono (quizá es hora local, o devuelve otra cosa). La p6 lo corrige.

### p6 (compilada): p5 + antigüedad con `rt_tick_get`
- La antigüedad se mide desde que el reloj ve cambiar el tiempo de la ubicación (`rt_tick_get`, `rt_tick_from_millisecond(1000)` = ticks/s). Un dato anterior a abrir la esfera se marca como "(dato viejo)".
- Muestra `dt = time() - tiempo_tel` para averiguar qué devuelve `time()`. Si sale ≈ -21600, es hora local (UTC-6).
- Paquete: `pruebas/LITE3_41304_1_dial_p6.zip`, 1 082 984 B, MD5 12f6c91b73318fda6be0a7245bfd66ca. Todos los CRC dan OK.

### Resultado p6 (8 de diciembre de 2026, 00:36) ✅
- Se instaló en unos 98 s. Log: `datos/logs/instalacion_p6.log`. Muestra "hace 4 s" / "hace 8 s": la antigüedad con `rt_tick_get` funciona.
- **`dt = -21596 s`: `time()` del reloj da la hora LOCAL (UTC-6)**, no UTC. Las marcas de la app son UTC. Para comparar, hay que sumar el huso o usar `rt_tick_get`.
- **Cada petición trae una sola ubicación.**
  - La app pide actualizaciones continuas: `SystemLocationClientImpl` con `isOnce=false` para `SPORT_DEVICE_ASSIST`, cada 3 s y a 0 m.
  - Pero la petición se quita entre 30 y 350 ms después de cada escritura de 22 B. Pasó en p5 (00:24:07.376 → .404, 00:29:28.557 → .911) y en p6 (00:36:43.370 → .409).
  - Lo más probable es que el firmware mande el 0 al recibir la ubicación cuando no hay deporte en curso.
  - Consecuencia: la frecuencia la marca la esfera. Con p5/p6 hay una ubicación al encender la pantalla y otra cada 60 s. Para seguir el movimiento, hay que volver a pedir cada pocos segundos.

### p7 (compilada, 8 de diciembre de 2026): varios mapas + seguimiento
- **Mapas regenerados** (desde la caché de OSM, sin descargas nuevas) con **paleta de 256 colores en todos los niveles**: `mapas/una_omar_dengo` (nombre "UNA") y `mapas/plaza_viquez`.
  - ⚠️ Desde ahora `make paquete-p4/p5/p6` generaría piezas con paleta. Los paquetes probados están en `pruebas/`.
- **`cabecera_mapa.py --multi`** genera `visor/mapas_p7.h` con `NIVELES_i[]` y `MAPAS[]` (`mapa_t`: nombre, letra, niveles, centro, m/1e-7° de lon). El mapa i usa las piezas `ezip/<letra><z>_<col>_<fila>.bin` (letra a, b…).
- **Fuente `visor/p7_mapa.c`:**
  - Usa el primer mapa que contenga la posición en algún nivel; si ninguno la contiene, el más cercano, con el aviso "fuera del mapa / <nombre> a X km al <rumbo>". Al cambiar de mapa se pasa al nivel más detallado.
  - Vuelve a pedir la ubicación cada 8 s mientras la esfera está visible, si la última tiene 6 s o más. `pause` manda el 0.
  - La antigüedad se mide solo con `rt_tick_get`; se quitó la línea `dt`. Arriba se muestra "<mapa> z<n>" y "hace N s".
  - Probado en el Mac: Plaza Víquez → dentro de "Plaza Viquez"; 10.0, -84.11 → dentro de "UNA"; puntos intermedios → el mapa más cercano.
- **Paquete:** `pruebas/LITE3_41304_1_dial_p7.zip`, 1 651 975 B, MD5 ac9fcb74bddb8a0290280eb386be62a2.
  - 31 archivos (23 piezas de 218 188 B), 5,3 MB en el reloj. Todos los CRC dan OK.
  - `.so` de 47 GLOB_DAT y 8 RELATIVE (OPS, `MAPAS` → nombres y niveles), sin `.bss`.

### Brújula del reloj (v1102, funciones EXPORTADAS)
- `mbr_app_sensor_open_mag_from_wface(on)` está en 0x1015FA41 y está pensada para esferas: enciende o apaga el magnetómetro (sensor 5, con 0x100FA2F0 / 0x100F9E94).
- `int mbr_app_sensor_get_compass_data(c[16])` está en 0x1015F9B9. Si el dato es válido (byte +0x1C de 0x2004AAE4), copia 16 B desde 0x2004AAE4+0x20 y devuelve 1:
  - `+0` float azimut en grados;
  - `+0xC` int precisión 0..3.
  - Así lo imprime el propio firmware: `"azimuth: %d\naccuracy: %d"` en 0x10040530, y usa otro color si la precisión es ≤ 2.
- Existe también `mbr_app_sensor_open_baro_from_wface` (barómetro).

### p8 (compilada, 8 de diciembre de 2026): solo Plaza Víquez + flecha con brújula
- Se quitó el mapa de la UNA (`MAPAS_p8` = solo `mapas/plaza_viquez`; sus piezas pasan a ser `a16_*`/`a17_*`). Los archivos de la UNA siguen en `mapas/` porque los paquetes p1–p7 dependen de ellos.
- **Flecha estilo minimapa:** `herramientas/flecha.py` genera `visor/flecha.h`, un chevron azul con borde blanco y sombra de 44×44, en `LV_IMG_CF_TRUE_COLOR_ALPHA` (RGB565 LE + alfa, 5 808 B) como `lv_img_dsc_t` dentro del `.so`.
  - Va incrustada porque LVGL 7 solo rota imágenes completas en memoria.
  - La flecha gira con `lv_img_set_angle` y el pivote en el centro; el mapa queda con el norte arriba.
- **Fuente `visor/p8_mapa.c`** (derivada de p7):
  - La tarea corre cada 250 ms: lee la brújula y gira la flecha si el cambio es mayor de 1,5°. Cada 2 s actualiza posición, texto y petición.
  - Magnetómetro encendido en `resume` y apagado en `pause`.
  - Sin datos de brújula se dibuja el punto azul. Con precisión ≤ 1 se muestra "calibra la brujula".
- **Paquete:** `pruebas/LITE3_41304_1_dial_p8.zip`, 983 273 B, MD5 3108d8d027ff4e7dd8455deb403c7ed4. Son 18 archivos (2,5 MB en el reloj) y todos los CRC dan OK. El `.so` ocupa 14 056 B.
- **Sin probar:** imagen con alfa rotada en este LVGL, comportamiento del magnetómetro abierto desde una esfera, y si el azimut necesita corrección de declinación (en Costa Rica es de unos -1°, despreciable).

### Resultado p8 (8 de diciembre de 2026, 08:54) ✅
- Se instaló en 77 s. Log: `datos/logs/instalacion_p8.log`, sin cierres ni ANR de la app.
- **La flecha gira con la brújula:** la imagen ARGB incrustada se rota bien con `lv_img_set_angle`, y `mbr_app_sensor_open_mag_from_wface` + `get_compass_data` funcionan desde una esfera.
- **Peticiones de ubicación:** entre 08:54 y 08:57 hubo 15 peticiones, cada 8 a 12 s mientras la esfera estaba visible, y 8 escrituras de 22 B.
  - Cuando no llega ninguna ubicación, la petición se cierra a los 10 s, quizá por un tiempo límite del firmware.
  - Con el teléfono quieto, el proveedor "fused" (BALANCED) entregó ubicaciones nuevas más o menos cada 30 s (08:56:34, 08:57:04, 08:57:34).
  - Es decir: en reposo, la posición se refresca cada ~30 s. Al moverse debería ser más rápido; falta probarlo.

### p9 (compilada, 8 de diciembre de 2026): z17 + z18 y cono de visión
- **Mapa `mapas/viquez_cerca`** ("Plaza Viquez"), mismo bbox que `plaza_viquez`, con paleta de 256 colores en todo. **Se quitó z16.**
  - z17: 2×3 piezas.
  - z18: 4×5 piezas (88 tiles de OSM descargados a 1/s y guardados en la caché).
  - La esfera empieza en z18; un toque alterna entre z17 y z18. En el Mac, la posición del teléfono cae dentro en los dos niveles (z18 px 1004,1210).
- **Cono de visión:** `flecha.py --cono 70 --radio 85` (alfa 190 junto a la flecha, degradado `(1-r/R)^0.6`) genera `visor/flecha_cono.h`, una sola imagen ARGB de 170×170 (86 700 B) con el cono debajo de la flecha. Gira entera con la brújula. Vista previa a escala real revisada sobre una pieza de z18.
- **Fuente `visor/p9_mapa.c`** (p8 con `mapas_p9.h` y `flecha_cono.h`). `.so` de 94 948 B (LOAD RX 0x16EDC), sin `.bss`.
- **Paquete:** `pruebas/LITE3_41304_1_dial_p9.zip`, 1 753 250 B, MD5 34b0b6dc46ec21ea31cd552f1e1d4222. Son 34 archivos (26 piezas) y 6,05 MB en el reloj. Todos los CRC dan OK.
- ⚠️ **Sin probar:** un `.so` de 95 KB (antes 14 KB) y el costo de rotar una imagen de 170×170 sobre piezas leídas de archivo, en lo que respecta a fluidez y batería.

### Resultado p9 (8 de diciembre de 2026, 09:23) ✅
- Se instaló en unos 3 min (SPACE_RSP 09:20:38 → EntireEndRsp 09:23:38). Log: `datos/logs/instalacion_p9.log`, sin cierres ni ANR.
- Funcionan los niveles z17/z18 y el cono de visión que gira con la brújula. El `.so` de 95 KB carga sin problemas.

### p10 (compilada, 8 de diciembre de 2026): diagnóstico de almacenamiento (solo lectura)
- **Fuente `visor/p10_almacen.c`.** `.so` de 7 192 B sin `.bss`, con 43 importaciones, todas exportadas (`lv_i18n_lang_pack` viene de `wf_30220_res.so`). El compilador añadió `strlen`/`memset`, que también están exportadas.
- **Paquete:** `pruebas/LITE3_41304_1_dial_p10.zip` (`make paquete-p10`), 146 962 B, MD5 1aeeb7fdfd7067f8421b6ce9335e5d71. Es la esfera original con nuestro `.so` y sin piezas de mapa.
- **Qué hace:**
  1. `statfs()` en `/ /dyn /images /images_fs /fonts /language /music /ring /nvm /sys /app_config /ramfs`, una por ciclo. Muestra libre / total y el tamaño de bloque. Las particiones con los mismos números se marcan `= /otra`.
  2. Recorre `/dyn` entero con `opendir`/`readdir`, pocas entradas por ciclo de 40 ms. El tamaño sale de `open` + `lseek(fin)` + `close`. Suma por carpeta de primer nivel y por cada esfera de `dynamic_app/watchface/<id>`.
  3. Un toque cambia de vista: particiones → `/dyn` por carpeta → esferas. También escribe todo con `rt_kprintf`, que va a la consola del reloj y no al logcat.
- **Firmas verificadas en el desensamblado:**
  - `statfs` (0x101d9c11) llama a `dfs_statfs` (0x10121670), que hace `fs->ops->statfs(fs, buf)`; `buf` = {`f_bsize`, `f_blocks`, `f_bfree`, …}.
  - `readdir` avanza con `ldrh [dirent+2]`, así que `dirent` = {u8 `d_type`, u8 `d_namlen`, u16 `d_reclen`, `d_name`}.
- **Qué hay que leer en la foto:** el libre de `/dyn`, que es el límite real para mapas, y cuánto ocupan las otras esferas instaladas.

### Resultado p10 (8 de diciembre de 2026, 10:10) ✅
- Se instaló en 19 s (290 KB, entireStart 10:09:43 → EntireEndRsp 10:10:02). Log: `datos/logs/instalacion_p10.log`, sin cierres ni ANR.
- `statfs`, `opendir`, `readdir`, `open` y `lseek` funcionan desde una esfera. Los resultados están en "Almacenamiento del reloj".
- Fallo menor: la vista de particiones no cabe en la pantalla redonda, y se cortan el título y la línea de `/`.

### Escalera de pruebas
- ~~p0~~ hecho ✅
- ~~p1: cambio visible~~ hecho: fondo = pieza del mapa ✅
- ~~p2: esfera propia mínima~~ hecho ✅
- ~~p3: diagnóstico de ubicación~~ hecho ✅ (teléfono OK; GPS propio pendiente de prueba al aire libre)
- ~~p4: visor de mapa~~ hecho ✅ (falta verlo con la posición dentro del campus)
- ~~p5: Plaza Víquez, paleta de 256 colores y petición de ubicación~~ hecho ✅ (la antigüedad no se mostraba)
- ~~p6: antigüedad con `rt_tick_get` + diagnóstico de `time()`~~ hecho ✅ (`time()` = hora local; una ubicación por petición)
- p7: UNA + Plaza Víquez con paleta, petición cada 8 s. Instalada OK; el seguimiento en movimiento queda sin probar.
- ~~p8: solo Plaza Víquez + flecha orientada por la brújula~~ hecho ✅
- ~~p9: z17 + z18 y cono de visión~~ hecho ✅
- ~~p10: diagnóstico de almacenamiento~~ hecho ✅ (`/dyn` = 14,6 MiB, con 14,0 libres)
- ~~p11: mapa vectorial de toda la GAM dibujado en el reloj~~ hecho ✅ (193 ms por vista en z17, 123 KB de RAM libre)
- ~~p12: p11 + nombres de calles~~ hecho ✅
- ~~p13: p12 + puntos de interés con íconos~~ hecho ✅ (z17: 215 + 193 ms)
- ~~p14: solo z17/z18 + 14 tipos de puntos de interés con íconos Maki/Temaki~~ hecho ✅ (z17: 215 + 70 ms)
- ~~p15: letra de 16 px y más puntos de interés~~ hecho ✅ (el usuario confirma que las letras se ven bien y se leen)
- ~~p16: tema "Póster turquesa" diseñado en Figma (paleta, anchos, rayado de cuadras, flecha e íconos)~~ instalada ✅ (z17: 183 + 72 ms)
- ~~p17: la hora arriba, como en Figma; el diagnóstico pasa a la consola~~ instalada ✅
- ~~p18: ubicación en vivo con el modo deporte del firmware (experimento, solo en el Lite3 Pro)~~ funciona ✅ ("GPS · hace 3 s"); p18b corrige la antigüedad ✅
- ~~p19: más rápida (archivos abiertos, caché de nombres, fijación cada 250 ms) + tiempos en pantalla~~ instalada ✅ (z17: d121, dec96, lv83)
- ~~p20: dibujo indexado por clase (sin regenerar el mapa) + flecha sin antialias~~ instalada ✅ (z18: d65 → 28 ms)
- ~~p21: cono más corto (radio 60) + redibujo cada 12 px~~ instalada ✅ (fl 42 → 24 ms)
- ~~p22: versión estable = p21 sin la línea de diagnóstico~~ instalada ✅
- ~~p23: versión estable = p22 sin el texto "© OpenStreetMap" en pantalla~~ instalada ✅
- **p24: VERSIÓN ESTABLE** = p23 que arranca en la última ubicación conocida y en z18 — instalada (z18 ✅; falta probar el arranque fuera de casa)
- ~~p25: mapa que gira con la brújula (rumbo hacia arriba, como un minimapa)~~ instalada ✅ (saltos de 8° muy bruscos)
- ~~p26: versión estable = p25 con el giro animado (pasos chicos cada 30 ms mientras gira)~~ instalada ✅
- ~~p27: versión estable = p26 con la posición a 2/3 de la pantalla, flecha atenuada con dato viejo y tema oscuro amarillo~~ instalada ✅
- ~~p28: p27 con "lo más cercano" (tocar el recuadro de la hora) y tema plano azul~~ instalada; el usuario pidió quitar la función
- **p29: VERSIÓN ESTABLE** = p27 con el tema oscuro gris (sin lo más cercano) — instalada ✅ (falta probar fuera de casa el arranque en el último punto, desde p24)

### Resultado p14 (8 de diciembre de 2026, 12:57) ✅
- Se instaló en 2 min 21 s (4,49 MB), sin errores. Log: `datos/logs/instalacion_p14.log`.
- Foto en z17: íconos nuevos de pan, carrito, restaurante y escuela. Tarda 215 ms en dibujar y 70 ms en nombres + íconos.
- **Pedidos del usuario:**
  - No aparecen todos los puntos de interés.
  - Hay que achicar la letra de los nombres de calles.

### Fuentes del sistema: `lv_ext_set_local_font(obj, tam, color)` (exportada, 0x10124719)
- Se descompone así: `fuente = f_10017e68(tam & 0xFF)`, luego se fija esa fuente de texto y `color` (RGB565).
- `0x10017e68`: si `tam` va de 0 a 11 es un **índice**: 0→16 px, 1→22, 2→26, 3→32, 4→40, 5→56, 6→64, 7→72, 8→18, 9→80, 10→48, 11→32. Si es mayor que 11, se pasa tal cual como tamaño en px.
- `0x1011f3c8(px)` busca en la lista de fuentes FreeType registradas la que tiene ese tamaño. Si no la encuentra, avisa por consola y devuelve la primera. **Solo sirven los tamaños de la tabla; el más chico es 16 px.**

## Diseño en Figma (8 de diciembre de 2026)
- Archivo de Figma "Mapa reloj – temas" (en los borradores del usuario). Copia en el repositorio: `diseno/` (`temas.json` con los valores de las variables, `pantallas/*.png` con las 10 pantallas).
- Colección de variables "Mapa", un modo por tema (10, el máximo del plan Pro): Claro, Oscuro (rojo), Plano claro, Plano azul, Oscuro amarillo, morado, verde y gris, Póster rojo y Póster turquesa.
  - `mapa/*` = colores 0–13 de la paleta del búfer del mapa (`mapa/textura` = 13, rayado de las cuadras; igual al fondo = sin rayado).
  - `capa/*` = colores de las capas LVGL (rótulos, flecha, íconos); `ancho/*` = ancho de línea a z17.
- Geometría real para Figma: `make svg-viquez` (`visor/host_svg.c`) exporta la vista de Plaza Víquez z17 como trazados SVG en px de pantalla, con rótulos e íconos tal como los coloca la esfera.
- Del diseño al código: `herramientas/temas_figma.py --tema <tema>` genera `visor/tema_<tema>.h` (VM_COLORES, VM_ETAPAS, TEMA_*). Los anchos de z15/z16/z18 se escalan desde z17 (×0,4, ×0,65, ×1,5). Si el borde de una vía es del mismo color que el relleno, su etapa se omite.
- Para actualizar: cambiar en Figma, volver a exportar las variables a `diseno/temas.json` y recompilar.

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

### p18 (compilada, 8 de diciembre de 2026): ubicación en vivo, EXPERIMENTO
- **Prueba previa del usuario:** con un deporte con GPS abierto en el reloj, la esfera tampoco recibe la ubicación (el deporte en segundo plano no sirve). Por eso se hace el experimento.
- **Qué hace `visor/p18_gps.c`** (p17 + modo deporte): al mostrarse la esfera (`resume`), guarda F, S+4 y S+7 del módulo de deportes (`S = 0x200541F8`) y pone lo que exige `0x1017BC78` para aceptar la fijación:
  - F |= 0x1001 (deporte con GPS) | 0x4000 (ya pasaron 2 s: copia cada fijación) | 0x80 (aviso de "GPS listo" ya dado);
  - F &= ~(0x2 | 0x2000); S+4 bit 0 = 0; S+7 ≥ 4.
  - Al ocultarse (`pause`/`destroy`): pide parar al teléfono y restaura los tres valores guardados.
  - Cada 2 s comprueba que las banderas sigan puestas y, si el firmware quitó alguna, las vuelve a poner (se cuentan en la consola como "reactivaciones").
  - Los cambios en RAM se hacen con interrupciones desactivadas (`rt_hw_interrupt_disable`/`enable`, exportadas), porque la orden BLE llega en otro hilo.
- **Lectura:** la posición sale de S+0x130 (u32 tiempo, relleno, double +8, double +16) cuando S+0x12C (rt_tick de la última fijación aceptada) cambia respecto del valor al activar. La antigüedad se mide con ese tick. No está confirmado qué double es lon y cuál lat: el manejador 0x4E escribe la 1.ª coordenada del mensaje en +16. Se usa el orden que queda más cerca del centro del mapa. Si no hay fijación nueva, se usa como antes la struct de la orden 0x26.
- **Qué más hace el firmware con cada fijación aceptada** (revisado en el desensamblado):
  - `0x1011CC00(5, 13, 0)` = mensaje al servicio de deportes; el despachador está en 0x1017A744 y el caso 13 en 0x1017A924.
  - Ese caso necesita F & 0x1000. Si 0x4000 está puesto y 0x80 no, pone 0x80 y llama `0x10122A64(3)` → `0x100F55C0(0,3,1)`, probablemente vibración. **Por eso p18 pone 0x80 desde el principio.**
  - Luego manda el mensaje de interfaz 0xA74E con lat/lon (`0x10119E28`), toma el mutex S+0x9C (`rt_mutex_take` con espera infinita), llama hasta 4 callbacks registrados en S+0x148..0x154 y suelta el mutex.
  - **Salvaguarda:** `rt_mutex_take` comprueba que el tipo del objeto (byte +20, RT_NAME_MAX = 20) sea 3, y si no lo es se cuelga. Por eso p18 solo activa el modo si `S+0x9C+20 & 0x7F == 3`; si no, muestra "GPS · sin acceso".
  - Firmas comprobadas antes de tocar nada: el inicio de 0x1017BC78 y de 0x1017A924, y los literales `0x200541F8` en 0x1017BD00, 0x1010DD70 y 0x1017AE1C.
- **Riesgos mientras la esfera está visible** (todo en RAM; se arregla reiniciando):
  - `0x1010DD64` ("¿deporte en curso?") devuelve 1. Lo usan cuatro sitios:
    - 0x100DECDA: un estado que se informa, quizá al teléfono;
    - 0x100E2AE0: una bandera 0x10 de notificaciones;
    - 0x10116676: la ruta de "sleep_mode", que mandaría `(5,5,1)` al servicio de deportes;
    - 0x1011F6A2: el apagado, que espera hasta 1 s a que termine el deporte.
  - El mensaje 0xA74E a la interfaz, cuyo efecto con la esfera en primer plano no conocemos.
- **Línea de estado nueva:**
  - "GPS · esperando": el modo está activo pero no ha llegado ninguna fijación;
  - "GPS · sin acceso": las firmas o el mutex no cuadran;
  - "GPS · hace N s": la fijación es nueva.
- **Paquete:** `pruebas/LITE3_41304_1_dial_p18.zip`, 3 392 603 B, MD5 de9d60fb0244e6c26e332444784b11e7 (tema Póster turquesa). `.so` de 130 980 B. Sus únicas importaciones nuevas son `rt_hw_interrupt_disable` y `rt_hw_interrupt_enable`, las dos exportadas.
- **Qué mirar en la prueba:**
  - si sale "hace N s" y se renueva sola (en el log: escrituras de 22 B cada ~3 s y la localización del teléfono abierta mientras se ve la esfera);
  - si el punto queda en el sitio correcto (orden lon/lat);
  - si vibra;
  - si al salir de la esfera el reloj sigue normal (notificaciones, menú y deportes).

### Resultado p29 (8 de diciembre de 2026, 23:05) ✅
- Se instaló en 2 min 18 s (entireStart 23:03:28 → EntireEndRsp 23:05:46, 29 archivos), sin errores ni ANR. Log: `datos/logs/instalacion_p29.log`.
- El usuario confirma que **todo funciona**. **p29 es la versión estable actual.**

### p29 (compilada, 8 de diciembre de 2026): p27 con tema oscuro gris
- **Resultado p28:** se instaló en 2 min 23 s (entireStart 22:53:12 → EntireEndRsp 22:55:35, 30 archivos), sin errores ni ANR. Log: `datos/logs/instalacion_p28.log`. El usuario pide **quitar la función de lo más cercano** (búsqueda, tercera línea y marcador) y cambiar el tema a oscuro gris.
- **`visor/p29_gris.c`** = `p27_adelante.c` con otro nombre; tema `oscuro_gris` (`T29` en el Makefile). `p28_cercano.c` y `herramientas/indice_poi.py` se conservan por si se retoma la idea.
- **Makefile:** los paquetes copian solo `v_NNN.bin`, `v_idx.bin` y `v_nom.bin` (más `EXTRA_<pN>`; solo p28 lleva `v_poi.bin`). El zip de p29 tiene los mismos 38 archivos que el de p27.
- **Paquete:** `pruebas/LITE3_41304_1_dial_p29.zip`, 3 393 254 B, MD5 01d618371e7597c6b8bb34a441d0c548, `.so` de 89 596 B (63 importaciones), sin avisos al compilar.

### p28 (compilada, 8 de diciembre de 2026): lo más cercano + tema plano azul
- **Pedido del usuario:** la sugerencia 5 (lo más cercano) y cambiar al tema azul (`plano_azul`).
- **Uso:** tocar el recuadro de la hora cambia lo que se busca: apagado → Parada → Súper → Pulpería → Comida (restaurante + comida rápida) → Café → Salud (hospital + clínica) → apagado. Se descartó el toque largo porque en los relojes suele abrir el selector de esferas. Tocar el mapa sigue cambiando el zoom.
  - El recuadro gana una tercera línea: "Parada · 180 m", "Parada · 1,2 km", "· no hay cerca" (nada a 20 km) o "· buscando" (sin ubicación).
  - **Marcador:** el ícono del lugar dentro de un círculo del color de acento. Va sobre el lugar si cae a menos de 196 px del centro de la pantalla; si no, en ese borde, en su dirección. Se recoloca en cada redibujo (también en cada cuadro del giro).
  - No hay farmacias en los datos (los 14 tipos son los de `TIPOS_POI`).
- **Datos: `ezip/v_poi.bin`** (`herramientas/indice_poi.py`, nuevo). Se saca de las celdas de detalle del mapa ya generado, sin volver a procesar OSM:
  - Cabecera "VPOI", versión 1, 14 tipos, f32 metros por unidad z20 (0,1470 en la latitud del centro).
  - Por tipo, registros {u32 X, u32 Y, i32 nombre}, ordenados por X.
  - 11 048 lugares, 132 700 B (87 KB comprimido en el zip). Por tipo: 52 553 444 34 833 162 2036 513 1327 672 351 2386 1218 467.
  - El Makefile lo genera en `mapas/gam_vectorial/` (ignorado por git, como los `v_*.bin`); `paquete-p28` depende de él.
- **Búsqueda (`poi_actualizar`):**
  - Búsqueda binaria del primer X ≥ X − r y lectura en bloques de 32 registros hasta X + r, con r = 1 km, luego 4 km y luego 20 km. Lo que se encuentra dentro de r es el más cercano de verdad, porque todo lo que queda fuera de la ventana está a más de r.
  - Se repite al cambiar la selección o al moverse 25 m.
  - Solo usa aritmética de 32 bits y float, para no añadir importaciones (`__aeabi_l2f` no está exportada).
  - Archivos abiertos: la tabla pasa a 5 (`[2]` = v_poi.bin).
- **Prueba en la Mac** (`prueba_poi.py` en el scratchpad): la búsqueda por ventanas da lo mismo que la fuerza bruta en 300 puntos al azar. En la vista de prueba (9.9233, −84.0766): parada a 250 m, Palí a 209 m, pulpería a 259 m, café a 462 m.
- **Paquete:** `pruebas/LITE3_41304_1_dial_p28.zip`, 3 482 124 B, MD5 56352e011ab935a8ea60c1e0ab794190, `.so` de 91 836 B (63 importaciones), sin avisos al compilar. El zip lleva 30 archivos (antes 29).
- **Qué mirar en el reloj:** que tocar el recuadro cambie la selección (y no lo interprete el sistema), que el marcador apunte bien al girar, y que la distancia baje al acercarse.

### Resultado p27 (8 de diciembre de 2026, 22:29) ✅
- Se instaló en 2 min 17 s (entireStart 22:27:17 → EntireEndRsp 22:29:34), sin errores ni ANR. Log: `datos/logs/instalacion_p27.log`. Mibro Fit sigue pidiendo la ubicación al mostrarse la esfera.
- El usuario confirma que **todo está en orden y funciona como debe** (tema, posición a 2/3, flecha atenuada). **p27 es la versión estable actual.**

### p27 (compilada, 8 de diciembre de 2026): más mapa por delante, flecha atenuada, tema oscuro amarillo
- **Pedido del usuario:** las sugerencias 1 (ver más de lo que viene) y 2 (flecha que avisa del dato viejo), y el tema oscuro amarillo.
- **`visor/p27_adelante.c`** (desde p26):
  - **Posición a ~2/3:** la flecha (o el punto) va en y = 313 (`DESP_Y` 80 px bajo el centro). Para dibujar, la vista se centra en el punto que queda 80 px por delante de la posición, girado con el rumbo: (dx, dy) = (80·sen, −80·cos) px → unidades z20. `vmapa.h` no cambia y las celdas cargadas siguen cubriendo el círculo. La reserva de la flecha para rótulos/íconos se mueve con ella. La "N" sigue girando alrededor del centro de la pantalla.
  - **Flecha atenuada:** si la ubicación no es en vivo ("esperando", "dato viejo", última de antigüedad desconocida) o tiene **60 s o más**, la flecha (`lv_obj_set_style_local_image_opa`, exportada) y el punto bajan a opacidad 90/255.
  - **Tema `oscuro_amarillo`** fijo para p27 (`T27` en el Makefile).
- **Corrección del Makefile:** las reglas `flecha_%.h`, `flechachica_%.h` e `iconos_%.h` sacaban los colores de `$(TEMA)` y no del nombre del archivo. Ahora usan `TEMA_DE` (`--tema $*`). Los archivos del tema por defecto salen iguales.
- **Vista previa** (copia de `host_vista.c` con el mismo desplazamiento): con rumbo 0° y 90° la posición queda a 2/3 y en el mismo sitio de la cuadra que en p25.
- **Paquete:** `pruebas/LITE3_41304_1_dial_p27.zip`, 3 393 147 B, MD5 8aca2276b107ad972318fcc0f19f785a, `.so` de 89 600 B (63 importaciones), sin avisos al compilar.

### Resultado p26 (8 de diciembre de 2026, 21:29) ✅
- Se instaló en 2 min 19 s (entireStart 21:26:51 → EntireEndRsp 21:29:10), sin errores ni ANR. Log: `datos/logs/instalacion_p26.log`. Mibro Fit sigue pidiendo la ubicación al mostrarse la esfera.
- El usuario confirma que **todo responde como debería**: giro fluido, frenado, nombres e íconos al parar, quieto sin temblor, deslizar y tocar normales. **p26 es la versión estable actual.**

### p26 (compilada, 8 de diciembre de 2026): giro animado
- **Resultado p25:** se instaló en 2 min 21 s (entireStart 21:13:35 → EntireEndRsp 21:15:56), sin errores ni ANR. Log: `datos/logs/instalacion_p25.log`. El usuario confirma que el giro, la "N" y la quietud están bien, pero **los saltos al girar son muy bruscos**.
- **Límite:** la pantalla puede refrescar más rápido, pero cada cuadro del mapa girado es un redibujo completo: ~28 ms de dibujo z18 + ~71 ms de refresco de LVGL (imagen indexada de 4 bits, sin RAM para RGB565 ni giro por LVGL). Tope realista: **~8–10 cuadros/s** mientras gira.
- **`visor/p26_suave.c`** (desde p25):
  - Mientras hay giro pendiente, la tarea pasa a **30 ms** (`lv_task_set_period`, exportada en 0x10120e01); al terminar vuelve a 250 ms.
  - Cada cuadro avanza el **40 % de lo que falta**, entre 1° y 20°: arranca rápido y frena al llegar.
  - **Zona muerta de 3°** sobre la brújula para que no tiemble quieto.
  - Nombres e íconos se ocultan durante el giro y vuelven al parar (también si se pausa a medio giro).
  - Lo lento (fijación, hora, estado) sigue cada 250 ms / 2 s como antes.
- **Paquete:** `pruebas/LITE3_41304_1_dial_p26.zip`, 3 393 467 B, MD5 d58b1cae5cb7c50aac0c6f67df26cd53, `.so` de 89 208 B (62 importaciones), sin avisos al compilar.

### p25 (compilada, 8 de diciembre de 2026): el mapa gira, la flecha queda fija
- **Pedido del usuario:** que no gire la flecha sino el mapa, como el minimapa de un videojuego.
- **Por qué no con LVGL:** LVGL 7 no puede girar imágenes indexadas (el mapa es 4 bits indexado y no hay RAM para RGB565). El giro se hace en nuestro dibujador.
- **`vmapa.h` con `-DVM_GIRO`:**
  - `vm_t` gana `gc`, `gs` (cos y sen en Q14).
  - La macro `VM_A_PANTALLA` gira cada punto alrededor del centro antes de rasterizar: x' = x·cos + y·sen, y' = y·cos − x·sen (multiplicación en 64 bits; no añade importaciones).
  - Calles, áreas, íconos y candidatos a rótulo salen ya girados; los rótulos siguen horizontales y el rayado sigue fijo a la pantalla.
  - Sin `VM_GIRO` el código es el de antes (p16–p24 y `host_vista` sin cambios).
  - Las celdas que se cargan cubren un cuadrado de ±245 px, que contiene el círculo de la pantalla para cualquier giro.
- **`visor/p25_giro.c`** (desde p24):
  - Tabla `SENO_Q14[0..90]`; `poner_giro()` antes de cada `vm_dibujar`.
  - La flecha ya no usa `lv_img_set_angle`: apunta siempre hacia arriba.
  - El mapa se redibuja entero cuando el rumbo cambia **≥ 8°** (`GIRO_MIN` 80), para no seguir el temblor de la brújula. Cada giro cuesta ≈ 28 ms de dibujo z18 + ~71 ms de refresco.
  - Una **"N"** (16 px, color de acento) en el borde, a 218 px del centro, marca el norte.
  - Sin brújula: norte arriba y el punto en lugar de la flecha, como antes.
- **Vista previa:** `host_vista.c` acepta un 6.º argumento opcional con el rumbo (compilado con `-DVM_GIRO -lm`). Con 90° (este arriba), el parque que está al suroeste queda abajo a la derecha: el sentido del giro es correcto.
- **Paquete:** `pruebas/LITE3_41304_1_dial_p25.zip`, 3 393 143 B, MD5 6db4d110e7dce55a73668c8472bde6d2, `.so` de 88 800 B (61 importaciones), sin avisos al compilar.
- **Qué mirar en el reloj:** que el mapa gire hacia el lado correcto al girar el cuerpo, que no tiemble estando quieto, y si la respuesta (~0,1 s por giro, a partir de 8°) se siente fluida o lenta.

### Resultado p24: instalación (8 de diciembre de 2026, 21:01)
- Se instaló en 2 min 20 s (entireStart 20:58:51 → EntireEndRsp 21:01:12), sin errores ni ANR. Log: `datos/logs/instalacion_p24.log`.
- Mibro Fit pide la ubicación al mostrarse la esfera, como antes (sesiones fused a las 21:01:14, 21:01:22, 21:01:34, 21:03:39 y 21:03:47).
- El usuario confirma que abre en **z18** ✅.
- **Pendiente:** probar fuera de la casa que al encender la pantalla aparezca el último punto y no la casa.

### p24 (compilada, 8 de diciembre de 2026): arranque en la última ubicación + z18
- **Prueba caminando con la p23 (relato del usuario, ~2 h, sin log):**
  - La ubicación se actualiza bien al caminar y la flecha sigue la calle.
  - La batería no fue problema y las tildes se ven bien.
  - **Fallo:** al encender la pantalla aparece primero la casa y ~5 s después salta a la posición actual.
  - En z17 cuesta leer el mapa a simple vista en la calle.
- **Causa del salto:** en `resume`, `deporte_activar` tomaba la fijación que ya estaba en S+0x130 como base y la ignoraba (`t == fij_base`). Sin fijación "nueva", `leer_pos` usaba la struct de la orden 0x26 (ubicación que manda Mibro Fit al sincronizar, la de la casa) hasta que llegaba otra fijación del teléfono.
- **Arreglo (`visor/p24_estable.c`):**
  - Si la fijación de S+0x130 es la última que vio la esfera (`t == fij_ult`), no se toma como base: se sigue usando con su antigüedad real (`tick_vivo`, el estado sobrevive a pause/resume).
  - Si es de antigüedad desconocida (p. ej. tras `create`), también se usa como posición, con "GPS · esperando", hasta que llegue una nueva (`leer_pos_deporte` devuelve 2, `e->ultima`).
  - La struct del clima solo se usa si S+0x130 está vacía o no es válida.
  - `Z_INICIAL` 17 → **18**; el toque sigue alternando z17/z18.
- Lo que no cambia: si se camina con la pantalla apagada, al encenderla se ve primero el punto donde se apagó y unos segundos después el actual (el teléfono no manda ubicación con la pantalla apagada, para no gastar batería).
- **Paquete:** `pruebas/LITE3_41304_1_dial_p24.zip`, 3 392 548 B, MD5 33da99d23483f722cac461b5d2e1e308, `.so` de 88 128 B (62 importaciones), sin avisos al compilar.

### Resultado p23 (8 de diciembre de 2026, 18:03) ✅
- Se instaló en 2 min 17 s (entireStart 18:01:26 → EntireEndRsp 18:03:44), sin errores ni ANR. Log: `datos/logs/instalacion_p23.log` (se corta a las 18:27 porque el teléfono se desconectó de adb; no afecta).
- El usuario confirma que ya no aparece "© OpenStreetMap" y que todo funciona bien. **p23 es la versión estable actual.**

### p23 (compilada, 8 de diciembre de 2026): VERSIÓN ESTABLE sin créditos en pantalla
- A pedido del usuario se quita la etiqueta "© OpenStreetMap" de abajo (`visor/p23_estable.c`). Su hueco en las reservas de los rótulos queda vacío, así que los nombres y los íconos pueden usar también la parte de abajo.
- **Licencia (ODbL):** la atribución "© colaboradores de OpenStreetMap" sigue en `diseno/README.md` y aquí. Para uso personal en el reloj basta. **Si la esfera se distribuye, se publica o se muestra en capturas, hay que volver a mostrar la atribución** en algún lugar razonable, por ejemplo un toque largo, la descripción de la esfera o junto a la captura.
- **Paquete:** `pruebas/LITE3_41304_1_dial_p23.zip`, 3 392 511 B, MD5 36b1d3394a3c13461d5b097a2f7484e7, `.so` de 88 092 B.

### Resultado p22 (8 de diciembre de 2026, 17:50) ✅
- Se instaló en 2 min 12 s (entireStart 17:47:59 → EntireEndRsp 17:50:12), sin errores ni ANR. Log: `datos/logs/instalacion_p22.log`.
- El usuario confirma que ya no aparece la línea de números y que todo lo demás funciona como debe.

### p22 (compilada, 8 de diciembre de 2026): VERSIÓN ESTABLE
- **`visor/p22_estable.c`** = p21 sin la línea de diagnóstico de abajo y sin los `lv_refr_now` forzados que solo servían para medir: LVGL vuelve a refrescar a su ritmo.
- Los tiempos (dibujo, rótulos, io, nombres, celdas, KB leídos, RAM) siguen saliendo por `rt_kprintf` en cada redibujo.
- **Qué incluye:**
  - mapa vectorial de la GAM en z17/z18 (indexado por clase);
  - tema Póster turquesa, con hora, estado del GPS, rótulos e íconos;
  - flecha con cono corto que gira con la brújula;
  - ubicación en vivo del teléfono con el modo deporte del firmware v1102, revisada cada 250 ms;
  - archivos abiertos y caché de nombres.
- **Paquete:** `pruebas/LITE3_41304_1_dial_p22.zip`, 3 392 693 B, MD5 ff34a0438a6bbebbd41406e9ff7cfd2b, `.so` de 88 568 B (65 importaciones, todas exportadas por el firmware).

### Resultado p21 (8 de diciembre de 2026, 17:37) ✅
- Se instaló en 2 min 15 s (entireStart 17:35:03 → EntireEndRsp 17:37:18), sin errores ni ANR. Log: `datos/logs/instalacion_p21.log`.
- **Medidas (ms), fotos de las 5:38 PM:**

  | Vista | d | io | r | n | lv | fl |
  |---|---|---|---|---|---|---|
  | z17, primer dibujo (carga de celdas) | 69 | 21 | 26 | 15 | 0* | **24** |
  | z18, celdas en caché | 28 | 0 | 3 | 0 | **71** | **24** |

  \* `lv` = 0: dibujo hecho en `create`, todavía sin medir.
- **Flecha:** cada giro baja de 41–45 a **24 ms** (−45 %), como se esperaba de la mitad de área. Ahora caben ~40 giros por segundo.
- **Pantalla completa:** baja de 81 a 71 ms, porque la flecha es más pequeña.
- **Del dato a la pantalla** en z18: revisión ≤ 250 ms + 28 + 3 + 71 ≈ 0,1–0,35 s.
- **Teléfono:** la fijación de Mibro Fit de las 17:38:02 trae hAcc = 100 m. Las de 14–78 m de 17:38:34 a 17:38:56 eran de otra app (Mibro no tenía sesión abierta).

### p21 (compilada, 8 de diciembre de 2026): menos trabajo de pantalla
- **`visor/p21_ligera.c`** (p20 +):
  - Cono de la flecha con **radio 60 px** (antes 85): imagen de 120×120 en lugar de 170×170, la mitad de área (`flechachica_<tema>.h`, regla nueva del Makefile; mismos colores y apertura de 56°). Las p16–p20 siguen usando `flecha_<tema>.h`.
  - **Vuelve el antialias** de la flecha, porque en p20 quitarlo no ahorró tiempo.
  - **El mapa se redibuja si la posición se movió ≥ 12 px** (antes 6). Cada redibujo cuesta ~30–45 ms de dibujo más ~80 ms de pantalla, y con el error de ~100 m de las fijaciones los saltos pequeños son ruido.
- Se espera `fl` ≈ 20–25 ms (antes 41–45).
- **Paquete:** `pruebas/LITE3_41304_1_dial_p21.zip`, 3 393 126 B, MD5 82946b7936b66104384968ee6d821b5a. El `.so` baja de 132 640 a 89 140 B por la imagen más pequeña.

### Resultado p20 (8 de diciembre de 2026, 17:14) ✅
- Se instaló en 2 min 16 s (entireStart 17:12:02 → EntireEndRsp 17:14:18), sin errores ni ANR. Log: `datos/logs/instalacion_p20.log`.
- **Medidas (ms), fotos de las 5:20 PM:**

  | Vista | d | io | r | n | lv | fl | p19 |
  |---|---|---|---|---|---|---|---|
  | z18, celdas en caché | **28** | 0 | 3 | 0 | 81 | 45 | d65, fl38 |
  | z17, primer dibujo (carga de celdas) | **66** | 16 | 24 | 18 | 0* | 41 | d121, fl42 |

  \* `lv` = 0 porque ese dibujo se hizo en `create`, antes de `resume`, cuando todavía no se mide.
- **Dibujo:** z18 pasa de 65 a 28 ms (−57 %, como en la Mac). En z17, los 66 ms incluyen cargar e indexar las celdas (io 16 ms) y la primera lectura de nombres (n 18 ms). Con las celdas ya en caché debería quedar en ~35–45 ms.
- **La flecha no mejoró** (41–45 ms frente a 38–42): quitar el antialias no influye. El costo está en que LVGL vuelve a componer el mapa indexado bajo el rectángulo de la flecha y el cono girados, no en la rotación. Conviene volver a poner el antialias y atacar el tamaño del cono o la frecuencia de giro.
- **El refresco de pantalla completo (`lv` ≈ 81 ms) es ahora el mayor costo** de cada movimiento del mapa, por delante del dibujo.
- **Teléfono:** las fijaciones de Mibro Fit siguen con hAcc = 100 m (17:14:20, 17:17:07, 17:20:13, 17:20:43). Entre 17:14:31 y 17:14:53 llegaron fijaciones de 18–82 m, pero en ese momento Mibro no tenía la sesión abierta: eran de otra app.

### p20 (compilada, 8 de diciembre de 2026): dibujo indexado por clase
- **Descubrimiento:** `generar_vectorial.py` ya escribe los elementos de cada celda **ordenados por clase**, así que no hace falta cambiar el formato ni regenerar los mapas. Comprobado en las 14 680 celdas de `mapas/gam_vectorial`: ninguna desordenada ni mayor de 64 KB.
- **`vmapa.h`:**
  - `vm_indexar` recorre la celda una vez al cargarla, saltando las coordenadas con `vm_saltar`, y guarda en `vm_celda_t.ini[c]` (u16) dónde empieza cada clase c = 0..32. Todos los puntos de interés van juntos en 32.
  - `vm_celda_etapa` recorre solo `ini[clase] .. ini[clase+1]`; la etapa de puntos de interés, desde `ini[32]` hasta el final.
  - Si una celda no está ordenada o pasa de 64 KB, se recorre entera como antes. Como las celdas quedan en caché, el índice se hace una sola vez por celda.
  - Cuesta 68 B por celda en caché (1,4 KB en total).
- **Comprobado en la Mac:** las imágenes, los rótulos y los puntos de interés son idénticos a los de antes en z17 y z18 (Plaza Víquez) y en 3 posiciones más. El perfil de z17 baja de 0,71 a 0,31 ms (−56 %). En el reloj se espera d ≈ 121 − 96 ≈ 30–40 ms en z17.
- **`visor/p20_indice.c`** (p19 +): flecha y cono rotados sin antialias, para abaratar `fl` (~40 ms). El diagnóstico queda como `d io r n lv fl` (se quitó `dec`).
- **Paquete:** `pruebas/LITE3_41304_1_dial_p20.zip`, 3 393 967 B, MD5 5f246b91c200e1a2e9b6e03340cc531c, `.so` de 132 640 B.

### Resultado p19 (8 de diciembre de 2026, 16:57) ✅
- Se instaló en 2 min 20 s (entireStart 16:55:04 → EntireEndRsp 16:57:24), sin errores ni ANR. Log: `datos/logs/instalacion_p19.log`.
- **Medidas en el reloj (ms), fotos de las 4:58 PM:**

  | Vista | d (dibujo) | io | dec (×12) | r (rótulos) | n | lv | fl |
  |---|---|---|---|---|---|---|---|
  | z17 | 121 | 0 | 96 | 5 | 0 | 83 | 42 |
  | z18 | 65 | 0 | 48 | 2 | 0 | 79 | 38 |

- **Qué dicen:**
  - **Decodificar los datos 12 veces es ~80 % del dibujo** (96 de 121 ms en z17, 48 de 65 en z18). Rasterizar de verdad cuesta solo ~25 ms en z17 y ~17 en z18. Ordenar las celdas por clase (una sola decodificación) dejaría z17 en ~35 ms.
  - El dibujo z17 bajó de 183 ms (p16) a 121 ms, aunque la p19 añade la pasada de medición. Los 183 ms incluían abrir archivos: ahora `io` = 0 con las celdas en caché y los archivos abiertos.
  - Rótulos: de 72 ms (p16) a 2–5 ms, gracias a la caché de nombres y a los archivos abiertos (`n` = 0).
  - **El refresco de LVGL pesa:** 80 ms para pintar la pantalla entera tras redibujar, porque convierte la imagen indexada de 4 bits a RGB565 píxel a píxel. Cada giro de la flecha cuesta ~40 ms (la flecha con el cono, 170×170 ARGB rotada con antialias, más el mapa debajo): como mucho ~25 giros por segundo.
  - **Total desde que llega una fijación hasta verla movida:** ≤ 250 ms (revisión) + 121 (dibujo) + 5 (rótulos) + 83 (pantalla) ≈ 0,2–0,45 s.
- **Teléfono:** sesión de 16:57:53 a 16:58:33 (40 s). Fijaciones de Mibro Fit cada 30 s exactos (16:57:26, 16:57:56, 16:58:26), todas con hAcc = 100 m.

### p19 (compilada, 8 de diciembre de 2026): más rápida y con medidas en pantalla
- **Fuente `visor/p19_rapida.c`** (p18b +):
  - **Fijación cada 250 ms:** la tarea de la brújula compara la hora de S+0x130 con la última vista (un u32) y, si cambió, llama `actualizar` enseguida. Antes había que esperar hasta la vuelta 8 (2 s).
  - **Archivos abiertos:** tabla de 4 descriptores (índice, nombres y los 2 archivos de datos usados más recientemente) en el estado; `vm_leer` hace solo lseek + read. Si `open` falla, vuelve al open/close de antes. Se cierran en `destroy`.
  - **Caché de 32 nombres** de calle (id + 40 B) antes de leer `v_nom.bin`.
- **Línea de diagnóstico temporal** (arriba de "© OpenStreetMap"), en ms: `d` dibujo · `io` lectura de archivos dentro del dibujo · `dec` una pasada que solo decodifica las celdas, ×12 etapas (lo que se ahorraría ordenando las celdas por clase) · `r` rótulos · `n` lectura de nombres dentro de r · `lv` refresco de LVGL tras redibujar (`lv_refr_now`, exportada) · `fl` el mayor refresco al girar la flecha en los últimos ~16 s.
  - Para medir, el refresco se fuerza con `lv_refr_now(NULL)` al redibujar (si la esfera está activa) y cada vez que gira la flecha. Es el mismo trabajo que LVGL haría un poco después.
  - La pasada extra de `dec` añade ~1/12 de la decodificación a cada redibujo; se quitará cuando ya no haga falta medir.
- **Paquete:** `pruebas/LITE3_41304_1_dial_p19.zip`, 3 393 804 B, MD5 350550863c610fbb1f01ad2caa7f0456. `.so` de 132 496 B, sin .bss. Importaciones nuevas: `lv_refr_now` y `memcpy`, las dos exportadas.

### Tiempos y latencia del mapa: análisis (8 de diciembre de 2026)
- **Perfil en la Mac** (mismo `vmapa.h`, Plaza Víquez, tema turquesa; arnés en la carpeta temporal):
  - z17: 0,88 ms por vista (9 celdas, 2 050 elementos, 9 195 puntos, 33 KB de celdas). Una pasada que solo decodifica todas las celdas cuesta 0,04 ms, y como cada una de las 12 etapas vuelve a decodificar todo, son **0,44 ms: ~50 % del dibujo**. Los edificios (relleno) son el 20 %; limpiar el búfer, menos del 5 %.
  - z18: 0,26 ms (4 celdas); decodificar repetido ≈ 58 %.
  - En el reloj la vista z17 tarda 183 ms (~200× la Mac), así que el reparto debería ser parecido, salvo la lectura de archivos.
- **Archivos:** `vm_leer` hace open + lseek + read + close en **cada** lectura. Una celda nueva = 2 aperturas (índice + datos); un nombre = 2 aperturas (v_nom.bin). Al moverse se cargan celdas nuevas, y cada rótulo nuevo lee su nombre del archivo.
- **Cadencia:** la tarea corre cada 250 ms, pero `actualizar` (leer la posición y redibujar) solo cada 8 vueltas: una fijación nueva tarda **hasta 2 s** en verse.
- **Teléfono (app, `SystemLocationClientImpl`):** `requestLocationUpdates("fused", 3000 ms, 0 m)` con la API antigua, que Android trata como **BALANCED** (wifi/celdas, sin GPS).
  - En `instalacion_p18b.log` todas las fijaciones de Mibro Fit traen **hAcc = 100 m** (las de 14–30 m de las 15:46 eran de otra app). En reposo llega una cada ~30 s. No se puede cambiar desde el reloj, y la orden 0x4E no lleva la precisión.
  - Las sesiones de 20 s son el tiempo que la pantalla del reloj queda encendida: `pause` manda el 0. Al encender, la primera fijación llega en ~50–100 ms, pero suele ser la última guardada en caché de fused.
  - Un segundo `pedir(1)` con la sesión abierta lo ignora la app ("App已经在记录手表轨迹"): pedir cada 8 s no reinicia nada.
- **Sin medir:** el tiempo de LVGL en pantalla. El mapa es una imagen indexada de 4 bits, de 466×466, que LVGL 7 convierte píxel a píxel en cada refresco. La flecha (170×170 ARGB) se rota encima, lo que obliga a recomponer esa zona del mapa cada vez que gira.

### Resultado p18b (8 de diciembre de 2026, 15:40) ✅
- Se instaló en 2 min 17 s (entireStart 15:38:25 → EntireEndRsp 15:40:42), sin errores ni ANR. Log: `datos/logs/instalacion_p18b.log`.
- **El usuario confirma que todo está en orden:**
  - antes de que llegue la primera fijación sale "GPS · esperando";
  - después, los segundos son normales, sin el error de los 978 min;
  - no informó de vibración ni de fallos al salir de la esfera.
- **Teléfono:** sesiones de localización de Mibro Fit de hasta 20 s (15:42:17 → 15:42:37, 15:50:03 → 15:50:24, 15:50:27 → 15:50:47), con ubicaciones "fused" cada ~30 s en reposo.

### Resultado p18 (8 de diciembre de 2026, 15:21) ✅ **la ubicación en vivo funciona**
- Se instaló en 2 min 17 s: 29 archivos y 4,49 MB (entireStart 15:18:43 → EntireEndRsp 15:21:00), sin errores ni ANR. Log: `datos/logs/instalacion_p18.log`.
- Foto a las 3:27 PM: **"GPS · hace 3 s"**. El firmware acepta las fijaciones con el modo deporte puesto, y la esfera las lee en S+0x130. El punto y el cono quedan en la calle donde está el usuario, así que el orden lon/lat elegido por cercanía al centro del mapa es correcto.
- **Error:** al encender la pantalla salió "GPS · hace 978 min" (foto de las 3:26).
  - La antigüedad se medía con S+0x12C, y algo del firmware escribe en ese campo. La rutina que arranca el GPS del deporte (0x1017AD90) lo pone a 0, y con 0 la cuenta da el tiempo desde que se encendió el reloj (~16 h).
  - Corregido en **p18b:** una fijación es nueva cuando cambia su hora (u32 en S+0x130, que pone el teléfono), y la antigüedad se mide con nuestro `rt_tick_get()` desde que la esfera la ve. Ya no se usa S+0x12C.
- **Teléfono:** la localización de Mibro Fit sigue abriéndose y cerrándose, pero las sesiones son más largas que con p17: de 15:24 a 15:27, entre 8 y 28 s cada una, frente a 0,1–20 s antes. La esfera vuelve a pedir cada 8 s; en reposo, "fused" entregó una ubicación cada 30 s (15:23:01 → 15:27:01).
- No se informó de vibración ni de fallos al salir de la esfera; queda por confirmar con p18b.
- **Paquete p18b:** `pruebas/LITE3_41304_1_dial_p18b.zip`, 3 392 647 B, MD5 cdca1632114d6243c71298b559309854, `.so` de 131 016 B. El zip de p18 se sobrescribió al recompilar; sus datos están arriba.

### Resultado p17 (8 de diciembre de 2026, 14:38) ✅
- Se instaló en 2 min 16 s: 29 archivos y 4,49 MB (entireStart 14:36:05 → EntireEndRsp 14:38:21), sin errores ni ANR. Log: `datos/logs/instalacion_p17.log`.
- La foto muestra "2:42 PM", la hora correcta en formato de 12 h: `time()` da la hora local y `mbr_config_get_time_format() == 1` corresponde a 12 h.
- La línea de estado decía "calibra la brújula": **la ú se ve bien, así que la fuente del sistema tiene acentos**. El "·" no apareció en la foto; queda por ver con un dato de GPS fresco.
- El recuadro de la hora tapa bien la calle de arriba; el diseño coincide con Figma.

### p17 (compilada, 8 de diciembre de 2026): hora en la esfera
- Recuadro arriba al centro con el fondo del tema al 85 % y radio 14, como en la pantalla de Figma:
  - **Hora** en 32 px (`lv_ext_set_local_font(obj, 3, color)`), la fuente registrada más cercana a los 30 px del diseño, con el color del texto.
  - **Línea de estado** en 16 px con el color de acento: "GPS · hace N s/min", "GPS · dato viejo", "sin ubicación", "sin conexión", "GPS no disponible" o "calibra la brújula".
- **Hora local:** `time()`, que en este reloj ya devuelve la hora local (ver p6); se toman los minutos del día con `(t / 60) % 1440`. El texto se renueva cuando cambia el minuto (se revisa cada 2 s).
- **Formato 12/24 h:** `mbr_config_get_time_format()` (exportada, 0x10120df5) lee un byte de la configuración. El firmware compara el resultado con 1 para crear la etiqueta AM/PM (0x10034bb8), así que 1 = 12 h. Con 12 h se muestra "2:35 PM".
- **Diagnóstico** (ms de dibujo y rótulos, celdas, KB leídos, RAM libre) solo por `rt_kprintf`, al redibujar.
- **Primera prueba en pantalla de letras con acento** (ó, ú) y del punto medio "·".
- **Paquete:** `pruebas/LITE3_41304_1_dial_p17.zip`, 3 391 738 B, MD5 911ffd54f7ab884a274b9f7ca957a5bb (tema Póster turquesa).

### Resultado p16 (8 de diciembre de 2026, 14:15) ✅
- Se instaló en 2 min 21 s: 29 archivos y 4,49 MB (entireStart 14:13:28 → EntireEndRsp 14:15:49), sin errores ni ANR. Log: `datos/logs/instalacion_p16.log`.
- Foto en z17: calles turquesa y crema, nombres sobre el fondo del tema, íconos crema y cono claro. Tarda 183 ms en dibujar (antes 193–215 ms: hay menos etapas de borde) y 72 ms en nombres + íconos. Quedan 123 KB de RAM libre, igual que antes.
- En la foto el fondo se ve más claro que en Figma, pero es la exposición de la cámara. **El usuario confirma que a simple vista el fondo es oscuro, como en Figma, y que todo se ve bien:** rayado de cuadras, calles, nombres e íconos. El tema "Póster turquesa" queda aprobado.
- Sigue apareciendo "dato viejo" (pendiente: probar caminando).

### p16 (compilada, 8 de diciembre de 2026): tema "Póster turquesa"
- p15 con el tema de Figma, mediante `make p16 TEMA=poster_turquesa` (es el valor por defecto; `temas_figma.py --lista` muestra los demás).
- Calles turquesa (#3CCBB2, 2–3 px a z17) y principales crema (#F1F6D8, 6 px) sobre fondo #0E4A47, sin bordes: 5 etapas de línea menos.
- **Rayado de las cuadras:** etapa especial `VM_RAYADO` de vmapa.h, color 13 (#062E2C) en los píxeles con (x − y) % 6 == 0, fija a la pantalla. Va sobre los edificios y debajo de parques, agua y calles. Son unas 36 000 escrituras de píxel, menos de 1 ms en la Mac.
- Rótulos, texto de diagnóstico y créditos con el fondo del mapa al 85 % y el texto #F1F6D8; el punto sin brújula usa el acento.
- Flecha y cono crema (`flecha.py --lado 32 --cono 56 --radio 85`). Íconos con un solo estilo: círculo crema, pictograma turquesa y borde de 2 px del fondo (`iconos_poi.py --color`).
- Vista previa en la Mac: `make vista-tema` → `build/vista/poster_turquesa_z17.ppm`. Coincide con la pantalla de Figma.
- **Paquete:** `pruebas/LITE3_41304_1_dial_p16.zip`, 3 391 479 B, MD5 093e4e4c2ae37f1391190404043766f0. El .so pesa 129 176 B (igual que la p15).
- Pendiente del diseño: la hora en lugar del diagnóstico → p17.

### p15 (compilada, 8 de diciembre de 2026): letra de 16 px y más puntos de interés
- **Instalación (13:13):** 29 archivos y 4,49 MB en 2 min 18 s (entireStart 13:10:55 → EntireEndRsp 13:13:13), sin errores ni ANR. Log: `datos/logs/instalacion_p15.log`.
- Nombres de calles y texto de diagnóstico con `lv_ext_set_local_font(obj, 0, color)`, es decir, 16 px. Antes se usaba la fuente pequeña del tema, de unos 22–26 px. El recuadro de diagnóstico se achica y deja más espacio.
- **Por qué faltaban puntos** (depuración con `cc -DVM_DEPURAR host_vista.c`): en Plaza Víquez z17 había 14 candidatos y solo se colocaban 4.
  - Se exigía que el ícono entero cupiera en el círculo; ahora basta con su centro.
  - La reserva de la flecha era de 64×64 px; ahora es de 40×40.
  - El tope era de 12/16 íconos; ahora es de 24 en z17 y z18, con hasta 96 candidatos, y los íconos pueden tocarse entre sí.
  - **Resultado en la vista previa:** Plaza Víquez z17 pasa de 4 a 8 íconos. En el centro de San José z17 hay 24 (el máximo) de 96 o más candidatos.
- **Paquete:** `pruebas/LITE3_41304_1_dial_p15.zip`, 3 397 919 B, MD5 6c764d7ad07caa52aeb2737983cc0080. Usa los mismos datos VMAP v4 que la p14.

### Resultado p13 (8 de diciembre de 2026, 12:34) ✅
- Se instaló en 2 min 51 s (5,7 MB), sin errores. Log: `datos/logs/instalacion_p13.log`.
- Foto en z17: íconos de tiendas, restaurante, nombres "C. 5A" y "C. 9". Tarda 215 ms en dibujar y 193 ms en nombres + íconos.
- **Decisiones del usuario:**
  - Conservar solo z17/z18.
  - Íconos minimalistas.
  - Separar panadería, restaurante y tiendas tipo Palí y pulperías.
  - Pan de Temaki para la panadería.
  - Comida rápida y café por separado.
  - Agregar ferreterías; no mostrar las demás tiendas genéricas.
  - El diseño de las calles se hará después en Figma.

### Íconos minimalistas: búsqueda (8 de diciembre de 2026)
- **Maki** (Mapbox, CC0, sin atribución): pictogramas sólidos diseñados para mapas a 15 px, con casi todas las categorías de OSM. **Elegido.**
- **Temaki** (rapideditor, CC0): complemento de Maki; de ahí salen `shopping_mall` y `bread`.
- Tabler (MIT): de contorno, demasiado fino a 14 px. Descartado.
- Paquetes npm descargados en `datos/iconos_terceros/` (ignorado en git). Los 14 SVG elegidos están copiados en `herramientas/iconos/`, con `LEEME.md` (origen y licencia).

### p14 (compilada, 8 de diciembre de 2026): solo z17/z18 y 14 tipos con íconos Maki/Temaki
- **Datos VMAP v4** (`generar_vectorial.py --sin-general`): ya no lleva la rejilla general.
  - 3,68 MB de datos en 19 archivos, 13 602 nombres (261 KB).
  - El generador ahora borra los `v_NNN.bin` sobrantes de generaciones anteriores.
- **Tipos y etiquetas de OSM:**

  | Tipo | Etiquetas | Cantidad (GAM) |
  |---|---|---|
  | hospital | `amenity=hospital` | 52 |
  | clínica | `clinic`, `doctors` | 553 |
  | centro comercial | `shop=mall` | 444 |
  | museo | | 34 |
  | escuela | `school`, `kindergarten` | 833 |
  | universidad | `college`, `university` | 162 |
  | parada | | 2 036 |
  | supermercado | `shop=supermarket` sin "pulpería/abastecedor/minisúper" en el nombre | 513 |
  | pulpería | `convenience`, `general`, `grocery` o supermercado con esos nombres | 1 327 |
  | panadería | `bakery`, `pastry` | 672 |
  | ferretería | `hardware`, `doityourself` | 351 |
  | restaurante | `restaurant`, `food_court` | 2 386 |
  | comida rápida | `fast_food` | 1 218 |
  | café | `cafe` | 467 |

- **Íconos (`herramientas/iconos_poi.py`):** rasteriza el SVG con `svgelements` (relleno par-impar, supermuestreo ×16) en un glifo blanco de 14 px, sobre un círculo de color de 26 px con borde blanco y sombra.
- **Esfera `visor/p14_iconos.c`:** un toque alterna z17 ↔ z18. Muestra todos los tipos, con 12/16 íconos como máximo. `.so` de 129 KB.
- **Paquete:** `pruebas/LITE3_41304_1_dial_p14.zip`, 3 397 939 B, MD5 1c330ddd44dee0c7f737b41549b53407. Son 38 archivos y 4,5 MB en el reloj.

### p13 (compilada, 8 de diciembre de 2026): puntos de interés
- **Datos VMAP v3:**
  - Clase 32 + tipo, con nombre opcional (bit 0x80) y un solo punto (zigzag x, y en la celda).
  - Se toman de nodos y del punto representativo de las áreas; se descartan repetidos (mismo tipo y lugar a 1e-5°).
  - GAM: 10 339 tiendas, 4 075 restaurantes/cafés, 2 036 paradas, 995 escuelas, 553 clínicas, 444 centros comerciales (`shop=mall`, incluye plazas pequeñas), 52 hospitales y 34 museos. Ocupan unos 125 KB.
  - La rejilla general (z15/z16) solo lleva los tipos 0–4.
  - Los nombres de los puntos también van a `v_nom.bin` (18 898 nombres, 372 KB). Ya se cortan en el último espacio para no partir palabras.
  - Total: 4,82 MB de datos.
- **Tipos por importancia** (también es el orden de prioridad): 0 hospital (`amenity=hospital`), 1 centro comercial (`shop=mall`), 2 museo, 3 escuela (school, kindergarten, college, university), 4 clínica (clinic, doctors), 5 parada (`highway=bus_stop` o plataforma de bus), 6 restaurante/café/comida rápida, 7 tienda (cualquier `shop`).
- **Por zoom:**
  - Tipos visibles: z15 hasta museos; z16 hasta clínicas; z17/z18 todos.
  - Íconos como máximo: 5/8/12/16.
- **Colocación:** primero los nombres de calles. Luego los íconos, por tipo y cercanía al centro, sin tapar nombres, flecha ni textos y dentro del círculo (`vm_colocar_poi`, hasta 64 candidatos).
- **Íconos:**
  - `herramientas/iconos_poi.py` genera `visor/iconos_poi.h`: 8 imágenes ARGB de 26 px (círculo de color, borde blanco y pictograma).
  - **Para usar diseños de Figma:** exportar `poi_<tipo>.png` a una carpeta y compilar con `make paquete-p13 ICONOS_DIR=carpeta` (borrar antes `visor/iconos_poi.h` para que se regenere).
- **Vista previa:** `herramientas/vista_previa.py` (nombres + íconos sobre `host_vista`).
- **Paquete:** `pruebas/LITE3_41304_1_dial_p13.zip`, 4 417 843 B, MD5 49a1d0ef327a115a72fa0c03142966b0. Son 43 archivos y 5,7 MB en el reloj. El `.so` pesa 117 KB.

### Resultado p12 (8 de diciembre de 2026, 12:01) ✅ nombres de calles en el reloj
- Se instaló en 2 min 43 s (5,28 MB, entireStart 11:58:47 → EntireEndRsp 12:01:31), sin errores ni ANR. Log: `datos/logs/instalacion_p12.log`.
- **Fotos:**
  - z15: "C. 13", "Diag. 26", "Vía 209".
  - z16: "Av. 24A", "C. 11", "Vía 209", "C. 5A", "C. 15".
  - Los rótulos coinciden con la vista previa de la Mac y la fuente pequeña del tema tiene buen tamaño.
- **Tiempos (dibujo + rótulos):**
  - z15: 122 + 20 ms (9 celdas, 27 KB leídos).
  - z16: 54 + 116 ms (celdas ya en caché, 6 nombres nuevos).
  - **Leer un nombre cuesta unos 20 ms** (dos aperturas de `v_nom.bin` por nombre): es lo más lento.
- **Pendiente de mejorar:**
  - El mapa se ve pálido en la pantalla y el fondo blanco de los rótulos casi no se distingue.
  - "dato viejo" persistente: el teléfono sí atiende las peticiones (fused, 12:12:21), pero la esfera no ve cambiar la hora de la ubicación. Revisarlo con el reloj en movimiento.
  - Falta comprobar las tildes y la "ñ" (en estas vistas no salió ningún nombre con ellas).

### p12 (compilada, 8 de diciembre de 2026): nombres de calles
- **Datos VMAP v2:**
  - En una LÍNEA, el bit 0x80 de la clase indica que tiene nombre; detrás va un varint con su índice en `ezip/v_nom.bin`.
  - Formato de `v_nom.bin`: u32 n, u32 desp[n+1] y los textos en UTF-8.
  - 6 160 nombres abreviados ("Avenida"→"Av.", "Calle"→"C.", etc., máx. 28 B), 104 KB. Los datos crecen a 4,67 MB.
- **Colocación (`vmapa.h`, la misma en la Mac y en el reloj):**
  - Al dibujar el borde de cada vía con nombre, se guarda su tramo más largo que queda a 24 px o más del borde. Se juntan hasta 40 candidatos, uno por nombre.
  - `vm_rotular` los ordena por importancia de la vía (autopista > primaria > terciaria > calle > servicio/senda) y por largo. Coloca hasta 8 cajas horizontales dentro del círculo de la pantalla, sin solaparse entre sí ni con el texto de arriba, la flecha o los créditos.
  - Rango mínimo por zoom: z15 terciarias, z16 calles, z17/z18 todo.
- **En el reloj:**
  - 8 `lv_label` con `lv_theme_get_font_small()`, texto #333, fondo blanco con opacidad 190 y radio 8. Llevan un espacio a cada lado porque `pad_*` no está exportado.
  - El tamaño de cada rótulo se mide con `lv_obj_get_width/height`. Un rótulo solo vuelve a leer su nombre de la flash si cambia.
  - El texto de diagnóstico muestra "dibujo+rótulos ms".
- **Vista previa:** `visor/build/rotulos.py` sobre `host_vista`. Allí la fuente es aproximada, con 11 px por letra.
- **Paquete:** `pruebas/LITE3_41304_1_dial_p12.zip`, 4 157 788 B, MD5 b8c20b3294747914a19baf110c14f616. Son 42 archivos y 5,3 MB en el reloj.

### p11 (compilada, 8 de diciembre de 2026): mapa VECTORIAL de la GAM
- **Datos:** `herramientas/generar_vectorial.py` (pyosmium + shapely) genera `mapas/gam_vectorial`, con bbox -84,26 9,83 -83,85 10,10 y formato VMAP v1 (descrito en el encabezado del script).
  - Coordenadas: píxeles de mundo Web Mercator en z20 (1 u ≈ 0,147 m). En pantalla, `px = (X - centro) >> (20 - z)`.
  - Rejilla «detalle» (para z17/z18): celdas de 2^11 u (≈300 m), simplificación de 1 m y todas las clases. 14 680 celdas con datos; la mayor pesa 10,5 KB.
  - Rejilla «general» (para z15/z16): celdas de 2^13 u (≈1,2 km) y simplificación de 4 m, sin edificios, sendas ni servicio. La mayor celda pesa 4,3 KB.
  - Total: 4,50 MB de datos en 23 archivos `v_NNN.bin` de ≤200 KB, más un índice `v_idx.bin` de 130 KB. Todo va en `ezip/` con el CRC Mibro.
  - Por clase en «detalle»: edificios 1,17 MB, calles 0,67, verde 0,64, servicio 0,41, ríos 0,24, sendas 0,18 MB.
  - Proyección del teléfono → z20: X lineal, Y cuadrática ajustada; error < 2 u (0,3 m) en toda la GAM.
- **Dibujo:** `visor/vmapa.h` es portable y lo comparten la esfera y `visor/host_vista.c` (`make vista-p11` hace las vistas previas en la Mac).
  - Búfer LVGL `INDEXED_4BIT` de 466×466 (106 KB más la paleta de 16 colores).
  - Áreas con relleno par-impar por línea de barrido; líneas gruesas como cuadriláteros con extremos cuadrados; Bresenham para 1 px.
  - 16 etapas por zoom: áreas, ríos, tren, sendas, bordes y rellenos de las vías. Caché de 20 celdas.
- **Comprobado en la Mac:**
  - Alineación exacta con las piezas de OSM: la correlación da 0 px de desfase.
  - 1–2 ms por vista. En el M33 se espera del orden de 100 ms.
- **Esfera `visor/p11_vector.c`** (ubicación, brújula y flecha con cono como en la p9):
  - La vista sigue la posición y se redibuja si esta se mueve 6 px o más.
  - Un toque cambia el zoom: 17 → 18 → 15 → 16.
  - El texto muestra los ms de dibujo, las celdas, los KB leídos y el mayor bloque de RAM libre (búsqueda binaria con `rt_malloc`).
  - `.so` de 97 KB, sin `.bss`, con 55 importaciones exportadas.
- **Paquete:** `pruebas/LITE3_41304_1_dial_p11.zip` (rehecho), 3 986 876 B, MD5 77717d3769833716b8ea2ba2fac15684. Son 41 archivos y 5,0 MB en el reloj.

### Resultado p11 (8 de diciembre de 2026, 10:56) ✅ EL MAPA VECTORIAL FUNCIONA EN EL RELOJ
- Segundo intento, con los archivos alineados a 4 bytes: se instaló en 2 min 29 s (entireStart 10:54:09 → EntireEndRsp 10:56:38). Eran 5 007 264 B (≈34 KB/s), sin errores ni ANR. **Esto confirma que el error 21 venía del tamaño no alineado.**
- Foto en z17: dibuja calles, edificios, parque y avenidas (naranja) con la flecha y el cono encima.
  - **193 ms** el primer dibujo (9 celdas, 31 KB leídos de la flash).
  - **RAM libre: 123 KB** como mayor bloque, después de reservar los ~130 KB nuestros (búfer de 106 KB, puntos de 24 KB y celdas).
- Pendiente: medir z18/z15/z16 (z15 es la vista más cargada), ver el redibujo al moverse y probar el GPS en movimiento.

### Primer intento de la p11 (8 de diciembre de 2026, 10:40) ❌: archivos con tamaño no múltiplo de 4
- El reloj aceptó el inicio y el espacio (`needTotalBlock=2456`, `blockLeft=7368`). Pero al **inicio del primer archivo** (`v_005.bin`, 204 797 B) respondió `03 00 15 00` y el SDK dio `Device Reponse Error Code:21`; no llegó a enviar datos. Log: `datos/logs/instalacion_p11.log`.
- Después, Mibro Fit reinstaló sola la esfera ORIGINAL (8 archivos, 297 KB, OK). El reloj quedó bien.
- ⚠️ Tras el fallo, Mibro Fit **sobrescribió `DCIM/dial/41304_1_dial.zip`** con la esfera original, que descargó de nuevo (149 369 B, 10:40). Las dos instalaciones siguientes (10:45 y 10:49) fueron de la original. **Después de cualquier fallo hay que volver a hacer el push** y comprobar el MD5 en el teléfono.
- **Causa probable:** todos los archivos aceptados en p0–p10 y en las esferas oficiales miden un múltiplo de 4 bytes; los `v_*.bin` no lo eran.
- **Arreglos:**
  - `generar_vectorial.py` rellena con ceros cada archivo hasta un múltiplo de 4.
  - `rearmar_zip.py` se niega a empaquetar archivos de tamaño no alineado.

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

## Investigación: mapa completo sin descargar zonas (8 de diciembre de 2026)
**Problema del ráster.**
- Con paleta de 256 colores, 1 pieza de 466 px pesa 218 KB y en z17 cubre unos 0,3 km². Eso da unos 730 KB/km² en z17 y unos 2,9 MB/km² en z18; Plaza Víquez (1 km²) en z17+z18 ya ocupa 5,7 MB.
- El reloj tiene unos 11,6 MB libres. Solo la GAM (~1 300 km²) en z17 necesitaría ~1 GB.
- Ni con ezip (≈4× más compacto) cabe una ciudad en z16–z18. El ráster sirve solo para zonas pequeñas.

**Alternativa: mapa vectorial dibujado en el reloj.**
- Extracto de OSM de Geofabrik: `datos/osm_pbf/costa-rica-latest.osm.pbf` (39 MB, 7 de diciembre de 2026). Medido con `herramientas/medir_vectorial.py` (pyosmium).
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
- Tiles: `mapas/una_omar_dengo/` (campus Omar Dengo, Heredia), z16 de 2×2 y z17 de 3×3 piezas de 466 px. bbox -84.1140, 9.9960, -84.1060, 10.0040. Caché de OSM en `datos/osm_cache`.
- OSM bloqueó el primer User-Agent con una imagen "Access blocked" servida con HTTP 200. Revisa visualmente los tiles nuevos.

## Formato de las esferas (verificado con wf_50231)
- Estructura del zip: `dyn/dynamic_app/watchface/installer/{wf_N.so, wf_N_res.so, wf_N_tn.bin, wf_N.dsc}` y `dyn/dynamic_app/watchface/wf_N/ezip/*.bin`.
- **CRC:** en todos los archivos (incluido el `.dsc`), los últimos 4 bytes son el CRC-32/MPEG-2 (little-endian) de todo lo anterior. La herramienta es `herramientas/crc_mpeg2.py`; los 6 archivos de la esfera dan OK.
- Los `.so` son ELF DYN compilados con GCC 8.2.1, ARMv8-M Mainline, FPv5 SP y hard-float.
- **Contrato de entrada** (sacado del desensamblado):
  - `module_init` reserva el gestor de recursos (44 B), carga el idioma y llama a `<registro>()`.
  - `<registro>` llama a `app_clock_register("wf_N", titulo, &ops, 0)`, donde `ops = {create, pause, resume, destroy}`.
  - `create` arma la UI con LVGL 7. `pause` y `resume` paran y relanzan el `lv_task`. `destroy` se desuscribe y libera los datos del usuario.
- `lv_i18n_lang_pack` no lo da el firmware sino `wf_N_res.so`.
- Las imágenes se cargan con `lv_img_set_src(img, "/dyn/dynamic_app/watchface/wf_N/ezip/xxx.bin")`. Cabecera ezip: lv_img_header (4 B) + tamaño (BE).
- El `.dsc` (76 B) contiene los nombres de los archivos y un CRC. El resto de su formato no se ha estudiado.

## Pendiente
- [ ] Descargar una esfera para el GS (466×466) en Mibro Fit y localizar su caché en el teléfono.
- [ ] Averiguar qué servicio o ID de datos publica la ubicación (desensamblar alrededor de `gps_loc` y `datas_register`).
- [ ] Conseguir `ezip` para macOS/Linux (SDK de SiFli) o usar `ezip.exe` del repo de m0tral.
- [ ] Estudiar el formato del `.dsc` y escribir un script que empaquete el zip.
- [x] Instalar el toolchain y compilar `visor/` (p2 y p3).
- [ ] **Depender menos del teléfono (pendiente de diagnóstico, decidido el 8 de diciembre de 2026).** Hoy la ubicación llega al 100 % del teléfono (Bluetooth + Mibro Fit, ~100 m, cada ~30 s quieto). El mapa, la brújula y la hora funcionan sin él. Dos pasos a valorar:
  1. **GPS del reloj durante un deporte (riesgo bajo):** esfera de diagnóstico que, con un deporte al aire libre iniciado desde el reloj, lea el contexto NMEA (`*(0x20049764+4)`, flags +0x3C, posible lat/lon `double` en +0x40/+0x48, velocidad +0x58, rumbo +0x5C) y confirme los offsets. Si se confirman, la esfera usaría el GPS propio en deportes (sin teléfono y más preciso, a costa de batería). Sustituye la tarea anterior "Validar los offsets NMEA con la p3".
  2. **Encender el GPS del reloj desde la esfera, sin deporte (riesgo alto):** llamar al driver del chip GNSS (alrededor de 0x101E0300, protocolo propietario `COM1`/`GNR`/`BDR`). Solo después de confirmar el paso 1, y con un dump de respaldo de la flash.
- [ ] Probar fuera de casa el arreglo de p24: al encender la pantalla tras caminar debe aparecer el último punto, no la casa.
- [x] Visor con el contrato real: `visor/p4_mapa.c`.
