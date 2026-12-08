/*
 * Exporta una vista del mapa vectorial como JSON de trazados SVG en píxeles de pantalla (466×466),
 * para diseñar estilos en Figma con la geometría real. Usa el mismo vmapa.h que la esfera.
 *   cc -O2 -o build/host_svg host_svg.c
 *   build/host_svg ../mapas/gam_vectorial LAT LON Z > vista.json
 * Salida: { "z":.., "capas": { "<clase>": "d..." }, "rotulos": [[x0,y0,x1,y1,"nombre"]], "poi": [[tipo,x,y]] }
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *DIR_MAPA;

static int vm_leer(int archivo, uint32_t desp, void *dst, uint32_t n)
{
    char ruta[512];
    if (archivo == -2)
        snprintf(ruta, sizeof ruta, "%s/v_nom.bin", DIR_MAPA);
    else if (archivo < 0)
        snprintf(ruta, sizeof ruta, "%s/v_idx.bin", DIR_MAPA);
    else
        snprintf(ruta, sizeof ruta, "%s/v_%03d.bin", DIR_MAPA, archivo);
    FILE *f = fopen(ruta, "rb");
    if (!f) return -1;
    fseek(f, (long)desp, SEEK_SET);
    int r = (int)fread(dst, 1, n, f);
    fclose(f);
    return r;
}
static void *vm_alloc(uint32_t n) { return malloc(n); }
static void vm_free(void *p) { free(p); }

#include "vmapa.h"

static char TEXTOS[16][64];
static int medir(void *ctx, int hueco, int32_t nombre, int *w, int *h)
{
    (void)ctx;
    if (hueco >= 16 || vm_nombre(nombre, TEXTOS[hueco], 64) <= 0) return 0;
    int n = 0;
    for (const char *p = TEXTOS[hueco]; *p; p++) if ((*p & 0xC0) != 0x80) n++;
    *w = n * 8 + 8;
    *h = 20;
    return 1;
}

/* un búfer de texto por clase */
typedef struct { char *s; size_t n, cap; } buf_t;
static buf_t CAPA[64];
static void bput(buf_t *b, const char *t)
{
    size_t l = strlen(t);
    if (b->n + l + 1 > b->cap) {
        b->cap = (b->n + l + 1) * 2;
        b->s = realloc(b->s, b->cap);
    }
    memcpy(b->s + b->n, t, l + 1);
    b->n += l;
}

#define FUERA 40   /* margen alrededor de la pantalla, px */

static void exportar_celda(const vm_celda_t *k, int32_t ox, int32_t oy, int sh)
{
    const uint8_t *p = k->datos, *fin = k->datos + k->n;
    static int32_t px[VM_MAX_PTS * 2];
    while (p < fin) {
        uint8_t clase = *p++;
        if (clase & 0x80) {
            clase &= 0x7F;
            vm_varint(&p, fin);
        }
        if (clase >= VM_P_BASE) {
            vm_varint(&p, fin);
            vm_varint(&p, fin);
            continue;
        }
        int es_area = clase < 16;
        int nan = es_area ? (int)vm_varint(&p, fin) : 1;
        char tmp[64];
        buf_t el = { 0 };
        int visible = 0;
        for (int a = 0; a < nan; a++) {
            uint32_t n = vm_varint(&p, fin);
            int32_t x = 0, y = 0;
            int m = 0;
            for (uint32_t i = 0; i < n && p < fin; i++) {
                x += vm_zz(vm_varint(&p, fin));
                y += vm_zz(vm_varint(&p, fin));
                int32_t sx = ((((ox + x) * 16) >> sh) + VM_W * 8);   /* 1/16 px */
                int32_t sy = ((((oy + y) * 16) >> sh) + VM_H * 8);
                int qx = (sx + 4) / 8, qy = (sy + 4) / 8;          /* medio píxel */
                if (m && px[2 * m - 2] == qx && px[2 * m - 1] == qy) continue;
                if (m < VM_MAX_PTS) { px[2 * m] = qx; px[2 * m + 1] = qy; m++; }
                if (qx > -FUERA * 2 && qx < (VM_W + FUERA) * 2 && qy > -FUERA * 2 && qy < (VM_H + FUERA) * 2) visible = 1;
            }
            if (m < 2) continue;
            for (int i = 0; i < m; i++) {
                double X = px[2 * i] / 2.0, Y = px[2 * i + 1] / 2.0;
                snprintf(tmp, sizeof tmp, i ? "L%g %g" : "M%g %g", X, Y);
                bput(&el, tmp);
            }
            if (es_area) bput(&el, "Z");
        }
        if (visible && el.s) bput(&CAPA[clase], el.s);
        free(el.s);
    }
}

static void json_str(const char *s)
{
    putchar('"');
    for (; *s; s++) {
        if (*s == '"' || *s == '\\') putchar('\\');
        putchar(*s);
    }
    putchar('"');
}

int main(int argc, char **argv)
{
    if (argc < 5) {
        fprintf(stderr, "uso: %s DIR LAT LON Z\n", argv[0]);
        return 2;
    }
    DIR_MAPA = argv[1];
    static vm_t vm;
    vm.img = malloc(VM_IMG_BYTES);
    vm.pts = malloc(VM_MAX_PTS * 8);
    if (!vm_abrir(&vm)) return 1;
    int32_t lat = (int32_t)(atof(argv[2]) * 1e7), lon = (int32_t)(atof(argv[3]) * 1e7);
    uint32_t cx, cy;
    vm_proyectar(&vm, lat, lon, &cx, &cy);
    int z = atoi(argv[4]);

    /* rótulos y puntos de interés exactamente como en la esfera */
    vm_dibujar(&vm, cx, cy, z);
    static const int MAX_POI[4] = { 5, 8, 24, 24 };
    vm_caja_t res[2 + 8] = { { 140, 28, 326, 100 }, { 213, 213, 253, 253 } };
    vm_caja_t cajas[16];
    int nr = vm_rotular(&vm, 8, medir, NULL, res, 2, cajas);
    for (int i = 0; i < nr; i++) res[2 + i] = cajas[i];
    vm_caja_t cpoi[24];
    uint8_t ipoi[24];
    int np = vm_colocar_poi(&vm, MAX_POI[z - 15], 26, res, 2 + nr, cpoi, ipoi);

    /* geometría: mismas celdas que vm_dibujar */
    int r = z >= 17 ? 0 : 1, sh = 20 - z, cs = vm.shift[r];
    const vm_rejilla_t *g = &vm.rej[r];
    int32_t medio = (VM_W / 2 + 12) << sh;
    int32_t rx = (int32_t)(cx - g->x0), ry = (int32_t)(cy - g->y0);
    int c0 = (rx - medio) >> cs, c1 = (rx + medio) >> cs, f0 = (ry - medio) >> cs, f1 = (ry + medio) >> cs;
    if (c0 < 0) c0 = 0;
    if (f0 < 0) f0 = 0;
    if (c1 >= g->cols) c1 = g->cols - 1;
    if (f1 >= g->filas) f1 = g->filas - 1;
    for (int f = f0; f <= f1; f++)
        for (int c = c0; c <= c1; c++) {
            vm_celda_t *k = vm_celda(&vm, r, c, f);
            if (!k || !k->datos) continue;
            int32_t ox = (int32_t)(g->x0 + ((uint32_t)k->c << cs) - cx);
            int32_t oy = (int32_t)(g->y0 + ((uint32_t)k->f << cs) - cy);
            exportar_celda(k, ox, oy, sh);
        }

    printf("{\"z\":%d,\"capas\":{", z);
    int primero = 1;
    for (int c = 0; c < 64; c++) {
        if (!CAPA[c].s) continue;
        printf("%s\"%d\":", primero ? "" : ",", c);
        json_str(CAPA[c].s);
        primero = 0;
    }
    printf("},\"rotulos\":[");
    for (int i = 0; i < nr; i++) {
        printf("%s[%d,%d,%d,%d,", i ? "," : "", cajas[i].x0, cajas[i].y0, cajas[i].x1, cajas[i].y1);
        json_str(TEXTOS[i]);
        printf("]");
    }
    printf("],\"poi\":[");
    for (int i = 0; i < np; i++)
        printf("%s[%d,%d,%d]", i ? "," : "", vm.poi[ipoi[i]].tipo, cpoi[i].x0 + 13, cpoi[i].y0 + 13);
    printf("]}\n");
    vm_cerrar(&vm);
    return 0;
}
