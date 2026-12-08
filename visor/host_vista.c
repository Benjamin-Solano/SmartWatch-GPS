/*
 * Vista previa en la Mac del mapa vectorial con el MISMO código de dibujo que la esfera (vmapa.h).
 *   cc -O2 -o build/host_vista host_vista.c
 *   build/host_vista ../mapas/gam_vectorial LAT LON Z salida.ppm
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static const char *DIR_MAPA;

static int vm_leer(int archivo, uint32_t desp, void *dst, uint32_t n)
{
    char ruta[512];
    if (archivo < 0)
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

int main(int argc, char **argv)
{
    if (argc < 6) {
        fprintf(stderr, "uso: %s DIR LAT LON Z salida.ppm\n", argv[0]);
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
    clock_t t0 = clock();
    vm_dibujar(&vm, X, Y, z);
    double ms = (clock() - t0) * 1000.0 / CLOCKS_PER_SEC;
    clock_t t1 = clock();
    vm_dibujar(&vm, X, Y, z);                       /* segunda vez: con las celdas en caché */
    double ms2 = (clock() - t1) * 1000.0 / CLOCKS_PER_SEC;
    printf("z%d X=%u Y=%u celdas=%u elementos=%u puntos=%u leidos=%u recortes=%u  %.1f ms (cache %.1f ms)\n", z, X, Y,
           vm.celdas, vm.elementos, vm.puntos, vm.bytes_leidos, vm.recortes, ms, ms2);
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
