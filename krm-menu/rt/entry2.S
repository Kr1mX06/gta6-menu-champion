    .section .entry, "ax"
    .globl _entry
_entry:
    jmp krm_hook
    .balign 8
    jmp krm_pad
    .balign 8
    jmp krm_script
    .balign 8
    jmp leo_page_items          /* +0x18 : crochet Champions page_items (krm_leo.h) */
    .balign 8
    jmp leo_get_item            /* +0x20 : crochet Champions get_item */
    .balign 8
    jmp krm_pose                /* +0x28 : crochet call eval_pose job pose 0x8944ea0 (krm_pose.h) */
    .balign 8
    jmp krm_expr                /* +0x30 : crochet job crExpressions 0x88a0350 (lea r8 0x895eba3) */
    .balign 8
    jmp krm_fast                /* +0x38 : crochet job pose rapide 0x8944ac0 (lea r8 0x895f3c0) */
