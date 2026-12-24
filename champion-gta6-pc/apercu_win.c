/* apercu_win.c - ApercuChampion.exe : le menu CHAMPION dans une fenetre Windows, sans le jeu.
 * Fleches : bouger et regler. Entree : valider. Retour arriere : retour. A / E : categorie. F : favori. F4 : ouvrir, fermer. */
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include "dessin.h"
static uint32_t *g_fond, *g_img; static int g_f4; static BITMAPINFO g_bi;
static void peindre(HWND h, HDC dc)
{
    RECT r; GetClientRect(h, &r); int H = r.bottom, W = H * menu_w / menu_h; if (W > r.right) { W = r.right; H = W * menu_h / menu_w; }
    int x = (r.right - W) / 2, y = (r.bottom - H) / 2;
    SetStretchBltMode(dc, HALFTONE); SetBrushOrgEx(dc, 0, 0, 0);
    StretchDIBits(dc, x, y, W, H, 0, 0, menu_w, menu_h, g_img, &g_bi, DIB_RGB_COLORS, SRCCOPY);
    ExcludeClipRect(dc, x, y, x + W, y + H); FillRect(dc, &r, GetStockObject(BLACK_BRUSH));
}
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == WM_KEYDOWN && w == VK_F4 && !(l & 1 << 30)) g_f4 = 3;
    if (m == WM_PAINT) { PAINTSTRUCT p; HDC dc = BeginPaint(h, &p); peindre(h, dc); EndPaint(h, &p); return 0; }
    if (m == WM_ERASEBKGND) return 1;
    if (m == WM_DESTROY) { PostQuitMessage(0); return 0; }
    return DefWindowProcW(h, m, w, l);
}
static uint32_t touches(HWND h)
{
    static const struct { int vk; uint32_t b; } T[] = { { VK_UP, B_HAUT }, { VK_DOWN, B_BAS }, { VK_LEFT, B_GAUCHE }, { VK_RIGHT, B_DROITE }, { VK_RETURN, B_CROIX }, { VK_BACK, B_ROND }, { 'A', B_L1 }, { 'E', B_R1 }, { 'F', B_CARRE } };
    uint32_t b = 0; if (GetForegroundWindow() != h) return 0;
    if (g_f4) { g_f4--; return B_L1 | B_DROITE; }
    for (unsigned i = 0; i < sizeof T / sizeof *T; i++) if (GetAsyncKeyState(T[i].vk) & 0x8000) b |= T[i].b;
    if ((b & (B_L1 | B_DROITE)) == (B_L1 | B_DROITE)) b &= ~(uint32_t)B_L1;   /* A + droite n'ouvre pas : c'est F4 */
    return b;
}
int WINAPI wWinMain(HINSTANCE hi, HINSTANCE hp, PWSTR cmd, int show)
{
    (void)hp; (void)cmd; menu_init();
    size_t n = (size_t)menu_w * menu_h; g_fond = malloc(n * 4); g_img = malloc(n * 4); if (!g_fond || !g_img) return 1;
    for (int y = 0; y < menu_h; y++) for (int x = 0; x < menu_w; x++) { uint32_t k = (uint32_t)(y * 255 / menu_h); g_fond[(size_t)y * menu_w + x] = (60 + k / 2) << 16 | (90 + k / 4) << 8 | (150 - k / 3); }
    memcpy(g_img, g_fond, n * 4);
    g_bi.bmiHeader = (BITMAPINFOHEADER){ sizeof(BITMAPINFOHEADER), menu_w, -menu_h, 1, 32, BI_RGB, 0, 0, 0, 0, 0 };
    SetProcessDPIAware();
    WNDCLASSW c = { 0 }; c.lpfnWndProc = proc; c.hInstance = hi; c.lpszClassName = L"ChampionApercu"; c.hCursor = LoadCursor(0, IDC_ARROW); RegisterClassW(&c);
    int H = GetSystemMetrics(SM_CYSCREEN) * 8 / 10; RECT r = { 0, 0, H * menu_w / menu_h, H }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, 0);
    HWND h = CreateWindowW(c.lpszClassName, L"Menu CHAMPION - aperçu PC (F4 : ouvrir / fermer)", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, 0, 0, hi, 0);
    if (!h) return 1; ShowWindow(h, show); g_f4 = 3;
    LARGE_INTEGER f, t; QueryPerformanceFrequency(&f); int ouvert = 0;
    for (;;) {
        MSG m; while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) { if (m.message == WM_QUIT) return 0; TranslateMessage(&m); DispatchMessageW(&m); }
        QueryPerformanceCounter(&t); uint64_t us = 1000000 + (uint64_t)((double)t.QuadPart * 1e6 / (double)f.QuadPart);
        int o = menu_tour(touches(h), us, g_fond, g_img); if (!o && ouvert) memcpy(g_img, g_fond, n * 4);
        if (o || ouvert) { HDC dc = GetDC(h); peindre(h, dc); ReleaseDC(h, dc); } ouvert = o; Sleep(14);
    }
}
