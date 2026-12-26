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
    .dynamic : { *(.dynamic) }
    .dynsym : { *(.dynsym) }
    .dynstr : { *(.dynstr) }
    .hash : { *(.hash) }
    .gnu.hash : { *(.gnu.hash) }
    . = ALIGN(4096);
    __bss_start = .;
    .bss : { *(.bss .bss.* COMMON) }
    __bss_end = .;
    .rela.dyn : { *(.rela*) }          /* lue par gen_rt2.py dans l'elf ; hors du bloc envoye (KRM_CH2_REL la remplace) */
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
