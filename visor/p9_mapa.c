/*
 * Prueba p9: p8 con niveles más cercanos y cono de visión.
 *
 *   - Mapa de Plaza Víquez solo en z17 (2×3 piezas) y z18 (4×5 piezas), con paleta de 256 colores
 *     (mapas/viquez_cerca; piezas a17_*, a18_*). Empieza en z18; un toque alterna z17/z18.
 *   - La flecha lleva debajo un cono semitransparente de 70° y 85 px (campo de visión) que se
 *     desvanece hacia afuera: es una sola imagen ARGB de 170×170 (flecha_cono.h) que gira con la
 *     brújula alrededor de su centro.
 *   - El resto como p8 (posición del teléfono cada 8 s, brújula solo mientras se ve la esfera).
 *
 * (Texto de p8:)
 * Prueba p8: visor de mapa con FLECHA orientada por la brújula del reloj (estilo minimapa).
 *
 *   - Solo el mapa de Plaza Víquez (piezas a16_*, a17_*), con paleta de 256 colores.
 *   - Posición: la del teléfono, pedida cada 8 s mientras la esfera está visible (como p7).
 *   - Orientación: magnetómetro del reloj con las funciones EXPORTADAS para esferas
 *       mbr_app_sensor_open_mag_from_wface(1/0)  (en resume / pause)
 *       mbr_app_sensor_get_compass_data(&c)      -> c.azimut (float, grados), c.precision (0..3)
 *     La flecha (imagen ARGB incrustada, flecha.h) gira con lv_img_set_angle cada 250 ms.
 *     Sin datos de brújula se dibuja el punto azul de antes. Con precisión <= 1 se avisa
 *     "calibra la brujula" (la app Brújula del reloj tiene la calibración en 8).
 *   - El mapa sigue con el norte arriba; gira la flecha, no el mapa.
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
extern void lv_img_set_angle(lv_obj_t *img, int16_t angle);       /* décimas de grado */
extern void lv_img_set_pivot(lv_obj_t *img, lv_coord_t x, lv_coord_t y);
extern void lv_img_set_antialias(lv_obj_t *img, int en);
typedef struct { float azimut; float r1, r2; int32_t precision; } brujula_t;   /* 16 B, ver NOTAS.md */
extern int mbr_app_sensor_get_compass_data(brujula_t *c);
extern void mbr_app_sensor_open_mag_from_wface(int on);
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
#include "flecha_cono.h"        /* generado: FLECHA (lv_img_dsc_t, ARGB 170×170: flecha + cono, punta al norte) */

typedef struct {
    uint8_t z, cols, filas;
    int32_t lat0_e7, lon0_e7;   /* punto de referencia (centro del nivel) */
    float x0, y0;               /* píxel de ese punto dentro de la rejilla */
    float kx, ky;               /* píxeles por 1e-7 grados */
} nivel_t;
typedef struct {
    const char *nombre;
    char letra;                 /* piezas ezip/<letra><z>_<col>_<fila>.bin */
    const nivel_t *niveles;
    uint8_t n;
    int32_t lat_c, lon_c;       /* centro (para "X a N km al Y") */
    float m_por_e7_lon;
} mapa_t;
#include "mapas_p9.h"           /* generado: NIVELES_i[], MAPAS[], MAPA_PIEZA, M_POR_E7_LAT */
#define N_MAPAS ((int)(sizeof(MAPAS) / sizeof(MAPAS[0])))

typedef struct {
    lv_obj_t *pieza[2][2];
    char ruta[2][2][64];
    lv_obj_t *punto;
    lv_obj_t *flecha;
    int angulo;                 /* décimas de grado aplicadas a la flecha, -1 = sin brújula */
    int precision;              /* 0..3 de la brújula, -1 = sin datos */
    int vueltas;                /* cuenta de la tarea rápida (250 ms): cada 8, la lenta */
    lv_obj_t *info;
    lv_obj_t *creditos;
    lv_task_t *tarea;
    int mapa, nivel;
    int hay_pos;
    int32_t lat_e7, lon_e7;
    uint32_t t_pos;
    int ult_wx, ult_wy, ult_mapa, ult_nivel, ult_mx, ult_my, ult_s, ult_prec, ult_con_flecha;  /* para no redibujar sin cambios */
    uint32_t tick_peticion;     /* rt_tick_get() de la última petición al teléfono */
    uint32_t t_visto, tick_visto;  /* último tiempo_tel visto y rt_tick_get() cuando cambió */
    int fresco;                 /* 1 si ese cambio se vio con la esfera abierta */
    int peticion_ok;            /* -1 sin firmware conocido, 0 sin conexión BLE, 1 enviada */
    char texto[96];
} estado_t;

static estado_t *E(void) { return (estado_t *)dlmodule_get_user_data(WF_ID, sizeof(estado_t)); }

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

/* ---- Petición de ubicación al teléfono (solo v1102, función verificada byte a byte) ----
 * El firmware corta la petición tras cada ubicación recibida (fuera de un deporte), así que
 * cada llamada con 1 trae UNA ubicación: se repite cada CADA_S segundos mientras se ve la esfera. */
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
    e->tick_peticion = rt_tick_get();
}

/* ---- Geometría ---- */
/* a - b en float sin desbordar int32 (la conversión int64->float no está exportada) */
static float dif_e7(int32_t a, int32_t b)
{
    int64_t d = (int64_t)a - b;
    if (d > 2000000000 || d < -2000000000)
        return (float)a - (float)b;               /* muy lejos: la precisión da igual */
    return (float)(int32_t)d;
}

static int limitar(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

/* Píxel de la posición en un nivel; devuelve 1 si cae dentro de la rejilla. */
static int proyectar(const estado_t *e, const nivel_t *n, int *mx, int *my)
{
    float fx = n->x0 + dif_e7(e->lon_e7, n->lon0_e7) * n->kx;
    float fy = n->y0 + dif_e7(e->lat_e7, n->lat0_e7) * n->ky;
    if (fx < 0.0f || fy < 0.0f || fx >= (float)(n->cols * MAPA_PIEZA) || fy >= (float)(n->filas * MAPA_PIEZA))
        return 0;
    *mx = (int)fx;
    *my = (int)fy;
    return 1;
}

static float distancia_m(const estado_t *e, const mapa_t *m, float *dx, float *dy)
{
    *dx = dif_e7(m->lon_c, e->lon_e7) * m->m_por_e7_lon;
    *dy = dif_e7(m->lat_c, e->lat_e7) * M_POR_E7_LAT;
    return __builtin_sqrtf(*dx * *dx + *dy * *dy);
}

/* Elige el mapa: el primero que contenga la posición en algún nivel; si ninguno, el más cercano. */
static int elegir_mapa(const estado_t *e)
{
    if (!e->hay_pos)
        return e->mapa;
    int mejor = 0;
    float dmin = 0.0f;
    for (int i = 0; i < N_MAPAS; i++) {
        int x, y;
        for (int k = 0; k < MAPAS[i].n; k++)
            if (proyectar(e, &MAPAS[i].niveles[k], &x, &y))
                return i;
        float dx, dy, d = distancia_m(e, &MAPAS[i], &dx, &dy);
        if (i == 0 || d < dmin) {
            dmin = d;
            mejor = i;
        }
    }
    return mejor;
}

static const char *rumbo(float dx, float dy)   /* dx al este, dy al norte (m) */
{
    float ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
    if (ax < 0.4142f * ay) return dy > 0 ? "N" : "S";
    if (ay < 0.4142f * ax) return dx > 0 ? "E" : "O";
    if (dy > 0) return dx > 0 ? "NE" : "NO";
    return dx > 0 ? "SE" : "SO";
}

/* ---- Dibujo ---- */
static void mostrar_piezas(estado_t *e, const mapa_t *m, const nivel_t *n, int wx, int wy)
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
            rt_snprintf(r, sizeof r, DIR_MAPA "%c%d_%d_%d.bin", m->letra, n->z, c, f);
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

static void actualizar(lv_task_t *t)
{
    (void)t;
    estado_t *e = E();
    if (!e || !e->pieza[0][0])
        return;
    e->hay_pos = leer_pos(e);

    /* antigüedad: desde que el reloj VE cambiar el tiempo de la ubicación (time() es hora local) */
    uint32_t tps = ticks_por_s(), ahora = rt_tick_get();
    int seg = -1;
    if (e->hay_pos) {
        if (e->t_visto == 0) {
            e->t_visto = e->t_pos;                    /* dato previo a abrir la esfera: edad desconocida */
        } else if (e->t_pos != e->t_visto) {
            e->t_visto = e->t_pos;
            e->tick_visto = ahora;
            e->fresco = 1;
        }
        if (e->fresco)
            seg = (int)((ahora - e->tick_visto) / tps);
    }
    if (e->tarea && (seg < 0 || seg >= CADA_S - 2) && ahora - e->tick_peticion >= CADA_S * tps)
        pedir_ubicacion(e, 1);

    int im = elegir_mapa(e);
    if (im != e->mapa) {
        e->mapa = im;
        e->nivel = MAPAS[im].n - 1;                   /* al cambiar de mapa: nivel más detallado */
    }
    const mapa_t *m = &MAPAS[e->mapa];
    const nivel_t *n = &m->niveles[e->nivel];
    int ancho = n->cols * MAPA_PIEZA, alto = n->filas * MAPA_PIEZA;

    int mx = -1, my = -1;
    int dentro = e->hay_pos && proyectar(e, n, &mx, &my);
    int cx = dentro ? mx : ancho / 2, cy = dentro ? my : alto / 2;
    int wx = limitar(cx - PANTALLA / 2, 0, ancho - PANTALLA);
    int wy = limitar(cy - PANTALLA / 2, 0, alto - PANTALLA);

    if (wx == e->ult_wx && wy == e->ult_wy && e->mapa == e->ult_mapa && e->nivel == e->ult_nivel &&
        mx == e->ult_mx && my == e->ult_my && seg == e->ult_s && e->precision == e->ult_prec &&
        (e->angulo >= 0) == e->ult_con_flecha)
        return;                                       /* nada cambió */
    e->ult_wx = wx; e->ult_wy = wy; e->ult_mapa = e->mapa; e->ult_nivel = e->nivel;
    e->ult_mx = mx; e->ult_my = my; e->ult_s = seg; e->ult_prec = e->precision;
    e->ult_con_flecha = (e->angulo >= 0);

    mostrar_piezas(e, m, n, wx, wy);

    if (dentro) {
        lv_obj_set_pos(e->punto, (lv_coord_t)(mx - wx - RADIO_PUNTO), (lv_coord_t)(my - wy - RADIO_PUNTO));
        lv_obj_set_pos(e->flecha, (lv_coord_t)(mx - wx - FLECHA_LADO / 2), (lv_coord_t)(my - wy - FLECHA_LADO / 2));
        lv_obj_set_hidden(e->punto, e->angulo >= 0);
        lv_obj_set_hidden(e->flecha, e->angulo < 0);
        if (seg < 0)
            rt_snprintf(e->texto, sizeof e->texto, "%s z%d\n(dato viejo)", m->nombre, n->z);
        else if (seg < 120)
            rt_snprintf(e->texto, sizeof e->texto, "%s z%d\nhace %d s", m->nombre, n->z, seg);
        else if (seg < 7200)
            rt_snprintf(e->texto, sizeof e->texto, "%s z%d\nhace %d min", m->nombre, n->z, seg / 60);
        else
            rt_snprintf(e->texto, sizeof e->texto, "%s z%d\nhace %d h", m->nombre, n->z, seg / 3600);
    } else {
        lv_obj_set_hidden(e->punto, 1);
        lv_obj_set_hidden(e->flecha, 1);
        if (!e->hay_pos) {
            rt_snprintf(e->texto, sizeof e->texto, "%s z%d\nsin ubicacion del telefono", m->nombre, n->z);
        } else {
            float dx, dy;
            int hm = (int)(distancia_m(e, m, &dx, &dy) / 100.0f);   /* hectómetros */
            rt_snprintf(e->texto, sizeof e->texto, "fuera del mapa\n%s a %d.%d km al %s",
                        m->nombre, hm / 10, hm % 10, rumbo(dx, dy));
        }
    }
    if (e->precision >= 0 && e->precision <= 1) {
        int k = 0;
        while (e->texto[k]) k++;
        rt_snprintf(e->texto + k, sizeof e->texto - k, "\ncalibra la brujula");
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

/* Cada 250 ms: gira la flecha según la brújula; cada 2 s, el resto (posición, texto, petición). */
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
        if (e->angulo < 0 || (d > 15 && d < 3585)) {   /* más de 1,5°: girar */
            e->angulo = a;
            lv_img_set_angle(e->flecha, (int16_t)a);
        }
        e->precision = (int)c.precision;
    } else {
        e->angulo = -1;
        e->precision = -1;
    }
    if (e->vueltas++ % 8 == 0)
        actualizar(t);
    else if ((e->angulo >= 0) != e->ult_con_flecha)
        actualizar(t);                                /* aparece/desaparece la flecha: ya */
}

static void al_tocar(lv_obj_t *obj, lv_event_t ev)
{
    (void)obj;
    if (ev != LV_EVENT_SHORT_CLICKED)
        return;
    estado_t *e = E();
    if (!e)
        return;
    e->nivel = (e->nivel + 1) % MAPAS[e->mapa].n;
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
static int p9_create(lv_obj_t **raiz)
{
    lv_obj_t *padre = *raiz;
    estado_t *e = E();
    if (!e)
        return 0;
    char *p = (char *)e;
    for (unsigned i = 0; i < sizeof(*e); i++) p[i] = 0;
    e->nivel = MAPAS[0].n - 1;                        /* empieza en el nivel más detallado */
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

    e->flecha = lv_img_create(padre, NULL);
    lv_img_set_src(e->flecha, &FLECHA);
    lv_img_set_pivot(e->flecha, FLECHA_LADO / 2, FLECHA_LADO / 2);
    lv_img_set_antialias(e->flecha, 1);
    lv_obj_set_click(e->flecha, 0);
    lv_obj_set_hidden(e->flecha, 1);
    e->angulo = -1;
    e->precision = -1;

    e->info = lv_label_create(padre, NULL);
    estilo_etiqueta(e->info);

    e->creditos = lv_label_create(padre, NULL);
    estilo_etiqueta(e->creditos);
    lv_label_set_text(e->creditos, "\xC2\xA9 OpenStreetMap");   /* atribución obligatoria (ODbL) */
    lv_obj_align(e->creditos, NULL, LV_ALIGN_IN_BOTTOM_MID, 0, -24);

    actualizar(NULL);
    rt_kprintf("[" WF_ID "] p9 mapa create\n");
    return 0;
}

static int p9_resume(void)
{
    estado_t *e = E();
    if (e && !e->tarea) {
        mbr_app_sensor_open_mag_from_wface(1);        /* brújula encendida solo mientras se ve */
        e->tarea = lv_task_create(tarea, 250, 2, NULL);
        pedir_ubicacion(e, 1);
        e->ult_wx = -1;                               /* forzar redibujo del texto */
    }
    return 0;
}

static int p9_pause(void)
{
    estado_t *e = E();
    if (e && e->tarea) {
        lv_task_del(e->tarea);
        e->tarea = NULL;
        pedir_ubicacion(e, 0);                        /* que el teléfono deje de usar su GPS */
        mbr_app_sensor_open_mag_from_wface(0);
    }
    return 0;
}

static int p9_destroy(void)
{
    p9_pause();
    dlmodule_free_user_data(WF_ID);
    return 0;
}

static const clock_ops_t OPS = { p9_create, p9_pause, p9_resume, p9_destroy };

void wf_clk_p9_register(void)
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
    wf_clk_p9_register();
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
