/*
 * Prueba p10: DIAGNÓSTICO DE ALMACENAMIENTO (solo lectura: no borra ni escribe nada).
 *
 *   1. statfs() de cada punto de montaje conocido -> tamaño total y LIBRE real de cada partición
 *      (blockLeft del protocolo no es el espacio libre, ver NOTAS.md).
 *   2. Recorre /dyn entero (opendir/readdir; tamaño con open + lseek(fin) + close) y suma bytes y
 *      archivos por grupo: carpetas de primer nivel de /dyn y, aparte, cada esfera instalada en
 *      /dyn/dynamic_app/watchface/<id>.
 *   Todo se hace poco a poco en una lv_task (una partición o unas pocas entradas por ciclo) para no
 *   bloquear la interfaz. Un toque cambia de vista: particiones / grupos de /dyn / esferas.
 *
 * Firmas (RT-Thread DFS, comprobadas en el desensamblado de v1102):
 *   statfs(path, buf): dfs_statfs -> fs->ops->statfs(fs, buf); buf = {f_bsize, f_blocks, f_bfree, ...}
 *   readdir(DIR*): devuelve struct dirent {u8 d_type; u8 d_namlen; u16 d_reclen; char d_name[]}
 *                  (readdir avanza con ldrh [dirent+2] = d_reclen).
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
typedef struct DIR DIR;
struct dirent { uint8_t d_type; uint8_t d_namlen; uint16_t d_reclen; char d_name[256]; };

/* Firmware: todas exportadas en datos/v1102/exports_hcpu.tsv */
extern lv_obj_t *lv_obj_create(lv_obj_t *parent, const lv_obj_t *copy);
extern void lv_obj_align(lv_obj_t *obj, const lv_obj_t *base, uint8_t align, lv_coord_t x, lv_coord_t y);
extern void lv_obj_set_size(lv_obj_t *obj, lv_coord_t w, lv_coord_t h);
extern void lv_obj_set_pos(lv_obj_t *obj, lv_coord_t x, lv_coord_t y);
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
extern void lv_obj_set_style_local_border_width(lv_obj_t *obj, uint8_t part, uint8_t state, lv_coord_t w);
extern void lv_obj_set_style_local_radius(lv_obj_t *obj, uint8_t part, uint8_t state, lv_coord_t r);
extern lv_task_t *lv_task_create(lv_task_cb_t cb, uint32_t period, uint8_t prio, void *user_data);
extern void lv_task_del(lv_task_t *task);
extern int rt_snprintf(char *buf, unsigned long size, const char *fmt, ...);
extern void rt_kprintf(const char *fmt, ...);
extern void *rt_malloc(unsigned long size);
extern void rt_free(void *p);
extern int open(const char *path, int flags, ...);
extern int close(int fd);
extern long lseek(int fd, long off, int whence);
extern int statfs(const char *path, void *buf);
extern DIR *opendir(const char *path);
extern struct dirent *readdir(DIR *d);
extern int closedir(DIR *d);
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
#define PANTALLA    466

#define LV_ALIGN_CENTER         0
#define LV_LABEL_ALIGN_CENTER   1
#define LV_EVENT_SHORT_CLICKED  3
#define PART_MAIN 0
#define STATE_DEF 0
#define BLANCO  0xFFFFu
#define NEGRO   0x0000u

#define DT_REG  1
#define DT_DIR  2
#define SEEK_END 2

static const char *const MONTAJES[] = {
    "/", "/dyn", "/images", "/images_fs", "/fonts", "/language", "/music",
    "/ring", "/nvm", "/sys", "/app_config", "/ramfs",
};
#define N_MONT ((int)(sizeof(MONTAJES) / sizeof(MONTAJES[0])))
#define RAIZ        "/dyn"
#define DIR_ESFERAS "/dyn/dynamic_app/watchface/"
#define PROF_MAX    10
#define N_GRUPOS    28
#define POR_CICLO   6           /* entradas de directorio procesadas por ciclo de la tarea */

typedef struct {
    char nombre[22];
    uint8_t esfera;             /* 1 = /dyn/dynamic_app/watchface/<nombre> */
    uint32_t bytes, archivos;
} grupo_t;

typedef struct {
    int32_t ok;                 /* resultado de statfs */
    uint32_t bsize, blocks, bfree;
} montaje_t;

typedef struct {
    lv_obj_t *fondo, *texto_obj;
    lv_task_t *tarea;
    int fase;                   /* 0 = statfs, 1 = recorrido de /dyn, 2 = terminado */
    int i_mont;
    montaje_t mont[N_MONT];
    DIR *pila[PROF_MAX];
    uint16_t largo[PROF_MAX];   /* largo de ruta[] al entrar en cada nivel */
    int prof;
    char ruta[300];
    grupo_t grupo[N_GRUPOS];
    int n_grupos;
    uint32_t otros_bytes, otros_archivos;
    uint32_t tot_bytes, tot_archivos, tot_dirs, errores;
    int vista;                  /* 0 particiones, 1 grupos /dyn, 2 esferas */
    int ciclos;
    char texto[900];
} estado_t;

static estado_t *E(void) { return (estado_t *)dlmodule_get_user_data(WF_ID, sizeof(estado_t)); }

static int largo(const char *s) { int n = 0; while (s[n]) n++; return n; }
static int empieza(const char *s, const char *p) { while (*p) if (*s++ != *p++) return 0; return 1; }
static int igual_n(const char *a, const char *b, int n)
{
    for (int i = 0; i < n; i++) if (a[i] != b[i]) return 0;
    return b[n] == 0;
}

/* KB de bloques × tamaño de bloque sin pasar de 32 bits */
static uint32_t kb(uint32_t bloques, uint32_t bsize)
{
    if (bsize >= 1024) return bloques * (bsize / 1024);
    return (uint32_t)(((uint64_t)bloques * bsize) >> 10);
}

/* "12.3M" / "456K" / "789B" */
static void tam(char *b, int n, uint32_t bytes)
{
    if (bytes >= 1024u * 1024u) {
        uint32_t d = (bytes / 1024u) * 10u / 1024u;
        rt_snprintf(b, n, "%u.%uM", (unsigned)(d / 10), (unsigned)(d % 10));
    } else if (bytes >= 1024u)
        rt_snprintf(b, n, "%uK", (unsigned)(bytes / 1024u));
    else
        rt_snprintf(b, n, "%uB", (unsigned)bytes);
}
static void tam_kb(char *b, int n, uint32_t k)
{
    if (k >= 1024u) {
        uint32_t d = k * 10u / 1024u;
        rt_snprintf(b, n, "%u.%uM", (unsigned)(d / 10), (unsigned)(d % 10));
    } else
        rt_snprintf(b, n, "%uK", (unsigned)k);
}

/* ---- Fase 0: particiones ---- */
static void medir_montaje(estado_t *e, int i)
{
    uint32_t buf[16];
    for (int k = 0; k < 16; k++) buf[k] = 0;
    montaje_t *m = &e->mont[i];
    m->ok = statfs(MONTAJES[i], buf);
    m->bsize = buf[0];
    m->blocks = buf[1];
    m->bfree = buf[2];
    rt_kprintf("[" WF_ID "] statfs %s -> %d bsize=%u blocks=%u bfree=%u (%u %u)\n", MONTAJES[i], (int)m->ok,
               (unsigned)buf[0], (unsigned)buf[1], (unsigned)buf[2], (unsigned)buf[3], (unsigned)buf[4]);
}

/* ---- Fase 1: recorrido de /dyn ---- */
static void sumar(estado_t *e, uint32_t bytes)
{
    const char *r = e->ruta;
    const char *nom;
    int n, esfera = 0;
    if (empieza(r, DIR_ESFERAS)) {
        nom = r + sizeof(DIR_ESFERAS) - 1;
        esfera = 1;
    } else
        nom = r + sizeof(RAIZ);                       /* tras "/dyn/" */
    for (n = 0; nom[n] && nom[n] != '/'; n++) {}
    if (!nom[n] && !esfera)                           /* archivo suelto en /dyn */
        nom = "(raiz)", n = 6;
    else if (!nom[n] && esfera)                       /* archivo suelto en watchface/ */
        nom = "(sueltos)", n = 9;
    e->tot_bytes += bytes;
    e->tot_archivos++;
    for (int g = 0; g < e->n_grupos; g++)
        if (e->grupo[g].esfera == esfera && igual_n(nom, e->grupo[g].nombre, n < 21 ? n : 21)) {
            e->grupo[g].bytes += bytes;
            e->grupo[g].archivos++;
            return;
        }
    if (e->n_grupos < N_GRUPOS) {
        grupo_t *g = &e->grupo[e->n_grupos++];
        int k;
        for (k = 0; k < n && k < 21; k++) g->nombre[k] = nom[k];
        g->nombre[k] = 0;
        g->esfera = esfera;
        g->bytes = bytes;
        g->archivos = 1;
    } else {
        e->otros_bytes += bytes;
        e->otros_archivos++;
    }
}

static int entrar(estado_t *e)                        /* abre e->ruta como nuevo nivel */
{
    if (e->prof >= PROF_MAX)
        return 0;
    DIR *d = opendir(e->ruta);
    if (!d)
        return 0;
    e->pila[e->prof] = d;
    e->largo[e->prof] = largo(e->ruta);
    e->prof++;
    e->tot_dirs++;
    return 1;
}

static void salir(estado_t *e)
{
    e->prof--;
    closedir(e->pila[e->prof]);
    e->pila[e->prof] = NULL;
    if (e->prof > 0)
        e->ruta[e->largo[e->prof - 1]] = 0;
}

static void paso_recorrido(estado_t *e)
{
    for (int k = 0; k < POR_CICLO && e->prof > 0; k++) {
        int base = e->largo[e->prof - 1];
        e->ruta[base] = 0;
        struct dirent *de = readdir(e->pila[e->prof - 1]);
        if (!de) {
            salir(e);
            continue;
        }
        const char *nm = de->d_name;
        if (nm[0] == '.' && (!nm[1] || (nm[1] == '.' && !nm[2])))
            continue;
        int n = largo(nm);
        if (base + 1 + n >= (int)sizeof(e->ruta) - 1) {
            e->errores++;
            continue;
        }
        e->ruta[base] = '/';
        for (int i = 0; i <= n; i++) e->ruta[base + 1 + i] = nm[i];
        if (de->d_type == DT_DIR || (de->d_type != DT_REG && entrar(e))) {
            if (de->d_type == DT_DIR && !entrar(e))
                e->errores++;
            continue;
        }
        int fd = open(e->ruta, 0);
        if (fd < 0) {
            e->errores++;
            sumar(e, 0);
            continue;
        }
        long t = lseek(fd, 0, SEEK_END);
        close(fd);
        sumar(e, t > 0 ? (uint32_t)t : 0);
    }
}

static void cerrar_todo(estado_t *e)
{
    while (e->prof > 0)
        salir(e);
}

/* ---- Pantalla ---- */
static void pintar(estado_t *e)
{
    char *b = e->texto, a[16], c[16];
    int n = sizeof(e->texto), p = 0;
#define AGREGAR(...) do { if (p < n) p += rt_snprintf(b + p, n - p, __VA_ARGS__); } while (0)
    if (e->vista == 0) {
        AGREGAR("PARTICIONES  libre / total\n");
        for (int i = 0; i < N_MONT; i++) {
            montaje_t *m = &e->mont[i];
            if (i >= e->i_mont && e->fase == 0) {
                AGREGAR("%s ...\n", MONTAJES[i]);
                break;
            }
            if (m->ok < 0 || !m->blocks) {
                AGREGAR("%s  (no montado %d)\n", MONTAJES[i], (int)m->ok);
                continue;
            }
            int igual = 0;
            for (int j = 0; j < i; j++)
                if (e->mont[j].ok >= 0 && e->mont[j].blocks == m->blocks && e->mont[j].bfree == m->bfree &&
                    e->mont[j].bsize == m->bsize) {
                    AGREGAR("%s  = %s\n", MONTAJES[i], MONTAJES[j]);
                    igual = 1;
                    break;
                }
            if (igual)
                continue;
            tam_kb(a, sizeof(a), kb(m->bfree, m->bsize));
            tam_kb(c, sizeof(c), kb(m->blocks, m->bsize));
            AGREGAR("%s  %s / %s  b%u\n", MONTAJES[i], a, c, (unsigned)m->bsize);
        }
    } else {
        int esf = e->vista == 2;
        AGREGAR(esf ? "ESFERAS (watchface/)\n" : "/dyn POR CARPETA\n");
        for (int g = 0; g < e->n_grupos; g++) {
            grupo_t *gr = &e->grupo[g];
            if (gr->esfera != esf)
                continue;
            tam(a, sizeof(a), gr->bytes);
            AGREGAR("%s  %s  (%u)\n", gr->nombre, a, (unsigned)gr->archivos);
        }
        if (!esf && e->otros_archivos) {
            tam(a, sizeof(a), e->otros_bytes);
            AGREGAR("otros  %s  (%u)\n", a, (unsigned)e->otros_archivos);
        }
        tam(a, sizeof(a), e->tot_bytes);
        AGREGAR("TOTAL /dyn %s, %u arch, %u dir\n", a, (unsigned)e->tot_archivos, (unsigned)e->tot_dirs);
        if (e->errores)
            AGREGAR("errores: %u\n", (unsigned)e->errores);
    }
    if (e->fase < 2)
        AGREGAR(e->fase == 0 ? "midiendo particiones..." : "recorriendo /dyn... %u", (unsigned)e->tot_archivos);
    else
        AGREGAR("listo - toca para cambiar (%d/3)", e->vista + 1);
#undef AGREGAR
    lv_label_set_text(e->texto_obj, b);
    lv_obj_align(e->texto_obj, NULL, LV_ALIGN_CENTER, 0, 0);
}

static void tarea(lv_task_t *t)
{
    (void)t;
    estado_t *e = E();
    if (!e)
        return;
    int repintar = 0;
    if (e->fase == 0) {
        medir_montaje(e, e->i_mont++);
        repintar = 1;
        if (e->i_mont >= N_MONT) {
            e->fase = 1;
            for (unsigned i = 0; i < sizeof(RAIZ); i++) e->ruta[i] = RAIZ[i];   /* incluye el 0 final */
            if (!entrar(e))
                e->errores++, e->fase = 2;
        }
    } else if (e->fase == 1) {
        paso_recorrido(e);
        if (e->prof == 0) {
            e->fase = 2;
            repintar = 1;
            rt_kprintf("[" WF_ID "] /dyn: %u bytes, %u archivos, %u dirs, %u errores\n", (unsigned)e->tot_bytes,
                       (unsigned)e->tot_archivos, (unsigned)e->tot_dirs, (unsigned)e->errores);
            for (int g = 0; g < e->n_grupos; g++)
                rt_kprintf("[" WF_ID "]   %s%s %u B %u arch\n", e->grupo[g].esfera ? "wf/" : "", e->grupo[g].nombre,
                           (unsigned)e->grupo[g].bytes, (unsigned)e->grupo[g].archivos);
        } else if (++e->ciclos % 10 == 0)
            repintar = 1;
    }
    if (repintar)
        pintar(e);
}

static void al_tocar(lv_obj_t *obj, lv_event_t ev)
{
    (void)obj;
    if (ev != LV_EVENT_SHORT_CLICKED)
        return;
    estado_t *e = E();
    if (!e)
        return;
    e->vista = (e->vista + 1) % 3;
    pintar(e);
}

/* ---- Operaciones de la esfera ---- */
static int p10_create(lv_obj_t **raiz)
{
    lv_obj_t *padre = *raiz;
    estado_t *e = E();
    if (!e)
        return 0;
    char *p = (char *)e;
    for (unsigned i = 0; i < sizeof(*e); i++) p[i] = 0;

    e->fondo = lv_obj_create(padre, NULL);
    lv_obj_set_size(e->fondo, PANTALLA, PANTALLA);
    lv_obj_set_pos(e->fondo, 0, 0);
    lv_obj_set_style_local_bg_opa(e->fondo, PART_MAIN, STATE_DEF, 255);
    lv_obj_set_style_local_bg_color(e->fondo, PART_MAIN, STATE_DEF, NEGRO);
    lv_obj_set_style_local_border_width(e->fondo, PART_MAIN, STATE_DEF, 0);
    lv_obj_set_style_local_radius(e->fondo, PART_MAIN, STATE_DEF, 0);
    lv_obj_set_click(e->fondo, 1);
    lv_page_glue_obj(e->fondo, 1);                    /* los deslizamientos siguen yendo al sistema */
    lv_obj_set_parent_event(e->fondo, 1);
    lv_obj_set_event_cb(e->fondo, al_tocar);

    e->texto_obj = lv_label_create(e->fondo, NULL);
    lv_label_set_align(e->texto_obj, LV_LABEL_ALIGN_CENTER);
    lv_obj_set_style_local_text_color(e->texto_obj, PART_MAIN, STATE_DEF, BLANCO);
    lv_obj_set_click(e->texto_obj, 0);
    pintar(e);
    rt_kprintf("[" WF_ID "] p10 almacen create\n");
    return 0;
}

static int p10_resume(void)
{
    estado_t *e = E();
    if (e && !e->tarea && e->fase < 2)
        e->tarea = lv_task_create(tarea, 40, 2, NULL);
    return 0;
}

static int p10_pause(void)
{
    estado_t *e = E();
    if (e && e->tarea) {
        lv_task_del(e->tarea);
        e->tarea = NULL;
    }
    return 0;
}

static int p10_destroy(void)
{
    p10_pause();
    estado_t *e = E();
    if (e)
        cerrar_todo(e);
    dlmodule_free_user_data(WF_ID);
    return 0;
}

static const clock_ops_t OPS = { p10_create, p10_pause, p10_resume, p10_destroy };

void wf_clk_p10_register(void)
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
    wf_clk_p10_register();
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
