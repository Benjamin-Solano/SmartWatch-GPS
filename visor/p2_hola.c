/*
 * Prueba p2: primera esfera con código propio para el Mibro Watch Lite3 Pro (fw v1102).
 *
 * Reemplaza el código de Step Rhythm Core (wf_30220) manteniendo su nombre, su _res.so y sus
 * rutas, y copia exactamente su contrato (desensamblado con herramientas/anotar_so.py):
 *   module_init(m):   res = rt_malloc(44); dlmodule_set_res_mng(m, res);
 *                     lv_ext_res_mng_builtin_init(res, lv_i18n_lang_pack);
 *                     lv_ext_set_locale(res, lv_ext_get_locale()); registrar();
 *   registrar():      res = dlmodule_get_res_mng(dlmodule_find("wf_30220"));
 *                     titulo = lv_ext_str_get(res, 0, "Unknown string id");
 *                     app_clock_register("wf_30220", titulo, &OPS, 0);
 *   OPS = { create(lv_obj_t **raiz), pause(), resume(), destroy() }
 *   module_cleanup(m): res = dlmodule_get_res_mng(m); lv_ext_res_mng_builtin_destroy(res); rt_free(res);
 *
 * Qué hace: fondo = pieza del mapa de la UNA (la misma de p1) + una etiqueta con texto propio.
 * Sin variables globales escribibles (el original no tiene .bss) y sin tareas.
 */
#include <stdint.h>
#include <stddef.h>

typedef struct _lv_obj_t lv_obj_t;
typedef int16_t lv_coord_t;
struct rt_dlmodule;

/* Firmware: todas exportadas en datos/v1102/exports_hcpu.tsv */
extern lv_obj_t *lv_img_create(lv_obj_t *parent, const lv_obj_t *copy);
extern void lv_img_set_src(lv_obj_t *img, const void *src);
extern void lv_img_set_auto_size(lv_obj_t *img, int en);
extern void lv_obj_align(lv_obj_t *obj, const lv_obj_t *base, uint8_t align, lv_coord_t x, lv_coord_t y);
extern void lv_obj_set_click(lv_obj_t *obj, int en);
extern void lv_page_glue_obj(lv_obj_t *obj, int glue);
extern void lv_obj_set_parent_event(lv_obj_t *obj, int en);
extern lv_obj_t *lv_label_create(lv_obj_t *parent, const lv_obj_t *copy);
extern void lv_label_set_text(lv_obj_t *label, const char *text);
extern void *rt_malloc(unsigned long size);
extern void rt_free(void *p);
extern void rt_kprintf(const char *fmt, ...);
extern struct rt_dlmodule *dlmodule_find(const char *name);
extern void dlmodule_set_res_mng(struct rt_dlmodule *m, void *res);
extern void *dlmodule_get_res_mng(struct rt_dlmodule *m);
extern void lv_ext_res_mng_builtin_init(void *res, const void *lang_pack);
extern void lv_ext_res_mng_builtin_destroy(void *res);
extern int lv_ext_get_locale(void);
extern void lv_ext_set_locale(void *res, int locale);
extern const char *lv_ext_str_get(void *res, int id, const char *def);

/* Lo exporta wf_30220_res.so (el original, sin cambios) */
extern const char lv_i18n_lang_pack[];

typedef struct {
    int  (*create)(lv_obj_t **raiz);
    void (*pause)(void);
    void (*resume)(void);
    void (*destroy)(void);
} clock_ops_t;
extern int app_clock_register(const char *id, const char *name, const clock_ops_t *ops, int flags);

#define WF_ID   "wf_30220"
#define FONDO   "/dyn/dynamic_app/watchface/" WF_ID "/ezip/" WF_ID "_step_rhythm_core_bg.bin"
#define LV_ALIGN_CENTER 0

static int p2_create(lv_obj_t **raiz)
{
    lv_obj_t *padre = *raiz;

    lv_obj_t *fondo = lv_img_create(padre, NULL);
    lv_img_set_auto_size(fondo, 1);
    lv_img_set_src(fondo, FONDO);
    lv_obj_align(fondo, padre, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_click(fondo, 1);
    lv_page_glue_obj(fondo, 1);          /* deja pasar los deslizamientos al sistema */
    lv_obj_set_parent_event(fondo, 1);

    lv_obj_t *texto = lv_label_create(fondo, NULL);
    lv_label_set_text(texto, "UNA - p2\ncodigo propio OK");
    lv_obj_align(texto, fondo, LV_ALIGN_CENTER, 0, 0);

    rt_kprintf("[" WF_ID "] p2 create\n");
    return 0;
}

static void p2_pause(void) {}
static void p2_resume(void) {}
static void p2_destroy(void) {}   /* los objetos los borra el sistema con el padre, como en el original */

static const clock_ops_t OPS = { p2_create, p2_pause, p2_resume, p2_destroy };

void wf_clk_p2_register(void)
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
    wf_clk_p2_register();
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
