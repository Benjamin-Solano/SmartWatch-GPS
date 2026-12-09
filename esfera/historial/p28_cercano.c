/*
 * p28: p27 con "lo más cercano" y tema plano azul.
 *
 *   - Tocar el recuadro de la hora cambia lo que se busca: apagado → Parada → Súper → Pulpería →
 *     Comida → Café → Salud → apagado. Debajo del estado aparece "Parada · 180 m".
 *   - Un marcador (el ícono del lugar con aro del color de acento) señala el más cercano: sobre el
 *     lugar si se ve en la pantalla, o en el borde (radio R_MARCA) en su dirección si no.
 *   - Datos: ezip/v_poi.bin (herramientas/indice_poi.py, sacado de las celdas del mapa): por tipo,
 *     lista {X, Y, nombre} ordenada por X. Búsqueda binaria + ventana en X de ±1 km, ±4 km o ±20 km:
 *     se leen unos pocos KB. Se repite al moverse 25 m o al cambiar la selección.
 *   - Tema: plano_azul (Makefile).
 *
 * (Texto de p27:)
 * p27: p26 con más mapa por delante, flecha atenuada con dato viejo y tema oscuro amarillo.
 *
 *   - La posición ya no va en el centro sino DESP_Y px más abajo (≈ 2/3 de la pantalla): con el mapa
 *     girando (rumbo arriba) se ve más de lo que viene y menos de lo que quedó atrás. Se dibuja
 *     centrando la vista en el punto que queda DESP_Y px por delante (girado con el rumbo), así que
 *     vmapa.h no cambia y las celdas cargadas siguen cubriendo el círculo de la pantalla.
 *   - Flecha (o punto) atenuada al OPA_VIEJO cuando la ubicación no es en vivo o tiene VIEJO_S s o más.
 *   - Tema: oscuro_amarillo (Makefile).
 *
 * (Texto de p26:)
 * p26: p25 con el giro animado (más fluido).
 *
 *   - En p25 el mapa saltaba de golpe al rumbo nuevo cuando cambiaba 8° o más (como mucho 4 veces por
 *     segundo, por la tarea de 250 ms). Ahora, mientras hay giro pendiente, la tarea corre cada
 *     ANIM_MS (30 ms) y cada vuelta acerca el mapa al rumbo un 40 % de lo que falta (entre 1° y 20°
 *     por cuadro): pasos chicos que frenan al llegar. El límite real es el redibujo (~28 ms de dibujo
 *     z18 + ~71 ms de refresco de LVGL), o sea unos 8–10 cuadros por segundo.
 *   - Zona muerta de 3° sobre el rumbo de la brújula: quieto no tiembla.
 *   - Durante el giro se ocultan nombres e íconos (no se recolocan en cada cuadro); al parar vuelven.
 *   - Fuera del giro la tarea vuelve a 250 ms (lo demás funciona como en p25).
 *
 * (Texto de p25:)
 * p25: p24 con el mapa que gira (rumbo hacia arriba, como el minimapa de un videojuego).
 *
 *   - LVGL 7 no puede girar imágenes indexadas, así que el giro lo hace nuestro dibujador: vmapa.h
 *     con VM_GIRO gira cada punto alrededor del centro antes de rasterizar (cos/sen en Q14).
 *     Calles, áreas, íconos y candidatos a rótulo salen ya girados; los rótulos siguen horizontales.
 *   - La flecha queda fija apuntando hacia arriba. El mapa se vuelve a dibujar cuando el rumbo cambia
 *     GIRO_MIN décimas de grado o más (8°), para no redibujar con el temblor de la brújula
 *     (cada redibujo z18 ≈ 28 ms + ~71 ms de refresco de pantalla).
 *   - Una "N" en el borde marca dónde queda el norte. Sin brújula, el mapa vuelve a norte arriba.
 *
 * (Texto de p24:)
 * p24: VERSIÓN ESTABLE = p23 + arranque en la última ubicación conocida + z18 por defecto.
 *
 *   - Antes, al encender la pantalla (resume) la fijación que ya estaba en S+0x130 se tomaba como
 *     base "vieja" y se ignoraba, así que se usaba la ubicación del clima (la casa) hasta que llegaba
 *     una nueva (~5 s). Ahora, si esa fijación es la última que vio la esfera, se sigue usando con su
 *     antigüedad real (tick_vivo). Si es desconocida (p. ej. tras create), también se muestra, como
 *     "GPS · esperando", hasta que llegue una nueva. La ubicación del clima solo se usa si S+0x130
 *     está vacía o no es válida.
 *   - Zoom inicial 18 (más legible en la calle); el toque sigue alternando z17/z18.
 *
 * (Texto de p23:)
 * p23: VERSIÓN ESTABLE = p22 sin el texto "© OpenStreetMap" en pantalla (pedido del usuario).
 *
 *   - La atribución de los datos (© colaboradores de OpenStreetMap, ODbL) queda en el repositorio
 *     (diseno/README.md, NOTAS.md). Si la esfera se distribuye o se muestra en público,
 *     hay que volver a mostrarla en algún lugar razonable (ver NOTAS.md).
 *   - El hueco que reservaba la etiqueta para los rótulos queda vacío: los nombres e íconos pueden
 *     usar también la parte de abajo.
 *
 * (Texto de p22:)
 * p22: VERSIÓN ESTABLE = p21 sin la línea de diagnóstico.
 *
 *   - Se quitan la etiqueta de abajo y los refrescos forzados con lv_refr_now que solo servían para
 *     medir (LVGL vuelve a refrescar a su ritmo). Los tiempos de dibujo, archivos y nombres siguen
 *     saliendo por la consola (rt_kprintf) al redibujar.
 *   - Medidas de p21 en el reloj (ms): z18 dibujo 28, rótulos 3, pantalla completa 71, giro de flecha 24.
 *
 * (Texto de p21:)
 * p21: p20 con menos trabajo de pantalla.
 *
 *   - Cono de la flecha más corto: radio 60 px (antes 85), imagen de 120x120 en lugar de 170x170
 *     (flechachica_<tema>.h): cada giro repinta la mitad de área. Vuelve el antialias (en p20 no ahorró nada).
 *   - El mapa se redibuja si la posición se movió >= 12 px (antes 6): con el error de ~100 m de las
 *     fijaciones del teléfono, los saltos pequeños son ruido y cada redibujo cuesta ~80 ms de pantalla.
 *
 * (Texto de p20:)
 * p20: p19 con el DIBUJO INDEXADO POR CLASE y la flecha más ligera.
 *
 *   - vmapa.h: al cargar una celda se anota dónde empieza cada clase (los elementos ya vienen ordenados
 *     por clase desde generar_vectorial.py); cada etapa recorre solo su tramo, en lugar de decodificar la
 *     celda entera 12 veces. Mismo mapa píxel a píxel (comprobado en la Mac), sin regenerar archivos.
 *   - Flecha y cono rotados SIN antialias (lv_img_set_antialias(.., 0)) para abaratar cada giro.
 *   - Diagnóstico: d io r n lv fl (se quitó dec).
 *
 * (Texto de p19:)
 * p19: p18b más RÁPIDA y con MEDIDAS de tiempo en pantalla (ver NOTAS.md, "Tiempos y latencia").
 *
 *   - La ubicación nueva se revisa cada 250 ms (antes cada 2 s): una fijación se ve en <= 0,25 s.
 *   - Archivos del mapa abiertos todo el tiempo (índice, nombres y hasta 2 de datos) en lugar de
 *     open/lseek/read/close en cada lectura; si open falla, se vuelve al modo anterior.
 *   - Caché en RAM de 32 nombres de calle ya leídos.
 *   - Línea de diagnóstico abajo (temporal), en ms:
 *       d = dibujo (vm_dibujar), io = lectura de archivos dentro del dibujo, dec ~ decodificar las celdas
 *       12 veces (una pasada medida aparte x 12), r = rótulos (n = lectura de nombres), lv = refresco de
 *       LVGL tras redibujar (lv_refr_now), fl = refresco al girar la flecha (máximo de los últimos 2 s).
 *
 * (Texto de p18:)
 * p18: p17 recibiendo la UBICACIÓN EN VIVO del teléfono (experimento, solo firmware v1102).
 *
 *   - El firmware descarta las ubicaciones que manda el teléfono (orden BLE 0x4E -> 0x1017BC78) si no hay
 *     un deporte con GPS en curso, y además le pide al teléfono que pare (ver NOTAS.md, "Por qué siempre
 *     sale 'dato viejo'"). Mientras la esfera está visible, p28 pone en el estado del módulo de deportes
 *     (S = 0x200541F8) las banderas que esa función exige y lee la fijación que guarda en S+0x130.
 *   - F (u16 en S+0): se ponen 0x1001 (deporte con GPS), 0x4000 (ya pasaron 2 s desde el arranque: copia
 *     cada fijación sin esperar) y 0x80 (aviso de "GPS listo" ya dado: no vibra); se quitan 0x2 y 0x2000.
 *     S+4 bit 0 a 0 y S+7 >= 4. Todo se guarda antes y se restaura en pause/destroy (o al reiniciar).
 *   - Solo se activa si el código del firmware coincide (firmas) y si el mutex S+0x9C que toma el
 *     servicio de deportes al recibir la fijación es un rt_mutex válido (tipo 3); si hay un deporte real,
 *     no toca nada y solo lee.
 *   - Fijación nueva = cambia su hora (u32 en S+0x130); la antigüedad se mide con nuestro rt_tick desde
 *     que la vemos (S+0x12C no sirve: en la primera prueba dio 978 min al encender la pantalla). Orden lon/lat en S+0x130 no
 *     confirmado: se usa el que cae más cerca del centro del mapa.
 *   - Línea de estado: "GPS · hace N s", "GPS · esperando" (modo activo, sin fijación nueva aún),
 *     "GPS · dato viejo" (solo el dato antiguo de la orden 0x26) o "GPS · sin acceso" (no se pudo activar).
 *
 * (Texto de p17:)
 * p17: p16 con la HORA arriba, como en el diseño de Figma.
 *
 *   - Recuadro arriba al centro con el fondo del tema al 85 %: la hora en 32 px (fuente registrada más
 *     cercana a los 30 px de Figma) con el color del texto y debajo una línea de estado de 16 px con el
 *     color de acento: "GPS · hace 3 s", "GPS · dato viejo", "sin ubicación", "calibra la brújula"...
 *   - Hora local con time() (en este reloj ya da la hora local, ver p6) y formato 12/24 h de
 *     mbr_config_get_time_format() (1 = 12 h, como hace el firmware para mostrar AM/PM).
 *   - El diagnóstico (ms de dibujo y rótulos, celdas, KB leídos, RAM) pasa a la consola (rt_kprintf).
 *
 * (Texto de p16:)
 * p16: p15 con el TEMA de Figma (por defecto "Póster turquesa", diseno/temas.json).
 *
 *   - Paleta, anchos de línea por zoom y orden de dibujo generados por herramientas/temas_figma.py
 *     (visor/tema_<tema>.h, incluido por vmapa.h con -DTEMA_H). Calles sin borde: el borde tiene el
 *     mismo color que el relleno, así que esa etapa se omite.
 *   - Rayado diagonal de las cuadras: color 13 en los píxeles con (x - y) % 6 == 0, sobre los edificios
 *     y debajo de parques, agua y calles (como en Figma).
 *   - Rótulos, texto de arriba y créditos con el fondo del mapa al 85 % y el texto del tema.
 *   - Flecha y cono del color de acento; íconos con un solo color (círculo crema, pictograma turquesa).
 *   - make p16 TEMA=<tema> elige otro tema (temas_figma.py --lista).
 *
 * (Texto de p15:)
 * p15: p14 con letra más pequeña y más puntos de interés.
 *
 *   - Nombres de calles y texto de diagnóstico con la fuente de 16 px del sistema
 *     (lv_ext_set_local_font(obj, 0, color): tamaños registrados 16/18/22/26/32/40/48/56/64/72/80 px;
 *     0..11 es un índice de esa tabla, ver NOTAS.md).
 *   - Hasta 24 íconos en z17 y z18 (antes 12/16), que pueden tocarse entre sí; hasta 96 candidatos.
 *   - Un ícono vale si su centro está en el círculo de la pantalla; la reserva de la flecha baja a 40×40 px.
 *
 * (Texto de p14:)
 * Prueba p14: solo z17/z18 e íconos minimalistas (Maki/Temaki, CC0) con 14 tipos (VMAP v4).
 *
 *   - Un toque alterna z17 <-> z18; el paquete ya no lleva la rejilla general (z15/z16).
 *   - Tipos: hospital, clínica, centro comercial, museo, escuela, universidad, parada, supermercado
 *     (Palí, Más x Menos...), pulpería/minisúper/abastecedor, panadería, ferretería, restaurante,
 *     comida rápida y café (SVG de herramientas/iconos; iconos_poi.h).
 *
 * (Texto de p13:)
 * Prueba p13: p12 + PUNTOS DE INTERÉS (VMAP v3).
 *
 *   - 18 500 puntos de OSM en la GAM: hospitales, centros comerciales, museos, escuelas, clínicas,
 *     paradas de bus, restaurantes/cafés y tiendas (nodos y centros de áreas), guardados en las celdas.
 *   - Íconos ARGB de 26 px incrustados (iconos_poi.h, herramientas/iconos_poi.py: se pueden cambiar por
 *     PNG de Figma con --dir). Hasta 5/8/12/16 íconos en z15/z16/z17/z18, por importancia y cercanía.
 *   - Por zoom: z15 hospitales, centros comerciales y museos; z16 también escuelas y clínicas; z17/z18 todo.
 *   - Primero se colocan los nombres de calles; los íconos van donde no tapan nombres, flecha ni textos.
 *
 * (Texto de p12:)
 * Prueba p12: p11 + NOMBRES DE CALLES.
 *
 *   - Datos VMAP v2 (mapas/gam_vectorial): cada vía con nombre lleva su índice en ezip/v_nom.bin
 *     (6 160 nombres abreviados: "Av.", "C.", ...).
 *   - Al dibujar, vmapa.h junta las calles visibles con su tramo más largo; vm_rotular elige hasta
 *     8 rótulos sin solaparse entre sí, con el texto de arriba, la flecha ni los créditos, y dentro
 *     del círculo de la pantalla. Rótulos horizontales: lv_label con la fuente pequeña del tema,
 *     fondo blanco semitransparente.
 *   - Por zoom se rotulan: z15 terciarias o más, z16 también calles, z17/z18 todo lo que tenga nombre.
 *   - El texto de diagnóstico añade los ms de los rótulos.
 *
 * (Texto de p11:)
 * Prueba p11: MAPA VECTORIAL de toda la GAM dibujado en el reloj (formato VMAP, vmapa.h).
 *
 *   - Datos: mapas/gam_vectorial (herramientas/generar_vectorial.py), unos 4,6 MB en 24 archivos
 *     ezip/v_idx.bin + ezip/v_NNN.bin. Se leen solo las celdas visibles (caché de 20 celdas).
 *   - Dibujo propio en un búfer LV_IMG_CF_INDEXED_4BIT de 466×466 (106 KB, rt_malloc) que se
 *     muestra con un lv_img; zoom z15..z18 (un toque cambia: 17 -> 18 -> 15 -> 16 -> 17).
 *   - La vista sigue la posición del teléfono (pedida cada 8 s); la flecha con cono va en el centro.
 *   - Diagnóstico en pantalla: ms de dibujo, celdas, KB leídos y mayor bloque de RAM libre.
 */
#include <stdint.h>
#include <stddef.h>

typedef struct _lv_obj_t lv_obj_t;
typedef struct _lv_task_t lv_task_t;
typedef int16_t lv_coord_t;
typedef uint8_t lv_event_t;
typedef void (*lv_task_cb_t)(lv_task_t *);
typedef void (*lv_event_cb_t)(lv_obj_t *obj, lv_event_t ev);
struct rt_dlmodule;

/* Firmware: todas exportadas en datos/v1102/exports_hcpu.tsv */
extern lv_obj_t *lv_obj_create(lv_obj_t *parent, const lv_obj_t *copy);
extern lv_obj_t *lv_img_create(lv_obj_t *parent, const lv_obj_t *copy);
extern void lv_img_set_src(lv_obj_t *img, const void *src);
extern void lv_img_set_auto_size(lv_obj_t *img, int en);
extern void lv_obj_align(lv_obj_t *obj, const lv_obj_t *base, uint8_t align, lv_coord_t x, lv_coord_t y);
extern void lv_obj_set_pos(lv_obj_t *obj, lv_coord_t x, lv_coord_t y);
extern void lv_obj_set_size(lv_obj_t *obj, lv_coord_t w, lv_coord_t h);
extern void lv_obj_set_hidden(lv_obj_t *obj, int en);
extern void lv_obj_set_click(lv_obj_t *obj, int en);
extern void lv_obj_set_event_cb(lv_obj_t *obj, lv_event_cb_t cb);
extern void lv_page_glue_obj(lv_obj_t *obj, int glue);
extern void lv_obj_set_parent_event(lv_obj_t *obj, int en);
extern lv_obj_t *lv_label_create(lv_obj_t *parent, const lv_obj_t *copy);
extern void lv_label_set_text(lv_obj_t *label, const char *text);
extern void lv_label_set_align(lv_obj_t *label, uint8_t align);
extern void lv_obj_set_style_local_bg_opa(lv_obj_t *obj, uint8_t part, uint8_t state, uint8_t opa);
extern void lv_obj_set_style_local_bg_color(lv_obj_t *obj, uint8_t part, uint8_t state, uint16_t color);
extern void lv_obj_set_style_local_text_color(lv_obj_t *obj, uint8_t part, uint8_t state, uint16_t color);
extern void lv_obj_set_style_local_radius(lv_obj_t *obj, uint8_t part, uint8_t state, lv_coord_t r);
extern void lv_obj_set_style_local_border_color(lv_obj_t *obj, uint8_t part, uint8_t state, uint16_t color);
extern void lv_obj_set_style_local_border_width(lv_obj_t *obj, uint8_t part, uint8_t state, lv_coord_t w);
extern void lv_obj_set_style_local_image_opa(lv_obj_t *obj, uint8_t part, uint8_t state, uint8_t opa);
extern void lv_obj_set_style_local_border_opa(lv_obj_t *obj, uint8_t part, uint8_t state, uint8_t opa);
extern void lv_img_set_angle(lv_obj_t *img, int16_t angle);       /* décimas de grado */
extern void lv_img_set_pivot(lv_obj_t *img, lv_coord_t x, lv_coord_t y);
extern void lv_img_set_antialias(lv_obj_t *img, int en);
typedef struct { float azimut; float r1, r2; int32_t precision; } brujula_t;   /* 16 B, ver NOTAS.md */
extern int mbr_app_sensor_get_compass_data(brujula_t *c);
extern void mbr_app_sensor_open_mag_from_wface(int on);
extern lv_task_t *lv_task_create(lv_task_cb_t cb, uint32_t period, uint8_t prio, void *user_data);
extern void lv_task_del(lv_task_t *task);
extern void lv_task_set_period(lv_task_t *task, uint32_t period);
extern int rt_snprintf(char *buf, unsigned long size, const char *fmt, ...);
extern void rt_kprintf(const char *fmt, ...);
extern void *rt_malloc(unsigned long size);
extern void rt_free(void *p);
extern uint32_t time(void *t);
extern uint32_t rt_tick_get(void);
extern uint32_t rt_tick_from_millisecond(int32_t ms);   /* time_t de 32 o 64 bits: en ambos casos r0 = los 32 bits bajos */
extern void *dlmodule_get_user_data(const char *name, uint32_t size);
extern void dlmodule_free_user_data(const char *name);
extern struct rt_dlmodule *dlmodule_find(const char *name);
extern void dlmodule_set_res_mng(struct rt_dlmodule *m, void *res);
extern void *dlmodule_get_res_mng(struct rt_dlmodule *m);
extern void lv_ext_res_mng_builtin_init(void *res, const void *lang_pack);
extern void lv_ext_res_mng_builtin_destroy(void *res);
extern int lv_ext_get_locale(void);
extern void lv_ext_set_locale(void *res, int locale);
extern const char *lv_ext_str_get(void *res, int id, const char *def);
extern const char lv_i18n_lang_pack[];   /* de wf_30220_res.so */

typedef struct {
    int (*create)(lv_obj_t **raiz);
    int (*pause)(void);
    int (*resume)(void);
    int (*destroy)(void);
} clock_ops_t;
extern int app_clock_register(const char *id, const char *name, const clock_ops_t *ops, int flags);
#define WF_ID       "wf_30220"
#define DIR_MAPA    "/dyn/dynamic_app/watchface/" WF_ID "/ezip/"
#define PANTALLA    466
#define RADIO_PUNTO 10
#define DESP_Y      80          /* la posición va 80 px por debajo del centro (y = 313, ≈ 2/3) */
#define Y_POS       (PANTALLA / 2 + DESP_Y)
#define VIEJO_S     60          /* a partir de aquí la ubicación se considera vieja */
#define OPA_VIEJO   90          /* opacidad de la flecha/punto con ubicación vieja (de 255) */
#define R_MARCA     196         /* radio del borde donde va el marcador de lo más cercano */
#define MARCA_LADO  (ICONO_LADO + 8)
#define BUSCAR_M    25          /* volver a buscar al moverse estos metros */
#define ZONA_MUERTA 30          /* décimas de grado: cambio de rumbo que mueve el objetivo del giro */
#define PASO_MIN    10          /* paso mínimo del giro por cuadro (1°); por debajo, el giro termina */
#define PASO_MAX    200         /* paso máximo por cuadro (20°) */
#define ANIM_MS     30          /* periodo de la tarea mientras el mapa gira */
#define TAREA_MS    250         /* periodo normal de la tarea */
#define RADIO_NORTE 218         /* distancia del centro a la "N" */
#define CADA_S      8           /* volver a pedir la ubicación si la última tiene más de 6 s */

/* LVGL 7 */
#define LV_ALIGN_IN_TOP_MID     2
#define LV_ALIGN_IN_BOTTOM_MID  5
#define LV_LABEL_ALIGN_CENTER   1
#define LV_EVENT_SHORT_CLICKED  3
#define LV_RADIUS_CIRCLE        0x7FFF
#define PART_MAIN 0
#define STATE_DEF 0
#define BLANCO  0xFFFFu
#define NEGRO   0x0000u
#define AZUL    0x041Fu

typedef struct {
    uint32_t header;            /* lv_img_header_t de LVGL 7: cf:5 always_zero:3 reserved:2 w:11 h:11 */
    uint32_t data_size;
    const uint8_t *data;
} lv_img_dsc_t;
#ifndef TEMA_H
#error "compilar con -DTEMA_H=... (make p16)"
#endif
#include FLECHA_H
#include ICONOS_H         /* generado: ICONOS[8] (lv_img_dsc_t ARGB de ICONO_LADO px), ICONO_LADO */        /* generado: FLECHA (lv_img_dsc_t, ARGB 170×170: flecha + cono, punta al norte) */

/* Archivos POSIX del firmware (exportados) */
extern int open(const char *path, int flags, ...);
extern int read(int fd, void *buf, unsigned long n);
extern long lseek(int fd, long off, int whence);
extern int close(int fd);
extern void lv_img_cache_invalidate_src(const void *src);
extern void lv_obj_invalidate(lv_obj_t *obj);
extern lv_coord_t lv_obj_get_width(const lv_obj_t *obj);
extern lv_coord_t lv_obj_get_height(const lv_obj_t *obj);
extern lv_coord_t lv_obj_get_y(const lv_obj_t *obj);
extern const void *lv_theme_get_font_small(void);
extern void lv_ext_set_local_font(lv_obj_t *obj, uint8_t tam, uint16_t color);   /* tam 0..11 = índice, >11 = px */
#define FUENTE_16PX 0
#define FUENTE_32PX 3
extern uint8_t mbr_config_get_time_format(void);   /* 1 = 12 h */
extern void lv_obj_set_style_local_text_font(lv_obj_t *obj, uint8_t part, uint8_t state, const void *font);

/* ---- Plataforma para vmapa.h ---- */
/* Archivos abiertos: [0] índice, [1] nombres, [2] lugares, [3..4] datos. Se guarda fd + 1 (0 = cerrado). */
#define N_FD 5
typedef struct { int fd1; int archivo; uint32_t uso; } fd_abierto_t;
static uint32_t *medida_io(void);

static int abrir_ruta(int archivo)
{
    char ruta[64];
    if (archivo == -2)
        rt_snprintf(ruta, sizeof ruta, DIR_MAPA "v_nom.bin");
    else if (archivo == -3)
        rt_snprintf(ruta, sizeof ruta, DIR_MAPA "v_poi.bin");
    else if (archivo < 0)
        rt_snprintf(ruta, sizeof ruta, DIR_MAPA "v_idx.bin");
    else
        rt_snprintf(ruta, sizeof ruta, DIR_MAPA "v_%03d.bin", archivo);
    return open(ruta, 0);
}

static fd_abierto_t *tabla_fd(void);

static int vm_leer(int archivo, uint32_t desp, void *dst, uint32_t n)
{
    uint32_t t0 = rt_tick_get();
    fd_abierto_t *t = tabla_fd();
    int r = -1, fd = -1;
    fd_abierto_t *ranura = NULL;
    if (t) {
        if (archivo == -1) ranura = &t[0];
        else if (archivo == -2) ranura = &t[1];
        else if (archivo == -3) ranura = &t[2];
        else {
            fd_abierto_t *viejo = &t[3];
            for (int i = 3; i < N_FD; i++) {
                if (t[i].fd1 && t[i].archivo == archivo) { ranura = &t[i]; break; }
                if (!t[i].fd1 || t[i].uso < viejo->uso) viejo = &t[i];
            }
            if (!ranura) {
                if (viejo->fd1) { close(viejo->fd1 - 1); viejo->fd1 = 0; }
                ranura = viejo;
            }
        }
        if (!ranura->fd1) {
            int f = abrir_ruta(archivo);
            if (f >= 0) { ranura->fd1 = f + 1; ranura->archivo = archivo; }
        }
        if (ranura->fd1) {
            ranura->uso = t0;
            fd = ranura->fd1 - 1;
        }
    }
    if (fd >= 0) {                                    /* archivo ya abierto */
        if (lseek(fd, (long)desp, 0) == (long)desp)
            r = read(fd, dst, n);
    } else {                                          /* sin tabla o open falló: como antes */
        fd = abrir_ruta(archivo);
        if (fd >= 0) {
            if (lseek(fd, (long)desp, 0) == (long)desp)
                r = read(fd, dst, n);
            close(fd);
        }
    }
    uint32_t *io = medida_io();
    if (io) *io += rt_tick_get() - t0;
    return r;
}
static void *vm_alloc(uint32_t n) { return rt_malloc(n); }
static void vm_free(void *p) { rt_free(p); }
#include "vmapa.h"

/* sen(0..90°) en Q14 */
static const int16_t SENO_Q14[91] = { 0, 286, 572, 857, 1143, 1428, 1713, 1997, 2280, 2563, 2845, 3126, 3406, 3686, 3964, 4240, 4516, 4790, 5063, 5334, 5604, 5872, 6138, 6402, 6664, 6924, 7182, 7438, 7692, 7943, 8192, 8438, 8682, 8923, 9162, 9397, 9630, 9860, 10087, 10311, 10531, 10749, 10963, 11174, 11381, 11585, 11786, 11982, 12176, 12365, 12551, 12733, 12911, 13085, 13255, 13421, 13583, 13741, 13894, 14044, 14189, 14330, 14466, 14598, 14726, 14849, 14968, 15082, 15191, 15296, 15396, 15491, 15582, 15668, 15749, 15826, 15897, 15964, 16026, 16083, 16135, 16182, 16225, 16262, 16294, 16322, 16344, 16362, 16374, 16382, 16384 };

static int32_t seno_q14(int g)                      /* g en grados, cualquier valor */
{
    g %= 360;
    if (g < 0) g += 360;
    if (g <= 90) return SENO_Q14[g];
    if (g <= 180) return SENO_Q14[180 - g];
    if (g <= 270) return -SENO_Q14[g - 180];
    return -SENO_Q14[360 - g];
}

/* Gira el mapa para que el rumbo 'd10' (décimas de grado) quede hacia arriba */
static void poner_giro(vm_t *vm, int d10)
{
    int g = (d10 + 5) / 10;
    vm->gs = seno_q14(g);
    vm->gc = seno_q14(g + 90);
}

#define LV_IMG_CF_INDEXED_4BIT 9
#define Z_INICIAL 18
#define MOVER_PX  12            /* redibujar si la posición se movió al menos esto en pantalla */
#define N_ROT     8             /* rótulos de calle como máximo */
#define N_ICONOS  24            /* íconos de puntos de interés como máximo */
static const uint8_t MAX_ICONOS[4] = { 5, 8, 24, 24 };   /* por zoom z15..z18 */

typedef struct {
    vm_t vm;
    lv_img_dsc_t dsc;
    lv_obj_t *mapa;
    lv_obj_t *punto;
    lv_obj_t *flecha;
    lv_obj_t *norte;            /* "N" en el borde */
    int giro;                   /* décimas de grado con que está girado el mapa dibujado (0 = norte arriba) */
    int objetivo;               /* rumbo al que va el giro (décimas de grado) */
    int girando;                /* 1 = animando el giro (tarea rápida, sin rótulos) */
    int viejo;                  /* -1 = sin aplicar; 1 = flecha atenuada (ubicación vieja) */
    uint32_t vx, vy;            /* centro de la vista dibujada (unidades z20) */
    /* lo más cercano */
    int sel;                    /* 0 = apagado, 1..N_GRUPOS */
    int poi_ok;                 /* 1 = v_poi.bin leído, -1 = no hay */
    float mpu;                  /* metros por unidad z20 */
    uint32_t poi_desp[16], poi_n[16];
    int busq_sel;               /* selección de la última búsqueda (-1 = repetir) */
    uint32_t busq_x, busq_y;    /* posición de la última búsqueda */
    int cerca_tipo;             /* -1 = no encontrado */
    uint32_t cerca_x, cerca_y;
    int cerca_m;                /* metros, -1 = no hay */
    int ult_sel, ult_m;
    lv_obj_t *marca, *marca_img;
    int marca_tipo;
    lv_obj_t *cerca;            /* tercera línea del recuadro: "Parada · 180 m" */
    char texto_cerca[40];
    uint32_t tick_lento;        /* última vuelta "lenta" (cada 250 ms) */
    lv_obj_t *caja;            /* recuadro de la hora */
    lv_obj_t *hora;
    lv_obj_t *info;            /* línea de estado debajo de la hora */
    int ult_min;
    lv_obj_t *rotulo[N_ROT];
    int32_t rot_nombre[N_ROT];  /* nombre que tiene ahora cada rótulo (-1 = ninguno) */
    int n_rot, ms_rot;
    lv_obj_t *icono[N_ICONOS];
    int8_t icono_tipo[N_ICONOS];
    int n_iconos;
    lv_task_t *tarea;
    int angulo;                 /* décimas de grado aplicadas a la flecha, -1 = sin brújula */
    int precision;              /* 0..3 de la brújula, -1 = sin datos */
    int vueltas;
    int z;
    int hay_pos;
    int32_t lat_e7, lon_e7;
    uint32_t t_pos;
    uint32_t cx, cy;            /* centro dibujado (unidades z20) */
    int dibujado_z;             /* zoom del último dibujo, 0 = nunca */
    int ms_dibujo, ms_max;
    uint32_t ram_max_kb;        /* mayor bloque que rt_malloc pudo dar (tras reservar lo nuestro) */
    int ult_s, ult_prec, ult_con_flecha;
    uint32_t tick_peticion;
    uint32_t t_visto, tick_visto;
    int fresco;
    int peticion_ok;
    int modo;                   /* 0 = sin modo deporte, 1 = activado por nosotros, 2 = deporte real, -1 = sin acceso */
    uint16_t f_guardado;        /* estado original del módulo de deportes */
    uint8_t s4_guardado, s7_guardado;
    uint32_t fij_base;          /* tiempo de S+0x130 al activar: una fijación es nueva si cambia */
    uint32_t fij_ult;           /* tiempo de la última fijación vista (su antigüedad se mide con nuestro tick) */
    int vivo;                   /* 1 = la posición viene de S+0x130 */
    int ultima;                 /* 1 = posición de S+0x130 de antigüedad desconocida (anterior a esta sesión) */
    uint32_t tick_vivo;
    int reactivaciones;
    fd_abierto_t fds[N_FD];
    uint32_t ticks_io;          /* ticks acumulados dentro de vm_leer */
    struct { int32_t id; char s[40]; } nom[32];   /* caché de nombres (id + 1; 0 = vacío) */
    int nom_sig;
    uint32_t ticks_nom;
    int ms_io, ms_nom;
    char texto[48];
    char texto_hora[12];
} estado_t;

static estado_t *E(void) { return (estado_t *)dlmodule_get_user_data(WF_ID, sizeof(estado_t)); }
static fd_abierto_t *tabla_fd(void) { estado_t *e = E(); return e ? e->fds : NULL; }
static uint32_t *medida_io(void) { estado_t *e = E(); return e ? &e->ticks_io : NULL; }

static void cerrar_archivos(estado_t *e)
{
    for (int i = 0; i < N_FD; i++)
        if (e->fds[i].fd1) { close(e->fds[i].fd1 - 1); e->fds[i].fd1 = 0; }
}

/* Nombre de calle con caché en RAM */
static int nombre_cache(estado_t *e, int32_t id, char *buf, int n)
{
    for (int i = 0; i < 32; i++)
        if (e->nom[i].id == id + 1) {
            int k = 0;
            while (e->nom[i].s[k] && k < n - 1) { buf[k] = e->nom[i].s[k]; k++; }
            buf[k] = 0;
            return k;
        }
    uint32_t t0 = rt_tick_get();
    int r = vm_nombre(id, buf, n);
    e->ticks_nom += rt_tick_get() - t0;
    if (r > 0 && r < (int)sizeof e->nom[0].s) {
        int i = e->nom_sig++ & 31;
        e->nom[i].id = id + 1;
        for (int k = 0; k <= r; k++) e->nom[i].s[k] = buf[k];
    }
    return r;
}

static uint32_t ticks_por_s(void)
{
    uint32_t t = rt_tick_from_millisecond(1000);
    return t ? t : 1000u;
}

/* ---- Ubicación del teléfono (ver NOTAS.md, "Resultado p3") ---- */
typedef struct { uint32_t getter, estructura; } fw_t;
static const fw_t FW[] = {
    { 0x10112FF0u, 0x20054368u },   /* v1099 */
    { 0x10113EA8u, 0x200543F8u },   /* v1102 */
};

static uint32_t estructura_tel(void)
{
    for (unsigned i = 0; i < sizeof(FW) / sizeof(FW[0]); i++) {
        const volatile uint16_t *ins = (const volatile uint16_t *)FW[i].getter;
        if (ins[0] == 0x4800 && ins[1] == 0x4770 && *(const volatile uint32_t *)(FW[i].getter + 4) == FW[i].estructura)
            return FW[i].estructura;
    }
    return 0;
}

/* ---- Modo deporte (ver cabecera y NOTAS.md) ---- */
#define DEP_S        0x200541F8u
#define DEP_F        (*(volatile uint16_t *)DEP_S)
#define DEP_B4       (*(volatile uint8_t *)(DEP_S + 4))
#define DEP_B7       (*(volatile uint8_t *)(DEP_S + 7))
#define DEP_TICK     (*(volatile uint32_t *)(DEP_S + 0x12C))
#define DEP_FIJ      (DEP_S + 0x130)                     /* u32 tiempo, pad, double, double */
#define DEP_MUTEX_T  (*(volatile uint8_t *)(DEP_S + 0x9C + 20))   /* rt_object.type (RT_NAME_MAX = 20) */
#define DEP_PONER    (0x1001u | 0x4000u | 0x0080u)
#define DEP_QUITAR   (0x0002u | 0x2000u)

extern uint32_t rt_hw_interrupt_disable(void);
extern void rt_hw_interrupt_enable(uint32_t nivel);

static int deporte_firmas_ok(void)
{
    const volatile uint16_t *a = (const volatile uint16_t *)0x1017BC78u;   /* acepta la fijación */
    const volatile uint16_t *m = (const volatile uint16_t *)0x1017A924u;   /* mensaje (5, 13) */
    return estructura_tel() == 0x200543F8u &&
           a[0] == 0xB570 && a[1] == 0x4D21 && a[2] == 0x4604 && a[3] == 0xF241 && a[4] == 0x0103 &&
           *(const volatile uint32_t *)0x1017BD00u == DEP_S &&
           *(const volatile uint32_t *)0x1010DD70u == DEP_S &&
           m[0] == 0xF8DF && m[1] == 0x74F4 && *(const volatile uint32_t *)0x1017AE1Cu == DEP_S;
}

static int deporte_aplicado(void)
{
    return (DEP_F & (DEP_PONER | DEP_QUITAR)) == DEP_PONER && !(DEP_B4 & 1) && DEP_B7 >= 4;
}

static void deporte_aplicar(void)
{
    uint32_t n = rt_hw_interrupt_disable();
    DEP_F = (uint16_t)((DEP_F | DEP_PONER) & ~DEP_QUITAR);
    DEP_B4 = (uint8_t)(DEP_B4 & ~1u);
    if (DEP_B7 < 4) DEP_B7 = 4;
    rt_hw_interrupt_enable(n);
}

static void deporte_activar(estado_t *e)
{
    if (e->modo == 1 || e->modo == 2)
        return;
    if (!deporte_firmas_ok() || (DEP_MUTEX_T & 0x7F) != 3) {
        e->modo = -1;
        return;
    }
    uint32_t t = *(const volatile uint32_t *)DEP_FIJ;
    if (t != e->fij_ult)                               /* si es la última que vimos, conserva su antigüedad */
        e->fij_base = e->fij_ult = t;
    if (DEP_F & 1) {                                   /* deporte real en curso: no tocar */
        e->modo = 2;
        return;
    }
    uint32_t n = rt_hw_interrupt_disable();
    e->f_guardado = DEP_F;
    e->s4_guardado = DEP_B4;
    e->s7_guardado = DEP_B7;
    rt_hw_interrupt_enable(n);
    deporte_aplicar();
    e->modo = 1;
    rt_kprintf("[" WF_ID "] p28 modo deporte: F %04x -> %04x, S4 %02x, S7 %u\n",
               (unsigned)e->f_guardado, (unsigned)DEP_F, (unsigned)e->s4_guardado, (unsigned)e->s7_guardado);
}

static void deporte_restaurar(estado_t *e)
{
    if (e->modo == 1) {
        uint32_t n = rt_hw_interrupt_disable();
        DEP_F = e->f_guardado;
        DEP_B4 = e->s4_guardado;
        DEP_B7 = e->s7_guardado;
        rt_hw_interrupt_enable(n);
        rt_kprintf("[" WF_ID "] p28 modo deporte restaurado: F %04x (%d reactivaciones)\n",
                   (unsigned)DEP_F, e->reactivaciones);
    }
    e->modo = 0;
}

static int coord_ok(int32_t lat, int32_t lon)
{
    return !(lat == 0 && lon == 0) && lat >= -850000000 && lat <= 850000000 &&
           lon >= -1800000000 && lon <= 1800000000;
}

static uint32_t dist_centro(estado_t *e, int32_t lat, int32_t lon)
{
    uint32_t X, Y;
    vm_proyectar(&e->vm, lat, lon, &X, &Y);
    uint32_t dx = X > e->vm.X0c ? X - e->vm.X0c : e->vm.X0c - X;
    uint32_t dy = Y > e->vm.Y0c ? Y - e->vm.Y0c : e->vm.Y0c - Y;
    return (dx >> 4) + (dy >> 4);
}

/* Posición en S+0x130: 0 = no hay, 1 = fijación vista por la esfera (antigüedad conocida),
 * 2 = la que ya estaba al activar (antigüedad desconocida) */
static int leer_pos_deporte(estado_t *e)
{
    if (e->modo != 1 && e->modo != 2)
        return 0;
    uint32_t t = *(const volatile uint32_t *)DEP_FIJ;   /* hora del teléfono de la fijación */
    if (t == 0)
        return 0;
    double a = *(const volatile double *)(DEP_FIJ + 8), b = *(const volatile double *)(DEP_FIJ + 16);
    int32_t a7 = (int32_t)(a * 1e7), b7 = (int32_t)(b * 1e7);
    int ok1 = coord_ok(b7, a7), ok2 = coord_ok(a7, b7);   /* 1: lon +8, lat +16; 2: al revés */
    if (!ok1 && !ok2)
        return 0;
    if (ok1 && (!ok2 || !e->vm.ok || dist_centro(e, b7, a7) <= dist_centro(e, a7, b7))) {
        e->lat_e7 = b7;
        e->lon_e7 = a7;
    } else {
        e->lat_e7 = a7;
        e->lon_e7 = b7;
    }
    if (t == e->fij_base)
        return 2;
    if (t != e->fij_ult) {                               /* fijación nueva: la antigüedad cuenta desde ahora */
        e->fij_ult = t;
        e->tick_vivo = rt_tick_get();
    }
    return 1;
}

static int leer_pos(estado_t *e)
{
    int r = leer_pos_deporte(e);
    e->vivo = (r == 1);
    e->ultima = (r == 2);
    if (r)
        return 1;
    uint32_t s = estructura_tel();
    if (!s)
        return 0;
    int32_t lon = (int32_t)(*(const volatile double *)(s + 0xB8) * 1e7);
    int32_t lat = (int32_t)(*(const volatile double *)(s + 0xC0) * 1e7);
    uint32_t t = *(const volatile uint32_t *)(s + 0xB4);
    if (t == 0 || (lat == 0 && lon == 0) || lat < -850000000 || lat > 850000000 ||
        lon < -1800000000 || lon > 1800000000)
        return 0;
    e->lat_e7 = lat;
    e->lon_e7 = lon;
    e->t_pos = t;
    return 1;
}

#define PEDIR_LOC_V1102 0x1016D888u
typedef int (*pedir_loc_t)(int on);

static pedir_loc_t funcion_pedir(void)
{
    const volatile uint16_t *h = (const volatile uint16_t *)PEDIR_LOC_V1102;
    if (estructura_tel() != 0x200543F8u)
        return NULL;
    if (h[0] != 0xB570 || h[1] != 0x4605 || h[10] != 0x2006 ||
        *(const volatile uint32_t *)(PEDIR_LOC_V1102 + 0x6C) != 0x4E018805u)
        return NULL;
    return (pedir_loc_t)(PEDIR_LOC_V1102 | 1u);
}

static void pedir_ubicacion(estado_t *e, int on)
{
    pedir_loc_t f = funcion_pedir();
    if (!f) {
        e->peticion_ok = -1;
        return;
    }
    e->peticion_ok = f(on) ? 1 : 0;
    e->tick_peticion = rt_tick_get();
}

/* Mayor bloque que da rt_malloc (búsqueda binaria, se libera enseguida), en KB */
static uint32_t ram_max_kb(void)
{
    uint32_t lo = 0, hi = 4096;
    while (lo < hi) {
        uint32_t m = (lo + hi + 1) / 2;
        void *p = rt_malloc(m * 1024u);
        if (p) { rt_free(p); lo = m; }
        else hi = m - 1;
    }
    return lo;
}

/* ---- Rótulos ---- */
static int medir_rotulo(void *ctx, int hueco, int32_t nombre, int *w, int *h)
{
    estado_t *e = (estado_t *)ctx;
    if (hueco >= N_ROT)
        return 0;
    if (e->rot_nombre[hueco] != nombre) {
        char b[40];
        b[0] = ' ';                                   /* espacios a los lados: no hay pad_* exportado */
        int n = nombre_cache(e, nombre, b + 1, sizeof b - 3);
        if (n <= 0)
            return 0;
        b[n + 1] = ' ';
        b[n + 2] = 0;
        lv_label_set_text(e->rotulo[hueco], b);
        e->rot_nombre[hueco] = nombre;
    }
    *w = lv_obj_get_width(e->rotulo[hueco]);
    *h = lv_obj_get_height(e->rotulo[hueco]);
    return *w > 0;
}

static void colocar_rotulos(estado_t *e)
{
    uint32_t t0 = rt_tick_get();
    vm_caja_t res[3 + N_ROT];
    int ah = lv_obj_get_height(e->caja), aw = lv_obj_get_width(e->caja), ay = lv_obj_get_y(e->caja);
    res[0].x0 = (int16_t)(PANTALLA / 2 - aw / 2); res[0].x1 = (int16_t)(PANTALLA / 2 + aw / 2);
    res[0].y0 = (int16_t)ay; res[0].y1 = (int16_t)(ay + ah);
    res[1].x0 = PANTALLA / 2 - 20; res[1].x1 = PANTALLA / 2 + 20;   /* flecha (el cono es transparente) */
    res[1].y0 = Y_POS - 20; res[1].y1 = Y_POS + 20;
    res[2].x0 = res[2].x1 = res[2].y0 = res[2].y1 = -1000;   /* antes: créditos (ya no hay) */
    vm_caja_t cajas[N_ROT];
    int n = vm_rotular(&e->vm, N_ROT, medir_rotulo, e, res, 3, cajas);
    for (int i = 0; i < N_ROT; i++) {
        if (i < n) {
            lv_obj_set_pos(e->rotulo[i], cajas[i].x0, cajas[i].y0);
            lv_obj_set_hidden(e->rotulo[i], 0);
        } else
            lv_obj_set_hidden(e->rotulo[i], 1);
    }
    e->n_rot = n;
    /* íconos: donde no tapan nombres, flecha ni textos */
    for (int i = 0; i < n; i++) res[3 + i] = cajas[i];
    vm_caja_t cpoi[N_ICONOS];
    uint8_t ipoi[N_ICONOS];
    int np = vm_colocar_poi(&e->vm, MAX_ICONOS[e->z - 15], ICONO_LADO, res, 3 + n, cpoi, ipoi);
    for (int i = 0; i < N_ICONOS; i++) {
        if (i < np) {
            int t = e->vm.poi[ipoi[i]].tipo;
            if (t >= N_TIPOS_POI) t = N_TIPOS_POI - 1;
            if (e->icono_tipo[i] != t) {
                lv_img_set_src(e->icono[i], &ICONOS[t]);
                e->icono_tipo[i] = (int8_t)t;
            }
            lv_obj_set_pos(e->icono[i], cpoi[i].x0, cpoi[i].y0);
            lv_obj_set_hidden(e->icono[i], 0);
        } else
            lv_obj_set_hidden(e->icono[i], 1);
    }
    e->n_iconos = np;
    e->ms_rot = (int)((rt_tick_get() - t0) * 1000u / ticks_por_s());
}

/* ---- Dibujo ---- */
/* ---- Lo más cercano ---- */
typedef struct { const char *nombre; uint16_t tipos; } grupo_t;
static const grupo_t GRUPOS[] = {
    { "Parada", 1u << 6 },
    { "S\xC3\xBAper", 1u << 7 },
    { "Pulper\xC3\xAD" "a", 1u << 8 },
    { "Comida", (1u << 11) | (1u << 12) },
    { "Caf\xC3\xA9", 1u << 13 },
    { "Salud", (1u << 0) | (1u << 1) },
};
#define N_GRUPOS ((int)(sizeof(GRUPOS) / sizeof(GRUPOS[0])))

static int poi_abrir(estado_t *e)
{
    if (e->poi_ok)
        return e->poi_ok > 0;
    uint8_t c[12 + 8 * 16];
    e->poi_ok = -1;
    if (vm_leer(-3, 0, c, 12) != 12 || c[0] != 'V' || c[1] != 'P' || c[2] != 'O' || c[3] != 'I')
        return 0;
    int nt = vm_u16(c + 6);
    if (nt < 1 || nt > 16 || vm_leer(-3, 12, c + 12, 8u * nt) != (int)(8 * nt))
        return 0;
    e->mpu = vm_f32(c + 8);
    if (!(e->mpu > 0.01f && e->mpu < 1.0f))
        return 0;
    for (int t = 0; t < 16; t++) {
        e->poi_desp[t] = t < nt ? vm_u32(c + 12 + 8 * t) : 0;
        e->poi_n[t] = t < nt ? vm_u32(c + 16 + 8 * t) : 0;
    }
    e->poi_ok = 1;
    return 1;
}

/* El más cercano del tipo t a (X, Y) con |dx| <= r (unidades): actualiza *mejor (d² en unidades², float) */
static void poi_buscar_tipo(estado_t *e, int t, uint32_t X, uint32_t Y, uint32_t r, float *mejor)
{
    uint32_t n = e->poi_n[t], base = e->poi_desp[t];
    if (!n) return;
    uint32_t xmin = X > r ? X - r : 0, lo = 0, hi = n;
    uint8_t b[12 * 32];
    while (lo < hi) {                                 /* primer registro con x >= xmin */
        uint32_t m = (lo + hi) / 2;
        if (vm_leer(-3, base + 12 * m, b, 4) != 4) return;
        if (vm_u32(b) < xmin) lo = m + 1; else hi = m;
    }
    for (uint32_t i = lo; i < n;) {
        uint32_t k = n - i < 32 ? n - i : 32;
        if (vm_leer(-3, base + 12 * i, b, 12 * k) != (int)(12 * k)) return;
        for (uint32_t j = 0; j < k; j++) {
            uint32_t x = vm_u32(b + 12 * j), y = vm_u32(b + 12 * j + 4);
            if (x > X + r) return;
            float dx = (float)(int32_t)(x - X), dy = (float)(int32_t)(y - Y);
            float d2 = dx * dx + dy * dy;
            if (d2 < *mejor) {
                *mejor = d2;
                e->cerca_tipo = t;
                e->cerca_x = x;
                e->cerca_y = y;
            }
        }
        i += k;
    }
}

/* Busca si cambió la selección o nos movimos BUSCAR_M. Devuelve 1 si cambió el resultado. */
static int poi_actualizar(estado_t *e, uint32_t X, uint32_t Y)
{
    if (!e->sel || !e->hay_pos || !poi_abrir(e))
        return 0;
    if (e->busq_sel == e->sel) {
        int32_t dx = (int32_t)(X - e->busq_x), dy = (int32_t)(Y - e->busq_y);
        float m = __builtin_sqrtf((float)dx * dx + (float)dy * dy) * e->mpu;
        if (m < BUSCAR_M)
            return 0;
    }
    e->busq_sel = e->sel;
    e->busq_x = X;
    e->busq_y = Y;
    int antes = e->cerca_m;
    uint32_t ax = e->cerca_x, ay = e->cerca_y;
    e->cerca_tipo = -1;
    e->cerca_m = -1;
    static const uint16_t RADIOS_M[] = { 1000, 4000, 20000 };
    uint16_t tipos = GRUPOS[e->sel - 1].tipos;
    for (unsigned i = 0; i < sizeof(RADIOS_M) / sizeof(RADIOS_M[0]); i++) {
        uint32_t r = (uint32_t)(RADIOS_M[i] / e->mpu);
        float mejor = (float)r * (float)r;            /* solo vale lo que está dentro del radio */
        for (int t = 0; t < 16; t++)
            if (tipos & (1u << t))
                poi_buscar_tipo(e, t, X, Y, r, &mejor);
        if (e->cerca_tipo >= 0) {
            e->cerca_m = (int)(__builtin_sqrtf(mejor) * e->mpu + 0.5f);
            break;
        }
    }
    return e->cerca_m != antes || e->cerca_x != ax || e->cerca_y != ay;
}

/* Coloca el marcador: sobre el lugar si cae dentro de R_MARCA, si no en el borde en su dirección */
static void colocar_marca(estado_t *e)
{
    if (!e->marca)
        return;
    if (!e->sel || e->cerca_tipo < 0 || !e->hay_pos || !e->vm.img) {
        lv_obj_set_hidden(e->marca, 1);
        return;
    }
    int sh = 20 - e->z;
    int32_t dx = (int32_t)(e->cerca_x - e->vx) >> sh, dy = (int32_t)(e->cerca_y - e->vy) >> sh;   /* px */
    if (dx > 30000) dx = 30000;                       /* 30000 · 16384 · 2 cabe en 32 bits */
    if (dx < -30000) dx = -30000;
    if (dy > 30000) dy = 30000;
    if (dy < -30000) dy = -30000;
    float sx = (float)((dx * e->vm.gc + dy * e->vm.gs) >> 14), sy = (float)((dy * e->vm.gc - dx * e->vm.gs) >> 14);
    float r = __builtin_sqrtf(sx * sx + sy * sy);
    if (r > R_MARCA) {
        sx = sx * R_MARCA / r;
        sy = sy * R_MARCA / r;
    }
    int t = e->cerca_tipo < N_TIPOS_POI ? e->cerca_tipo : N_TIPOS_POI - 1;
    if (e->marca_tipo != t) {
        lv_img_set_src(e->marca_img, &ICONOS[t]);
        e->marca_tipo = t;
    }
    lv_obj_set_pos(e->marca, PANTALLA / 2 + (int)sx - MARCA_LADO / 2, PANTALLA / 2 + (int)sy - MARCA_LADO / 2);
    lv_obj_set_hidden(e->marca, 0);
}

static void redibujar(estado_t *e)
{
    if (!e->vm.img || !e->mapa)
        return;
    uint32_t t0 = rt_tick_get();
    e->ticks_io = 0;
    poner_giro(&e->vm, e->giro);
    {   /* centro de la vista: DESP_Y px por delante de la posición, girado con el rumbo */
        int sh = 20 - e->z;
        int32_t dx = (int32_t)((DESP_Y * e->vm.gs) >> 14), dy = (int32_t)((DESP_Y * e->vm.gc) >> 14);
        uint32_t vx = e->cx + (uint32_t)(dx * (1 << sh)), vy = e->cy - (uint32_t)(dy * (1 << sh));
        vm_dibujar(&e->vm, vx, vy, e->z);
        e->vx = vx;
        e->vy = vy;
        colocar_marca(e);
    }
    if (e->norte) {                                   /* el norte (0, -1) girado: (-sen, -cos) */
        int w = lv_obj_get_width(e->norte), h = lv_obj_get_height(e->norte);
        int x = PANTALLA / 2 - (int)((RADIO_NORTE * e->vm.gs) >> 14);
        int y = PANTALLA / 2 - (int)((RADIO_NORTE * e->vm.gc) >> 14);
        lv_obj_set_pos(e->norte, x - w / 2, y - h / 2);
    }
    uint32_t tps = ticks_por_s();
    e->ms_dibujo = (int)((rt_tick_get() - t0) * 1000u / tps);
    e->ms_io = (int)(e->ticks_io * 1000u / tps);
    if (e->ms_dibujo > e->ms_max) e->ms_max = e->ms_dibujo;
    e->dibujado_z = e->z;
    lv_img_cache_invalidate_src(&e->dsc);
    lv_obj_invalidate(e->mapa);
    rt_kprintf("[" WF_ID "] p28 z%d %d ms celdas=%u elem=%u pts=%u leidos=%u\n", e->z, e->ms_dibujo,
               (unsigned)e->vm.celdas, (unsigned)e->vm.elementos, (unsigned)e->vm.puntos, (unsigned)e->vm.bytes_leidos);
}

/* Recuadro de la hora: hora arriba, estado debajo, centrado arriba de la pantalla (y = 28) */
static void colocar_hora(estado_t *e)
{
    int wh = lv_obj_get_width(e->hora), hh = lv_obj_get_height(e->hora);
    int wi = lv_obj_get_width(e->info), hi = lv_obj_get_height(e->info);
    int wc = 0, hc = 0;
    if (e->sel) {
        wc = lv_obj_get_width(e->cerca);
        hc = lv_obj_get_height(e->cerca);
    }
    int w = (wh > wi ? wh : wi), h = hh + hi + hc + 6;
    if (wc > w) w = wc;
    w += 28;
    lv_obj_set_size(e->caja, w, h);
    lv_obj_set_pos(e->caja, PANTALLA / 2 - w / 2, 28);
    lv_obj_set_pos(e->hora, w / 2 - wh / 2, 1);
    lv_obj_set_pos(e->info, w / 2 - wi / 2, 1 + hh);
    if (e->sel)
        lv_obj_set_pos(e->cerca, w / 2 - wc / 2, 1 + hh + hi);
}

static void actualizar(lv_task_t *t, int forzar)
{
    (void)t;
    estado_t *e = E();
    if (!e || !e->mapa)
        return;
    if (e->tarea && e->modo == 1 && !deporte_aplicado()) {   /* el firmware quitó alguna bandera */
        deporte_aplicar();
        e->reactivaciones++;
    }
    e->hay_pos = leer_pos(e);

    uint32_t tps = ticks_por_s(), ahora = rt_tick_get();
    int seg = -1;
    if (e->vivo) {
        seg = (int)((ahora - e->tick_vivo) / tps);
    } else if (e->hay_pos && !e->ultima) {
        if (e->t_visto == 0) {
            e->t_visto = e->t_pos;
        } else if (e->t_pos != e->t_visto) {
            e->t_visto = e->t_pos;
            e->tick_visto = ahora;
            e->fresco = 1;
        }
        if (e->fresco)
            seg = (int)((ahora - e->tick_visto) / tps);
    }
    int viejo = !e->hay_pos || seg < 0 || seg >= VIEJO_S;   /* flecha atenuada si el dato no sirve */
    if (viejo != e->viejo) {
        e->viejo = viejo;
        lv_obj_set_style_local_image_opa(e->flecha, PART_MAIN, STATE_DEF, viejo ? OPA_VIEJO : 255);
        lv_obj_set_style_local_bg_opa(e->punto, PART_MAIN, STATE_DEF, viejo ? OPA_VIEJO : 255);
        lv_obj_set_style_local_border_opa(e->punto, PART_MAIN, STATE_DEF, viejo ? OPA_VIEJO : 255);
    }
    if (e->tarea && (seg < 0 || seg >= CADA_S - 2) && ahora - e->tick_peticion >= CADA_S * tps)
        pedir_ubicacion(e, 1);

    /* centro: la posición del teléfono, o el centro del mapa si no hay */
    uint32_t X, Y;
    if (e->hay_pos)
        vm_proyectar(&e->vm, e->lat_e7, e->lon_e7, &X, &Y);
    else
        X = e->vm.X0c, Y = e->vm.Y0c;
    int sh = 20 - e->z;
    int32_t mx = (int32_t)(X - e->cx) >> sh, my = (int32_t)(Y - e->cy) >> sh;
    if (forzar || e->dibujado_z != e->z || mx > MOVER_PX || mx < -MOVER_PX || my > MOVER_PX || my < -MOVER_PX) {
        e->cx = X;
        e->cy = Y;
        redibujar(e);
        forzar = 1;
    }
    if (poi_actualizar(e, X, Y))
        colocar_marca(e);

    uint32_t ahora_s = time(NULL);                    /* hora local */
    int min_dia = (int)((ahora_s / 60u) % 1440u);
    if (!forzar && seg == e->ult_s && e->precision == e->ult_prec && (e->angulo >= 0) == e->ult_con_flecha &&
        min_dia == e->ult_min && e->sel == e->ult_sel && e->cerca_m == e->ult_m)
        return;
    e->ult_sel = e->sel;
    e->ult_m = e->cerca_m;
    e->ult_s = seg;
    e->ult_prec = e->precision;
    e->ult_con_flecha = (e->angulo >= 0);
    e->ult_min = min_dia;

    lv_obj_set_hidden(e->punto, !e->hay_pos || e->angulo >= 0);
    lv_obj_set_hidden(e->flecha, !e->hay_pos || e->angulo < 0);

    int hh = min_dia / 60, mm = min_dia % 60;
    if (mbr_config_get_time_format() == 1) {
        int h12 = hh % 12 ? hh % 12 : 12;
        rt_snprintf(e->texto_hora, sizeof e->texto_hora, "%d:%02d %s", h12, mm, hh < 12 ? "AM" : "PM");
    } else
        rt_snprintf(e->texto_hora, sizeof e->texto_hora, "%02d:%02d", hh, mm);

    if (!e->vm.ok)
        rt_snprintf(e->texto, sizeof e->texto, "sin datos del mapa");
    else if (!e->vm.img)
        rt_snprintf(e->texto, sizeof e->texto, "sin RAM para el mapa");
    else if (e->peticion_ok < 0)
        rt_snprintf(e->texto, sizeof e->texto, "GPS no disponible");
    else if (e->peticion_ok == 0)
        rt_snprintf(e->texto, sizeof e->texto, "sin conexi\xC3\xB3n");
    else if (!e->hay_pos)
        rt_snprintf(e->texto, sizeof e->texto, "sin ubicaci\xC3\xB3n");
    else if (e->precision >= 0 && e->precision <= 1)
        rt_snprintf(e->texto, sizeof e->texto, "calibra la br\xC3\xBAjula");
    else if (seg < 0 && e->modo == -1)
        rt_snprintf(e->texto, sizeof e->texto, "GPS \xC2\xB7 sin acceso");
    else if (seg < 0 && e->modo > 0)
        rt_snprintf(e->texto, sizeof e->texto, "GPS \xC2\xB7 esperando");
    else if (seg < 0)
        rt_snprintf(e->texto, sizeof e->texto, "GPS \xC2\xB7 dato viejo");
    else if (seg < 120)
        rt_snprintf(e->texto, sizeof e->texto, "GPS \xC2\xB7 hace %d s", seg);
    else
        rt_snprintf(e->texto, sizeof e->texto, "GPS \xC2\xB7 hace %d min", seg / 60);
    lv_label_set_text(e->hora, e->texto_hora);
    lv_label_set_text(e->info, e->texto);
    if (e->sel) {
        const char *g = GRUPOS[e->sel - 1].nombre;
        if (e->poi_ok < 0)
            rt_snprintf(e->texto_cerca, sizeof e->texto_cerca, "%s \xC2\xB7 sin datos", g);
        else if (!e->hay_pos || e->busq_sel != e->sel)
            rt_snprintf(e->texto_cerca, sizeof e->texto_cerca, "%s \xC2\xB7 buscando", g);
        else if (e->cerca_m < 0)
            rt_snprintf(e->texto_cerca, sizeof e->texto_cerca, "%s \xC2\xB7 no hay cerca", g);
        else if (e->cerca_m < 1000)
            rt_snprintf(e->texto_cerca, sizeof e->texto_cerca, "%s \xC2\xB7 %d m", g, (e->cerca_m + 5) / 10 * 10);
        else
            rt_snprintf(e->texto_cerca, sizeof e->texto_cerca, "%s \xC2\xB7 %d,%d km", g, e->cerca_m / 1000,
                        (e->cerca_m % 1000) / 100);
        lv_label_set_text(e->cerca, e->texto_cerca);
    }
    lv_obj_set_hidden(e->cerca, !e->sel);
    colocar_hora(e);
    if (forzar && e->vm.img && e->girando) {           /* girando: sin nombres ni íconos */
        for (int i = 0; i < N_ROT; i++) lv_obj_set_hidden(e->rotulo[i], 1);
        for (int i = 0; i < N_ICONOS; i++) lv_obj_set_hidden(e->icono[i], 1);
    } else if (forzar && e->vm.img) {                         /* tras un redibujo: rótulos, ya con el texto de arriba puesto */
        e->ticks_nom = 0;
        colocar_rotulos(e);
        e->ms_nom = (int)(e->ticks_nom * 1000u / ticks_por_s());
        rt_kprintf("[" WF_ID "] p28 z%d %d+%d ms (io %d, nombres %d, max %d) %uc %uK, rotulos %d de %d, iconos %d de %d, RAM libre %uK\n",
                   e->z, e->ms_dibujo, e->ms_rot, e->ms_io, e->ms_nom, e->ms_max, (unsigned)e->vm.celdas, (unsigned)(e->vm.bytes_leidos / 1024),
                   e->n_rot, e->vm.ncand, e->n_iconos, e->vm.npoi, (unsigned)e->ram_max_kb);
    }
}

/* Diferencia de ángulos a - b en décimas de grado, en (-1800, 1800] */
static int difang(int a, int b)
{
    int d = (a - b) % 3600;
    if (d > 1800) d -= 3600;
    if (d <= -1800) d += 3600;
    return d;
}

/* Cada 250 ms (cada 30 ms mientras el mapa gira): brújula, giro animado; cada 2 s, el resto. */
static void tarea(lv_task_t *t)
{
    estado_t *e = E();
    if (!e || !e->flecha)
        return;
    brujula_t c = { 0 };
    if (mbr_app_sensor_get_compass_data(&c) && c.azimut >= 0.0f && c.azimut < 360.5f) {
        int a = (int)(c.azimut * 10.0f + 0.5f) % 3600;
        int d = a - e->angulo;
        if (d < 0) d = -d;
        if (e->angulo < 0 || (d > 15 && d < 3585))
            e->angulo = a;
        e->precision = (int)c.precision;
    } else {
        e->angulo = -1;
        e->precision = -1;
    }
    int nueva = 0;                                     /* ¿fijación nueva? (barato: un u32) */
    if (e->modo == 1 || e->modo == 2) {
        uint32_t tf = *(const volatile uint32_t *)DEP_FIJ;
        nueva = tf && tf != e->fij_base && tf != e->fij_ult;
    }
    int rumbo = e->angulo >= 0 ? e->angulo : 0;     /* sin brújula: norte arriba */
    if (rumbo == 0 && e->angulo < 0)
        e->objetivo = 0;
    else if (difang(rumbo, e->objetivo) >= ZONA_MUERTA || difang(rumbo, e->objetivo) <= -ZONA_MUERTA)
        e->objetivo = rumbo;
    int dg = difang(e->objetivo, e->giro);            /* lo que falta girar, con signo */
    if (dg >= PASO_MIN || dg <= -PASO_MIN) {          /* un cuadro del giro: 40 % de lo que falta */
        int paso = dg * 2 / 5;
        if (paso > PASO_MAX) paso = PASO_MAX;
        if (paso < -PASO_MAX) paso = -PASO_MAX;
        if (paso > -PASO_MIN && paso < PASO_MIN) paso = dg > 0 ? PASO_MIN : -PASO_MIN;
        e->giro = (e->giro + paso + 3600) % 3600;
        if (!e->girando) {
            e->girando = 1;
            lv_task_set_period(t, ANIM_MS);
        }
        actualizar(t, 1);
        return;
    }
    if (e->girando) {                                 /* terminó el giro: nombres e íconos de nuevo */
        e->girando = 0;
        lv_task_set_period(t, TAREA_MS);
        actualizar(t, 1);
        return;
    }
    uint32_t ahora = rt_tick_get();
    if (ahora - e->tick_lento < rt_tick_from_millisecond(TAREA_MS - 20) && !nueva)
        return;
    e->tick_lento = ahora;
    if (e->vueltas++ % 8 == 0 || nueva || (e->angulo >= 0) != e->ult_con_flecha)
        actualizar(t, 0);
}

static void al_tocar_caja(lv_obj_t *obj, lv_event_t ev)
{
    (void)obj;
    if (ev != LV_EVENT_SHORT_CLICKED)
        return;
    estado_t *e = E();
    if (!e)
        return;
    e->sel = (e->sel + 1) % (N_GRUPOS + 1);         /* apagado → Parada → … → Salud → apagado */
    e->busq_sel = -1;
    e->cerca_tipo = -1;
    e->cerca_m = -1;
    lv_obj_set_hidden(e->marca, 1);
    e->ult_s = -2;                                    /* rehacer los textos */
    actualizar(NULL, 0);
}

static void al_tocar(lv_obj_t *obj, lv_event_t ev)
{
    (void)obj;
    if (ev != LV_EVENT_SHORT_CLICKED)
        return;
    estado_t *e = E();
    if (!e)
        return;
    e->z = e->z == 18 ? 17 : 18;                     /* solo z17 <-> z18 */
    actualizar(NULL, 1);
}

/* ---- Operaciones de la esfera ---- */
static int p28_create(lv_obj_t **raiz)
{
    lv_obj_t *padre = *raiz;
    estado_t *e = E();
    if (!e)
        return 0;
    char *p = (char *)e;
    for (unsigned i = 0; i < sizeof(*e); i++) p[i] = 0;
    e->z = Z_INICIAL;
    e->peticion_ok = 1;
    e->ult_s = -2;

    vm_abrir(&e->vm);
    e->vm.img = (uint8_t *)rt_malloc(VM_IMG_BYTES);
    e->vm.pts = (int32_t *)rt_malloc(VM_MAX_PTS * 8);
    if (!e->vm.img || !e->vm.pts) {
        if (e->vm.img) rt_free(e->vm.img);
        if (e->vm.pts) rt_free(e->vm.pts);
        e->vm.img = NULL;
        e->vm.pts = NULL;
        e->vm.ok = 0;
    }
    e->ram_max_kb = ram_max_kb();
    rt_kprintf("[" WF_ID "] p28 (" VM_TEMA_NOMBRE ") create: mapa=%d img=%p ram_max=%uK\n", e->vm.ok, e->vm.img, (unsigned)e->ram_max_kb);

    e->mapa = lv_img_create(padre, NULL);
    lv_obj_set_click(e->mapa, 1);
    lv_page_glue_obj(e->mapa, 1);                     /* los deslizamientos siguen yendo al sistema */
    lv_obj_set_parent_event(e->mapa, 1);
    lv_obj_set_event_cb(e->mapa, al_tocar);
    lv_obj_set_pos(e->mapa, 0, 0);
    if (e->vm.img) {
        e->dsc.header = LV_IMG_CF_INDEXED_4BIT | (uint32_t)VM_W << 10 | (uint32_t)VM_H << 21;
        e->dsc.data_size = VM_IMG_BYTES;
        e->dsc.data = e->vm.img;
        poner_giro(&e->vm, 0);
        vm_dibujar(&e->vm, e->vm.X0c, e->vm.Y0c, e->z);   /* algo que mostrar ya */
        lv_img_set_src(e->mapa, &e->dsc);
    } else {
        lv_obj_set_size(e->mapa, PANTALLA, PANTALLA);
    }

    for (int i = 0; i < N_ICONOS; i++) {           /* debajo de los nombres y de la flecha */
        lv_obj_t *o = lv_img_create(padre, NULL);
        lv_obj_set_click(o, 0);
        lv_obj_set_hidden(o, 1);
        e->icono[i] = o;
        e->icono_tipo[i] = -1;
    }
    const void *fuente = lv_theme_get_font_small();
    for (int i = 0; i < N_ROT; i++) {
        lv_obj_t *l = lv_label_create(padre, NULL);
        (void)fuente;
        lv_ext_set_local_font(l, FUENTE_16PX, TEMA_TEXTO);
        lv_obj_set_style_local_bg_color(l, PART_MAIN, STATE_DEF, TEMA_FONDO);
        lv_obj_set_style_local_bg_opa(l, PART_MAIN, STATE_DEF, TEMA_ROTULO_OPA);
        lv_obj_set_style_local_radius(l, PART_MAIN, STATE_DEF, 4);
        lv_obj_set_click(l, 0);
        lv_obj_set_hidden(l, 1);
        e->rotulo[i] = l;
        e->rot_nombre[i] = -1;
    }

    e->punto = lv_obj_create(padre, NULL);
    lv_obj_set_size(e->punto, 2 * RADIO_PUNTO, 2 * RADIO_PUNTO);
    lv_obj_set_click(e->punto, 0);
    lv_obj_set_style_local_radius(e->punto, PART_MAIN, STATE_DEF, LV_RADIUS_CIRCLE);
    lv_obj_set_style_local_bg_opa(e->punto, PART_MAIN, STATE_DEF, 255);
    lv_obj_set_style_local_bg_color(e->punto, PART_MAIN, STATE_DEF, TEMA_ACENTO);
    lv_obj_set_style_local_border_color(e->punto, PART_MAIN, STATE_DEF, TEMA_FONDO);
    lv_obj_set_style_local_border_width(e->punto, PART_MAIN, STATE_DEF, 3);
    lv_obj_set_style_local_border_opa(e->punto, PART_MAIN, STATE_DEF, 255);
    lv_obj_set_pos(e->punto, PANTALLA / 2 - RADIO_PUNTO, Y_POS - RADIO_PUNTO);
    lv_obj_set_hidden(e->punto, 1);

    e->flecha = lv_img_create(padre, NULL);
    lv_img_set_src(e->flecha, &FLECHA);
    lv_img_set_pivot(e->flecha, FLECHA_LADO / 2, FLECHA_LADO / 2);
    lv_img_set_antialias(e->flecha, 1);
    lv_obj_set_click(e->flecha, 0);
    lv_obj_set_pos(e->flecha, PANTALLA / 2 - FLECHA_LADO / 2, Y_POS - FLECHA_LADO / 2);
    e->viejo = -1;
    lv_obj_set_hidden(e->flecha, 1);
    e->angulo = -1;
    e->precision = -1;

    e->norte = lv_label_create(padre, NULL);
    lv_obj_set_click(e->norte, 0);
    lv_ext_set_local_font(e->norte, FUENTE_16PX, TEMA_ACENTO);
    lv_obj_set_style_local_bg_color(e->norte, PART_MAIN, STATE_DEF, TEMA_FONDO);
    lv_obj_set_style_local_bg_opa(e->norte, PART_MAIN, STATE_DEF, TEMA_ROTULO_OPA);
    lv_obj_set_style_local_radius(e->norte, PART_MAIN, STATE_DEF, 4);
    lv_label_set_text(e->norte, "N");
    lv_obj_set_pos(e->norte, PANTALLA / 2 - lv_obj_get_width(e->norte) / 2,
                   PANTALLA / 2 - RADIO_NORTE - lv_obj_get_height(e->norte) / 2);
    lv_obj_set_hidden(e->norte, !e->vm.img);

    e->marca = lv_obj_create(padre, NULL);
    lv_obj_set_click(e->marca, 0);
    lv_obj_set_size(e->marca, MARCA_LADO, MARCA_LADO);
    lv_obj_set_style_local_radius(e->marca, PART_MAIN, STATE_DEF, LV_RADIUS_CIRCLE);
    lv_obj_set_style_local_bg_opa(e->marca, PART_MAIN, STATE_DEF, 255);
    lv_obj_set_style_local_bg_color(e->marca, PART_MAIN, STATE_DEF, TEMA_ACENTO);
    lv_obj_set_style_local_border_width(e->marca, PART_MAIN, STATE_DEF, 0);
    e->marca_img = lv_img_create(e->marca, NULL);
    lv_obj_set_click(e->marca_img, 0);
    lv_img_set_src(e->marca_img, &ICONOS[6]);
    e->marca_tipo = 6;
    lv_obj_set_pos(e->marca_img, (MARCA_LADO - ICONO_LADO) / 2, (MARCA_LADO - ICONO_LADO) / 2);
    lv_obj_set_hidden(e->marca, 1);
    e->cerca_tipo = -1;
    e->cerca_m = -1;
    e->busq_sel = -1;

    e->caja = lv_obj_create(padre, NULL);
    lv_obj_set_click(e->caja, 1);                    /* tocar el recuadro: lo más cercano */
    lv_page_glue_obj(e->caja, 1);
    lv_obj_set_parent_event(e->caja, 1);
    lv_obj_set_event_cb(e->caja, al_tocar_caja);
    lv_obj_set_style_local_bg_color(e->caja, PART_MAIN, STATE_DEF, TEMA_FONDO);
    lv_obj_set_style_local_bg_opa(e->caja, PART_MAIN, STATE_DEF, TEMA_ROTULO_OPA);
    lv_obj_set_style_local_radius(e->caja, PART_MAIN, STATE_DEF, 14);
    lv_obj_set_style_local_border_width(e->caja, PART_MAIN, STATE_DEF, 0);
    e->hora = lv_label_create(e->caja, NULL);
    lv_obj_set_click(e->hora, 0);
    lv_ext_set_local_font(e->hora, FUENTE_32PX, TEMA_TEXTO);
    e->info = lv_label_create(e->caja, NULL);
    lv_obj_set_click(e->info, 0);
    lv_ext_set_local_font(e->info, FUENTE_16PX, TEMA_ACENTO);
    e->cerca = lv_label_create(e->caja, NULL);
    lv_obj_set_click(e->cerca, 0);
    lv_ext_set_local_font(e->cerca, FUENTE_16PX, TEMA_TEXTO);
    lv_obj_set_hidden(e->cerca, 1);
    e->ult_min = -1;


    actualizar(NULL, 1);
    return 0;
}

static int p28_resume(void)
{
    estado_t *e = E();
    if (e && !e->tarea) {
        mbr_app_sensor_open_mag_from_wface(1);
        if (e->girando) {                             /* se pausó a medio giro: devolver nombres e íconos */
            e->girando = 0;
            actualizar(NULL, 1);
        }
        e->tarea = lv_task_create(tarea, TAREA_MS, 2, NULL);
        deporte_activar(e);
        pedir_ubicacion(e, 1);
        e->ult_s = -2;
    }
    return 0;
}

static int p28_pause(void)
{
    estado_t *e = E();
    if (e && e->tarea) {
        lv_task_del(e->tarea);
        e->tarea = NULL;
        pedir_ubicacion(e, 0);
        deporte_restaurar(e);
        mbr_app_sensor_open_mag_from_wface(0);
    }
    return 0;
}

static int p28_destroy(void)
{
    p28_pause();
    estado_t *e = E();
    if (e) {
        vm_cerrar(&e->vm);
        cerrar_archivos(e);
        if (e->vm.img) rt_free(e->vm.img);
        if (e->vm.pts) rt_free(e->vm.pts);
        e->vm.img = NULL;
        e->vm.pts = NULL;
    }
    dlmodule_free_user_data(WF_ID);
    return 0;
}

static const clock_ops_t OPS = { p28_create, p28_pause, p28_resume, p28_destroy };

void wf_clk_p28_register(void)
{
    void *res = dlmodule_get_res_mng(dlmodule_find(WF_ID));
    const char *titulo = lv_ext_str_get(res, 0, "Unknown string id");
    app_clock_register(WF_ID, titulo, &OPS, 0);
}

int module_init(struct rt_dlmodule *m)
{
    void *res = rt_malloc(44);
    dlmodule_set_res_mng(m, res);
    lv_ext_res_mng_builtin_init(res, lv_i18n_lang_pack);
    lv_ext_set_locale(res, lv_ext_get_locale());
    wf_clk_p28_register();
    return 0;
}

void module_cleanup(struct rt_dlmodule *m)
{
    void *res = dlmodule_get_res_mng(m);
    if (res) {
        lv_ext_res_mng_builtin_destroy(res);
        rt_free(res);
    }
}
