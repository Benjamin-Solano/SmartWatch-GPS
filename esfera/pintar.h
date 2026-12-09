/*
 * pintar.h: copia la imagen indexada de 4 bits del mapa (vmapa.h) al búfer RGB565 de LVGL.
 *
 * Desde p32 el objeto del mapa tiene un "design_cb" propio que llama a pintar_mapa() en lugar de
 * dejar que LVGL decodifique la imagen indexada píxel por píxel (era lo más caro de cada cuadro del
 * giro). Un byte de la imagen son 2 píxeles (el par = nibble alto primero); la tabla 'par' da los
 * 2 píxeles RGB565 juntos en un uint32_t (el primero en la mitad baja, little-endian).
 *
 * Sin dependencias de LVGL ni del firmware: lo prueba host/host_pintar.c en la Mac.
 */
#ifndef PINTAR_H
#define PINTAR_H
#include <stdint.h>

typedef struct { int16_t x1, y1, x2, y2; } pint_area_t;

/* Paleta BGRA de 16 entradas (la de la imagen) -> RGB565 suelto y tabla de pares */
static void pintar_tabla(const uint8_t *paleta_bgra, uint16_t c16[16], uint32_t par[256])
{
    for (int i = 0; i < 16; i++) {
        const uint8_t *p = paleta_bgra + 4 * i;
        c16[i] = (uint16_t)((p[2] >> 3) << 11 | (p[1] >> 2) << 5 | p[0] >> 3);
    }
    for (int b = 0; b < 256; b++)
        par[b] = (uint32_t)c16[b >> 4] | (uint32_t)c16[b & 15] << 16;
}

/*
 * Pinta en 'buf' (RGB565, que representa el área 'ab' de la pantalla) la parte de la imagen
 * (de w x h píxeles, filas de 'fila' bytes, colocada en 'obj') que cae dentro de 'clip'.
 * Devuelve los píxeles pintados.
 */
static int pintar_mapa(uint16_t *buf, const pint_area_t *ab, const pint_area_t *clip, const pint_area_t *obj,
                       const uint8_t *pix, int w, int h, int fila, const uint16_t c16[16], const uint32_t par[256])
{
    int x1 = clip->x1, y1 = clip->y1, x2 = clip->x2, y2 = clip->y2;
    if (x1 < ab->x1) x1 = ab->x1;
    if (y1 < ab->y1) y1 = ab->y1;
    if (x2 > ab->x2) x2 = ab->x2;
    if (y2 > ab->y2) y2 = ab->y2;
    if (x1 < obj->x1) x1 = obj->x1;
    if (y1 < obj->y1) y1 = obj->y1;
    if (x2 > obj->x2) x2 = obj->x2;
    if (y2 > obj->y2) y2 = obj->y2;
    if (x2 > obj->x1 + w - 1) x2 = obj->x1 + w - 1;
    if (y2 > obj->y1 + h - 1) y2 = obj->y1 + h - 1;
    if (x1 > x2 || y1 > y2)
        return 0;
    int bw = ab->x2 - ab->x1 + 1;
    int sx0 = x1 - obj->x1;
    for (int y = y1; y <= y2; y++) {
        uint16_t *d = buf + (int32_t)(y - ab->y1) * bw + (x1 - ab->x1);
        const uint8_t *s = pix + (int32_t)(y - obj->y1) * fila + (sx0 >> 1);
        int n = x2 - x1 + 1;
        if (sx0 & 1) {                                   /* empieza en el nibble bajo */
            *d++ = c16[*s++ & 15];
            n--;
        }
        if (((uintptr_t)d & 2) == 0) {                   /* alineado: 2 píxeles por escritura */
            uint32_t *d32 = (uint32_t *)d;
            for (; n >= 2; n -= 2)
                *d32++ = par[*s++];
            d = (uint16_t *)d32;
        } else {
            for (; n >= 2; n -= 2) {
                uint32_t p = par[*s++];
                d[0] = (uint16_t)p;
                d[1] = (uint16_t)(p >> 16);
                d += 2;
            }
        }
        if (n)                                           /* termina en el nibble alto */
            *d = c16[*s >> 4];
    }
    return (x2 - x1 + 1) * (y2 - y1 + 1);
}

#endif
