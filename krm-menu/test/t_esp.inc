/* mode 7 : traits et cadres, page d'essais, dessin une fois par image */
static u8 *im; static void px(int x, int y, u32 c, int a) { if (x < 0 || y < 0 || x >= 1920 || y >= 1080) return; u8 *p = im + (y * 1920 + x) * 3; for (int k = 0; k < 3; k++) p[k] = (u8)((p[k] * (255 - a) + (int)(c >> (16 - 8 * k) & 255) * a) / 255); }
static void paint(const char *f)      /* rotation dans l'espace 0..1, comme esp_line la suppose */
{
    im = malloc(1920 * 1080 * 3); for (int i = 0; i < 1920 * 1080 * 3; i++) im[i] = (u8)(70 + i / 3 / 1920 * 60 / 1080);
    for (int i = 0; i < dl_n; i++) { if (dl[i].a < 0) continue; float *q = dl[i].q, ox = 0, oy = 0; if (dl[i].o >= 0) { ox = tst_org[dl[i].o][0]; oy = tst_org[dl[i].o][1]; } float c = cosf(q[4]), s = sinf(q[4]); int n = (int)(q[2] * 3840) + 1, m = (int)(q[3] * 4320) + 1;
        static u8 seen_[1920 * 1080]; memset(seen_, 0, sizeof seen_); for (int a = 0; a <= n; a++) for (int b = 0; b <= m; b++) { float u = ((float)a / n - .5f) * q[2], v = ((float)b / m - .5f) * q[3], x = q[0] + ox + u * c + v * s, y = q[1] + oy - u * s + v * c; int X = (int)(x * 1920), Y = (int)(y * 1080); if (X >= 0 && Y >= 0 && X < 1920 && Y < 1080 && !seen_[Y * 1920 + X]) { seen_[Y * 1920 + X] = 1; px(X, Y, dl[i].c, dl[i].a); } } }
    FILE *o = fopen(f, "wb"); fprintf(o, "P6\n1920 1080\n255\n"); fwrite(im, 1, 1920 * 1080 * 3, o); fclose(o); free(im);
}
static void org_save(void) { u32 ix = G32(0xeab6fe8) & 1; const float *m = (const float *)(0xe0c8350ull + (u64)(ix ^ 1) * 0x730); for (u32 k = 0; k < G32(0xc752cf0 + ix * 0x410) && k < 32; k++) { float *q = (float *)(0xc7528f0ull + ix * 0x410 + k * 0x20); V3 d = { q[0] - m[0x3c], q[1] - m[0x3d], q[2] - m[0x3e] }; float X = d.x * m[0x30] + d.y * m[0x31] + d.z * m[0x32], Y = d.x * m[0x34] + d.y * m[0x35] + d.z * m[0x36], Z = -(d.x * m[0x38] + d.y * m[0x39] + d.z * m[0x3a]); tst_org[k][0] = .5f + .5f * 1.4f * X / Z; tst_org[k][1] = .5f - .5f * 1.4f * 16.f / 9.f * Y / Z; } }
static int esp_test(void)
{
    int er = 0; in_car = 0; S.open = 0;
#define CT(c, ...) do { int o_ = !!(c); er += !o_; printf(__VA_ARGS__); printf(" %s\n", o_ ? "ok" : "FAUX"); } while (0)
    for (int i = 1; i < NP_; i++) { PFL[i] = 0; *(u8 **)(peds[i].b + 0x20) = 0; } *(V3 *)(peds[0].b + 0x70) = (V3){ 0, 0, 10 };
    for (int i = 0; i < 100; i++) frame(0); frame(0); dl_frame(); CT(!dl_n, "eteint : %d dessin", dl_n);
    float yaw = .6f; for (int i = 2; i < 40; i++) { float r = 6.f + (float)(i * 37 % 100), a = yaw + ((float)(i * 53 % 100) / 100.f - .5f) * 1.6f; mk(1, i, D_MODEL[i].k, (V3){ r * cosf(a), r * sinf(a), 10.f }); if (i % 6 == 0) *(u32 *)(models + (40 + i) * 0x400 + 0x264) = 1; }
    f_esp = 1; f_esph = 1; frame(0); org_save(); dl_frame(); int hum = 0; for (int i = 2; i < 40; i++) hum += *(u32 *)(models + (40 + i) * 0x400 + 0x264) == 0xf6a70676u && dist(epos(peds[i].b), epos(peds[0].b)) < 100.f;
    CT(esp_n > 10 && esp_n <= c_espn && dl_n == esp_n * 7, "traces : %d passants sur %d humains, %d dessins", esp_n, hum, dl_n); paint("/tmp/esp.ppm");
    /* chaque cadre tombe sur un vrai passant */
    int good_ = 0; for (int i = 2; i < 40; i++) { V3 p = epos(peds[i].b), d = { p.x + 3.f, p.y + 2.f, p.z - 12.f }; const float *m = (const float *)0xe0c8350ull; float X = d.x * m[0x30] + d.y * m[0x31] + d.z * m[0x32], Z = -(d.x * m[0x38] + d.y * m[0x39] + d.z * m[0x3a]); float sx_ = .5f + .7f * X / Z; for (int k = 0; k < dl_n; k++) if (dl[k].a == 255 && dl[k].q[4] == 0 && dl[k].q[2] > dl[k].q[3] && fabsf(dl[k].q[0] + (dl[k].o >= 0 ? tst_org[dl[k].o][0] : 0) - sx_) < .0007f) { good_++; break; } }
    CT(good_ >= esp_n, "cadres poses sur un passant : %d", good_); int an = 0; for (int k = 0; k < dl_n; k++) an += dl[k].o >= 0; CT(an, "accroches au monde : %d dessins sur %d", an, dl_n);
    f_espa = 1; c_espn = 40; c_espr = 300; frame(0); dl_frame(); CT(esp_n > hum && dl_n <= 300, "avec les animaux : %d, %d dessins", esp_n, dl_n); f_espa = 0;
    u8 *dd = GP(0xb4f6398); int b4 = esp_n; for (int i = 2; i < 40; i++) dd[i] = 5; frame(0); CT(!esp_n && b4, "tous morts : %d", esp_n); f_espd = 1; frame(0); CT(esp_n, "morts aussi : %d", esp_n); f_espd = 0; memset(dd, 0, 64);
    f_espl = f_espb = 0; f_esph = 0; frame(0); dl_frame(); CT(!dl_n && esp_n, "ni trait ni cadre"); f_espl = f_espb = 1;
    G32(0xc74abe0 + (G32(0xeab6fe8) & 1) * 0x7d08) = 365; { u64 t = T0; (void)t; T0 += 16667; ch_script(0); } dl_frame(); CT(dl_n <= 373, "liste du jeu presque pleine : %d", dl_n);
    /* images du jeu plus rapides que le tour du menu : jamais une image vide */
    int vide = 0; for (int i = 0; i < 300; i++) { T0 += i % 3 ? 7000 : 21000; ch_script(0); ch_script(0); dl_frame(); vide += !dl_n; } CT(!vide, "rythme irregulier : %d images vides sur 300", vide);
    { int n0; T0 += 16667; ch_script(0); n0 = (int)G32(0xc74abe0 + (G32(0xeab6fe8) & 1) * 0x7d08); T0 += 13000; ch_script(0); CT((int)G32(0xc74abe0 + (G32(0xeab6fe8) & 1) * 0x7d08) == n0, "deux tours dans la meme image : pas de doublon"); dl_frame(); }
    u64 a = 0, m = 0; for (int i = 0; i < 2000; i++) { dl_frame(); T0 += 16667; u64 t = cyc(); ch_script(0); t = cyc() - t; a += t; if (t > m) m = t; } printf("cout avec traits : moyenne %llu cycles, max %llu\n", (unsigned long long)(a / 2000), (unsigned long long)m); f_esp = 0;
    /* planches */
    for (int pg = 0; pg < 2; pg++) { S.open = 1; g_sp = 0; frame(0); S.open = 1; go_page(pg ? PG_TTEX : PG_TICO, 0, "x"); int lo = 1000; if (!pg) { for (c_ico = 1; c_ico <= 39; c_ico++) { frame(0); org_save(); dl_frame(); if (dl_n < lo) lo = dl_n; } c_ico = 1; CT(lo > 30, "39 planches d'icones, au moins %d dessins", lo); }
        else { int nn = 0; for (c_tdir = 0; c_tdir < NEL(D_TDIR); c_tdir++) { a_tdir(0); for (c_tsh = 1; c_tsh <= I_TTEX[2].mx; c_tsh++) { frame(0); dl_frame(); nn += dl_n - 1; if (dl_n < 2) { printf("planche vide %d %d\n", c_tdir, c_tsh); er++; } } } CT(nn == NEL(D_TTEX), "textures montrees %d", nn); c_tdir = 0; CT(txd_n == 1, "dossiers charges %d", txd_n); } S.open = 0; for (int i = 0; i < 200; i++) frame(0); dl_frame(); CT(!dl_n && !txd_n, "page fermee : rien, dossiers %d", txd_n); }
    for (int i = 0; i < 10; i++) { int n0 = nf_n; nf_do(i); CT(i == 9 || nf_n == n0 + 1, "notification %d", i); } nf_font(15); puts(g_note); G8(0xb3a9500) = 0; int n0 = nf_n; for (int i = 0; i < 8; i++) nf_do(i); CT(nf_n == n0, "jeu pas pret : rien"); G8(0xb3a9500) = 1;
    printf("traits et essais : %d erreurs, %d mauvais appels, liste au plus %d\n", er, bad_args, dl_max); return er || bad_args;
}
