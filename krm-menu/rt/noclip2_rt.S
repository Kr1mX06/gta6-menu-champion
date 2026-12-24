// noclip2_rt.S - noclip Champions (leonida-v2/noclip2.S) a l'identique dans runtime glass, + 7 vitesses.
// Symboles fournis par krm_rt2.c / krm_feat.h : G_PADBTN G_PADLX G_PADLY (manette), FLAG (f_noclip), V_X (5 dwords), PREV.
// Noclip KRM pour Leonida v0.2 (GTA VI PPSA38500 v01.002.001)
// Dans dbg_sample (0x16e15, 471 o, code debug mort). Appelé depuis script_hook @0x91 (bloc debug mort).
// Stick gauche = avancer/latéral suivant caméra, R1 monte, L1 descend, L2 = vitesse suivante (6, cycle),
// R2 seul = quitter, L3 maintenu = on/off (nc_l3, krm_feat.h). Ligne menu "Noclip" -> FLAG.
// rbx = &V_X : X +0 Y +4 Z +8 MODE +0xc ON +0x10
.intel_syntax noprefix
.text
.globl noclip_entry
noclip_entry:
    push rbp
    mov rbp, rsp
    push rbx
    push r12
    sub rsp, 0x110
    lea rbx, [rip + V_X]
    mov eax, dword ptr [rip + G_PADBTN]
    mov ecx, dword ptr [rip + PREV]
    mov dword ptr [rip + PREV], eax
    cmp dword ptr [rip + FLAG], 0
    je 20f
    mov edx, eax
    and edx, 0x300
    cmp edx, 0x200                          // R2 seul -> quitter
    jne 2f
    and dword ptr [rip + FLAG], 0
    jmp 20f
2:
    cmp edx, 0x100                          // L2 seul, front montant -> vitesse suivante
    jne 3f
    test ecx, 0x100
    jnz 3f
    inc dword ptr [rbx + 0xc]
    cmp dword ptr [rbx + 0xc], 10
    jb 3f
    and dword ptr [rbx + 0xc], 0
3:
    call zero
    mov eax, 0x707c1d0                      // PLAYER_PED_ID
    xor edx, edx
    call ncall
    vmovups xmm0, xmmword ptr [rbp - 0xc0]
    vmovups xmmword ptr [rbp - 0x20], xmm0
    vptest xmm0, xmm0
    jz 9f
    call ped_arg                            // patron : dans vehicule -> noclip deplace vehicule
    mov eax, 0x6eeeb50                      // GET_VEHICLE_PED_IS_IN(ped, 0)
    push 3
    pop rdx
    call ncall
    vmovups xmm0, xmmword ptr [rbp - 0xc0]
    vptest xmm0, xmm0
    jz 7f
    vmovups xmmword ptr [rbp - 0x20], xmm0
7:
    call ped_arg
    mov byte ptr [rbp - 0x70], 1
    mov eax, 0x6f5d2e0                      // GET_ENTITY_COORDS(ped, 1)
    push 3
    pop rdx
    call ncall
    lea rsi, [rip + K]
    vmovss xmm7, dword ptr [rsi + K_ABS]
    vmovss xmm6, dword ptr [rsi + K_4]
    cmp dword ptr [rbx + 0x10], 0           // resync si juste activé ou téléporté (>4 m)
    je 4f
    xor ecx, ecx
0:
    vmovss xmm0, dword ptr [rbp - 0xc0 + rcx*4]
    vsubss xmm0, xmm0, dword ptr [rbx + rcx*4]
    vandps xmm0, xmm0, xmm7
    vucomiss xmm0, xmm6
    ja 4f
    inc ecx
    cmp ecx, 3
    jb 0b
    jmp 5f
4:
    mov rax, qword ptr [rbp - 0xc0]
    mov qword ptr [rbx], rax
    mov eax, dword ptr [rbp - 0xb8]
    mov dword ptr [rbx + 8], eax
    mov dword ptr [rbx + 0x10], 1
5:
    vmovss xmm5, dword ptr [rsi + K_INV128]
    vmovss xmm6, dword ptr [rsi + K_DEAD]
    movzx eax, byte ptr [rip + G_PADLY]
    sub eax, 128                            // axe cam +0x430 = arrière -> signe inversé
    vcvtsi2ss xmm1, xmm1, eax
    vmulss xmm1, xmm1, xmm5
    vandps xmm0, xmm1, xmm7
    vucomiss xmm0, xmm6
    ja 6f
    vxorps xmm1, xmm1, xmm1
6:
    movzx eax, byte ptr [rip + G_PADLX]
    mov ecx, 128
    sub ecx, eax
    vcvtsi2ss xmm2, xmm2, ecx
    vmulss xmm2, xmm2, xmm5
    vandps xmm0, xmm2, xmm7
    vucomiss xmm0, xmm6
    ja 7f
    vxorps xmm2, xmm2, xmm2
7:
    mov eax, dword ptr [0xeab6fe8]          // frame caméra
    imul eax, eax, 0x730
    vmovss xmm3, dword ptr [rax + 0xe0c8430]
    vmovss xmm4, dword ptr [rax + 0xe0c8434]
    vmovss xmm8, dword ptr [rax + 0xe0c8438]
    mov eax, dword ptr [rbx + 0xc]           // vitesse = table 10 modes + 10 = lent (L2 maintenu)
    cmp eax, 10
    jbe 71f
    xor eax, eax
71:
    lea rcx, [rip + NCV]
    vmovss xmm5, dword ptr [rcx + rax*4]
    vmulss xmm0, xmm1, xmm5
    xor ecx, ecx
8:
    vmovss xmm9, dword ptr [rbx + rcx*4]
    vmovaps xmm10, xmm3
    cmp ecx, 1
    jne 81f
    vmovaps xmm10, xmm4
81:
    cmp ecx, 2
    jne 82f
    vmovaps xmm10, xmm8
82:
    vfmadd231ss xmm9, xmm10, xmm0
    vmovss dword ptr [rbx + rcx*4], xmm9
    inc ecx
    cmp ecx, 3
    jb 8b
    vmulss xmm0, xmm3, xmm3                 // latéral : droite = (fy, -fx)/|fxy|
    vfmadd231ss xmm0, xmm4, xmm4
    vsqrtss xmm0, xmm0, xmm0
    vucomiss xmm0, dword ptr [rsi + K_INV128]
    jbe 10f
    vmulss xmm2, xmm2, xmm5
    vdivss xmm2, xmm2, xmm0
    vmovss xmm0, dword ptr [rbx]
    vfmadd231ss xmm0, xmm4, xmm2
    vmovss dword ptr [rbx], xmm0
    vmovss xmm0, dword ptr [rbx + 4]
    vfnmadd231ss xmm0, xmm3, xmm2
    vmovss dword ptr [rbx + 4], xmm0
10:                                      // xmm5 = vitesse L2 (NCV) -> R1/L1 suivent vitesse
    vmovss xmm0, dword ptr [rbx + 8]
    mov eax, dword ptr [rip + G_PADBTN]
    test eax, 0x800                         // R1 monte
    jz 11f
    vaddss xmm0, xmm0, xmm5
11:
    test eax, 0x400                         // L1 descend
    jz 12f
    vsubss xmm0, xmm0, xmm5
12:
    vmovss dword ptr [rbx + 8], xmm0
    call ped_arg
    mov rax, qword ptr [rbx]
    mov qword ptr [rbp - 0x70], rax
    mov eax, dword ptr [rbx + 8]
    mov dword ptr [rbp - 0x68], eax
    call heading
    mov eax, 0x6f753e0                      // SET_ENTITY_COORDS
    push 8
    pop rdx
    call ncall
    jmp 9f
20:
    mov dword ptr [rbx + 0x10], 0
    and dword ptr [rbx + 0xc], 0            // off -> vitesse 1
9:
    lea rsp, [rbp - 0x10]
    pop r12
    pop rbx
    pop rbp
    ret

zero:
    lea rdi, [rbp - 0x120]
    xor eax, eax
    mov ecx, 0x20
    rep stosq
    ret

ncall:                                      // eax = handler, edx = argc
    lea rdi, [rbp - 0x120]
    lea rcx, [rbp - 0x80]
    mov qword ptr [rdi], rcx
    lea rcx, [rbp - 0xc0]
    mov qword ptr [rdi + 8], rcx
    mov dword ptr [rdi + 0x10], edx
    mov r12, rsp
    and rsp, -16
    call rax
    mov rsp, r12
    ret

ped_arg:
    call zero
    vmovups xmm0, xmmword ptr [rbp - 0x20]
    vmovups xmmword ptr [rbp - 0x80], xmm0
    ret

heading:                                    // cap = atan2 caméra -> [rbp-0x60]
    lea rcx, [rip + HK]
    vmovss xmm7, dword ptr [rcx]
    vmovss xmm14, dword ptr [rcx + 4]
    vxorps xmm8, xmm4, xmm14
    vandps xmm9, xmm3, xmm7
    vandps xmm10, xmm8, xmm7
    vmaxss xmm11, xmm9, xmm10
    vminss xmm12, xmm9, xmm10
    vxorps xmm0, xmm0, xmm0
    vucomiss xmm11, xmm0
    jbe 3f
    vdivss xmm12, xmm12, xmm11
    vmulss xmm13, xmm12, xmm12
    vmovss xmm0, dword ptr [rcx + 8]
    vfmadd213ss xmm0, xmm13, dword ptr [rcx + 12]
    vfmadd213ss xmm0, xmm13, dword ptr [rcx + 16]
    vmulss xmm0, xmm0, xmm13
    vfmadd213ss xmm0, xmm12, xmm12
    vucomiss xmm9, xmm10
    jbe 1f
    vsubss xmm0, xmm0, dword ptr [rcx + 20]
    vxorps xmm0, xmm0, xmm14
1:
    vxorps xmm1, xmm1, xmm1
    vucomiss xmm8, xmm1
    jae 2f
    vsubss xmm0, xmm0, dword ptr [rcx + 24]
    vxorps xmm0, xmm0, xmm14
2:
    vucomiss xmm3, xmm1
    jae 3f
    vxorps xmm0, xmm0, xmm14
3:
    vmovss dword ptr [rbp - 0x60], xmm0
    ret

.p2align 2
NCV:
    .float 2.0, 4.5, 10.0, 20.0, 35.0, 55.0, 80.0, 120.0, 160.0, 200.0
    .float 0.6666667                        // index 10 : L2 maintenu = cran 1 / 3
HK:
    .long 0x7fffffff, 0x80000000
    .float -0.0464964749, 0.15931422, -0.327622764, 1.57079633, 3.14159265
K:
K_HALF = . - K
    .float 0.5
K_4 = . - K
    .float 4.0
K_ABS = . - K
    .long 0x7fffffff
K_INV128 = . - K
    .float 0.0078125
K_DEAD = . - K
    .float 0.25
K_DZ = . - K
    .float 0.258819
