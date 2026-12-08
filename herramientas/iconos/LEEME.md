# Íconos de puntos de interés

Pictogramas SVG que usa `herramientas/iconos_poi.py` (círculo de color + pictograma blanco).

- **Maki** (Mapbox), CC0 1.0: hospital, clinica (doctor), museo (museum), escuela (school),
  universidad (college), parada (bus), supermercado (grocery), pulperia (convenience),
  ferreteria (hardware), restaurante (restaurant), comida_rapida (fast-food), cafe.
  https://github.com/mapbox/maki (paquete npm @mapbox/maki 8.2.0)
- **Temaki** (rapideditor), CC0 1.0: centro_comercial (shopping_mall), panaderia (bread).
  https://github.com/rapideditor/temaki (paquete npm @rapideditor/temaki)

Para cambiar un ícono: reemplazar el SVG con el mismo nombre (por ejemplo, exportado de Figma con un
solo trazo relleno), o poner `poi_<tipo>.png` en una carpeta y compilar con `ICONOS_DIR=carpeta`.
