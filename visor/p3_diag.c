/*
 * Prueba p3: esfera de DIAGNÓSTICO de ubicación para el Mibro Watch Lite3 Pro (fw v1099/v1102).
 *
 * Muestra cada segundo, sobre el mapa de la UNA y con fondo oscuro:
 *   - versión de firmware reconocida (por los bytes de los getters internos);
 *   - ubicación del TELÉFONO (comando BLE 0x30): estructura fija, double lon +0xB8 / lat +0xC0, u32 tiempo Unix UTC +0xB4;
 *   - contexto del lector NMEA del GPS del reloj: puntero en *(0x20049764+4), máscara u16 +0x3C,
 *     candidatos double lat/lon/alt en +0x40/+0x48/+0x50 y float vel/rumbo/precisión +0x58/+0x5C/+0x60,
 *     más un volcado hex de +0x38..+0x67 para comprobar los offsets.
 *
 * SOLO LECTURA de memoria. Antes de leer, se comprueban los bytes exactos del firmware; los punteros
 * leídos de RAM se validan contra los rangos de SRAM/PSRAM antes de desreferenciarlos.
 * Contrato y estructura idénticos a p2 / Step Rhythm Core (estado en dlmodule_get_user_data,
 * lv_task creado en resume y borrado en pause, dlmodule_free_user_data en destroy).
 * Doubles: solo __aeabi_dmul + __aeabi_d2iz (exportados); las comparaciones se hacen en enteros.
 */
#include <stdint.h>
#include <stddef.h>

typedef struct _lv_obj_t lv_obj_t;
typedef struct _lv_task_t lv_task_t;
typedef int16_t lv_coord_t;
typedef void (*lv_task_cb_t)(lv_task_t *);
struct rt_dlmodule;

extern lv_obj_t *lv_img_create(lv_obj_t *parent, const lv_obj_t *copy);
extern void lv_img_set_src(lv_obj_t *img, const void *src);
extern void lv_img_set_auto_size(lv_obj_t *img, int en);
extern void lv_obj_align(lv_obj_t *obj, const lv_obj_t *base, uint8_t align, lv_coord_t x, lv_coord_t y);
extern void lv_obj_set_click(lv_obj_t *obj, int en);
extern void lv_page_glue_obj(lv_obj_t *obj, int glue);
extern void lv_obj_set_parent_event(lv_obj_t *obj, int en);
extern lv_obj_t *lv_label_create(lv_obj_t *parent, const lv_obj_t *copy);
extern void lv_label_set_text(lv_obj_t *label, const char *text);
extern void lv_label_set_align(lv_obj_t *label, uint8_t align);
extern void lv_obj_set_style_local_bg_opa(lv_obj_t *obj, uint8_t part, uint8_t state, uint8_t opa);
extern void lv_obj_set_style_local_bg_color(lv_obj_t *obj, uint8_t part, uint8_t state, uint16_t color);
extern void lv_obj_set_style_local_text_color(lv_obj_t *obj, uint8_t part, uint8_t state, uint16_t color);
extern lv_task_t *lv_task_create(lv_task_cb_t cb, uint32_t period, uint8_t prio, void *user_data);
extern void lv_task_del(lv_task_t *task);
extern int rt_snprintf(char *buf, unsigned long size, const char *fmt, ...);
extern void *rt_malloc(unsigned long size);
extern void rt_free(void *p);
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

#define WF_ID   "wf_30220"
#define FONDO   "/dyn/dynamic_app/watchface/" WF_ID "/ezip/" WF_ID "_step_rhythm_core_bg.bin"
#define LV_ALIGN_CENTER     0
#define LV_LABEL_ALIGN_CENTER 1
#define PART_MAIN 0
#define STATE_DEF 0
#define BLANCO  0xFFFFu
#define NEGRO   0x0000u
#define AMARILLO 0xFFE0u

typedef struct {
    lv_obj_t *fondo;
    lv_obj_t *texto;
    lv_task_t *tarea;
    uint32_t n;
    char buf[512];
} estado_t;

static estado_t *E(void) { return (estado_t *)dlmodule_get_user_data(WF_ID, sizeof(estado_t)); }

/* ---- Firmware conocido ---- */
typedef struct {
    const char *nombre;
    uint32_t getter_tel, struct_tel;   /* getter "ldr r0,[pc,#0]; bx lr; .word struct" */
    uint32_t init_nmea;                /* función "push {r4,r5,r7,lr}; ldr r5,[pc,#64]" -> 0x20049764 */
} fw_t;
static const fw_t FW[] = {
    { "v1099", 0x10112FF0u, 0x20054368u, 0x101A7BA8u },
    { "v1102", 0x10113EA8u, 0x200543F8u, 0x101A90C8u },
};
#define NMEA_GLOBAL 0x20049764u

static uint16_t r16(uint32_t a) { return *(const volatile uint16_t *)a; }
static uint32_t r32(uint32_t a) { return *(const volatile uint32_t *)a; }

static const fw_t *detectar_fw(void)
{
    for (unsigned i = 0; i < sizeof(FW) / sizeof(FW[0]); i++) {
        const fw_t *f = &FW[i];
        if (r16(f->getter_tel) == 0x4800 && r16(f->getter_tel + 2) == 0x4770 &&
            r32(f->getter_tel + 4) == f->struct_tel &&
            r16(f->init_nmea) == 0xB5B0 && r16(f->init_nmea + 2) == 0x4D10 &&
            r32(f->init_nmea + 0x44) == NMEA_GLOBAL)
            return f;
    }
    return NULL;
}

static int ptr_valido(uint32_t p, uint32_t len)
{
    if (p & 3) return 0;
    if (p >= 0x20000000u && p + len <= 0x20100000u) return 1;   /* SRAM HPSYS */
    if (p >= 0x60000000u && p + len <= 0x61000000u) return 1;   /* PSRAM */
    return 0;
}

/* double en memoria -> grados * 1e6 (int). Solo __aeabi_dmul + __aeabi_d2iz. */
static int micro(uint32_t a)
{
    double v = *(const volatile double *)a;
    return (int)(v * 1000000.0);
}

static int fmt_grados(char *b, int n, int u)
{
    const char *s = u < 0 ? "-" : "";
    unsigned int m = u < 0 ? (unsigned int)(-u) : (unsigned int)u;
    return rt_snprintf(b, n, "%s%u.%06u", s, m / 1000000u, m % 1000000u);
}

static void actualizar(lv_task_t *t)
{
    (void)t;
    estado_t *e = E();
    if (!e || !e->texto) return;
    char *b = e->buf;
    int n = sizeof(e->buf), k = 0;
    char la[16], lo[16];

    const fw_t *f = detectar_fw();
    k += rt_snprintf(b + k, n - k, "DIAG p3  fw %s  #%u\n", f ? f->nombre : "DESCONOCIDO", (unsigned)e->n++);
    if (!f) {
        lv_label_set_text(e->texto, b);
        return;
    }

    /* Teléfono */
    uint32_t s = f->struct_tel;
    fmt_grados(la, sizeof la, micro(s + 0xC0));  /* lat */
    fmt_grados(lo, sizeof lo, micro(s + 0xB8));  /* lon */
    k += rt_snprintf(b + k, n - k, "TEL %s, %s\nTEL t=%u\n", la, lo, (unsigned)r32(s + 0xB4));

    /* GPS del reloj (lector NMEA) */
    uint32_t ctx = r32(NMEA_GLOBAL + 4);
    if (!ptr_valido(ctx, 0x70)) {
        k += rt_snprintf(b + k, n - k, "NMEA ctx 0x%08x (no valido)\n", (unsigned)ctx);
    } else {
        unsigned fl = r16(ctx + 0x3C);
        fmt_grados(la, sizeof la, micro(ctx + 0x40));
        fmt_grados(lo, sizeof lo, micro(ctx + 0x48));
        int alt = micro(ctx + 0x50) / 1000000;
        int vel10 = (int)(*(const volatile float *)(ctx + 0x58) * 10.0f);
        int rum10 = (int)(*(const volatile float *)(ctx + 0x5C) * 10.0f);
        int acc10 = (int)(*(const volatile float *)(ctx + 0x60) * 10.0f);
        k += rt_snprintf(b + k, n - k, "NMEA 0x%08x fl=0x%04x\nGPS %s, %s\nalt %d v %d.%d r %d.%d a %d.%d\n",
                         (unsigned)ctx, fl, la, lo, alt, vel10 / 10, (vel10 < 0 ? -vel10 : vel10) % 10,
                         rum10 / 10, (rum10 < 0 ? -rum10 : rum10) % 10, acc10 / 10, (acc10 < 0 ? -acc10 : acc10) % 10);
        for (uint32_t o = 0x38; o < 0x68; o += 0x10)
            k += rt_snprintf(b + k, n - k, "%02x:%08x %08x %08x %08x\n", (unsigned)o,
                             (unsigned)r32(ctx + o), (unsigned)r32(ctx + o + 4),
                             (unsigned)r32(ctx + o + 8), (unsigned)r32(ctx + o + 12));
    }
    (void)k;
    lv_label_set_text(e->texto, b);
    lv_obj_align(e->texto, e->fondo, LV_ALIGN_CENTER, 0, 0);
}

static int p3_create(lv_obj_t **raiz)
{
    lv_obj_t *padre = *raiz;
    estado_t *e = E();
    if (!e) return 0;
    char *p = (char *)e;
    for (unsigned i = 0; i < sizeof(*e); i++) p[i] = 0;

    e->fondo = lv_img_create(padre, NULL);
    lv_img_set_auto_size(e->fondo, 1);
    lv_img_set_src(e->fondo, FONDO);
    lv_obj_align(e->fondo, padre, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_click(e->fondo, 1);
    lv_page_glue_obj(e->fondo, 1);
    lv_obj_set_parent_event(e->fondo, 1);

    e->texto = lv_label_create(e->fondo, NULL);
    lv_label_set_align(e->texto, LV_LABEL_ALIGN_CENTER);
    lv_obj_set_style_local_bg_opa(e->texto, PART_MAIN, STATE_DEF, 220);
    lv_obj_set_style_local_bg_color(e->texto, PART_MAIN, STATE_DEF, NEGRO);
    lv_obj_set_style_local_text_color(e->texto, PART_MAIN, STATE_DEF, AMARILLO);
    actualizar(NULL);
    return 0;
}

static int p3_resume(void)
{
    estado_t *e = E();
    if (e && !e->tarea)
        e->tarea = lv_task_create(actualizar, 1000, 2, NULL);
    return 0;
}

static int p3_pause(void)
{
    estado_t *e = E();
    if (e && e->tarea) {
        lv_task_del(e->tarea);
        e->tarea = NULL;
    }
    return 0;
}

static int p3_destroy(void)
{
    p3_pause();
    dlmodule_free_user_data(WF_ID);
    return 0;
}

static const clock_ops_t OPS = { p3_create, p3_pause, p3_resume, p3_destroy };

void wf_clk_p3_register(void)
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
    wf_clk_p3_register();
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
