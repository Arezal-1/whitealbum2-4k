// d3d9 proxy v35 -- FIX attempt: remap the backlog backdrop strips (8 x 256x256-textured 848x84 bands
// at x[647..1495]) to fill the correct text-area rect, so the dark backdrop covers the whole area like
// the correct layout. Pure draw-geometry change; no engine patch; delete dll to revert.
#include <windows.h>
#include <d3d9.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#define OFF_CREATETEX 0x05C
#define OFF_SETTEX    0x104
#define OFF_DPUP      0x14C
#define OFF_CREATEDEV 0x040
#define OFF_PRESENT   0x044

// source strip-group rect (4K buffer coords) and target rect (derived from correct-layout reference)
static const float SX0 = 647.0f, SX1 = 1495.0f, SY0 = 0.0f, SY1 = 671.0f;
static const float TX0 = 651.0f, TX1 = 4000.0f, TY0 = 90.0f, TY1 = 1900.0f;

static HMODULE g_real = 0;
static FILE* g_log = 0;
static long g_lines = 0;
static IDirect3D9* (WINAPI* real_Direct3DCreate9)(UINT) = 0;
static void lg(const char* fmt, ...) { if (!g_log || g_lines > 50000) return; va_list ap; va_start(ap, fmt); vfprintf(g_log, fmt, ap); va_end(ap); g_lines++; fflush(g_log); }

static IDirect3DDevice9* g_dev = 0;
static void** g_devvt = 0;
static unsigned g_frame = 0;
static int g_seen4096 = 0;
static void* g_tex0 = 0;
static long g_remap = 0;
static long g_cand = 0;

struct TC { void* t; UINT w, h; DWORD f; };
static TC g_tc[256]; static int g_ntc = 0;
static void getTexInfo(void* tex, UINT* w, UINT* h) {
    *w = 0; *h = 0; if (!tex) return;
    for (int i = 0; i < g_ntc; i++) if (g_tc[i].t == tex) { *w = g_tc[i].w; *h = g_tc[i].h; return; }
    if (g_ntc < 256) { IDirect3DTexture9* t = (IDirect3DTexture9*)tex; D3DSURFACE_DESC dd; if (SUCCEEDED(t->GetLevelDesc(0, &dd))) { g_tc[g_ntc].t = tex; g_tc[g_ntc].w = dd.Width; g_tc[g_ntc].h = dd.Height; g_tc[g_ntc].f = dd.Format; g_ntc++; *w = dd.Width; *h = dd.Height; } }
}

static HRESULT (STDMETHODCALLTYPE* o_ctex)(IDirect3DDevice9*, UINT, UINT, UINT, DWORD, D3DFORMAT, D3DPOOL, IDirect3DTexture9**, HANDLE*) = 0;
static HRESULT (STDMETHODCALLTYPE* o_settex)(IDirect3DDevice9*, DWORD, IDirect3DBaseTexture9*) = 0;
static HRESULT (STDMETHODCALLTYPE* o_dpup)(IDirect3DDevice9*, D3DPRIMITIVETYPE, UINT, const void*, UINT) = 0;
static HRESULT (STDMETHODCALLTYPE* o_present)(IDirect3DDevice9*, const RECT*, const RECT*, HWND, const RGNDATA*) = 0;

static HRESULT STDMETHODCALLTYPE h_ctex(IDirect3DDevice9* d, UINT W, UINT H, UINT Lv, DWORD Use, D3DFORMAT Fmt, D3DPOOL Pool, IDirect3DTexture9** pp, HANDLE* sh) {
    HRESULT hr = o_ctex(d, W, H, Lv, Use, Fmt, Pool, pp, sh);
    if (W >= 3000 && H >= 3000) g_seen4096 = 1;
    return hr;
}
static HRESULT STDMETHODCALLTYPE h_settex(IDirect3DDevice9* d, DWORD stage, IDirect3DBaseTexture9* tex) {
    if (stage == 0) g_tex0 = (void*)tex;
    return o_settex(d, stage, tex);
}
static HRESULT STDMETHODCALLTYPE h_dpup(IDirect3DDevice9* d, D3DPRIMITIVETYPE pt, UINT pc, const void* pv, UINT stride) {
    if (g_seen4096 && pv && stride >= 16 && pc == 2 && pt == D3DPT_TRIANGLESTRIP) {
        int nv = 4;
        float minx = 1e18f, maxx = -1e18f, miny = 1e18f, maxy = -1e18f; int ok = 1;
        for (int i = 0; i < nv; i++) { const float* f = (const float*)((const char*)pv + (size_t)i * stride); float x = f[0], y = f[1]; if (!(x == x) || x > 1e7f || x < -1e7f) { ok = 0; break; } if (x < minx) minx = x; if (x > maxx) maxx = x; if (y < miny) miny = y; if (y > maxy) maxy = y; }
        if (ok) {
            UINT tw, th; getTexInfo(g_tex0, &tw, &th);
            if (g_cand < 80) { lg("CAND f=%u tex=%p %ux%u box=[%d,%d %d,%d] h=%d st=%d\n", g_frame, g_tex0, tw, th, (int)minx, (int)miny, (int)maxx, (int)maxy, (int)(maxy - miny), (int)stride); g_cand++; }
            // backdrop-strip signature (geometry only): left ~647, right ~1495, height ~84
            if (minx > 630.0f && minx < 665.0f && maxx > 1470.0f && maxx < 1510.0f && (maxy - miny) > 70.0f && (maxy - miny) < 100.0f) {
                char buf[16 * 32]; if (stride <= 32) {
                    memcpy(buf, pv, (size_t)nv * stride);
                    for (int i = 0; i < nv; i++) {
                        float* f = (float*)(buf + (size_t)i * stride);
                        float x = f[0], y = f[1];
                        float nx = TX0 + (x - SX0) * (TX1 - TX0) / (SX1 - SX0);
                        float ny = TY0 + (y - SY0) * (TY1 - TY0) / (SY1 - SY0);
                        f[0] = nx; f[1] = ny;
                    }
                    g_remap++;
                    if (g_remap <= 16) lg("REMAP f=%u box=[%d,%d %d,%d] tex=%p\n", g_frame, (int)minx, (int)miny, (int)maxx, (int)maxy, g_tex0);
                    o_dpup(d, pt, pc, buf, stride);
                    return o_dpup(d, pt, pc, buf, stride);
                }
            }
        }
    }
    return o_dpup(d, pt, pc, pv, stride);
}
static HRESULT STDMETHODCALLTYPE h_present(IDirect3DDevice9* d, const RECT* a, const RECT* b, HWND w, const RGNDATA* rg) {
    g_frame++;
    if ((g_frame % 300) == 0) lg("STAT f=%u remapTotal=%ld\n", g_frame, g_remap);
    return o_present(d, a, b, w, rg);
}

static void patch_device(IDirect3DDevice9* dev) {
    g_dev = dev; g_devvt = *(void***)dev;
    ULONG_PTR base = (ULONG_PTR)g_real, can = (ULONG_PTR)g_devvt[0x104 / 4];
    if (can < base || can > base + 0x500000) { lg("[patch] fail sanity\n"); return; }
    DWORD old; VirtualProtect(g_devvt, 0x900, PAGE_READWRITE, &old);
    o_ctex = (decltype(o_ctex))g_devvt[OFF_CREATETEX / 4]; g_devvt[OFF_CREATETEX / 4] = (void*)h_ctex;
    o_settex = (decltype(o_settex))g_devvt[OFF_SETTEX / 4]; g_devvt[OFF_SETTEX / 4] = (void*)h_settex;
    o_dpup = (decltype(o_dpup))g_devvt[OFF_DPUP / 4]; g_devvt[OFF_DPUP / 4] = (void*)h_dpup;
    o_present = (decltype(o_present))g_devvt[OFF_PRESENT / 4]; g_devvt[OFF_PRESENT / 4] = (void*)h_present;
    VirtualProtect(g_devvt, 0x900, old, &old);
    lg("[patch] v35 fix hooked SX[%d..%d]SY[%d..%d]->TX[%d..%d]TY[%d..%d]\n",(int)SX0,(int)SX1,(int)SY0,(int)SY1,(int)TX0,(int)TX1,(int)TY0,(int)TY1);
}

static HRESULT (STDMETHODCALLTYPE* o_create)(IDirect3D9*, UINT, D3DDEVTYPE, HWND, DWORD, D3DPRESENT_PARAMETERS*, IDirect3DDevice9**) = 0;
static HRESULT STDMETHODCALLTYPE h_create(IDirect3D9* d, UINT a, D3DDEVTYPE b, HWND c, DWORD e, D3DPRESENT_PARAMETERS* pp, IDirect3DDevice9** dev) {
    HRESULT hr = o_create(d, a, b, c, e, pp, dev);
    lg("CreateDevice hr=%#x BB=%ux%u\n", (unsigned)hr, pp ? pp->BackBufferWidth : 0, pp ? pp->BackBufferHeight : 0);
    if (SUCCEEDED(hr) && dev && *dev) patch_device(*dev);
    return hr;
}
extern "C" IDirect3D9* WINAPI Direct3DCreate9(UINT sdk) {
    if (!g_real) { char sys[MAX_PATH]; GetSystemDirectoryA(sys, MAX_PATH); lstrcatA(sys, "\\d3d9.dll"); g_real = LoadLibraryA(sys); if (g_real) real_Direct3DCreate9 = (IDirect3D9* (WINAPI*)(UINT))GetProcAddress(g_real, "Direct3DCreate9"); }
    if (!g_log) { g_log = fopen("D:\\Job Software\\Projects\\White Album 2 HD\\d3d9_log35f.txt", "w"); }
    if (!real_Direct3DCreate9) return NULL;
    IDirect3D9* d9 = real_Direct3DCreate9(sdk); if (!d9) return NULL;
    void** vt = *(void***)d9; DWORD old;
    if (VirtualProtect(vt, 0x200, PAGE_READWRITE, &old)) { o_create = (decltype(o_create))vt[OFF_CREATEDEV / 4]; vt[OFF_CREATEDEV / 4] = (void*)h_create; VirtualProtect(vt, 0x200, old, &old); }
    return d9;
}
BOOL WINAPI DllMain(HINSTANCE, DWORD, LPVOID) { return TRUE; }
