/* Linker script mínimo para dlmodules de esferas Mibro (RT-Thread, SiFli SF32LB55x).
 * Reproduce la forma de los .so originales (GCC 8.2): tres encabezados de programa
 * (LOAD RX, LOAD RW, DYNAMIC), tabla HASH SysV, solo relocaciones GLOB_DAT / RELATIVE,
 * sin PLT, sin GNU_STACK, sin .ARM.exidx. Exporta _stack como los originales. */
PHDRS
{
    text    PT_LOAD    FILEHDR PHDRS;
    data    PT_LOAD;
    dynamic PT_DYNAMIC;
}

SECTIONS
{
    . = SIZEOF_HEADERS;
    .hash     : { *(.hash) }            :text
    .dynsym   : { *(.dynsym) }          :text
    .dynstr   : { *(.dynstr) }          :text
    .rel.dyn  : { *(.rel.dyn) *(.rel.*) } :text
    .text     : SUBALIGN(4) { *(.text .text.*) } :text
    .rodata   : SUBALIGN(4) { *(.rodata .rodata.*) } :text

    . = ALIGN(4);
    .data.rel.ro : { *(.data.rel.ro .data.rel.ro.*) } :data
    .dynamic  : { *(.dynamic) }         :data :dynamic
    .got      : { *(.got.plt) *(.got) } :data
    .data     : { *(.data .data.*) }    :data
    .bss      : { *(.bss .bss.* COMMON) } :data
    _stack = .;

    /DISCARD/ : { *(.ARM.exidx*) *(.ARM.extab*) *(.note*) *(.comment) *(.interp) *(.plt) *(.rel.plt) }
}
