/*
 * Vista previa en la Mac del mapa vectorial con el MISMO código de dibujo que la esfera (vmapa.h).
 *   cc -O2 -o build/host_vista host_vista.c
 *   build/host_vista ../mapas/gam_vectorial LAT LON Z salida.ppm
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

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

/* Ancho aproximado de la fuente pequeña del reloj (se ajusta con la foto) */
static int ANCHO_LETRA = 8, ALTO_LETRA = 20;   /* fuente de 16 px (p15) */
static char TEXTOS[16][64];
static int medir(void *ctx, int hueco, int32_t nombre, int *w, int *h)
{
    (void)ctx;
    if (hueco >= 16 || vm_nombre(nombre, TEXTOS[hueco], 64) <= 0) return 0;
    int n = 0;
    for (const char *p = TEXTOS[hueco]; *p; p++) if ((*p & 0xC0) != 0x80) n++;   /* letras UTF-8 */
    *w = n * ANCHO_LETRA + 8;
    *h = ALTO_LETRA;
    return 1;
}

int main(int argc, char **argv)
{
    if (argc < 6) {
        fprintf(stderr, "uso: %s DIR LAT LON Z salida.ppm [RUMBO, con -DVM_GIRO]\n", argv[0]);
        return 2;
    }
    DIR_MAPA = argv[1];
    static vm_t vm;
    vm.img = malloc(VM_IMG_BYTES);
    vm.pts = malloc(VM_MAX_PTS * 8);
    if (!vm_abrir(&vm)) {
        fprintf(stderr, "no se pudo abrir %s\n", DIR_MAPA);
        return 1;
    }
    int32_t lat = (int32_t)(atof(argv[2]) * 1e7), lon = (int32_t)(atof(argv[3]) * 1e7);
    uint32_t X, Y;
    vm_proyectar(&vm, lat, lon, &X, &Y);
    int z = atoi(argv[4]);
#ifdef VM_GIRO
    double rumbo = argc > 6 ? atof(argv[6]) * 3.14159265358979 / 180.0 : 0.0;   /* 7.º argumento: rumbo en grados */
    vm.gc = (int32_t)lround(16384.0 * cos(rumbo));
    vm.gs = (int32_t)lround(16384.0 * sin(rumbo));
#endif
    clock_t t0 = clock();
    vm_dibujar(&vm, X, Y, z);
    double ms = (clock() - t0) * 1000.0 / CLOCKS_PER_SEC;
    clock_t t1 = clock();
    vm_dibujar(&vm, X, Y, z);                       /* segunda vez: con las celdas en caché */
    double ms2 = (clock() - t1) * 1000.0 / CLOCKS_PER_SEC;
    printf("z%d X=%u Y=%u celdas=%u elementos=%u puntos=%u leidos=%u recortes=%u  %.1f ms (cache %.1f ms)\n", z, X, Y,
           vm.celdas, vm.elementos, vm.puntos, vm.bytes_leidos, vm.recortes, ms, ms2);
    static const int MAX_POI[4] = { 5, 8, 24, 24 };   /* igual que la esfera */
    vm_caja_t res[2 + 8] = { { 140, 28, 326, 100 }, { 213, 213, 253, 253 } };   /* texto de arriba, flecha */
    vm_caja_t cajas[16];
    int nr = vm_rotular(&vm, 8, medir, NULL, res, 2, cajas);
    for (int i = 0; i < nr; i++) res[2 + i] = cajas[i];        /* los íconos van donde no hay nombres */
    vm_caja_t cpoi[24];
    uint8_t ipoi[24];
    int np = vm_colocar_poi(&vm, MAX_POI[z - 15], 26, res, 2 + nr, cpoi, ipoi);
    printf("puntos=%d iconos=%d\n", vm.npoi, np);
    for (int i = 0; i < np; i++)
        printf("POI %d %d %d\n", vm.poi[ipoi[i]].tipo, cpoi[i].x0, cpoi[i].y0);
    printf("candidatos=%d rotulos=%d\n", vm.ncand, nr);
    for (int i = 0; i < nr; i++)
        printf("ROT %d %d %d %d %s\n", cajas[i].x0, cajas[i].y0, cajas[i].x1, cajas[i].y1, TEXTOS[i]);
    FILE *o = fopen(argv[5], "wb");
    fprintf(o, "P6\n%d %d\n255\n", VM_W, VM_H);
    for (int y = 0; y < VM_H; y++)
        for (int x = 0; x < VM_W; x++) {
            uint8_t b = vm.img[VM_PALETA + y * VM_FILA + x / 2];
            int i = (x & 1) ? (b & 15) : (b >> 4);
            uint8_t rgb[3] = { vm.img[4 * i + 2], vm.img[4 * i + 1], vm.img[4 * i] };
            fwrite(rgb, 1, 3, o);
        }
    fclose(o);
    vm_cerrar(&vm);
    return 0;
}
