/*
 * Prueba de pintar.h en la Mac: compara pintar_mapa() con una decodificación píxel por píxel
 * (como la de LVGL) para muchas áreas al azar (bordes impares, búfer parcial, objeto desplazado
 * como al deslizar entre pantallas). Mide además el tiempo de una pantalla completa.
 *
 *   cc -O2 -I.. -o build/host_pintar host/host_pintar.c && build/host_pintar
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../pintar.h"

#define W 466
#define H 466
#define FILA 233

static uint16_t ref_px(const uint8_t *pix, const uint16_t c16[16], int x, int y)
{
    uint8_t b = pix[y * FILA + x / 2];
    return c16[(x & 1) ? (b & 15) : (b >> 4)];
}

static int azar(int a, int b) { return a + rand() % (b - a + 1); }

int main(void)
{
    static uint8_t img[64 + FILA * H];
    static uint16_t buf[W * H + 8], c16[16];
    static uint32_t par[256];
    srand(1234);
    for (size_t i = 0; i < sizeof img; i++) img[i] = (uint8_t)rand();
    pintar_tabla(img, c16, par);
    const uint8_t *pix = img + 64;
    int fallos = 0;
    for (int k = 0; k < 20000; k++) {
        pint_area_t obj = { 0, 0, W - 1, H - 1 };
        if (k % 3 == 0) {                                /* objeto desplazado (deslizamiento) */
            int dx = azar(-300, 300), dy = azar(-50, 50);
            obj.x1 += dx; obj.x2 += dx; obj.y1 += dy; obj.y2 += dy;
        }
        pint_area_t ab;                                  /* lo que cubre el búfer (completo o una franja) */
        if (k % 2) { ab.x1 = 0; ab.y1 = 0; ab.x2 = W - 1; ab.y2 = H - 1; }
        else { ab.x1 = (int16_t)azar(0, 40); ab.x2 = (int16_t)azar(W - 41, W - 1); ab.y1 = (int16_t)azar(0, H - 60); ab.y2 = (int16_t)(ab.y1 + azar(0, 59)); }
        pint_area_t cl = { (int16_t)azar(-10, W), (int16_t)azar(-10, H), 0, 0 };
        cl.x2 = (int16_t)(cl.x1 + azar(0, W)); cl.y2 = (int16_t)(cl.y1 + azar(0, H));
        int bw = ab.x2 - ab.x1 + 1, bh = ab.y2 - ab.y1 + 1;
        uint16_t *b = buf + (k & 1);                     /* también con el búfer desalineado */
        for (int i = 0; i < bw * bh; i++) b[i] = 0xDEAD;
        pintar_mapa(b, &ab, &cl, &obj, pix, W, H, FILA, c16, par);
        for (int y = ab.y1; y <= ab.y2; y++)
            for (int x = ab.x1; x <= ab.x2; x++) {
                int dentro = x >= cl.x1 && x <= cl.x2 && y >= cl.y1 && y <= cl.y2 &&
                             x >= obj.x1 && x <= obj.x2 && y >= obj.y1 && y <= obj.y2;
                uint16_t esp = dentro ? ref_px(pix, c16, x - obj.x1, y - obj.y1) : 0xDEAD;
                if (b[(y - ab.y1) * bw + (x - ab.x1)] != esp && fallos++ < 5)
                    printf("FALLO k=%d (%d,%d): %04x != %04x\n", k, x, y, b[(y - ab.y1) * bw + (x - ab.x1)], esp);
            }
    }
    pint_area_t todo = { 0, 0, W - 1, H - 1 };
    clock_t t0 = clock();
    for (int i = 0; i < 1000; i++)
        pintar_mapa(buf, &todo, &todo, &todo, pix, W, H, FILA, c16, par);
    double ms = (double)(clock() - t0) * 1000.0 / CLOCKS_PER_SEC / 1000;
    printf("%s: 20000 áreas al azar, %d fallos; pantalla completa %.3f ms en la Mac\n", fallos ? "MAL" : "bien", fallos, ms);
    return fallos != 0;
}
