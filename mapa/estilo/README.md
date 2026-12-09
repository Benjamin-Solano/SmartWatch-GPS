# Diseño del mapa

Temas visuales de la esfera de mapa (466×466, redonda), diseñados en Figma (archivo "Mapa reloj – temas").

Cada pantalla usa la geometría real de Plaza Víquez a z17. La exporta `make svg-viquez` (`esfera/host/host_svg.c`) con el mismo
`vmapa.h` que el reloj. Los rótulos y los íconos están donde los coloca la esfera.

Datos del mapa en las capturas: © colaboradores de OpenStreetMap (ODbL). Íconos: Maki y Temaki (CC0).

## Contenido

- `temas.json`: valores de las variables de Figma, un modo por tema. Figma admite 10 modos por colección, así que los temas
  están repartidos en las colecciones "Mapa", "Mapa 2" y "Mapa 3"; todas tienen las mismas variables.
  - `mapa/*`: los 14 colores de la paleta del búfer del mapa, índices 0–13.
  - `capa/*`: colores de las capas LVGL (texto, acento, íconos).
  - `ancho/*`: anchos de línea en px a z17.
- `../../docs/pantallas/`: captura de cada tema.

| Tema | Archivo | Idea |
|---|---|---|
| Claro | `claro.png` | Póster blanco y negro, acento naranja |
| Oscuro | `oscuro_rojo.png` | Calles principales rojo neón, secundarias rojo tenue |
| Oscuro amarillo / morado / verde / gris | `oscuro_*.png` | El oscuro con otro tono |
| Plano claro | `plano_claro.png` | Líneas finas negras sobre blanco, parques verdes |
| Plano azul | `plano_azul.png` | Plano arquitectónico: solo azul y blanco |
| Póster rojo | `poster_rojo.png` | Carmesí con calles crema y rayado de cuadras |
| **Póster turquesa** | `poster_turquesa.png` | Verde azulado con calles turquesa y crema y rayado de cuadras. **Es el de las pruebas en el reloj (p16).** |
| Claro morado / dorado / gris / celeste / café | `claro_*.png` | Como Plano azul: fondo de color con líneas blancas finas |
| Blanco rojo / azul / verde / morado / turquesa | `blanco_*.png` | Fondo blanco con líneas finas de un solo color en tres tonos (calle, primaria, autopista); parques sin pintar |
| Blanco amarillo | `blanco_amarillo.png` | Igual, en tono ámbar para que se lea sobre blanco |

## Del diseño al reloj

```sh
.venv/bin/python -I mapa/estilo/temas_figma.py --lista          # temas disponibles
cd visor && make vista-tema TEMA=poster_turquesa                 # vista previa en la Mac
cd visor && make paquete-p16 TEMA=poster_turquesa                # esfera de prueba
```

`mapa/estilo/temas_figma.py` convierte un tema en `esfera/tema_<tema>.h`:

- la paleta de 16 colores;
- las etapas de dibujo con los anchos por zoom, que se escalan desde z17;
- el rayado de cuadras, si `mapa/textura` es distinto del fondo;
- los colores RGB565 de rótulos y flecha.

La flecha y los íconos se generan con los colores del tema (`flecha.py`, `iconos_poi.py --color`).

**Si cambias algo en Figma,** vuelve a exportar las variables a `temas.json` (mismo formato) y recompila.

**Límites del reloj:**

- 16 colores en el mapa.
- Líneas sin suavizado.
- Fuentes del sistema: 16/18/22/26/32/40/48 px y otras más grandes.
- Los íconos y la flecha son imágenes ARGB aparte, así que esos sí pueden tener suavizado y transparencia.
