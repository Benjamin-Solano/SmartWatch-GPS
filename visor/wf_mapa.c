/*
 * Visor de mapa como "esfera" (dlmodule de RT-Thread + LVGL 7) para Mibro Watch GS.
 *
 * Contrato obtenido desensamblando la esfera real wf_50231.so (repo de m0tral):
 *   module_init(m):  res = rt_malloc(44); dlmodule_set_res_mng(m, res);
 *                    lv_ext_res_mng_builtin_init(res, lv_i18n_lang_pack);
 *                    lv_ext_set_locale(res, lv_ext_get_locale()); <registro>();
 *   <registro>():    m = dlmodule_find("wf_XXXXX"); res = dlmodule_get_res_mng(m);
 *                    titulo = lv_ext_str_get(res, 0, "Unknown string id");
 *                    app_clock_register("wf_XXXXX", titulo, &ops, 0);
 *   ops = { create, pause, resume, destroy }   (4 punteros a función)
 *   module_cleanup(m): res = dlmodule_get_res_mng(...); lv_ext_res_mng_builtin_destroy(res); rt_free(res);
 *
 * Este esqueleto no usa el gestor de textos (lv_ext_*), así que no necesita *_res.so:
 * registra el título directamente. Si la instalación lo exige, copiar el patrón de arriba.
 *
 * LO QUE AÚN ES SUPOSICIÓN (marcado con "SUPUESTO"):
 *   - firmas exactas de create/pause/resume/destroy y de app_clock_register;
 *   - qué hace el 4.º argumento de app_clock_register (la esfera original pasa 0);
 *   - que lv_img_set_src acepte una ruta a un .bin ezip (sí lo hace la esfera original).
 */
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
extern void *memset(void *s, int c, unsigned int n);

/* ---- Declaraciones mínimas (LVGL 7 / RT-Thread). Todas están en datos/exports_hcpu.tsv ---- */
typedef struct _lv_obj_t lv_obj_t;
typedef int16_t lv_coord_t;
typedef uint8_t lv_event_t;
typedef void (*lv_event_cb_t)(lv_obj_t *obj, lv_event_t ev);
typedef struct _lv_task_t lv_task_t;
typedef void (*lv_task_cb_t)(lv_task_t *);
typedef struct { lv_coord_t x, y; } lv_point_t;
typedef struct _lv_indev_t lv_indev_t;

extern lv_obj_t *lv_obj_create(lv_obj_t *parent, const lv_obj_t *copy);
extern void lv_obj_del(lv_obj_t *obj);
extern void lv_obj_set_pos(lv_obj_t *obj, lv_coord_t x, lv_coord_t y);
extern void lv_obj_set_size(lv_obj_t *obj, lv_coord_t w, lv_coord_t h);
extern lv_coord_t lv_obj_get_x(const lv_obj_t *obj);
extern lv_coord_t lv_obj_get_y(const lv_obj_t *obj);
extern void lv_obj_set_click(lv_obj_t *obj, bool en);
extern void lv_obj_set_event_cb(lv_obj_t *obj, lv_event_cb_t cb);
extern lv_obj_t *lv_img_create(lv_obj_t *parent, const lv_obj_t *copy);
extern void lv_img_set_src(lv_obj_t *img, const void *src);
extern lv_obj_t *lv_label_create(lv_obj_t *parent, const lv_obj_t *copy);
extern void lv_label_set_text(lv_obj_t *label, const char *text);
extern lv_indev_t *lv_indev_get_act(void);
extern void lv_indev_get_vect(const lv_indev_t *indev, lv_point_t *point);
extern lv_task_t *lv_task_create(lv_task_cb_t cb, uint32_t period, int prio, void *user_data);
extern void lv_task_del(lv_task_t *task);
extern int rt_snprintf(char *buf, unsigned long size, const char *fmt, ...);
extern void rt_kprintf(const char *fmt, ...);
extern void *rt_malloc(unsigned long size);
extern void rt_free(void *p);

/* Firmware Mibro (SUPUESTO: firmas deducidas del binario, no documentadas) */
typedef struct {
    int  (*create)(lv_obj_t *parent);
    void (*pause)(void);
    void (*resume)(void);
    void (*destroy)(void);
} clock_ops_t;
extern int app_clock_register(const char *id, const char *name, const clock_ops_t *ops, int flags);

/* Eventos LVGL 7 */
#define LV_EVENT_PRESSING        1
#define LV_EVENT_RELEASED        7
#define LV_EVENT_LONG_PRESSED    4

/* ---- Configuración del mapa: debe coincidir con mapas/<zona>/manifest.json ---- */
#ifndef WF_ID
#define WF_ID        "wf_90001"              /* ID propio: no usar uno de la tienda */
#endif
#define DIR_MAPA     "/dyn/dynamic_app/watchface/" WF_ID "/ezip/"
#define PIEZA        466                      /* px por pieza */
#define PANTALLA     466

typedef struct { uint8_t z; uint8_t cols, filas; } nivel_t;
static const nivel_t NIVELES[] = { {16, 2, 2}, {17, 3, 3} };   /* mapas/una_omar_dengo/manifest.json */
#define N_NIVELES (sizeof(NIVELES) / sizeof(NIVELES[0]))

/* ---- Estado ---- */
typedef struct {
    lv_obj_t *raiz;
    lv_obj_t *capa;          /* contiene la rejilla 3×3 de piezas y se arrastra */
    lv_obj_t *img[3][3];
    lv_obj_t *punto;         /* marcador de posición (GPS) */
    lv_obj_t *creditos;
    lv_task_t *tarea_gps;
    int nivel;
    int cx, cy;              /* pieza central (columna, fila) */
    int ox, oy;              /* desplazamiento de la capa en px */
    char ruta[3][3][80];     /* lv_img_set_src guarda el puntero: las rutas deben persistir */
} visor_t;

static visor_t *V;

static void cargar_piezas(void)
{
    const nivel_t *n = &NIVELES[V->nivel];
    for (int fy = 0; fy < 3; fy++) {
        for (int fx = 0; fx < 3; fx++) {
            int x = V->cx + fx - 1, y = V->cy + fy - 1;
            if (x < 0 || y < 0 || x >= n->cols || y >= n->filas) {
                V->ruta[fy][fx][0] = '\0';
                lv_img_set_src(V->img[fy][fx], "");     /* fuera del mapa */
                continue;
            }
            rt_snprintf(V->ruta[fy][fx], sizeof(V->ruta[fy][fx]), DIR_MAPA "%d_%d_%d.bin", n->z, x, y);
            lv_img_set_src(V->img[fy][fx], V->ruta[fy][fx]);
        }
    }
}

static void colocar_capa(void)
{
    /* la pieza central queda alineada con la pantalla cuando ox = oy = 0 */
    lv_obj_set_pos(V->capa, -PIEZA + V->ox, -PIEZA + V->oy);
}

static void al_tocar(lv_obj_t *obj, lv_event_t ev)
{
    (void)obj;
    if (ev == LV_EVENT_PRESSING) {
        lv_point_t v;
        lv_indev_get_vect(lv_indev_get_act(), &v);
        V->ox += v.x;
        V->oy += v.y;
        colocar_capa();
    } else if (ev == LV_EVENT_RELEASED) {
        /* si se arrastró más de media pieza, cambiar de pieza central y recargar */
        const nivel_t *n = &NIVELES[V->nivel];
        int dx = (V->ox > PIEZA / 2) ? -1 : (V->ox < -PIEZA / 2) ? 1 : 0;
        int dy = (V->oy > PIEZA / 2) ? -1 : (V->oy < -PIEZA / 2) ? 1 : 0;
        if ((dx || dy) && V->cx + dx >= 0 && V->cy + dy >= 0 && V->cx + dx < n->cols && V->cy + dy < n->filas) {
            V->cx += dx; V->cy += dy;
            V->ox += dx * PIEZA; V->oy += dy * PIEZA;
            cargar_piezas();
        }
        colocar_capa();
    } else if (ev == LV_EVENT_LONG_PRESSED) {
        /* zoom: pasar al siguiente nivel manteniendo aprox. el mismo punto central */
        int prev = V->nivel;
        V->nivel = (V->nivel + 1) % N_NIVELES;
        int f = 1 << (NIVELES[V->nivel].z) >> NIVELES[prev].z;  /* 2 al acercar, 0 al volver */
        if (f) { V->cx *= f; V->cy *= f; } else { V->cx = NIVELES[V->nivel].cols / 2; V->cy = NIVELES[V->nivel].filas / 2; }
        V->ox = V->oy = 0;
        cargar_piezas();
        colocar_capa();
    }
}

/* ---- Posición ----
 * Lite3 Pro XPAW019 (ver NOTAS.md, sección "Ubicación"):
 *   El comando BLE 0x30 del teléfono guarda la última ubicación del TELÉFONO como double
 *   en <estructura>+0xB8 (lon) y +0xC0 (lat) (verificado con p3). La estructura la devuelve un getter interno que
 *   es exactamente "ldr r0,[pc,#0]; bx lr; .word <estructura>". Por cada versión conocida se
 *   comprueban esos 8 bytes antes de leer: con un firmware desconocido no hay posición.
 *   Solo LECTURA de RAM: no se llama a nada interno.
 * GPS propio del reloj: pendiente (por confirmar con la esfera de diagnóstico). */
typedef struct { uint32_t getter; uint32_t estructura; } fw_ubic_t;
static const fw_ubic_t FW_CONOCIDOS[] = {
    { 0x10112FF0u, 0x20054368u },   /* v1099 */
    { 0x10113EA8u, 0x200543F8u },   /* v1102 */
};
#define UBIC_OFF_LAT     0xC0u
#define UBIC_OFF_LON     0xB8u

static uint32_t estructura_ubicacion(void)
{
    for (unsigned i = 0; i < sizeof(FW_CONOCIDOS) / sizeof(FW_CONOCIDOS[0]); i++) {
        const volatile uint16_t *ins = (const volatile uint16_t *)FW_CONOCIDOS[i].getter;
        const volatile uint32_t *lit = (const volatile uint32_t *)(FW_CONOCIDOS[i].getter + 4);
        if (ins[0] == 0x4800 /* ldr r0,[pc,#0] */ && ins[1] == 0x4770 /* bx lr */ &&
            *lit == FW_CONOCIDOS[i].estructura)
            return FW_CONOCIDOS[i].estructura;
    }
    return 0;
}

static bool obtener_posicion(int32_t *lat_e7, int32_t *lon_e7)
{
    uint32_t base = estructura_ubicacion();
    if (!base)
        return false;
    double lat = *(const volatile double *)(base + UBIC_OFF_LAT);
    double lon = *(const volatile double *)(base + UBIC_OFF_LON);
    if (!(lat >= -90.0 && lat <= 90.0 && lon >= -180.0 && lon <= 180.0) || (lat == 0.0 && lon == 0.0))
        return false;   /* sin dato todavía (o basura) */
    *lat_e7 = (int32_t)(lat * 1e7);
    *lon_e7 = (int32_t)(lon * 1e7);
    return true;
}

static void tarea_gps(lv_task_t *t)
{
    (void)t;
    int32_t lat, lon;
    if (obtener_posicion(&lat, &lon)) {
        /* TODO: proyectar Web Mercator con manifest.json (origen_px_mundo) y mover V->punto */
    }
}

/* ---- Operaciones de la esfera ---- */
static int wf_create(lv_obj_t *parent)
{
    V = rt_malloc(sizeof(visor_t));
    if (!V) return -1;
    memset(V, 0, sizeof(*V));
    V->cx = NIVELES[0].cols / 2;
    V->cy = NIVELES[0].filas / 2;

    V->raiz = lv_obj_create(parent, NULL);
    lv_obj_set_size(V->raiz, PANTALLA, PANTALLA);
    lv_obj_set_click(V->raiz, true);
    lv_obj_set_event_cb(V->raiz, al_tocar);

    V->capa = lv_obj_create(V->raiz, NULL);
    lv_obj_set_size(V->capa, 3 * PIEZA, 3 * PIEZA);
    lv_obj_set_click(V->capa, false);           /* los toques los recibe la raíz */
    for (int fy = 0; fy < 3; fy++)
        for (int fx = 0; fx < 3; fx++) {
            V->img[fy][fx] = lv_img_create(V->capa, NULL);
            lv_obj_set_pos(V->img[fy][fx], fx * PIEZA, fy * PIEZA);
        }

    V->creditos = lv_label_create(V->raiz, NULL);
    lv_label_set_text(V->creditos, "\xC2\xA9 OpenStreetMap");  /* atribución obligatoria (ODbL) */
    lv_obj_set_pos(V->creditos, 170, 430);

    cargar_piezas();
    colocar_capa();
    V->tarea_gps = lv_task_create(tarea_gps, 1000, 3 /* LV_TASK_PRIO_MID */, NULL);
    return 0;
}

static void wf_pause(void)
{
    if (V && V->tarea_gps) { lv_task_del(V->tarea_gps); V->tarea_gps = NULL; }
}

static void wf_resume(void)
{
    if (V && !V->tarea_gps) V->tarea_gps = lv_task_create(tarea_gps, 1000, 3, NULL);
}

static void wf_destroy(void)
{
    if (!V) return;
    wf_pause();
    /* los objetos LVGL los borra el sistema junto con el padre (SUPUESTO; la esfera original no los borra) */
    rt_free(V);
    V = NULL;
}

static const clock_ops_t OPS = { wf_create, wf_pause, wf_resume, wf_destroy };

/* ---- Punto de entrada del dlmodule ---- */
struct rt_dlmodule;

int module_init(struct rt_dlmodule *m)
{
    (void)m;
    rt_kprintf("[" WF_ID "] visor de mapa cargado\n");
    return app_clock_register(WF_ID, "Mapa", &OPS, 0);
}

void module_cleanup(struct rt_dlmodule *m)
{
    (void)m;
    wf_destroy();
}
