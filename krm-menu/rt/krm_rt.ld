/* blob plat : +0 entree (jmp krm_hook), +0x40 IMP, puis code / donnees / bss */
ENTRY(_entry)
SECTIONS
{
    . = 0;
    .entry : { KEEP(*(.entry)) }
    . = 0x40;
    .imp : { KEEP(*(.imp)) }
    . = ALIGN(64);
    .text : { *(.text .text.*) }
    .rodata : { *(.rodata .rodata.*) }
    .data : { *(.data .data.*) }
    .bss : { *(.bss .bss.* COMMON) }
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
