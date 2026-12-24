# calque menu (RGBA8 premultiplie, lignes de 1200) melange sur une image 64KB_R_X du jeu. wave32, groupes 8x8.
# s[0:1] table (0 : tampon calque, 32 : image du jeu)  s2 = x | y << 16  s3 = gain (1.0, moins en HDR)  s4 s5 = groupe  v0 v1 = local
    s_load_dwordx4 s[8:11], s[0:1], 0x0
    s_load_dwordx8 s[16:23], s[0:1], 0x20
    v_lshl_add_u32 v0, s4, 3, v0
    v_lshl_add_u32 v1, s5, 3, v1
    v_mad_u32_u24 v2, v1, 0x4b0, v0
    v_lshlrev_b32_e32 v2, 2, v2
    s_waitcnt lgkmcnt(0)
    buffer_load_dword v3, v2, s[8:11], 0 offen
    s_and_b32 s6, s2, 0xffff
    s_lshr_b32 s7, s2, 16
    v_add_nc_u32_e32 v0, s6, v0
    v_add_nc_u32_e32 v1, s7, v1
    v_mov_b32_e32 v12, 0x3b808081
    s_waitcnt vmcnt(0)
    v_cmpx_ne_u32_e32 0, v3
    s_cbranch_execz .Lfin
    image_load v[8:11], v[0:1], s[16:23] dmask:0xf dim:SQ_RSRC_IMG_2D unorm
    v_cvt_f32_ubyte0_e32 v4, v3
    v_cvt_f32_ubyte1_e32 v5, v3
    v_cvt_f32_ubyte2_e32 v6, v3
    v_cvt_f32_ubyte3_e32 v7, v3
    v_mul_f32_e32 v13, s3, v12
    v_mul_f32_e32 v4, v13, v4
    v_mul_f32_e32 v5, v13, v5
    v_mul_f32_e32 v6, v13, v6
    v_fma_f32 v7, -v7, v12, 1.0
    s_waitcnt vmcnt(0)
    v_fma_f32 v8, v8, v7, v4
    v_fma_f32 v9, v9, v7, v5
    v_fma_f32 v10, v10, v7, v6
    v_mov_b32_e32 v11, 1.0
    image_store v[8:11], v[0:1], s[16:23] dmask:0xf dim:SQ_RSRC_IMG_2D unorm
.Lfin:
    s_endpgm
    s_code_end
    s_code_end
    s_code_end
    s_code_end
    s_code_end
