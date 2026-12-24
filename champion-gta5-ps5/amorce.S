// amorce dans cave eboot : DOES_CAM_EXIST identique tant que blob absent ;
// 1er appel (thread script, contexte normal) -> mmap ; loader copie blob puis remplit st_entry -> jmp blob.
    .intel_syntax noprefix
    .text
    .globl _start
_start:
st_state: .quad 0
st_mmap:  .quad 0
st_size:  .quad 0
st_res:   .quad 0
st_entry: .quad 0
st_pool:  .quad 0
    .balign 64
code:
    cmp byte ptr [rip + st_state], 3
    jne 1f
    jmp qword ptr [rip + st_res]
1:
    mov rax, qword ptr [rdi + 0x10]
    mov eax, dword ptr [rax]
    test eax, eax
    js 3f
    mov rcx, qword ptr [rip + st_pool]
    mov rcx, qword ptr [rcx]
    mov edx, eax
    sar edx, 8
    mov rsi, qword ptr [rcx + 0x10]
    cmp byte ptr [rsi + rdx], al
    sete al
    cmp qword ptr [rcx + 8], 0
    setne cl
    and cl, al
    movzx eax, cl
    jmp 4f
3:
    xor eax, eax
4:
    mov rcx, qword ptr [rdi]
    mov dword ptr [rcx], eax
    cmp qword ptr [rip + st_state], 0
    jne 5f
    xor eax, eax
    mov ecx, 1
    lock cmpxchg qword ptr [rip + st_state], rcx
    jnz 5f
    push rbp
    mov rbp, rsp
    push rdi
    sub rsp, 8
    xor edi, edi
    mov rsi, qword ptr [rip + st_size]
    mov edx, 3
    mov ecx, 0x1002
    mov r8, -1
    xor r9d, r9d
    call qword ptr [rip + st_mmap]
    mov qword ptr [rip + st_res], rax
    mov qword ptr [rip + st_state], 2
    add rsp, 8
    pop rdi
    pop rbp
5:
    ret
