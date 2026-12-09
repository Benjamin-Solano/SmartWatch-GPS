/*
 * Mosaico en la Mac: dibuja un recuadro lat/lon completo del mapa vectorial con el MISMO código que la esfera
 * (vmapa.h), pegando vistas de 466×466 sin solaparse, y lo reduce R veces al vuelo (promedio de R×R píxeles).
 *
 *   cc -O2 -I. -DTEMA_H='"tema_blanco_azul.h"' -o build/host_mosaico_blanco_azul host/host_mosaico.c
 *   build/host_mosaico_blanco_azul DIR Z OESTE SUR ESTE NORTE salida.ppm [R [G]]
 *
 * DIR: carpeta VMAP (v_idx.bin, v_NNN.bin, v_nom.bin). Z: 17 o 18 (el reloj solo lleva la rejilla de detalle).
 * R: reducción (1 = sin reducir). G: refuerzo del contraste; aleja cada píxel del color de fondo G veces para que
 * las líneas finas no se pierdan al reducir (1 = sin refuerzo).
 * La imagen cubre exactamente el recuadro: (ESTE-OESTE) y (NORTE-SUR) en px de zoom Z, divididos por R.
 * Lo usa mapa/mosaico.py (make mosaico TEMA=...).
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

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

int main(int argc, char **argv)
{
    if (argc < 8) {
        fprintf(stderr, "uso: %s DIR Z OESTE SUR ESTE NORTE salida.ppm [REDUCCION [REFUERZO]]\n", argv[0]);
        return 2;
    }
    DIR_MAPA = argv[1];
    int z = atoi(argv[2]), sh = 20 - z;
    int R = argc > 8 ? atoi(argv[8]) : 1;
    double G = argc > 9 ? atof(argv[9]) : 1.0;
    if (R < 1) R = 1;
    static vm_t vm;
    vm.img = malloc(VM_IMG_BYTES);
    vm.pts = malloc(VM_MAX_PTS * 8);
#ifdef VM_GIRO
    vm.gc = 16384;
    vm.gs = 0;
#endif
    if (!vm_abrir(&vm)) {
        fprintf(stderr, "no se pudo abrir %s\n", DIR_MAPA);
        return 1;
    }
    uint32_t xa, ya, xb, yb;   /* esquinas noroeste y sureste en unidades del mapa */
    vm_proyectar(&vm, (int32_t)(atof(argv[6]) * 1e7), (int32_t)(atof(argv[3]) * 1e7), &xa, &ya);
    vm_proyectar(&vm, (int32_t)(atof(argv[4]) * 1e7), (int32_t)(atof(argv[5]) * 1e7), &xb, &yb);
    int W = (int)((xb - xa) >> sh), H = (int)((yb - ya) >> sh);
    int tc = (W + VM_W - 1) / VM_W, tf = (H + VM_H - 1) / VM_H;   /* vistas de 466×466 */
    int Ws = W / R, Hs = H / R;
    uint32_t *suma = calloc((size_t)Ws * Hs * 3, sizeof *suma);
    if (!suma) return 1;
    for (int f = 0; f < tf; f++)
        for (int c = 0; c < tc; c++) {
            uint32_t cx = xa + ((uint32_t)(c * VM_W + VM_W / 2) << sh), cy = ya + ((uint32_t)(f * VM_H + VM_H / 2) << sh);
            vm_dibujar(&vm, cx, cy, z);
            for (int y = 0; y < VM_H; y++)
                for (int x = 0; x < VM_W; x++) {
                    int gx = (c * VM_W + x) / R, gy = (f * VM_H + y) / R;
                    if (gx >= Ws || gy >= Hs) continue;
                    uint8_t b = vm.img[VM_PALETA + y * VM_FILA + x / 2];
                    int i = (x & 1) ? (b & 15) : (b >> 4);
                    uint32_t *p = suma + ((size_t)gy * Ws + gx) * 3;
                    p[0] += vm.img[4 * i + 2];
                    p[1] += vm.img[4 * i + 1];
                    p[2] += vm.img[4 * i];
                }
        }
    FILE *o = fopen(argv[7], "wb");
    if (!o) return 1;
    fprintf(o, "P6\n%d %d\n255\n", Ws, Hs);
    int fondo[3] = { (int)(VM_COLORES[0] >> 16 & 255), (int)(VM_COLORES[0] >> 8 & 255), (int)(VM_COLORES[0] & 255) };
    for (size_t k = 0; k < (size_t)Ws * Hs * 3; k++) {
        double v = fondo[k % 3] + ((double)suma[k] / (R * R) - fondo[k % 3]) * G;
        fputc(v < 0 ? 0 : v > 255 ? 255 : (int)(v + 0.5), o);
    }
    fclose(o);
    printf("%d x %d (%d x %d vistas)\n", Ws, Hs, tc, tf);
    vm_cerrar(&vm);
    return 0;
}
