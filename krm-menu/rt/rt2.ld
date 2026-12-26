/* blob plat runtime v2 : +0 jmp krm_hook, +8 jmp krm_pad, +0x40 IMP */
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
    .rela.dyn : { *(.rela*) }
    .dynamic : { *(.dynamic) }
    .dynsym : { *(.dynsym) }
    .dynstr : { *(.dynstr) }
    .hash : { *(.hash) }
    .gnu.hash : { *(.gnu.hash) }
    . = ALIGN(4096);
    __bss_start = .;
    .bss : { *(.bss.0pile) *(.bss .bss.* COMMON) }
    __bss_end = .;
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
