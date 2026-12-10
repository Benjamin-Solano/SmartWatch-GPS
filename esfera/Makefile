# Versión estable actual (la que está en el reloj): make estable / make paquete-estable
ESTABLE := p36
estable: $(ESTABLE)
paquete-estable: paquete-$(ESTABLE)

# Compila esferas (dlmodules de RT-Thread) para el Mibro Watch Lite3 Pro (SF32LB551, fw v1102).
# Reproduce la forma de los .so originales (GCC 8.2): ARMv8-M Mainline, FPv5 SP hard-float,
# -fPIC con llamadas vía GOT (solo relocaciones GLOB_DAT/RELATIVE, sin PLT), HASH SysV,
# 3 encabezados de programa (ver dlmodule.ld), sin .symtab, CRC-32/MPEG-2 al final.
#
#   make p2         -> build/p2/wf_30220.so   (prueba p2: código propio sobre Step Rhythm Core)
#   make p3         -> build/p3/wf_30220.so   (prueba p3: diagnóstico de ubicación)
#   make p4         -> build/p4/wf_30220.so   (prueba p4: visor de mapa)
#   make paquete-p4 -> ../pruebas/LITE3_41304_1_dial_p4.zip (esfera original + nuestro .so + piezas del mapa)
#   make p5 / paquete-p5 -> igual con el mapa de Plaza Víquez y la petición de ubicación al teléfono
#   make p6 / paquete-p6 -> p5 + antigüedad medida con rt_tick_get y diagnóstico de time()
#   make p7 / paquete-p7 -> varios mapas (UNA + Plaza Víquez, paleta de 256 colores) y petición cada 8 s
#   make p8 / paquete-p8 -> solo Plaza Víquez + flecha orientada por la brújula del reloj
#   make p9 / paquete-p9 -> Plaza Víquez z17+z18 + flecha con cono de visión
#   make p10 / paquete-p10 -> diagnóstico de almacenamiento (statfs de particiones + recorrido de /dyn)
#   make p11 / paquete-p11 -> mapa VECTORIAL de la GAM (mapa/salida/gam_vectorial, vmapa.h)
#   make p12 / paquete-p12 -> p11 + nombres de calles (ezip/v_nom.bin)
#   make p13 / paquete-p13 -> p12 + puntos de interés con íconos (ICONOS_DIR=carpeta con poi_<tipo>.png de Figma)
#   make p15 / paquete-p15 -> p14 con letra de 16 px y hasta 24 íconos
#   make p16 / paquete-p16 [TEMA=poster_turquesa] -> p15 con un tema de Figma (mapa/estilo/temas.json); make vista-tema para verlo en la Mac
#   make p17 / paquete-p17 -> p16 con la hora arriba (diseño de Figma) y el diagnóstico en la consola
#   make p18 / paquete-p18 -> p17 con la ubicación en vivo (modo deporte del firmware v1102, EXPERIMENTO)
#   make p19 / paquete-p19 -> p18b más rápida (archivos abiertos, caché de nombres, fijación cada 250 ms) + tiempos en pantalla
#   make p20 / paquete-p20 -> p19 con el dibujo indexado por clase (vmapa.h) y la flecha sin antialias
#   make p21 / paquete-p21 -> p20 con el cono más corto (radio 60) y redibujo cada 12 px
#   make p22 / paquete-p22 -> VERSIÓN ESTABLE: p21 sin la línea de diagnóstico
#   make p23 / paquete-p23 -> VERSIÓN ESTABLE: p22 sin el texto "© OpenStreetMap" en pantalla
#   make p24 / paquete-p24 -> VERSIÓN ESTABLE: p23 que arranca en la última ubicación conocida y en z18
#   make p25 / paquete-p25 -> p24 con el mapa que gira con la brújula (minimapa)
#   make p26 / paquete-p26 -> p25 con el giro animado (más fluido)
#   make p27 / paquete-p27 -> p26 con la posición a 2/3 de la pantalla, flecha atenuada con dato viejo y tema oscuro_amarillo
#   make p28 / paquete-p28 -> p27 con lo más cercano (tocar el recuadro de la hora; ezip/v_poi.bin) y tema plano_azul
#   make p29 / paquete-p29 -> p27 con el tema oscuro_gris (sin lo más cercano)
#   make p30 / paquete-p30 -> p29 con el tema blanco_amarillo
#   make p31 / paquete-p31 -> p30 con el tema claro_dorado
#   make p32 / paquete-p32 -> p31 con el mapa pintado por nosotros (pintar.h), giro según el tiempo y tema claro_cafe
#   make p33 / paquete-p33 -> p32 sin el diagnóstico del giro en pantalla y con el tema poster_turquesa
#   make p34 / paquete-p34 -> p33 con el tema claro_gris
#   make p35 / paquete-p35 -> p34 con el tema cafe_oscuro
#   make p36 / paquete-p36 -> p35 con los edificios más marcados (cafe_oscuro)
#   make prueba-pintar      -> prueba pintar.h en la Mac (host/host_pintar.c)
#   make vista-p11 ->vistas previas con el mismo código de dibujo (build/vista/)
#   make verificar -> analiza las importaciones contra firmware/datos/v1102/exports_hcpu.tsv
#   make clean

CC      := arm-none-eabi-gcc
STRIP   := arm-none-eabi-strip
PY      := python3 -I
CFLAGS  := -mcpu=cortex-m33 -mthumb -mfpu=fpv5-sp-d16 -mfloat-abi=hard -Os \
           -fPIC -mlong-calls -fno-plt -ffunction-sections -fdata-sections -fno-common \
           -fno-unwind-tables -fno-asynchronous-unwind-tables -fno-math-errno -Wall -Wextra -I.
LDFLAGS := -shared -nostdlib -nostartfiles -Wl,--gc-sections -Wl,--hash-style=sysv \
           -Wl,--build-id=none -Wl,-z,max-page-size=4 -Wl,-T,dlmodule.ld
EXPORTS := ../firmware/firmware/datos/v1102/exports_hcpu.tsv

BASE    := ../firmware/datos/esferas/41304_1_dial.zip
EZIP    := dyn/dynamic_app/watchface/wf_30220/ezip

p2: build/p2/wf_30220.so
p3: build/p3/wf_30220.so
p4: build/p4/wf_30220.so
p5: build/p5/wf_30220.so
p6: build/p6/wf_30220.so

historial/mapa_una.h: ../mapa/salida/una_omar_dengo/manifest.json ../mapa/cabecera_mapa.py
	$(PY) ../mapa/cabecera_mapa.py $< > $@
historial/mapa_viquez.h: ../mapa/salida/plaza_viquez/manifest.json ../mapa/cabecera_mapa.py
	$(PY) ../mapa/cabecera_mapa.py $< > $@

build/p4/wf_30220.so: historial/mapa_una.h
build/p5/wf_30220.so build/p6/wf_30220.so: historial/mapa_viquez.h

# Paquete: esfera original + nuestro .so + piezas <z>/<col>_<fila>.bin del mapa como
# ezip/m<z>_<col>_<fila>.bin con el CRC Mibro al final.
paquete-p4: P := p4
paquete-p4: MAPA := ../mapa/salida/una_omar_dengo
paquete-p5: P := p5
paquete-p5: MAPA := ../mapa/salida/plaza_viquez
paquete-p6: P := p6
paquete-p6: MAPA := ../mapa/salida/plaza_viquez
paquete-p6: build/p6/wf_30220.so
paquete-p4: build/p4/wf_30220.so
paquete-p5: build/p5/wf_30220.so
paquete-p4 paquete-p5 paquete-p6:
	mkdir -p build/piezas_$(P)
	for f in $(MAPA)/*/*.bin; do z=$$(basename $$(dirname $$f)); \
	  cp $$f build/piezas_$(P)/m$${z}_$$(basename $$f); done
	for f in build/piezas_$(P)/*.bin; do $(PY) ../empaquetado/crc_mpeg2.py anadir $$f > /dev/null; done
	$(PY) ../empaquetado/rearmar_zip.py $(BASE) ../pruebas/LITE3_41304_1_dial_$(P).zip \
	  dyn/dynamic_app/watchface/installer/wf_30220.so=build/$(P)/wf_30220.so \
	  $$(for f in build/piezas_$(P)/*.bin; do printf '+$(EZIP)/%s=%s ' $$(basename $$f) $$f; done)

# p7, p8 y p9: varios mapas; el mapa i (orden de MAPAS_pN) usa piezas ezip/<letra><z>_<col>_<fila>.bin, letra = a, b...
MAPAS_p7 := ../mapa/salida/una_omar_dengo ../mapa/salida/plaza_viquez
MAPAS_p8 := ../mapa/salida/plaza_viquez
MAPAS_p9 := ../mapa/salida/viquez_cerca
p7: build/p7/wf_30220.so
p8: build/p8/wf_30220.so
p9: build/p9/wf_30220.so
historial/mapas_p9.h: $(addsuffix /manifest.json,$(MAPAS_p9)) ../mapa/cabecera_mapa.py
	$(PY) ../mapa/cabecera_mapa.py --multi $(addsuffix /manifest.json,$(MAPAS_p9)) > $@
flecha_cono.h: ../mapa/estilo/flecha.py
	../.venv/bin/python -I ../mapa/estilo/flecha.py --cono 70 --radio 85 > $@
build/p9/wf_30220.so: historial/mapas_p9.h flecha_cono.h
historial/mapas_p7.h: $(addsuffix /manifest.json,$(MAPAS_p7)) ../mapa/cabecera_mapa.py
	$(PY) ../mapa/cabecera_mapa.py --multi $(addsuffix /manifest.json,$(MAPAS_p7)) > $@
historial/mapas_p8.h: $(addsuffix /manifest.json,$(MAPAS_p8)) ../mapa/cabecera_mapa.py
	$(PY) ../mapa/cabecera_mapa.py --multi $(addsuffix /manifest.json,$(MAPAS_p8)) > $@
flecha.h: ../mapa/estilo/flecha.py
	../.venv/bin/python -I ../mapa/estilo/flecha.py > $@
build/p7/wf_30220.so: historial/mapas_p7.h
build/p8/wf_30220.so: historial/mapas_p8.h flecha.h
paquete-p7: P := p7
paquete-p8: P := p8
paquete-p9: P := p9
paquete-p7: build/p7/wf_30220.so
paquete-p8: build/p8/wf_30220.so
paquete-p9: build/p9/wf_30220.so
paquete-p7 paquete-p8 paquete-p9:
	mkdir -p build/piezas_$(P)
	l=a; for d in $(MAPAS_$(P)); do \
	  for f in $$d/*/*.bin; do z=$$(basename $$(dirname $$f)); cp $$f build/piezas_$(P)/$${l}$${z}_$$(basename $$f); done; \
	  l=$$(echo $$l | tr 'a-y' 'b-z'); done
	for f in build/piezas_$(P)/*.bin; do $(PY) ../empaquetado/crc_mpeg2.py anadir $$f > /dev/null; done
	$(PY) ../empaquetado/rearmar_zip.py $(BASE) ../pruebas/LITE3_41304_1_dial_$(P).zip \
	  dyn/dynamic_app/watchface/installer/wf_30220.so=build/$(P)/wf_30220.so \
	  $$(for f in build/piezas_$(P)/*.bin; do printf '+$(EZIP)/%s=%s ' $$(basename $$f) $$f; done)

# p10: solo cambia el .so (sin piezas de mapa)
p10: build/p10/wf_30220.so
paquete-p10: build/p10/wf_30220.so
	$(PY) ../empaquetado/rearmar_zip.py $(BASE) ../pruebas/LITE3_41304_1_dial_p10.zip \
	  dyn/dynamic_app/watchface/installer/wf_30220.so=build/p10/wf_30220.so

# p11: mapa vectorial (archivos ezip/v_idx.bin y ezip/v_NNN.bin con el CRC Mibro al final)
VECTORIAL := ../mapa/salida/gam_vectorial
p11: build/p11/wf_30220.so
build/p11/wf_30220.so: vmapa.h flecha_cono.h
# p12: p11 + nombres de calles (VMAP v2: también ezip/v_nom.bin)
p12: build/p12/wf_30220.so
build/p12/wf_30220.so: vmapa.h flecha_cono.h
# p13: p12 + puntos de interés (VMAP v3) con íconos (iconos_poi.h; --dir para usar PNG de Figma)
ICONOS_DIR ?=
p13: build/p13/wf_30220.so
iconos_poi.h: ../mapa/estilo/iconos_poi.py $(wildcard ../mapa/estilo/iconos/*.svg)
	../.venv/bin/python -I ../mapa/estilo/iconos_poi.py $(if $(ICONOS_DIR),--dir $(ICONOS_DIR)) > $@
build/p13/wf_30220.so: vmapa.h flecha_cono.h iconos_poi.h
# p14: solo z17/z18 + 14 tipos de puntos de interés con íconos Maki/Temaki (VMAP v4, generar con --sin-general)
p14: build/p14/wf_30220.so
build/p14/wf_30220.so: vmapa.h flecha_cono.h iconos_poi.h
# p15: p14 con letra de 16 px (nombres y diagnóstico) y hasta 24 íconos
p15: build/p15/wf_30220.so
build/p15/wf_30220.so: vmapa.h flecha_cono.h iconos_poi.h
# p16: p15 con un tema de Figma (mapa/estilo/temas.json): paleta, anchos, rayado de cuadras, flecha e íconos
TEMA     ?= poster_turquesa
TEMA_PY  := ../.venv/bin/python -I ../mapa/estilo/temas_figma.py --tema $(TEMA)
TEMA_DEP := ../mapa/estilo/temas_figma.py ../mapa/estilo/temas.json
# en las reglas tema_%.h, flecha_%.h, etc.: el tema que dice el nombre del archivo ($*)
TEMA_DE   = ../.venv/bin/python -I ../mapa/estilo/temas_figma.py --tema $*
p16: build/p16/wf_30220.so
tema_%.h: $(TEMA_DEP)
	../.venv/bin/python -I ../mapa/estilo/temas_figma.py --tema $* > $@
flecha_%.h: ../mapa/estilo/flecha.py $(TEMA_DEP)
	../.venv/bin/python -I ../mapa/estilo/flecha.py --lado 32 --cono 56 --radio 85 --cono-alfa 110 \
	  --relleno "$$($(TEMA_DE) --valor capa/acento)" --borde "$$($(TEMA_DE) --valor mapa/fondo)" \
	  --cono-color "$$($(TEMA_DE) --valor capa/acento)" > $@
flechachica_%.h: ../mapa/estilo/flecha.py $(TEMA_DEP)
	../.venv/bin/python -I ../mapa/estilo/flecha.py --lado 32 --cono 56 --radio 60 --cono-alfa 110 \
	  --relleno "$$($(TEMA_DE) --valor capa/acento)" --borde "$$($(TEMA_DE) --valor mapa/fondo)" \
	  --cono-color "$$($(TEMA_DE) --valor capa/acento)" > $@
iconos_%.h: ../mapa/estilo/iconos_poi.py $(wildcard ../mapa/estilo/iconos/*.svg) $(TEMA_DEP)
	../.venv/bin/python -I ../mapa/estilo/iconos_poi.py --color "$$($(TEMA_DE) --valor 'capa/poi fondo')" \
	  --glifo-color "$$($(TEMA_DE) --valor 'capa/poi glifo')" --borde-color "$$($(TEMA_DE) --valor mapa/fondo)" > $@
CF_TEMA := -DTEMA_H='"tema_$(TEMA).h"' -DFLECHA_H='"flecha_$(TEMA).h"' -DICONOS_H='"iconos_$(TEMA).h"'
build/p16/wf_30220.so: CFLAGS += $(CF_TEMA)
build/p16/wf_30220.so: vmapa.h tema_$(TEMA).h flecha_$(TEMA).h iconos_$(TEMA).h
# vista previa del mapa con el tema (build/vista/<tema>_z17.png)
build/host_vista_$(TEMA): host/host_vista.c vmapa.h tema_$(TEMA).h
	mkdir -p build
	cc -O2 -Wall -Wextra -Wno-unused-function -I. -DTEMA_H='"tema_$(TEMA).h"' -o $@ host/host_vista.c
vista-tema: build/host_vista_$(TEMA)
	mkdir -p build/vista
	for z in 17 18; do build/host_vista_$(TEMA) $(VECTORIAL) 9.9233 -84.0766 $$z build/vista/$(TEMA)_z$$z.ppm; done
# mosaico de Costa Rica en hojas del tamaño de la GAM, para Figma (mapa/salida/mosaico/<tema>/):
#   make mosaico TEMA=blanco_azul
build/host_mosaico_$(TEMA): host/host_mosaico.c vmapa.h tema_$(TEMA).h
	mkdir -p build
	cc -O2 -Wall -Wextra -Wno-unused-function -I. -DTEMA_H='"tema_$(TEMA).h"' -o $@ host/host_mosaico.c
mosaico: build/host_mosaico_$(TEMA)
	cd .. && .venv/bin/python -I mapa/mosaico.py --host esfera/build/host_mosaico_$(TEMA) --tema $(TEMA)
paquete-p16: P := p16
paquete-p16: build/p16/wf_30220.so
# p17: p16 con la hora arriba (32 px) y una línea de estado; el diagnóstico pasa a la consola
p17: build/p17/wf_30220.so
build/p17/wf_30220.so: CFLAGS += $(CF_TEMA)
build/p17/wf_30220.so: vmapa.h tema_$(TEMA).h flecha_$(TEMA).h iconos_$(TEMA).h
paquete-p17: P := p17
paquete-p17: build/p17/wf_30220.so
# p18: p17 + ubicación en vivo: activa el modo deporte del firmware mientras la esfera está visible
p18: build/p18/wf_30220.so
build/p18/wf_30220.so: CFLAGS += $(CF_TEMA)
build/p18/wf_30220.so: vmapa.h tema_$(TEMA).h flecha_$(TEMA).h iconos_$(TEMA).h
paquete-p18: P := p18
paquete-p18: build/p18/wf_30220.so
# p19: p18b más rápida y con medidas de tiempo en pantalla
p19: build/p19/wf_30220.so
build/p19/wf_30220.so: CFLAGS += $(CF_TEMA)
build/p19/wf_30220.so: vmapa.h tema_$(TEMA).h flecha_$(TEMA).h iconos_$(TEMA).h
paquete-p19: P := p19
paquete-p19: build/p19/wf_30220.so
# p20: p19 con el dibujo indexado por clase y la flecha sin antialias
p20: build/p20/wf_30220.so
build/p20/wf_30220.so: CFLAGS += $(CF_TEMA)
build/p20/wf_30220.so: vmapa.h tema_$(TEMA).h flecha_$(TEMA).h iconos_$(TEMA).h
paquete-p20: P := p20
paquete-p20: build/p20/wf_30220.so
# p21: cono más corto (flechachica_<tema>.h) y redibujo cada 12 px
p21: build/p21/wf_30220.so
build/p21/wf_30220.so: CFLAGS += -DTEMA_H='"tema_$(TEMA).h"' -DFLECHA_H='"flechachica_$(TEMA).h"' -DICONOS_H='"iconos_$(TEMA).h"'
build/p21/wf_30220.so: vmapa.h tema_$(TEMA).h flechachica_$(TEMA).h iconos_$(TEMA).h
paquete-p21: P := p21
paquete-p21: build/p21/wf_30220.so
# p22: versión estable (p21 sin la línea de diagnóstico)
p22: build/p22/wf_30220.so
build/p22/wf_30220.so: CFLAGS += -DTEMA_H='"tema_$(TEMA).h"' -DFLECHA_H='"flechachica_$(TEMA).h"' -DICONOS_H='"iconos_$(TEMA).h"'
build/p22/wf_30220.so: vmapa.h tema_$(TEMA).h flechachica_$(TEMA).h iconos_$(TEMA).h
paquete-p22: P := p22
paquete-p22: build/p22/wf_30220.so
# p23: versión estable sin el texto de créditos en pantalla
p23: build/p23/wf_30220.so
build/p23/wf_30220.so: CFLAGS += -DTEMA_H='"tema_$(TEMA).h"' -DFLECHA_H='"flechachica_$(TEMA).h"' -DICONOS_H='"iconos_$(TEMA).h"'
build/p23/wf_30220.so: vmapa.h tema_$(TEMA).h flechachica_$(TEMA).h iconos_$(TEMA).h
paquete-p23: P := p23
paquete-p23: build/p23/wf_30220.so
# p24: versión estable que arranca en la última ubicación conocida y en z18
p24: build/p24/wf_30220.so
build/p24/wf_30220.so: CFLAGS += -DTEMA_H='"tema_$(TEMA).h"' -DFLECHA_H='"flechachica_$(TEMA).h"' -DICONOS_H='"iconos_$(TEMA).h"'
build/p24/wf_30220.so: vmapa.h tema_$(TEMA).h flechachica_$(TEMA).h iconos_$(TEMA).h
paquete-p24: P := p24
paquete-p24: build/p24/wf_30220.so
# p25: el mapa gira con la brújula (rumbo hacia arriba); vmapa.h con VM_GIRO
p25: build/p25/wf_30220.so
build/p25/wf_30220.so: CFLAGS += -DVM_GIRO -DTEMA_H='"tema_$(TEMA).h"' -DFLECHA_H='"flechachica_$(TEMA).h"' -DICONOS_H='"iconos_$(TEMA).h"'
build/p25/wf_30220.so: vmapa.h tema_$(TEMA).h flechachica_$(TEMA).h iconos_$(TEMA).h
paquete-p25: P := p25
paquete-p25: build/p25/wf_30220.so
# p26: giro del mapa animado (pasos chicos cada 30 ms mientras gira)
p26: build/p26/wf_30220.so
build/p26/wf_30220.so: CFLAGS += -DVM_GIRO -DTEMA_H='"tema_$(TEMA).h"' -DFLECHA_H='"flechachica_$(TEMA).h"' -DICONOS_H='"iconos_$(TEMA).h"'
build/p26/wf_30220.so: vmapa.h tema_$(TEMA).h flechachica_$(TEMA).h iconos_$(TEMA).h
paquete-p26: P := p26
paquete-p26: build/p26/wf_30220.so
# p27: posición a 2/3 de la pantalla, flecha atenuada con dato viejo; siempre con el tema oscuro_amarillo
T27 := oscuro_amarillo
p27: build/p27/wf_30220.so
build/p27/wf_30220.so: CFLAGS += -DVM_GIRO -DTEMA_H='"tema_$(T27).h"' -DFLECHA_H='"flechachica_$(T27).h"' -DICONOS_H='"iconos_$(T27).h"'
build/p27/wf_30220.so: vmapa.h tema_$(T27).h flechachica_$(T27).h iconos_$(T27).h
paquete-p27: P := p27
paquete-p27: build/p27/wf_30220.so
# p28: lo más cercano (ezip/v_poi.bin) y tema plano_azul
T28 := plano_azul
$(VECTORIAL)/v_poi.bin: ../mapa/indice_poi.py $(VECTORIAL)/v_idx.bin
	$(PY) ../mapa/indice_poi.py $(VECTORIAL) $@
p28: build/p28/wf_30220.so
build/p28/wf_30220.so: CFLAGS += -DVM_GIRO -DTEMA_H='"tema_$(T28).h"' -DFLECHA_H='"flechachica_$(T28).h"' -DICONOS_H='"iconos_$(T28).h"'
build/p28/wf_30220.so: vmapa.h tema_$(T28).h flechachica_$(T28).h iconos_$(T28).h
paquete-p28: P := p28
EXTRA_p28 := $(VECTORIAL)/v_poi.bin
paquete-p28: build/p28/wf_30220.so $(VECTORIAL)/v_poi.bin
# p29: p27 con el tema oscuro_gris (sin lo más cercano)
T29 := oscuro_gris
p29: build/p29/wf_30220.so
build/p29/wf_30220.so: CFLAGS += -DVM_GIRO -DTEMA_H='"tema_$(T29).h"' -DFLECHA_H='"flechachica_$(T29).h"' -DICONOS_H='"iconos_$(T29).h"'
build/p29/wf_30220.so: vmapa.h tema_$(T29).h flechachica_$(T29).h iconos_$(T29).h
paquete-p29: P := p29
paquete-p29: build/p29/wf_30220.so
# p30: p29 con el tema blanco_amarillo
T30 := blanco_amarillo
p30: build/p30/wf_30220.so
build/p30/wf_30220.so: CFLAGS += -DVM_GIRO -DTEMA_H='"tema_$(T30).h"' -DFLECHA_H='"flechachica_$(T30).h"' -DICONOS_H='"iconos_$(T30).h"'
build/p30/wf_30220.so: vmapa.h tema_$(T30).h flechachica_$(T30).h iconos_$(T30).h
paquete-p30: P := p30
paquete-p30: build/p30/wf_30220.so
# p31: p30 con el tema claro_dorado
T31 := claro_dorado
p31: build/p31/wf_30220.so
build/p31/wf_30220.so: CFLAGS += -DVM_GIRO -DTEMA_H='"tema_$(T31).h"' -DFLECHA_H='"flechachica_$(T31).h"' -DICONOS_H='"iconos_$(T31).h"'
build/p31/wf_30220.so: vmapa.h tema_$(T31).h flechachica_$(T31).h iconos_$(T31).h
paquete-p31: P := p31
paquete-p31: build/p31/wf_30220.so
# p32: giro más rápido (design_cb propio con pintar.h, paso según el tiempo) y tema claro_cafe
T32 := claro_cafe
p32: build/p32/wf_30220.so
build/p32/wf_30220.so: CFLAGS += -DVM_GIRO -DTEMA_H='"tema_$(T32).h"' -DFLECHA_H='"flechachica_$(T32).h"' -DICONOS_H='"iconos_$(T32).h"'
build/p32/wf_30220.so: vmapa.h pintar.h tema_$(T32).h flechachica_$(T32).h iconos_$(T32).h
paquete-p32: P := p32
paquete-p32: build/p32/wf_30220.so
build/host_pintar: host/host_pintar.c pintar.h
	mkdir -p build
	cc -O2 -Wall -Wextra -I. -o $@ host/host_pintar.c
# p33: p32 sin el diagnóstico del giro en pantalla, con el tema poster_turquesa
T33 := poster_turquesa
p33: build/p33/wf_30220.so
build/p33/wf_30220.so: CFLAGS += -DVM_GIRO -DTEMA_H='"tema_$(T33).h"' -DFLECHA_H='"flechachica_$(T33).h"' -DICONOS_H='"iconos_$(T33).h"'
build/p33/wf_30220.so: vmapa.h pintar.h tema_$(T33).h flechachica_$(T33).h iconos_$(T33).h
paquete-p33: P := p33
paquete-p33: build/p33/wf_30220.so
# p34: p33 con el tema claro_gris
T34 := claro_gris
p34: build/p34/wf_30220.so
build/p34/wf_30220.so: CFLAGS += -DVM_GIRO -DTEMA_H='"tema_$(T34).h"' -DFLECHA_H='"flechachica_$(T34).h"' -DICONOS_H='"iconos_$(T34).h"'
build/p34/wf_30220.so: vmapa.h pintar.h tema_$(T34).h flechachica_$(T34).h iconos_$(T34).h
paquete-p34: P := p34
paquete-p34: build/p34/wf_30220.so
# p35: p34 con el tema cafe_oscuro
T35 := cafe_oscuro
p35: build/p35/wf_30220.so
build/p35/wf_30220.so: CFLAGS += -DVM_GIRO -DTEMA_H='"tema_$(T35).h"' -DFLECHA_H='"flechachica_$(T35).h"' -DICONOS_H='"iconos_$(T35).h"'
build/p35/wf_30220.so: vmapa.h pintar.h tema_$(T35).h flechachica_$(T35).h iconos_$(T35).h
paquete-p35: P := p35
paquete-p35: build/p35/wf_30220.so
# p36: p35 con los edificios más marcados (mismo tema cafe_oscuro, ya cambiado en temas.json)
p36: build/p36/wf_30220.so
build/p36/wf_30220.so: CFLAGS += -DVM_GIRO -DTEMA_H='"tema_$(T35).h"' -DFLECHA_H='"flechachica_$(T35).h"' -DICONOS_H='"iconos_$(T35).h"'
build/p36/wf_30220.so: vmapa.h pintar.h tema_$(T35).h flechachica_$(T35).h iconos_$(T35).h
paquete-p36: P := p36
paquete-p36: build/p36/wf_30220.so
prueba-pintar: build/host_pintar
	build/host_pintar
paquete-p11: P := p11
paquete-p12: P := p12
paquete-p13: P := p13
paquete-p14: P := p14
paquete-p15: P := p15
paquete-p11: build/p11/wf_30220.so
paquete-p12: build/p12/wf_30220.so
paquete-p13: build/p13/wf_30220.so
paquete-p14: build/p14/wf_30220.so
paquete-p15: build/p15/wf_30220.so
paquete-p11 paquete-p12 paquete-p13 paquete-p14 paquete-p15 paquete-p16 paquete-p17 paquete-p18 paquete-p19 paquete-p20 paquete-p21 paquete-p22 paquete-p23 paquete-p24 paquete-p25 paquete-p26 paquete-p27 paquete-p28 paquete-p29 paquete-p30 paquete-p31 paquete-p32 paquete-p33 paquete-p34 paquete-p35 paquete-p36:
	mkdir -p build/piezas_$(P)
	rm -f build/piezas_$(P)/v_poi.bin
	cp $(VECTORIAL)/v_[0-9]*.bin $(VECTORIAL)/v_idx.bin $(VECTORIAL)/v_nom.bin $(EXTRA_$(P)) build/piezas_$(P)/
	for f in build/piezas_$(P)/*.bin; do $(PY) ../empaquetado/crc_mpeg2.py anadir $$f > /dev/null; done
	$(PY) ../empaquetado/rearmar_zip.py $(BASE) ../pruebas/LITE3_41304_1_dial_$(P).zip \
	  dyn/dynamic_app/watchface/installer/wf_30220.so=build/$(P)/wf_30220.so \
	  $$(for f in build/piezas_$(P)/*.bin; do printf '+$(EZIP)/%s=%s ' $$(basename $$f) $$f; done)
build/host_vista: host/host_vista.c vmapa.h
	mkdir -p build
	cc -O2 -Wall -Wextra -I. -o $@ host/host_vista.c
vista-p11: build/host_vista
	mkdir -p build/vista
	for z in 15 16 17 18; do build/host_vista $(VECTORIAL) 9.9233 -84.0766 $$z build/vista/viquez_z$$z.ppm; done
# Geometría de una vista en JSON (trazados SVG en px de pantalla) para diseñar estilos en Figma
build/host_svg: host/host_svg.c vmapa.h
	mkdir -p build
	cc -O2 -Wall -Wextra -Wno-unused-function -I. -o $@ host/host_svg.c
svg-viquez: build/host_svg
	mkdir -p build/vista
	build/host_svg $(VECTORIAL) 9.9233 -84.0766 17 > build/vista/viquez_z17.json

build/%/wf_30220.so: historial/%_*.c dlmodule.ld
	mkdir -p build/$*
	$(CC) $(CFLAGS) $(LDFLAGS) -o build/$*/$*.elf $<
	$(STRIP) --strip-unneeded -o $@ build/$*/$*.elf
	$(PY) ../empaquetado/crc_mpeg2.py anadir $@

verificar: build/p2/wf_30220.so build/p3/wf_30220.so build/p4/wf_30220.so build/p5/wf_30220.so build/p6/wf_30220.so
	cd .. && $(PY) empaquetado/analizar_esferas.py esfera/build/p2/p2.elf esfera/build/p3/p3.elf esfera/build/p4/p4.elf esfera/build/p5/p5.elf esfera/build/p6/p6.elf --exports firmware/datos/v1102/exports_hcpu.tsv --work firmware/datos/esferas_extraidas

clean:
	rm -rf build

.PHONY: estable paquete-estable p2 p3 p4 p5 p6 p7 p8 paquete-p4 paquete-p5 paquete-p6 paquete-p7 paquete-p8 p9 paquete-p9 p10 paquete-p10 p11 paquete-p11 vista-p11 p12 paquete-p12 p13 paquete-p13 p14 paquete-p14 p15 paquete-p15 p16 paquete-p16 p17 paquete-p17 p18 paquete-p18 p19 paquete-p19 p20 paquete-p20 p21 paquete-p21 p22 paquete-p22 p23 paquete-p23 p24 paquete-p24 p25 paquete-p25 p26 paquete-p26 p27 paquete-p27 p28 paquete-p28 p29 paquete-p29 p30 paquete-p30 p31 paquete-p31 p32 paquete-p32 p33 paquete-p33 p34 paquete-p34 p35 paquete-p35 p36 paquete-p36 prueba-pintar vista-tema mosaico verificar clean
