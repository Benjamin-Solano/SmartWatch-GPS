/*
 * vmapa.h: lector y dibujante del mapa VECTORIAL (formato VMAP v1 de herramientas/generar_vectorial.py).
 *
 * Portable: lo usan la esfera (p11) y el visor de la Mac (host_vista.c), así la vista previa sale
 * del MISMO código que corre en el reloj. Quien lo incluye define antes:
 *     static int  vm_leer(int archivo, uint32_t desp, void *dst, uint32_t n);  archivo -1 = v_idx.bin,
 *                                                                              -2 = v_nom.bin (nombres)
 *     static void *vm_alloc(uint32_t n);    static void vm_free(void *p);
 *
 * Imagen de salida: LVGL 7 LV_IMG_CF_INDEXED_4BIT de 466×466 = 16 colores BGRA (64 B) + 233 B por
 * fila (2 píxeles por byte, el de x par en el nibble ALTO). Coordenadas internas en subpíxeles de
 * 1/16 px. Todo en enteros salvo el ancho de las líneas gruesas (FPU, sqrtf en línea).
 */
#ifndef VMAPA_H
#define VMAPA_H
#include <stdint.h>

#define VM_W        466
#define VM_H        466
#define VM_FILA     233
#define VM_PALETA   64
#define VM_IMG_BYTES (VM_PALETA + VM_FILA * VM_H)
#define VM_CACHE    20
#define VM_MAX_PTS  3000          /* puntos por elemento (los que sobran se ignoran) */
#define VM_MAX_ANILLOS 64
#define VM_MAX_CRUCES 96

/* clases del formato */
#define A_AGUA 0
#define A_VERDE 1
#define A_EDIF 2
#define L_RIO 16
#define L_TREN 17
#define L_SENDA 18
#define L_SERV 19
#define L_CALLE 20
#define L_TERC 21
#define L_PRIM 22
#define L_AUTO 23

typedef struct { uint32_t x0, y0; uint16_t cols, filas; } vm_rejilla_t;
/* Candidato a rótulo: calle con nombre visible y su tramo más largo en pantalla */
#define VM_MAX_CAND 40
typedef struct { int32_t nombre; int16_t x, y; uint16_t largo; uint8_t rango; } vm_cand_t;
/* Punto de interés visible (VMAP v4): tipo 0 hospital, 1 clínica, 2 c. comercial, 3 museo, 4 escuela,
   5 universidad, 6 parada, 7 supermercado, 8 pulpería, 9 panadería, 10 ferretería, 11 restaurante,
   12 comida rápida, 13 café (menor = más importante) */
#define VM_P_BASE 32
#define VM_MAX_POI 96
typedef struct { int32_t nombre; int16_t x, y; uint8_t tipo; } vm_poi_t;
/* Índice por clase de una celda (los elementos vienen ordenados por clase desde generar_vectorial.py):
   ini[c] = desplazamiento del primer elemento de clase >= c, para c = 0..VM_P_BASE; ini[VM_P_BASE + 1] = n.
   indexada = 0 si la celda no está ordenada o es mayor de 64 KB: entonces se recorre entera. */
#define VM_N_INI (VM_P_BASE + 2)
typedef struct { uint8_t *datos; uint32_t n; uint16_t c, f; uint8_t rej, visible, indexada; uint16_t ini[VM_N_INI]; } vm_celda_t;

typedef struct {
    int ok;
    int32_t lat0_e7, lon0_e7;
    uint32_t X0c, Y0c;
    float kx, ky1, ky2;
    vm_rejilla_t rej[2];
    uint8_t shift[2];
    uint16_t n_archivos;
    vm_celda_t cache[VM_CACHE];
    uint8_t *img;                 /* VM_IMG_BYTES */
    int32_t *pts;                 /* VM_MAX_PTS × (x, y) en subpíxeles */
    uint16_t ini[VM_MAX_ANILLOS + 1];
    vm_cand_t cand[VM_MAX_CAND];
    int ncand;
    vm_poi_t poi[VM_MAX_POI];
    int npoi;
    /* estadísticas del último dibujo */
    uint32_t elementos, puntos, bytes_leidos, recortes, celdas;
#ifdef VM_GIRO
    int32_t gc, gs;               /* giro del mapa alrededor del centro: cos y sen en Q14 (gc = 16384, gs = 0: norte arriba) */
#endif
} vm_t;

/* Unidades z20 relativas al centro (ux, uy) -> subpíxeles de pantalla (sx, sy).
   Con VM_GIRO se gira el mapa: x' = x·cos + y·sen, y' = y·cos − x·sen (rumbo hacia arriba). */
#ifdef VM_GIRO
#define VM_A_PANTALLA(vm, ux, uy, sh, sx, sy) do {                                                   \
        int32_t gx_ = ((ux) * 16) >> (sh), gy_ = ((uy) * 16) >> (sh);                               \
        (sx) = (int32_t)(((int64_t)gx_ * (vm)->gc + (int64_t)gy_ * (vm)->gs) >> 14) + VM_W * 8;     \
        (sy) = (int32_t)(((int64_t)gy_ * (vm)->gc - (int64_t)gx_ * (vm)->gs) >> 14) + VM_H * 8;     \
    } while (0)
#else
#define VM_A_PANTALLA(vm, ux, uy, sh, sx, sy) do {                                                   \
        (sx) = (((ux) * 16) >> (sh)) + VM_W * 8;                                                     \
        (sy) = (((uy) * 16) >> (sh)) + VM_H * 8;                                                     \
    } while (0)
#endif

/* ---- utilidades ---- */
static uint32_t vm_u32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
static uint16_t vm_u16(const uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); }
static float vm_f32(const uint8_t *p) { union { uint32_t u; float f; } v; v.u = vm_u32(p); return v.f; }

static uint32_t vm_varint(const uint8_t **pp, const uint8_t *fin)
{
    const uint8_t *p = *pp;
    uint32_t v = 0;
    int s = 0;
    while (p < fin) {
        uint8_t b = *p++;
        v |= (uint32_t)(b & 0x7F) << s;
        if (!(b & 0x80))
            break;
        s += 7;
        if (s > 28)
            break;
    }
    *pp = p;
    return v;
}
static int32_t vm_zz(uint32_t v) { return (int32_t)(v >> 1) ^ -(int32_t)(v & 1); }

/* ---- apertura ---- */
static int vm_abrir(vm_t *vm)
{
    uint8_t c[64];
    vm->ok = 0;
    if (vm_leer(-1, 0, c, 64) != 64 || c[0] != 'V' || c[1] != 'M' || c[2] != 'A' || c[3] != 'P' ||
        vm_u16(c + 4) < 1 || vm_u16(c + 4) > 4)
        return 0;
    vm->n_archivos = vm_u16(c + 6);
    vm->lat0_e7 = (int32_t)vm_u32(c + 8);
    vm->lon0_e7 = (int32_t)vm_u32(c + 12);
    vm->X0c = vm_u32(c + 16);
    vm->Y0c = vm_u32(c + 20);
    vm->kx = vm_f32(c + 24);
    vm->ky1 = vm_f32(c + 28);
    vm->ky2 = vm_f32(c + 32);
    for (int r = 0; r < 2; r++) {
        const uint8_t *q = c + 36 + 12 * r;
        vm->rej[r].x0 = vm_u32(q);
        vm->rej[r].y0 = vm_u32(q + 4);
        vm->rej[r].cols = vm_u16(q + 8);
        vm->rej[r].filas = vm_u16(q + 10);
    }
    vm->shift[0] = c[60];
    vm->shift[1] = c[61];
    vm->ok = 1;
    return 1;
}

/* lat/lon (1e-7°) -> unidades z20. Válido cerca del área del mapa (proyección Y cuadrática). */
static void vm_proyectar(const vm_t *vm, int32_t lat_e7, int32_t lon_e7, uint32_t *X, uint32_t *Y)
{
    float dl = (float)(lon_e7 - vm->lon0_e7), d = (float)(lat_e7 - vm->lat0_e7);
    *X = vm->X0c + (uint32_t)(int32_t)(vm->kx * dl);
    *Y = vm->Y0c + (uint32_t)(int32_t)(vm->ky1 * d + vm->ky2 * d * d);
}

/* ---- caché de celdas ---- */
/* Salta un elemento sin decodificar sus coordenadas más de lo necesario; devuelve su clase (o -1) */
static int vm_saltar(const uint8_t **pp, const uint8_t *fin)
{
    const uint8_t *p = *pp;
    if (p >= fin) return -1;
    uint8_t clase = *p++;
    if (clase & 0x80) {
        clase &= 0x7F;
        vm_varint(&p, fin);
    }
    uint32_t nan = 1;
    if (clase >= VM_P_BASE)
        nan = 0;
    else if (clase < 16)
        nan = vm_varint(&p, fin);
    if (nan == 0) {                                 /* punto de interés: x, y */
        vm_varint(&p, fin);
        vm_varint(&p, fin);
    }
    for (uint32_t a = 0; a < nan && p < fin; a++) {
        uint32_t npts = vm_varint(&p, fin);
        for (uint32_t i = 0; i < 2 * npts && p < fin; i++)
            while (p < fin && (*p++ & 0x80)) {}
    }
    *pp = p;
    return clase;
}

static void vm_indexar(vm_celda_t *k)
{
    k->indexada = 0;
    if (!k->datos || k->n > 0xFFFF) return;
    const uint8_t *p = k->datos, *fin = k->datos + k->n;
    int sig = 0, ant = 0;                           /* sig = próxima clase cuyo inicio falta anotar */
    while (p < fin) {
        uint16_t pos = (uint16_t)(p - k->datos);
        int c = vm_saltar(&p, fin);
        if (c < 0) break;
        if (c > VM_P_BASE) c = VM_P_BASE;           /* todos los puntos de interés juntos */
        if (c < ant) return;                        /* no está ordenada */
        ant = c;
        while (sig <= c) k->ini[sig++] = pos;
    }
    while (sig < VM_N_INI) k->ini[sig++] = (uint16_t)k->n;
    k->indexada = 1;
}

static vm_celda_t *vm_celda(vm_t *vm, int r, int c, int f)
{
    vm_celda_t *libre = NULL;
    for (int i = 0; i < VM_CACHE; i++) {
        vm_celda_t *k = &vm->cache[i];
        if (k->datos && k->rej == r && k->c == c && k->f == f) {
            k->visible = 1;
            return k;
        }
        if (!libre && (!k->datos || !k->visible))
            libre = k;
    }
    if (!libre)
        return NULL;
    uint8_t e[8];
    uint32_t pos = 64 + (r ? 8u * vm->rej[0].cols * vm->rej[0].filas : 0) + 8u * ((uint32_t)f * vm->rej[r].cols + c);
    if (vm_leer(-1, pos, e, 8) != 8)
        return NULL;
    uint32_t ref = vm_u32(e), n = vm_u32(e + 4);
    if (libre->datos) {
        vm_free(libre->datos);
        libre->datos = NULL;
    }
    libre->rej = (uint8_t)r;
    libre->c = (uint16_t)c;
    libre->f = (uint16_t)f;
    libre->n = n;
    libre->visible = 1;
    if (n == 0)
        return NULL;                  /* vacía: no ocupa sitio en la caché */
    libre->datos = (uint8_t *)vm_alloc(n);
    if (!libre->datos)
        return NULL;
    if (vm_leer((int)(ref >> 24), ref & 0xFFFFFF, libre->datos, n) != (int)n) {
        vm_free(libre->datos);
        libre->datos = NULL;
        return NULL;
    }
    vm->bytes_leidos += n;
    vm_indexar(libre);
    return libre;
}

static void vm_cerrar(vm_t *vm)
{
    for (int i = 0; i < VM_CACHE; i++)
        if (vm->cache[i].datos) {
            vm_free(vm->cache[i].datos);
            vm->cache[i].datos = NULL;
        }
}

/* ---- rasterizado (4 bits por píxel) ---- */
static void vm_tramo(vm_t *vm, int y, int xa, int xb, uint8_t col)
{
    if (y < 0 || y >= VM_H) return;
    if (xa < 0) xa = 0;
    if (xb >= VM_W) xb = VM_W - 1;
    if (xa > xb) return;
    uint8_t *f = vm->img + VM_PALETA + y * VM_FILA;
    if (xa & 1) {                                   /* nibble bajo suelto al principio */
        f[xa >> 1] = (uint8_t)((f[xa >> 1] & 0xF0) | col);
        xa++;
    }
    if (!(xb & 1) && xb >= xa) {                    /* nibble alto suelto al final */
        f[xb >> 1] = (uint8_t)((f[xb >> 1] & 0x0F) | col << 4);
        xb--;
    }
    uint8_t dos = (uint8_t)(col << 4 | col);
    for (int i = xa >> 1; i <= (xb >> 1) && xa <= xb; i++)
        f[i] = dos;
}

static void vm_px(vm_t *vm, int x, int y, uint8_t col)
{
    if ((unsigned)x >= VM_W || (unsigned)y >= VM_H) return;
    uint8_t *b = vm->img + VM_PALETA + y * VM_FILA + (x >> 1);
    *b = (x & 1) ? (uint8_t)((*b & 0xF0) | col) : (uint8_t)((*b & 0x0F) | col << 4);
}

/* Relleno par-impar de varios anillos (puntos en subpíxeles, 1/16 px). */
static void vm_rellenar(vm_t *vm, const int32_t *p, const uint16_t *ini, int nan, uint8_t col)
{
    int total = ini[nan];
    if (total < 3) return;
    int32_t ymin = p[1], ymax = p[1], xmin = p[0], xmax = p[0];
    for (int i = 1; i < total; i++) {
        int32_t x = p[2 * i], y = p[2 * i + 1];
        if (y < ymin) ymin = y;
        if (y > ymax) ymax = y;
        if (x < xmin) xmin = x;
        if (x > xmax) xmax = x;
    }
    if (xmax < 0 || xmin >= VM_W * 16 || ymax < 0 || ymin >= VM_H * 16) return;
    int r0 = (ymin - 8 + 15) >> 4, r1 = (ymax - 8) >> 4;
    if (r0 < 0) r0 = 0;
    if (r1 >= VM_H) r1 = VM_H - 1;
    int32_t xs[VM_MAX_CRUCES];
    for (int r = r0; r <= r1; r++) {
        int32_t yc = r * 16 + 8;
        int n = 0;
        for (int a = 0; a < nan; a++) {
            int i0 = ini[a], i1 = ini[a + 1];
            for (int i = i0; i < i1; i++) {
                int j = (i + 1 < i1) ? i + 1 : i0;
                int32_t y0 = p[2 * i + 1], y1 = p[2 * j + 1];
                if ((y0 <= yc) == (y1 <= yc)) continue;
                int32_t x0 = p[2 * i], x1 = p[2 * j];
                int32_t x = x0 + (int32_t)((float)(yc - y0) * (float)(x1 - x0) / (float)(y1 - y0));
                if (n < VM_MAX_CRUCES) {
                    int k = n++;
                    while (k > 0 && xs[k - 1] > x) { xs[k] = xs[k - 1]; k--; }
                    xs[k] = x;
                }
            }
        }
        for (int k = 0; k + 1 < n; k += 2) {
            int xa = (xs[k] - 8 + 15) >> 4, xb = ((xs[k + 1] - 8 + 15) >> 4) - 1;
            vm_tramo(vm, r, xa, xb, col);
        }
    }
}

/* Línea de 1 px (Bresenham) */
static void vm_linea1(vm_t *vm, int32_t ax, int32_t ay, int32_t bx, int32_t by, uint8_t col)
{
    int x0 = ax >> 4, y0 = ay >> 4, x1 = bx >> 4, y1 = by >> 4;
    if ((x0 < 0 && x1 < 0) || (y0 < 0 && y1 < 0) || (x0 >= VM_W && x1 >= VM_W) || (y0 >= VM_H && y1 >= VM_H))
        return;
    int dx = x1 > x0 ? x1 - x0 : x0 - x1, sx = x0 < x1 ? 1 : -1;
    int dy = y1 > y0 ? y0 - y1 : y1 - y0, sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (int k = 0; k < 4 * VM_W; k++) {
        vm_px(vm, x0, y0, col);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

/* Segmento grueso: cuadrilátero con extremos cuadrados (prolongados medio ancho) */
static void vm_segmento(vm_t *vm, int32_t ax, int32_t ay, int32_t bx, int32_t by, int ancho, uint8_t col)
{
    int32_t m = ancho * 8 + 16;
    if ((ax < -m && bx < -m) || (ay < -m && by < -m) || (ax > VM_W * 16 + m && bx > VM_W * 16 + m) ||
        (ay > VM_H * 16 + m && by > VM_H * 16 + m))
        return;
    if (ancho <= 1) {
        vm_linea1(vm, ax, ay, bx, by, col);
        return;
    }
    float dx = (float)(bx - ax), dy = (float)(by - ay);
    float l = __builtin_sqrtf(dx * dx + dy * dy);
    float h = (float)ancho * 8.0f;                  /* medio ancho en subpíxeles */
    float ux, uy;
    if (l < 1.0f) { ux = h; uy = 0.0f; }
    else { ux = dx / l * h; uy = dy / l * h; }
    int32_t q[8];
    float a0x = (float)ax - ux, a0y = (float)ay - uy, b0x = (float)bx + ux, b0y = (float)by + uy;
    q[0] = (int32_t)(a0x - uy); q[1] = (int32_t)(a0y + ux);
    q[2] = (int32_t)(b0x - uy); q[3] = (int32_t)(b0y + ux);
    q[4] = (int32_t)(b0x + uy); q[5] = (int32_t)(b0y - ux);
    q[6] = (int32_t)(a0x + uy); q[7] = (int32_t)(a0y - ux);
    static const uint16_t ini4[2] = { 0, 4 };
    vm_rellenar(vm, q, ini4, 1, col);
}

/* ---- estilo ---- */
/* Etapas de dibujo en orden; ancho por zoom z15, z16, z17, z18 (px; en áreas, 1 = dibujar; en el rayado,
   el paso en px). rango > 0: en esta etapa se buscan candidatos a rótulo (importancia de la vía, 1..5) */
typedef struct { uint8_t clase, color, ancho[4], rango; } vm_etapa_t;
#define VM_RAYADO 0xFE          /* etapa especial: rayado diagonal en toda la vista (textura de las cuadras) */
#ifdef TEMA_H
/* Tema generado desde Figma (herramientas/temas_figma.py): VM_COLORES, VM_ETAPAS, TEMA_* */
#include TEMA_H
#else
/* Paleta (índice -> RGB) */
static const uint32_t VM_COLORES[16] = {
    0xF2EFE9, /* 0 fondo */      0xAAD3DF, /* 1 agua */       0xC8E6B0, /* 2 verde */
    0xD9D0C9, /* 3 edificio */   0x8A8A8A, /* 4 tren */       0xE0806E, /* 5 senda */
    0xFFFFFF, /* 6 calle */      0xBDB4AA, /* 7 borde calle */ 0xFCD6A4, /* 8 primaria */
    0xC9A06A, /* 9 borde prim. */ 0xE892A2, /* 10 autopista */ 0xB8586C, /* 11 borde autop. */
    0x7FB3D0, /* 12 río */        0x333333, /* 13 texto */     0xFFFFFF, /* 14 */  0x000000, /* 15 */
};
static const vm_etapa_t VM_ETAPAS[] = {
    { A_AGUA,  1,  { 1, 1, 1, 1 }, 0 },
    { A_VERDE, 2,  { 1, 1, 1, 1 }, 0 },
    { A_EDIF,  3,  { 0, 0, 1, 1 }, 0 },
    { L_RIO,  12,  { 1, 2, 3, 4 }, 0 },
    { L_TREN,  4,  { 1, 1, 2, 2 }, 0 },
    { L_SENDA, 5,  { 0, 0, 1, 2 }, 1 },
    { L_SERV,  7,  { 0, 0, 4, 6 }, 1 },     /* bordes */
    { L_CALLE, 7,  { 1, 4, 7, 11 }, 2 },
    { L_TERC,  7,  { 2, 5, 9, 13 }, 3 },
    { L_PRIM,  9,  { 3, 6, 10, 15 }, 4 },
    { L_AUTO, 11,  { 4, 8, 12, 17 }, 5 },
    { L_SERV,  6,  { 0, 0, 2, 4 }, 0 },     /* rellenos */
    { L_CALLE, 6,  { 0, 2, 5, 9 }, 0 },
    { L_TERC,  6,  { 0, 3, 7, 11 }, 0 },
    { L_PRIM,  8,  { 2, 4, 8, 13 }, 0 },
    { L_AUTO, 10,  { 3, 6, 10, 15 }, 0 },
    { VM_P_BASE, 0, { 1, 1, 1, 1 }, 0 },    /* no dibuja: recoge los puntos de interés */
};
#endif
/* tipo máximo de punto de interés por zoom z15..z18 */
static const uint8_t VM_POI_MAX[4] = { 3, 5, 15, 15 };

static void vm_poi_candidato(vm_t *vm, int tipo, int32_t nombre, int32_t sx, int32_t sy)
{
    int x = sx >> 4, y = sy >> 4;
    if (x < 8 || y < 8 || x >= VM_W - 8 || y >= VM_H - 8) return;
    int dx = x - VM_W / 2, dy = y - VM_H / 2;
    uint32_t clave = (uint32_t)tipo << 24 | (uint32_t)(dx * dx + dy * dy);   /* menor = mejor */
    vm_poi_t *c;
    if (vm->npoi < VM_MAX_POI) c = &vm->poi[vm->npoi++];
    else {
        int peor = 0;
        uint32_t pmax = 0;
        for (int i = 0; i < vm->npoi; i++) {
            int ex = vm->poi[i].x - VM_W / 2, ey = vm->poi[i].y - VM_H / 2;
            uint32_t k = (uint32_t)vm->poi[i].tipo << 24 | (uint32_t)(ex * ex + ey * ey);
            if (k > pmax) { pmax = k; peor = i; }
        }
        if (clave >= pmax) return;
        c = &vm->poi[peor];
    }
    c->nombre = nombre; c->x = (int16_t)x; c->y = (int16_t)y; c->tipo = (uint8_t)tipo;
}
/* rango mínimo de las calles rotuladas por zoom z15..z18 */
static const uint8_t VM_RANGO_MIN[4] = { 3, 2, 1, 1 };
#define VM_BORDE_ROT 24         /* el tramo rotulado debe quedar a esta distancia del borde */

static void vm_candidato(vm_t *vm, int32_t nombre, int rango, int32_t ax, int32_t ay, int32_t bx, int32_t by, int32_t l2)
{
    uint32_t largo = (uint32_t)(__builtin_sqrtf((float)l2) / 16.0f);   /* px */
    int16_t x = (int16_t)(((ax + bx) / 2) >> 4), y = (int16_t)(((ay + by) / 2) >> 4);
    uint32_t pt = (uint32_t)rango << 16 | largo;
    int peor = -1;
    uint32_t pmin = 0xFFFFFFFFu;
    for (int i = 0; i < vm->ncand; i++) {
        vm_cand_t *c = &vm->cand[i];
        if (c->nombre == nombre) {                 /* misma calle: quedarse con el tramo más largo */
            if (largo > c->largo) { c->largo = (uint16_t)largo; c->x = x; c->y = y; }
            return;
        }
        uint32_t pc = (uint32_t)c->rango << 16 | c->largo;
        if (pc < pmin) { pmin = pc; peor = i; }
    }
    vm_cand_t *c;
    if (vm->ncand < VM_MAX_CAND) c = &vm->cand[vm->ncand++];
    else if (pt > pmin) c = &vm->cand[peor];
    else return;
    c->nombre = nombre; c->x = x; c->y = y; c->largo = (uint16_t)largo; c->rango = (uint8_t)rango;
}

/* Lee el nombre i de v_nom.bin en buf (terminado en 0). Devuelve el largo o -1. */
static int vm_nombre(int32_t i, char *buf, int n)
{
    uint8_t d[8];
    if (i < 0 || vm_leer(-2, 4u + 4u * (uint32_t)i, d, 8) != 8) return -1;
    uint32_t a = vm_u32(d), b = vm_u32(d + 4);
    if (b < a || b - a >= (uint32_t)n) return -1;
    int r = vm_leer(-2, a, buf, b - a);
    if (r != (int)(b - a)) return -1;
    buf[r] = 0;
    return r;
}
#define VM_N_ETAPAS ((int)(sizeof(VM_ETAPAS) / sizeof(VM_ETAPAS[0])))

/* Recorre una celda dibujando solo los elementos de la clase de la etapa. */
static void vm_celda_etapa(vm_t *vm, const vm_celda_t *k, int32_t ox, int32_t oy, int sh, const vm_etapa_t *et, int ancho,
                           int iz)
{
    int rmin = VM_RANGO_MIN[iz];
    const uint8_t *p = k->datos, *fin = k->datos + k->n;
    if (k->indexada) {                              /* solo el tramo de la clase de esta etapa */
        int c = et->clase;
        if (c >= VM_P_BASE) {
            p = k->datos + k->ini[VM_P_BASE];
        } else if (c < VM_P_BASE) {
            p = k->datos + k->ini[c];
            fin = k->datos + k->ini[c + 1];
        }
    }
    while (p < fin) {
        uint8_t clase = *p++;
        int32_t nombre = -1;
        if (clase & 0x80) {
            clase &= 0x7F;
            nombre = (int32_t)vm_varint(&p, fin);
        }
        if (clase >= VM_P_BASE) {                  /* punto de interés: un solo punto */
            int32_t x = vm_zz(vm_varint(&p, fin)), y = vm_zz(vm_varint(&p, fin));
            if (et->clase == VM_P_BASE && clase - VM_P_BASE <= VM_POI_MAX[iz]) {
                int32_t sx, sy;
                VM_A_PANTALLA(vm, ox + x, oy + y, sh, sx, sy);
                vm_poi_candidato(vm, clase - VM_P_BASE, nombre, sx, sy);
            }
            continue;
        }
        int es_area = clase < 16;
        int nan = es_area ? (int)vm_varint(&p, fin) : 1;
        int dibujar = (clase == et->clase);
        int total = 0, nanill = 0;
        int rotular = dibujar && nombre >= 0 && et->rango && et->rango >= rmin;
        int32_t mejor = 0, ma = 0, mb = 0, mc = 0, md = 0;
        for (int a = 0; a < nan; a++) {
            uint32_t n = vm_varint(&p, fin);
            int32_t x = 0, y = 0;
            int32_t px_ = 0, py_ = 0;
            if (dibujar && nanill < VM_MAX_ANILLOS)
                vm->ini[nanill] = (uint16_t)total;
            for (uint32_t i = 0; i < n && p < fin; i++) {
                x += vm_zz(vm_varint(&p, fin));
                y += vm_zz(vm_varint(&p, fin));
                if (!dibujar)
                    continue;
                /* unidades z20 relativas al centro -> subpíxeles */
                int32_t sx, sy;
                VM_A_PANTALLA(vm, ox + x, oy + y, sh, sx, sy);
                if (es_area) {
                    if (nanill < VM_MAX_ANILLOS && total < VM_MAX_PTS) {
                        vm->pts[2 * total] = sx;
                        vm->pts[2 * total + 1] = sy;
                        total++;
                    } else
                        vm->recortes++;
                } else if (i > 0) {
                    vm_segmento(vm, px_, py_, sx, sy, ancho, et->color);
                    if (rotular) {
                        const int32_t lo = VM_BORDE_ROT * 16, hx = (VM_W - VM_BORDE_ROT) * 16, hy = (VM_H - VM_BORDE_ROT) * 16;
                        if (px_ > lo && px_ < hx && sx > lo && sx < hx && py_ > lo && py_ < hy && sy > lo && sy < hy) {
                            int32_t dx = (sx - px_) >> 2, dy = (sy - py_) >> 2;   /* /4 para no desbordar */
                            int32_t l2 = dx * dx + dy * dy;
                            if (l2 > mejor) { mejor = l2; ma = px_; mb = py_; mc = sx; md = sy; }
                        }
                    }
                }
                px_ = sx;
                py_ = sy;
                vm->puntos++;
            }
            if (dibujar && es_area && nanill < VM_MAX_ANILLOS)
                nanill++;
        }
        if (rotular && mejor > 0)
            vm_candidato(vm, nombre, et->rango, ma, mb, mc, md, mejor * 16);
        if (dibujar) {
            vm->elementos++;
            if (es_area && nanill) {
                vm->ini[nanill] = (uint16_t)total;
                vm_rellenar(vm, vm->pts, vm->ini, nanill, et->color);
            }
        }
    }
}

/* ---- rótulos ---- */
typedef struct { int16_t x0, y0, x1, y1; } vm_caja_t;
/* medir(ctx, hueco, nombre, &ancho, &alto): prepara el texto del rótulo número 'hueco' y da su tamaño
   en px; devuelve 0 si no hay texto. */
typedef int (*vm_medir_t)(void *ctx, int hueco, int32_t nombre, int *w, int *h);

static int vm_solapa(const vm_caja_t *a, const vm_caja_t *b, int m)
{
    return a->x0 < b->x1 + m && b->x0 < a->x1 + m && a->y0 < b->y1 + m && b->y0 < a->y1 + m;
}
static int vm_en_circulo(int x, int y)
{
    int dx = x - VM_W / 2, dy = y - VM_H / 2;
    return dx * dx + dy * dy < (VM_W / 2 - 10) * (VM_W / 2 - 10);
}

/* Elige hasta 'max' rótulos sin solaparse entre sí ni con las cajas reservadas; deja sus cajas en out[]
   (out[i] corresponde al hueco i de medir). Devuelve cuántos. */
static int vm_rotular(vm_t *vm, int max, vm_medir_t medir, void *ctx, const vm_caja_t *res, int nres, vm_caja_t *out)
{
    uint8_t orden[VM_MAX_CAND];
    int n = vm->ncand, puestos = 0;
    for (int i = 0; i < n; i++) {                   /* orden: rango, luego largo (desc.) */
        int k = i;
        uint32_t pi = (uint32_t)vm->cand[i].rango << 16 | vm->cand[i].largo;
        while (k > 0) {
            const vm_cand_t *c = &vm->cand[orden[k - 1]];
            if (((uint32_t)c->rango << 16 | c->largo) >= pi) break;
            orden[k] = orden[k - 1];
            k--;
        }
        orden[k] = (uint8_t)i;
    }
    for (int j = 0; j < n && puestos < max; j++) {
        const vm_cand_t *c = &vm->cand[orden[j]];
        if (c->largo < 12) continue;               /* tramo demasiado corto */
        int w, h;
        if (!medir(ctx, puestos, c->nombre, &w, &h)) continue;
        vm_caja_t b = { (int16_t)(c->x - w / 2), (int16_t)(c->y - h / 2), (int16_t)(c->x - w / 2 + w), (int16_t)(c->y - h / 2 + h) };
        if (!vm_en_circulo(b.x0, b.y0) || !vm_en_circulo(b.x1, b.y0) || !vm_en_circulo(b.x0, b.y1) || !vm_en_circulo(b.x1, b.y1))
            continue;
        int libre = 1;
        for (int i = 0; i < nres && libre; i++) if (vm_solapa(&b, &res[i], 4)) libre = 0;
        for (int i = 0; i < puestos && libre; i++) if (vm_solapa(&b, &out[i], 8)) libre = 0;
        if (!libre) continue;
        out[puestos++] = b;
    }
    return puestos;
}

/* Elige hasta 'max' puntos de interés (íconos de 'lado' px) por importancia y cercanía al centro, sin
   solaparse entre sí ni con las cajas reservadas. idx[i] = índice en vm->poi; out[i] = su caja. */
static int vm_colocar_poi(vm_t *vm, int max, int lado, const vm_caja_t *res, int nres, vm_caja_t *out, uint8_t *idx)
{
    uint8_t orden[VM_MAX_POI];
    uint32_t clave[VM_MAX_POI];
    int n = vm->npoi, puestos = 0;
    for (int i = 0; i < n; i++) {
        int dx = vm->poi[i].x - VM_W / 2, dy = vm->poi[i].y - VM_H / 2;
        clave[i] = (uint32_t)vm->poi[i].tipo << 24 | (uint32_t)(dx * dx + dy * dy);
        int k = i;
        while (k > 0 && clave[orden[k - 1]] > clave[i]) { orden[k] = orden[k - 1]; k--; }
        orden[k] = (uint8_t)i;
    }
    for (int j = 0; j < n && puestos < max; j++) {
        const vm_poi_t *c = &vm->poi[orden[j]];
        vm_caja_t b = { (int16_t)(c->x - lado / 2), (int16_t)(c->y - lado / 2), (int16_t)(c->x - lado / 2 + lado),
                        (int16_t)(c->y - lado / 2 + lado) };
        if (!vm_en_circulo(c->x, c->y)) {               /* basta con que el centro se vea */
#ifdef VM_DEPURAR
            printf("poi tipo %d (%d,%d): fuera del circulo\n", c->tipo, c->x, c->y);
#endif
            continue;
        }
        int libre = 1;
        for (int i = 0; i < nres && libre; i++) if (vm_solapa(&b, &res[i], 2)) libre = 0;
        for (int i = 0; i < puestos && libre; i++) if (vm_solapa(&b, &out[i], 0)) libre = 0;   /* pueden tocarse */
#ifdef VM_DEPURAR
        if (!libre) printf("poi tipo %d (%d,%d): tapa algo\n", c->tipo, c->x, c->y);
#endif
        if (!libre) continue;
        idx[puestos] = orden[j];
        out[puestos++] = b;
    }
    return puestos;
}

/* Dibuja la vista centrada en (cx, cy) (unidades z20) con zoom z (15..18). */
static void vm_dibujar(vm_t *vm, uint32_t cx, uint32_t cy, int z)
{
    uint8_t *img = vm->img;
    for (int i = 0; i < 16; i++) {                  /* paleta BGRA (lv_color32_t) */
        img[4 * i] = (uint8_t)VM_COLORES[i];
        img[4 * i + 1] = (uint8_t)(VM_COLORES[i] >> 8);
        img[4 * i + 2] = (uint8_t)(VM_COLORES[i] >> 16);
        img[4 * i + 3] = 0xFF;
    }
    for (int i = VM_PALETA; i < VM_IMG_BYTES; i++) img[i] = 0;
    vm->elementos = vm->puntos = vm->bytes_leidos = vm->recortes = vm->celdas = 0;
    vm->ncand = 0;
    vm->npoi = 0;
    if (!vm->ok) return;
    if (z < 15) z = 15;
    if (z > 18) z = 18;
    int r = z >= 17 ? 0 : 1, sh = 20 - z, cs = vm->shift[r];
    const vm_rejilla_t *g = &vm->rej[r];
    int32_t medio = (VM_W / 2 + 12) << sh;          /* medio ancho de la vista + margen, en unidades */
    int32_t rx = (int32_t)(cx - g->x0), ry = (int32_t)(cy - g->y0);
    int c0 = (rx - medio) >> cs, c1 = (rx + medio) >> cs, f0 = (ry - medio) >> cs, f1 = (ry + medio) >> cs;
    if (c0 < 0) c0 = 0;
    if (f0 < 0) f0 = 0;
    if (c1 >= g->cols) c1 = g->cols - 1;
    if (f1 >= g->filas) f1 = g->filas - 1;

    for (int i = 0; i < VM_CACHE; i++) vm->cache[i].visible = 0;
    const vm_celda_t *vis[VM_CACHE];
    int nv = 0;
    for (int f = f0; f <= f1; f++)
        for (int c = c0; c <= c1; c++) {
            if (nv >= VM_CACHE) break;
            vm_celda_t *k = vm_celda(vm, r, c, f);
            if (k && k->datos) vis[nv++] = k;
        }
    vm->celdas = nv;
    int iz = z - 15;
    for (int e = 0; e < VM_N_ETAPAS; e++) {
        const vm_etapa_t *et = &VM_ETAPAS[e];
        int ancho = et->ancho[iz];
        if (!ancho) continue;
        if (et->clase == VM_RAYADO) {                /* líneas "\" fijas a la pantalla: (x - y) % paso == 0 */
            for (int y = 0; y < VM_H; y++)
                for (int x = y % ancho; x < VM_W; x += ancho) vm_px(vm, x, y, et->color);
            continue;
        }
        for (int i = 0; i < nv; i++) {
            const vm_celda_t *k = vis[i];
            int32_t ox = (int32_t)(g->x0 + ((uint32_t)k->c << cs) - cx);
            int32_t oy = (int32_t)(g->y0 + ((uint32_t)k->f << cs) - cy);
            vm_celda_etapa(vm, k, ox, oy, sh, et, ancho, iz);
        }
    }
}

#endif
