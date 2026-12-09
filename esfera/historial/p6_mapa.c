/*
 * Prueba p6 = p5 + antigüedad medida con el reloj interno.
 * En p5 nunca apareció "hace N s": time() del reloj no es comparable con el tiempo UTC del teléfono
 * (o devuelve otra cosa). p6 mide la antigüedad con rt_tick_get() desde que el reloj VE cambiar el
 * tiempo de la ubicación, y muestra "dt" = time() - tiempo_tel para averiguar la diferencia.
 *
 * (Texto de p5:)
 * Prueba p5: visor de mapa (Plaza Víquez) que además PIDE la ubicación al teléfono.
 *
 * Novedades respecto a p4:
 *   - Mapa de Plaza Víquez: z16 en RGB565 (formato ya probado) y z17 con paleta de 256 colores
 *     (LV_IMG_CF_INDEXED_8BIT, la mitad de tamaño; NO probado: si z17 sale en blanco, es eso).
 *   - Petición de ubicación: el firmware solo pide la ubicación al teléfono durante un deporte con
 *     GPS, con mbr_ble_gps_send_phone_loc_req(on) (v1102: 0x1016D888, no exportada). Esta esfera la
 *     llama con 1 al hacerse visible (y cada 60 s si no llegan datos) y con 0 al pausarse. La app
 *     (DeviceTraceAssistUtils) responde enviando cada fijación del teléfono (orden 78).
 *     Antes de llamarla se comprueban sus bytes; con otro firmware no se llama.
 *   - Antigüedad en segundos cuando es menor que 2 min.
 *
 * (Texto original de p4:)
 * Visor de mapa como esfera para el Mibro Watch Lite3 Pro (fw v1099/v1102).
 *
 * Mapa: piezas de 466×466 en RGB565 (cabecera LVGL cf=4) en /dyn/dynamic_app/watchface/wf_30220/ezip/
 *       con nombre m<z>_<col>_<fila>.bin (mapas/una_omar_dengo, dos niveles: z16 2×2 y z17 3×3).
 * Posición: la última ubicación que el TELÉFONO manda al reloj (comando BLE 0x30), leída de la
 *       estructura fija verificada con la p3: double lon +0xB8, double lat +0xC0, u32 tiempo Unix +0xB4.
 *       Solo LECTURA, y solo si los bytes del getter coinciden con un firmware conocido.
 *
 * Pantalla:
 *   - Si la posición cae dentro del mapa: el mapa se centra en ella (limitado a los bordes) con un
 *     punto azul. Arriba, el nivel y la antigüedad de la ubicación.
 *   - Si no hay posición o cae fuera: el mapa centrado en el campus y un aviso con la distancia y
 *     la dirección hasta él ("UNA a 9.3 km al NO").
 *   - Toque corto: cambia entre z17 y z16. Los deslizamientos siguen yendo al sistema.
 *   - Abajo, la atribución obligatoria de OpenStreetMap (ODbL).
 *
 * Contrato idéntico a p2/p3 (Step Rhythm Core): estado en dlmodule_get_user_data, lv_task creado en
 * resume y borrado en pause, dlmodule_free_user_data en destroy. Sin .bss.
 * Aritmética: doubles solo con __aeabi_dmul/__aeabi_d2iz (exportados); el resto en enteros y float
 * (FPU de precisión simple, sin llamadas a libgcc).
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
extern void lv_obj_set_style_local_border_opa(lv_obj_t *obj, uint8_t part, uint8_t state, uint8_t opa);
extern lv_task_t *lv_task_create(lv_task_cb_t cb, uint32_t period, uint8_t prio, void *user_data);
extern void lv_task_del(lv_task_t *task);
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
    uint8_t z, cols, filas;
    int32_t lat0_e7, lon0_e7;   /* punto de referencia (centro del nivel) */
    float x0, y0;               /* píxel de ese punto dentro de la rejilla */
    float kx, ky;               /* píxeles por 1e-7 grados */
} nivel_t;
#include "mapa_viquez.h"        /* generado: NIVELES[], MAPA_PIEZA, MAPA_LAT_C/LON_C, M_POR_E7_* */
#define N_NIVELES ((int)(sizeof(NIVELES) / sizeof(NIVELES[0])))

typedef struct {
    lv_obj_t *pieza[2][2];
    char ruta[2][2][64];
    lv_obj_t *punto;
    lv_obj_t *info;
    lv_obj_t *creditos;
    lv_task_t *tarea;
    int nivel;
    int hay_pos;
    int32_t lat_e7, lon_e7;
    uint32_t t_pos;
    int ult_wx, ult_wy, ult_nivel, ult_mx, ult_my, ult_min;  /* para no redibujar sin cambios */
    uint32_t t_peticion;        /* time() de la última petición al teléfono */
    uint32_t t_visto, tick_visto;  /* último tiempo_tel visto y rt_tick_get() cuando cambió */
    int fresco;                 /* 1 si ese cambio se vio con la esfera abierta */
    int32_t dt;                 /* time() - tiempo_tel, para diagnóstico */
    int peticion_ok;            /* -1 sin firmware conocido, 0 sin conexión BLE, 1 enviada */
    char texto[96];
} estado_t;

static estado_t *E(void) { return (estado_t *)dlmodule_get_user_data(WF_ID, sizeof(estado_t)); }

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

static int leer_pos(estado_t *e)
{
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

/* ---- Petición de ubicación al teléfono (solo v1102, función verificada byte a byte) ---- */
#define PEDIR_LOC_V1102 0x1016D888u
typedef int (*pedir_loc_t)(int on);

static pedir_loc_t funcion_pedir(void)
{
    const volatile uint16_t *h = (const volatile uint16_t *)PEDIR_LOC_V1102;
    if (estructura_tel() != 0x200543F8u)                      /* exige v1102 */
        return NULL;
    if (h[0] != 0xB570 || h[1] != 0x4605 || h[10] != 0x2006 || /* push {r4-r6,lr}; mov r5,r0; ... movs r0,#6 */
        *(const volatile uint32_t *)(PEDIR_LOC_V1102 + 0x6C) != 0x4E018805u)   /* cabecera 05 88 01 4E */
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
    e->t_peticion = time(NULL);
    rt_kprintf("[" WF_ID "] pedir ubicacion %d -> %d\n", on, e->peticion_ok);
}

/* ---- Dibujo ---- */
/* a - b en float sin desbordar int32 (la conversión int64->float no está exportada) */
static float dif_e7(int32_t a, int32_t b)
{
    int64_t d = (int64_t)a - b;
    if (d > 2000000000 || d < -2000000000)
        return (float)a - (float)b;               /* muy lejos: la precisión da igual */
    return (float)(int32_t)d;
}

static int limitar(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

static void mostrar_piezas(estado_t *e, const nivel_t *n, int wx, int wy)
{
    int c0 = wx / MAPA_PIEZA, f0 = wy / MAPA_PIEZA;
    for (int j = 0; j < 2; j++)
        for (int i = 0; i < 2; i++) {
            lv_obj_t *o = e->pieza[j][i];
            int c = c0 + i, f = f0 + j;
            if (c >= n->cols || f >= n->filas) {
                lv_obj_set_hidden(o, 1);
                continue;
            }
            char r[64];
            rt_snprintf(r, sizeof r, DIR_MAPA "m%d_%d_%d.bin", n->z, c, f);
            int k = 0;
            while (r[k] && r[k] == e->ruta[j][i][k]) k++;
            if (r[k] || e->ruta[j][i][k]) {          /* ruta distinta: cargar */
                for (k = 0; (e->ruta[j][i][k] = r[k]) != 0; k++) {}
                lv_img_set_src(o, e->ruta[j][i]);
            }
            lv_obj_set_pos(o, (lv_coord_t)(c * MAPA_PIEZA - wx), (lv_coord_t)(f * MAPA_PIEZA - wy));
            lv_obj_set_hidden(o, 0);
        }
}

static const char *rumbo(float dx, float dy)   /* dx al este, dy al norte (m) */
{
    float ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
    if (ax < 0.4142f * ay) return dy > 0 ? "N" : "S";
    if (ay < 0.4142f * ax) return dx > 0 ? "E" : "O";
    if (dy > 0) return dx > 0 ? "NE" : "NO";
    return dx > 0 ? "SE" : "SO";
}

static void actualizar(lv_task_t *t)
{
    (void)t;
    estado_t *e = E();
    if (!e || !e->pieza[0][0])
        return;
    e->hay_pos = leer_pos(e);
    const nivel_t *n = &NIVELES[e->nivel];
    int ancho = n->cols * MAPA_PIEZA, alto = n->filas * MAPA_PIEZA;

    int mx = -1, my = -1, dentro = 0;
    if (e->hay_pos) {
        float fx = n->x0 + dif_e7(e->lon_e7, n->lon0_e7) * n->kx;
        float fy = n->y0 + dif_e7(e->lat_e7, n->lat0_e7) * n->ky;
        if (fx >= 0.0f && fy >= 0.0f && fx < (float)ancho && fy < (float)alto) {
            mx = (int)fx;
            my = (int)fy;
            dentro = 1;
        }
    }
    int cx = dentro ? mx : ancho / 2, cy = dentro ? my : alto / 2;
    int wx = limitar(cx - PANTALLA / 2, 0, ancho - PANTALLA);
    int wy = limitar(cy - PANTALLA / 2, 0, alto - PANTALLA);

    int minutos = -1;           /* en realidad segundos: se redibuja cuando cambian */
    uint32_t ahora = time(NULL);
    if (e->hay_pos) {
        e->dt = (int32_t)(ahora - e->t_pos);
        if (e->t_visto == 0) {
            e->t_visto = e->t_pos;                    /* dato previo a abrir la esfera: edad desconocida */
        } else if (e->t_pos != e->t_visto) {
            e->t_visto = e->t_pos;
            e->tick_visto = rt_tick_get();
            e->fresco = 1;
        }
        if (e->fresco) {
            uint32_t tps = rt_tick_from_millisecond(1000);
            minutos = (int)((rt_tick_get() - e->tick_visto) / (tps ? tps : 1000u));
        }
    }
    if (e->tarea && (minutos < 0 || minutos > 20) && ahora - e->t_peticion >= 60u)
        pedir_ubicacion(e, 1);   /* sin datos frescos: volver a pedir (la app ignora repeticiones) */
    if (wx == e->ult_wx && wy == e->ult_wy && e->nivel == e->ult_nivel && mx == e->ult_mx &&
        my == e->ult_my && minutos == e->ult_min)
        return;                                       /* nada cambió */
    e->ult_wx = wx; e->ult_wy = wy; e->ult_nivel = e->nivel;
    e->ult_mx = mx; e->ult_my = my; e->ult_min = minutos;

    mostrar_piezas(e, n, wx, wy);

    if (dentro) {
        lv_obj_set_pos(e->punto, (lv_coord_t)(mx - wx - RADIO_PUNTO), (lv_coord_t)(my - wy - RADIO_PUNTO));
        lv_obj_set_hidden(e->punto, 0);
        if (minutos < 0)
            rt_snprintf(e->texto, sizeof e->texto, "z%d  (dato viejo)", n->z);
        else if (minutos < 120)
            rt_snprintf(e->texto, sizeof e->texto, "z%d  hace %d s", n->z, minutos);
        else if (minutos < 7200)
            rt_snprintf(e->texto, sizeof e->texto, "z%d  hace %d min", n->z, minutos / 60);
        else
            rt_snprintf(e->texto, sizeof e->texto, "z%d  hace %d h", n->z, minutos / 3600);
    } else {
        lv_obj_set_hidden(e->punto, 1);
        if (!e->hay_pos) {
            rt_snprintf(e->texto, sizeof e->texto, "z%d  sin ubicacion\ndel telefono", n->z);
        } else {
            float dx = dif_e7(MAPA_LON_C, e->lon_e7) * M_POR_E7_LON;
            float dy = dif_e7(MAPA_LAT_C, e->lat_e7) * M_POR_E7_LAT;
            int hm = (int)(__builtin_sqrtf(dx * dx + dy * dy) / 100.0f);   /* hectómetros */
            rt_snprintf(e->texto, sizeof e->texto, "z%d  fuera del mapa\n" MAPA_NOMBRE " a %d.%d km al %s",
                        n->z, hm / 10, hm % 10, rumbo(dx, dy));
        }
    }
    if (e->hay_pos) {
        int k = 0;
        while (e->texto[k]) k++;
        rt_snprintf(e->texto + k, sizeof e->texto - k, "\ndt %d s", (int)e->dt);
    }
    if (e->peticion_ok <= 0) {
        int k = 0;
        while (e->texto[k]) k++;
        rt_snprintf(e->texto + k, sizeof e->texto - k, "\n%s",
                    e->peticion_ok < 0 ? "fw sin peticion" : "BLE sin conexion");
    }
    lv_label_set_text(e->info, e->texto);
    lv_obj_align(e->info, NULL, LV_ALIGN_IN_TOP_MID, 0, 36);
}

static void al_tocar(lv_obj_t *obj, lv_event_t ev)
{
    (void)obj;
    if (ev != LV_EVENT_SHORT_CLICKED)
        return;
    estado_t *e = E();
    if (!e)
        return;
    e->nivel = (e->nivel + 1) % N_NIVELES;
    actualizar(NULL);
}

static void estilo_etiqueta(lv_obj_t *l)
{
    lv_label_set_align(l, LV_LABEL_ALIGN_CENTER);
    lv_obj_set_style_local_bg_opa(l, PART_MAIN, STATE_DEF, 170);
    lv_obj_set_style_local_bg_color(l, PART_MAIN, STATE_DEF, NEGRO);
    lv_obj_set_style_local_text_color(l, PART_MAIN, STATE_DEF, BLANCO);
}

/* ---- Operaciones de la esfera ---- */
static int p6_create(lv_obj_t **raiz)
{
    lv_obj_t *padre = *raiz;
    estado_t *e = E();
    if (!e)
        return 0;
    char *p = (char *)e;
    for (unsigned i = 0; i < sizeof(*e); i++) p[i] = 0;
    e->nivel = N_NIVELES - 1;                         /* empieza en el nivel más detallado */
    e->ult_wx = -1;
    e->peticion_ok = 1;                               /* aún no se ha pedido: no mostrar aviso */

    for (int j = 0; j < 2; j++)
        for (int i = 0; i < 2; i++) {
            lv_obj_t *o = lv_img_create(padre, NULL);
            lv_img_set_auto_size(o, 1);
            lv_obj_set_click(o, 1);
            lv_page_glue_obj(o, 1);                   /* los deslizamientos siguen yendo al sistema */
            lv_obj_set_parent_event(o, 1);
            lv_obj_set_event_cb(o, al_tocar);
            lv_obj_set_hidden(o, 1);
            e->pieza[j][i] = o;
        }

    e->punto = lv_obj_create(padre, NULL);
    lv_obj_set_size(e->punto, 2 * RADIO_PUNTO, 2 * RADIO_PUNTO);
    lv_obj_set_click(e->punto, 0);
    lv_obj_set_style_local_radius(e->punto, PART_MAIN, STATE_DEF, LV_RADIUS_CIRCLE);
    lv_obj_set_style_local_bg_opa(e->punto, PART_MAIN, STATE_DEF, 255);
    lv_obj_set_style_local_bg_color(e->punto, PART_MAIN, STATE_DEF, AZUL);
    lv_obj_set_style_local_border_color(e->punto, PART_MAIN, STATE_DEF, BLANCO);
    lv_obj_set_style_local_border_width(e->punto, PART_MAIN, STATE_DEF, 3);
    lv_obj_set_style_local_border_opa(e->punto, PART_MAIN, STATE_DEF, 255);
    lv_obj_set_hidden(e->punto, 1);

    e->info = lv_label_create(padre, NULL);
    estilo_etiqueta(e->info);

    e->creditos = lv_label_create(padre, NULL);
    estilo_etiqueta(e->creditos);
    lv_label_set_text(e->creditos, "\xC2\xA9 OpenStreetMap");   /* atribución obligatoria (ODbL) */
    lv_obj_align(e->creditos, NULL, LV_ALIGN_IN_BOTTOM_MID, 0, -24);

    actualizar(NULL);
    rt_kprintf("[" WF_ID "] p6 mapa create\n");
    return 0;
}

static int p6_resume(void)
{
    estado_t *e = E();
    if (e && !e->tarea) {
        e->tarea = lv_task_create(actualizar, 2000, 2, NULL);
        pedir_ubicacion(e, 1);
        e->ult_wx = -1;                               /* forzar redibujo del texto */
    }
    return 0;
}

static int p6_pause(void)
{
    estado_t *e = E();
    if (e && e->tarea) {
        lv_task_del(e->tarea);
        e->tarea = NULL;
        pedir_ubicacion(e, 0);                        /* que el teléfono deje de usar su GPS */
    }
    return 0;
}

static int p6_destroy(void)
{
    p6_pause();
    dlmodule_free_user_data(WF_ID);
    return 0;
}

static const clock_ops_t OPS = { p6_create, p6_pause, p6_resume, p6_destroy };

void wf_clk_p6_register(void)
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
    wf_clk_p6_register();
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
