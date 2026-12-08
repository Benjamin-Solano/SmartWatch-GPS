/*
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

/* Archivos POSIX del firmware (exportados) */
extern int open(const char *path, int flags, ...);
extern int read(int fd, void *buf, unsigned long n);
extern long lseek(int fd, long off, int whence);
extern int close(int fd);
extern void lv_img_cache_invalidate_src(const void *src);
extern void lv_obj_invalidate(lv_obj_t *obj);

/* ---- Plataforma para vmapa.h ---- */
static int vm_leer(int archivo, uint32_t desp, void *dst, uint32_t n)
{
    char ruta[64];
    if (archivo < 0)
        rt_snprintf(ruta, sizeof ruta, DIR_MAPA "v_idx.bin");
    else
        rt_snprintf(ruta, sizeof ruta, DIR_MAPA "v_%03d.bin", archivo);
    int fd = open(ruta, 0);
    if (fd < 0)
        return -1;
    int r = -1;
    if (lseek(fd, (long)desp, 0) == (long)desp)
        r = read(fd, dst, n);
    close(fd);
    return r;
}
static void *vm_alloc(uint32_t n) { return rt_malloc(n); }
static void vm_free(void *p) { rt_free(p); }
#include "vmapa.h"

#define LV_IMG_CF_INDEXED_4BIT 9
#define Z_INICIAL 17
#define MOVER_PX  6             /* redibujar si la posición se movió al menos esto en pantalla */

typedef struct {
    vm_t vm;
    lv_img_dsc_t dsc;
    lv_obj_t *mapa;
    lv_obj_t *punto;
    lv_obj_t *flecha;
    lv_obj_t *info;
    lv_obj_t *creditos;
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
    char texto[160];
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

/* ---- Dibujo ---- */
static void redibujar(estado_t *e)
{
    if (!e->vm.img || !e->mapa)
        return;
    uint32_t t0 = rt_tick_get();
    vm_dibujar(&e->vm, e->cx, e->cy, e->z);
    e->ms_dibujo = (int)((rt_tick_get() - t0) * 1000u / ticks_por_s());
    if (e->ms_dibujo > e->ms_max) e->ms_max = e->ms_dibujo;
    e->dibujado_z = e->z;
    lv_img_cache_invalidate_src(&e->dsc);
    lv_obj_invalidate(e->mapa);
    rt_kprintf("[" WF_ID "] p11 z%d %d ms celdas=%u elem=%u pts=%u leidos=%u\n", e->z, e->ms_dibujo,
               (unsigned)e->vm.celdas, (unsigned)e->vm.elementos, (unsigned)e->vm.puntos, (unsigned)e->vm.bytes_leidos);
}

static void actualizar(lv_task_t *t, int forzar)
{
    (void)t;
    estado_t *e = E();
    if (!e || !e->mapa)
        return;
    e->hay_pos = leer_pos(e);

    uint32_t tps = ticks_por_s(), ahora = rt_tick_get();
    int seg = -1;
    if (e->hay_pos) {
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

    if (!forzar && seg == e->ult_s && e->precision == e->ult_prec && (e->angulo >= 0) == e->ult_con_flecha)
        return;
    e->ult_s = seg;
    e->ult_prec = e->precision;
    e->ult_con_flecha = (e->angulo >= 0);

    lv_obj_set_hidden(e->punto, !e->hay_pos || e->angulo >= 0);
    lv_obj_set_hidden(e->flecha, !e->hay_pos || e->angulo < 0);

    int k = 0;
    if (!e->vm.ok)
        k = rt_snprintf(e->texto, sizeof e->texto, "sin datos del mapa\n");
    else if (!e->vm.img)
        k = rt_snprintf(e->texto, sizeof e->texto, "sin RAM para el mapa\n");
    else if (!e->hay_pos)
        k = rt_snprintf(e->texto, sizeof e->texto, "z%d sin ubicacion\n", e->z);
    else if (seg < 0)
        k = rt_snprintf(e->texto, sizeof e->texto, "z%d (dato viejo)\n", e->z);
    else if (seg < 120)
        k = rt_snprintf(e->texto, sizeof e->texto, "z%d hace %d s\n", e->z, seg);
    else
        k = rt_snprintf(e->texto, sizeof e->texto, "z%d hace %d min\n", e->z, seg / 60);
    k += rt_snprintf(e->texto + k, sizeof e->texto - k, "%d ms (max %d) %uc %uK\nRAM libre %uK",
                     e->ms_dibujo, e->ms_max, (unsigned)e->vm.celdas, (unsigned)(e->vm.bytes_leidos / 1024),
                     (unsigned)e->ram_max_kb);
    if (e->precision >= 0 && e->precision <= 1)
        k += rt_snprintf(e->texto + k, sizeof e->texto - k, "\ncalibra la brujula");
    if (e->peticion_ok <= 0)
        rt_snprintf(e->texto + k, sizeof e->texto - k, "\n%s", e->peticion_ok < 0 ? "fw sin peticion" : "BLE sin conexion");
    lv_label_set_text(e->info, e->texto);
    lv_obj_align(e->info, NULL, LV_ALIGN_IN_TOP_MID, 0, 30);
}

/* Cada 250 ms: gira la flecha según la brújula; cada 2 s, el resto. */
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
        if (e->angulo < 0 || (d > 15 && d < 3585)) {
            e->angulo = a;
            lv_img_set_angle(e->flecha, (int16_t)a);
        }
        e->precision = (int)c.precision;
    } else {
        e->angulo = -1;
        e->precision = -1;
    }
    if (e->vueltas++ % 8 == 0 || (e->angulo >= 0) != e->ult_con_flecha)
        actualizar(t, 0);
}

static void al_tocar(lv_obj_t *obj, lv_event_t ev)
{
    (void)obj;
    if (ev != LV_EVENT_SHORT_CLICKED)
        return;
    estado_t *e = E();
    if (!e)
        return;
    e->z = e->z == 18 ? 15 : e->z + 1;               /* 17 -> 18 -> 15 -> 16 -> 17 */
    actualizar(NULL, 1);
}

static void estilo_etiqueta(lv_obj_t *l)
{
    lv_label_set_align(l, LV_LABEL_ALIGN_CENTER);
    lv_obj_set_style_local_bg_opa(l, PART_MAIN, STATE_DEF, 170);
    lv_obj_set_style_local_bg_color(l, PART_MAIN, STATE_DEF, NEGRO);
    lv_obj_set_style_local_text_color(l, PART_MAIN, STATE_DEF, BLANCO);
}

/* ---- Operaciones de la esfera ---- */
static int p11_create(lv_obj_t **raiz)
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
    rt_kprintf("[" WF_ID "] p11 create: mapa=%d img=%p ram_max=%uK\n", e->vm.ok, e->vm.img, (unsigned)e->ram_max_kb);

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
        vm_dibujar(&e->vm, e->vm.X0c, e->vm.Y0c, e->z);   /* algo que mostrar ya */
        lv_img_set_src(e->mapa, &e->dsc);
    } else {
        lv_obj_set_size(e->mapa, PANTALLA, PANTALLA);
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
    lv_obj_set_pos(e->punto, PANTALLA / 2 - RADIO_PUNTO, PANTALLA / 2 - RADIO_PUNTO);
    lv_obj_set_hidden(e->punto, 1);

    e->flecha = lv_img_create(padre, NULL);
    lv_img_set_src(e->flecha, &FLECHA);
    lv_img_set_pivot(e->flecha, FLECHA_LADO / 2, FLECHA_LADO / 2);
    lv_img_set_antialias(e->flecha, 1);
    lv_obj_set_click(e->flecha, 0);
    lv_obj_set_pos(e->flecha, PANTALLA / 2 - FLECHA_LADO / 2, PANTALLA / 2 - FLECHA_LADO / 2);
    lv_obj_set_hidden(e->flecha, 1);
    e->angulo = -1;
    e->precision = -1;

    e->info = lv_label_create(padre, NULL);
    estilo_etiqueta(e->info);

    e->creditos = lv_label_create(padre, NULL);
    estilo_etiqueta(e->creditos);
    lv_label_set_text(e->creditos, "\xC2\xA9 OpenStreetMap");   /* atribución obligatoria (ODbL) */
    lv_obj_align(e->creditos, NULL, LV_ALIGN_IN_BOTTOM_MID, 0, -24);

    actualizar(NULL, 1);
    return 0;
}

static int p11_resume(void)
{
    estado_t *e = E();
    if (e && !e->tarea) {
        mbr_app_sensor_open_mag_from_wface(1);
        e->tarea = lv_task_create(tarea, 250, 2, NULL);
        pedir_ubicacion(e, 1);
        e->ult_s = -2;
    }
    return 0;
}

static int p11_pause(void)
{
    estado_t *e = E();
    if (e && e->tarea) {
        lv_task_del(e->tarea);
        e->tarea = NULL;
        pedir_ubicacion(e, 0);
        mbr_app_sensor_open_mag_from_wface(0);
    }
    return 0;
}

static int p11_destroy(void)
{
    p11_pause();
    estado_t *e = E();
    if (e) {
        vm_cerrar(&e->vm);
        if (e->vm.img) rt_free(e->vm.img);
        if (e->vm.pts) rt_free(e->vm.pts);
        e->vm.img = NULL;
        e->vm.pts = NULL;
    }
    dlmodule_free_user_data(WF_ID);
    return 0;
}

static const clock_ops_t OPS = { p11_create, p11_pause, p11_resume, p11_destroy };

void wf_clk_p11_register(void)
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
    wf_clk_p11_register();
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
