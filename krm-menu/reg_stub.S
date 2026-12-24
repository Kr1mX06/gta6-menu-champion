# reg_stub.S - crochet sceVideoOutRegisterBuffers2 (etape 3c), blob position-independante.
# RegisterBuffers2(handle edi, setIndex esi, bufIndexStart edx, buffers* rcx, bufNum r8d, attr* r9, category [rsp+8], option [rsp+16])
# Enregistre jusqu'a 4 appels : 6 registres + 2 args pile + 0x100 o de buffers[] + 0x80 o de attr, puis jmp original.
# Disposition : +0 code, +0x3f8 orig (qword, ecrit par injecteur), +0x400 compteur, +0x500 enregistrements (4 x 0x200).
    .text
    .globl reg_stub
reg_stub:
    push %rax
    push %rbx
    push %rsi
    push %rdi
    push %rcx
    movl $1, %eax
    lock xaddq %rax, cnt(%rip)
    cmpq $4, %rax
    jae 9f
    shlq $9, %rax                 # idx * 0x200
    leaq recs(%rip), %rbx
    addq %rax, %rbx               # rbx = enregistrement
    movq 8(%rsp), %rax            # rdi sauve
    movq %rax, 0x00(%rbx)
    movq 16(%rsp), %rax           # rsi sauve
    movq %rax, 0x08(%rbx)
    movq %rdx, 0x10(%rbx)
    movq (%rsp), %rax             # rcx sauve
    movq %rax, 0x18(%rbx)
    movq %r8, 0x20(%rbx)
    movq %r9, 0x28(%rbx)
    movq 48(%rsp), %rax           # category (retour +40, 5 push)
    movq %rax, 0x30(%rbx)
    movq 56(%rsp), %rax           # option
    movq %rax, 0x38(%rbx)
    # copie buffers[] (0x100 o) depuis rcx d'origine
    movq (%rsp), %rsi
    testq %rsi, %rsi
    jz 1f
    leaq 0x40(%rbx), %rdi
    movl $0x100, %ecx
    rep movsb
1:  # copie attr (0x80 o) depuis r9
    testq %r9, %r9
    jz 9f
    movq %r9, %rsi
    leaq 0x140(%rbx), %rdi
    movl $0x80, %ecx
    rep movsb
9:  pop %rcx
    pop %rdi
    pop %rsi
    pop %rbx
    pop %rax
    jmpq *orig(%rip)

    .balign 8
    .org 0x3f8
orig: .quad 0
cnt:  .quad 0
    .org 0x500
recs: .space 0x800
