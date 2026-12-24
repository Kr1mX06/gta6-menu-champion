/* blob CHAMPION : +0 script, +8 manette, +0x10 vue du menu, +0x40 S */
    .section .entry, "ax"
    .globl _entry
_entry:
    jmp ch_script
    .balign 8
    jmp ch_pad
    .balign 8
    jmp ch_view
