// d3d9 proxy v32 -- suppress the incoming (2nd) full-screen background composite during transitions.
// Forensic v31 proved: a normal frame draws ONE full-screen background composite (the stable/old
// background atlas); a transition frame draws TWO (stable first, then the incoming layer whose
// right third is still uploading). Drawing only the FIRST full-screen background composite per
// frame keeps the engine's own COMPLETE old background on screen; the half-filled incoming composite
// is skipped. When the transition finishes the frame has one composite (the new current background)
// -> it shows -> a clean cut. No injection, no stale-frame paste, no readback feedback, no engine patch.
#include <windows.h>
#include <d3d9.h>
#include <stdio.h>
#include <stdarg.h>

#define OFF_CREATETEX 0x05C
#define OFF_SETTEX    0x104
#define OFF_DPUP      0x14C
#define OFF_CREATEDEV 0x040
#define OFF_PRESENT   0x044

static HMODULE g_real = 0;
static FILE* g_log = 0;
static long g_lines = 0;
static IDirect3D9* (WINAPI* real_Direct3DCreate9)(UINT) = 0;
static void lg(const char* fmt, ...) { if (!g_log || g_lines > 200000) return; va_list ap; va_start(ap, fmt); vfprintf(g_log, fmt, ap); va_end(ap); g_lines++; fflush(g_log); }

static IDirect3DDevice9* g_dev = 0;
static void** g_devvt = 0;
static unsigned g_frame = 0;
static int g_seen4096 = 0;
static void* g_tex0 = 0;
static int g_fullCount = 0;     // full-screen background composites drawn so far this frame
static long g_skipTotal = 0;    // total skipped (incoming) composites
static long g_framesWith2 = 0;  // frames that had >=2 composites

// texture size cache
struct TC { void* t; UINT w, h; DWORD f; };
static TC g_tc[256]; static int g_ntc = 0;
static void getTexInfo(void* tex, UINT* w, UINT* h) {
    *w = 0; *h = 0; if (!tex) return;
    for (int i = 0; i < g_ntc; i++) if (g_tc[i].t == tex) { *w = g_tc[i].w; *h = g_tc[i].h; return; }
    if (g_ntc < 256) {
        IDirect3DTexture9* t = (IDirect3DTexture9*)tex; D3DSURFACE_DESC dd;
        if (SUCCEEDED(t->GetLevelDesc(0, &dd))) { g_tc[g_ntc].t = tex; g_tc[g_ntc].w = dd.Width; g_tc[g_ntc].h = dd.Height; g_tc[g_ntc].f = dd.Format; g_ntc++; *w = dd.Width; *h = dd.Height; }
    }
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
    if (g_seen4096 && pv && stride >= 16 && pc >= 1 && pc <= 8) {
        int nv = (pt == D3DPT_TRIANGLELIST) ? (int)pc * 3 : (int)pc + 2;
        if (nv >= 3 && nv <= 10) {
            float minx = 1e18f, maxx = -1e18f, miny = 1e18f, maxy = -1e18f; int ok = 1;
            for (int i = 0; i < nv; i++) { const float* f = (const float*)((const char*)pv + (size_t)i * stride); float x = f[0], y = f[1]; if (!(x == x) || x > 1e7f || x < -1e7f) { ok = 0; break; } if (x < minx) minx = x; if (x > maxx) maxx = x; if (y < miny) miny = y; if (y > maxy) maxy = y; }
            if (ok) {
                int full = (minx < 60.0f && maxx > 3780.0f && miny < 60.0f && maxy > 2100.0f);
                if (full) {
                    UINT tw, th; getTexInfo(g_tex0, &tw, &th);
                    int bigtex = (tw >= 3000) || (tw == 0 && (stride == 32 || stride == 40));
                    if (bigtex) {
                        if (g_fullCount == 0) g_framesWith2++; // will at least be a candidate; refined below
                        g_fullCount++;
                        if (g_fullCount >= 2) {
                            g_skipTotal++;
                            if (g_skipTotal <= 30) lg("SKIP_INCOMING f=%u n=%d tex=%p %ux%u stride=%d\n", g_frame, g_fullCount, g_tex0, tw, th, stride);
                            return D3D_OK; // skip this incoming composite draw
                        }
                    }
                }
            }
        }
    }
    return o_dpup(d, pt, pc, pv, stride);
}
static HRESULT STDMETHODCALLTYPE h_present(IDirect3DDevice9* d, const RECT* a, const RECT* b, HWND w, const RGNDATA* rg) {
    g_frame++;
    if ((g_frame % 300) == 0) lg("STAT f=%u skipTotal=%ld\n", g_frame, g_skipTotal);
    g_fullCount = 0;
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
    lg("[patch] v32 hooked\n");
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
    if (!g_log) { g_log = fopen("D:\\Job Software\\Projects\\White Album 2 HD\\d3d9_log32.txt", "w"); }
    if (!real_Direct3DCreate9) return NULL;
    IDirect3D9* d9 = real_Direct3DCreate9(sdk); if (!d9) return NULL;
    void** vt = *(void***)d9; DWORD old;
    if (VirtualProtect(vt, 0x200, PAGE_READWRITE, &old)) { o_create = (decltype(o_create))vt[OFF_CREATEDEV / 4]; vt[OFF_CREATEDEV / 4] = (void*)h_create; VirtualProtect(vt, 0x200, old, &old); }
    return d9;
}

BOOL WINAPI DllMain(HINSTANCE, DWORD, LPVOID) { return TRUE; }
