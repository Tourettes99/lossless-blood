// BloodCAMG Native Platform, Direct3D 11 HLSL 5.0 GPU Renderer & RAM Offload Pool
// Zero-bloat C shim: all scene graph, keyframes, easing, templates, undo/redo,
// multi-core CPU parallel fallback, codecs, MCP server & Studio UI live in Blood.

#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#define COBJMACROS
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <windows.h>
#include <windowsx.h>
#include <commdlg.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <mmsystem.h>
#include <psapi.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <dxgi.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

// ---------------------------------------------------------------------------
// 1. Timing, CPU, Memory & Utility APIs
// ---------------------------------------------------------------------------
static LARGE_INTEGER g_qpc_freq;
static int g_qpc_init = 0;

uint64_t camg_now_ns(void) {
    if (!g_qpc_init) {
        QueryPerformanceFrequency(&g_qpc_freq);
        g_qpc_init = 1;
    }
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    double sec = (double)c.QuadPart / (double)g_qpc_freq.QuadPart;
    return (uint64_t)(sec * 1e9);
}

void camg_sleep_ms(uint32_t ms) {
    Sleep(ms);
}

uint32_t camg_cpu_count(void) {
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    return si.dwNumberOfProcessors > 0 ? si.dwNumberOfProcessors : 1;
}

uint64_t camg_total_ram_bytes(void) {
    MEMORYSTATUSEX ms;
    ms.dwLength = sizeof(ms);
    if (GlobalMemoryStatusEx(&ms)) return (uint64_t)ms.ullTotalPhys;
    return 0;
}

uint64_t camg_avail_ram_bytes(void) {
    MEMORYSTATUSEX ms;
    ms.dwLength = sizeof(ms);
    if (GlobalMemoryStatusEx(&ms)) return (uint64_t)ms.ullAvailPhys;
    return 0;
}

uint64_t camg_rss_bytes(void) {
    PROCESS_MEMORY_COUNTERS pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
        return (uint64_t)pmc.WorkingSetSize;
    }
    return 0;
}

uint64_t camg_file_mtime_ms(const uint8_t* path, uint64_t len) {
    char buf[1024];
    if (!path || len == 0 || len >= sizeof(buf)) return 0;
    memcpy(buf, path, (size_t)len);
    buf[len] = '\0';
    wchar_t wpath[1024];
    int wn = MultiByteToWideChar(CP_UTF8, 0, buf, -1, wpath, 1024);
    if (wn <= 0) return 0;
    WIN32_FILE_ATTRIBUTE_DATA fad;
    if (!GetFileAttributesExW(wpath, GetFileExInfoStandard, &fad)) return 0;
    ULARGE_INTEGER u;
    u.LowPart = fad.ftLastWriteTime.dwLowDateTime;
    u.HighPart = fad.ftLastWriteTime.dwHighDateTime;
    return (uint64_t)(u.QuadPart / 10000ULL);
}

void camg_open_path(const uint8_t* path, uint64_t len) {
    char buf[1024];
    if (!path || len == 0 || len >= sizeof(buf)) return;
    memcpy(buf, path, (size_t)len);
    buf[len] = '\0';
    wchar_t wpath[1024];
    if (MultiByteToWideChar(CP_UTF8, 0, buf, -1, wpath, 1024) > 0) {
        ShellExecuteW(NULL, L"open", wpath, NULL, NULL, SW_SHOWNORMAL);
    }
}

void camg_copy_clipboard(const uint8_t* text, uint64_t len) {
    if (!text || len == 0) return;
    if (!OpenClipboard(NULL)) return;
    EmptyClipboard();
    HGLOBAL hg = GlobalAlloc(GMEM_MOVEABLE, (SIZE_T)(len + 1));
    if (hg) {
        char* p = (char*)GlobalLock(hg);
        if (p) {
            memcpy(p, text, (size_t)len);
            p[len] = '\0';
            GlobalUnlock(hg);
            SetClipboardData(CF_TEXT, hg);
        }
    }
    CloseClipboard();
}

int32_t camg_dialog_save(const uint8_t* filter, uint64_t flen, const uint8_t* def_name, uint64_t dlen, uint8_t* out, uint64_t cap) {
    wchar_t wfilter[512];
    memset(wfilter, 0, sizeof(wfilter));
    if (filter && flen > 0 && flen < 250) {
        char fb[256];
        memcpy(fb, filter, (size_t)flen);
        fb[flen] = '\0';
        int n = MultiByteToWideChar(CP_UTF8, 0, fb, -1, wfilter, 250);
        for (int i = 0; i < n; i++) {
            if (wfilter[i] == L'|') wfilter[i] = L'\0';
        }
    }
    wchar_t wfile[1024];
    memset(wfile, 0, sizeof(wfile));
    if (def_name && dlen > 0 && dlen < 500) {
        char db[512];
        memcpy(db, def_name, (size_t)dlen);
        db[dlen] = '\0';
        MultiByteToWideChar(CP_UTF8, 0, db, -1, wfile, 500);
    }
    OPENFILENAMEW ofn;
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.lpstrFilter = wfilter[0] ? wfilter : L"All Files\0*.*\0";
    ofn.lpstrFile = wfile;
    ofn.nMaxFile = 1024;
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
    if (!GetSaveFileNameW(&ofn)) return 0;
    return (int32_t)WideCharToMultiByte(CP_UTF8, 0, wfile, -1, (char*)out, (int)cap, NULL, NULL) - 1;
}

int32_t camg_dialog_open(const uint8_t* filter, uint64_t flen, uint8_t* out, uint64_t cap) {
    wchar_t wfilter[512];
    memset(wfilter, 0, sizeof(wfilter));
    if (filter && flen > 0 && flen < 250) {
        char fb[256];
        memcpy(fb, filter, (size_t)flen);
        fb[flen] = '\0';
        int n = MultiByteToWideChar(CP_UTF8, 0, fb, -1, wfilter, 250);
        for (int i = 0; i < n; i++) {
            if (wfilter[i] == L'|') wfilter[i] = L'\0';
        }
    }
    wchar_t wfile[1024];
    memset(wfile, 0, sizeof(wfile));
    OPENFILENAMEW ofn;
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.lpstrFilter = wfilter[0] ? wfilter : L"All Files\0*.*\0";
    ofn.lpstrFile = wfile;
    ofn.nMaxFile = 1024;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (!GetOpenFileNameW(&ofn)) return 0;
    return (int32_t)WideCharToMultiByte(CP_UTF8, 0, wfile, -1, (char*)out, (int)cap, NULL, NULL) - 1;
}

// ---------------------------------------------------------------------------
// 2. Direct3D 11 Hardware GPU 2D Motion Graphics Renderer (HLSL 5.0)
// ---------------------------------------------------------------------------
typedef struct {
    float kind;
    float x, y, w, h;
    float rot, opacity, glow;
    float r, g, b, a;
    float r2, g2, b2, extra;
} CamgGpuLayer; // 64 bytes (16 floats)

static ID3D11Device* g_dev = NULL;
static ID3D11DeviceContext* g_ctx = NULL;
static ID3D11VertexShader* g_vs_full = NULL;
static ID3D11PixelShader* g_ps_bg = NULL;
static ID3D11VertexShader* g_vs_layer = NULL;
static ID3D11PixelShader* g_ps_layer = NULL;
static ID3D11Buffer* g_cb_frame = NULL;
static ID3D11Buffer* g_layer_buf = NULL;
static ID3D11ShaderResourceView* g_layer_srv = NULL;
static ID3D11BlendState* g_bs_alpha = NULL;
static ID3D11RasterizerState* g_rs_none = NULL;
static uint32_t g_layer_cap = 0;

static ID3D11Texture2D* g_rt_tex = NULL;
static ID3D11RenderTargetView* g_rt_rtv = NULL;
static ID3D11Texture2D* g_stage_tex = NULL;
static uint32_t g_rt_w = 0;
static uint32_t g_rt_h = 0;

static int g_gpu_tried = 0;
static int g_gpu_ready = 0;
static char g_gpu_name[128] = "CPU Only";
static uint64_t g_gpu_vram = 0;
static CRITICAL_SECTION g_gpu_cs;
static INIT_ONCE g_gpu_once = INIT_ONCE_STATIC_INIT;

static BOOL CALLBACK init_gpu_cs(PINIT_ONCE o, PVOID p, PVOID* c) {
    (void)o; (void)p; (void)c;
    InitializeCriticalSection(&g_gpu_cs);
    return TRUE;
}

typedef struct {
    float res_w, res_h, time_s, bg_style;
    float bg0[4];
    float bg1[4];
    float accent[4];
    float vignette, pad0, pad1, pad2;
} CamgCbFrame;

static const char* g_hlsl_bg =
"cbuffer FrameCB : register(b0) {\n"
"    float4 uResTimeBg;\n"   // w, h, time, bg_style
"    float4 uBg0;\n"
"    float4 uBg1;\n"
"    float4 uAccent;\n"
"    float4 uMisc;\n"        // vignette, pad...
"};\n"
"struct VSOut { float4 pos : SV_POSITION; float2 uv : TEXCOORD0; };\n"
"VSOut vs_main(uint vid : SV_VertexID) {\n"
"    VSOut o;\n"
"    float2 p = float2((vid == 1) ? 3.0 : -1.0, (vid == 2) ? -3.0 : 1.0);\n"
"    o.pos = float4(p, 0.0, 1.0);\n"
"    o.uv = float2(p.x * 0.5 + 0.5, 0.5 - p.y * 0.5);\n"
"    return o;\n"
"}\n"
"float hash21(float2 p) {\n"
"    p = frac(p * float2(123.34, 456.21));\n"
"    p += dot(p, p + 45.32);\n"
"    return frac(p.x * p.y);\n"
"}\n"
"float4 ps_bg(VSOut inp) : SV_TARGET {\n"
"    float2 uv = inp.uv;\n"
"    float t = uResTimeBg.z;\n"
"    int style = (int)(uResTimeBg.w + 0.5);\n"
"    float asp = uResTimeBg.x / max(uResTimeBg.y, 1.0);\n"
"    float2 p = (uv - 0.5) * float2(asp, 1.0);\n"
"    float3 col = lerp(uBg0.rgb, uBg1.rgb, saturate(uv.y * 0.85 + uv.x * 0.25));\n"
"    if (style == 1) {\n" // Aurora
"        float w1 = sin(uv.x * 5.0 + t * 1.1 + sin(uv.y * 3.0 - t * 0.7)) * 0.5 + 0.5;\n"
"        float w2 = cos(uv.x * 3.7 - t * 0.8 + uv.y * 4.5) * 0.5 + 0.5;\n"
"        float band1 = smoothstep(0.55, 0.0, abs(uv.y - (0.35 + 0.16 * sin(uv.x * 4.0 + t))));\n"
"        float band2 = smoothstep(0.55, 0.0, abs(uv.y - (0.62 + 0.14 * cos(uv.x * 3.2 - t * 0.9))));\n"
"        col += uAccent.rgb * band1 * (0.28 + 0.22 * w1);\n"
"        col += lerp(uBg1.rgb, float3(0.25, 0.95, 0.85), 0.5) * band2 * (0.22 + 0.20 * w2);\n"
"    } else if (style == 2) {\n" // Starfield
"        col = lerp(uBg0.rgb * 0.65, uBg1.rgb * 0.8, uv.y);\n"
"        for (int layer = 0; layer < 2; layer++) {\n"
"            float sc = (layer == 0) ? 14.0 : 24.0;\n"
"            float2 g = uv * float2(asp, 1.0) * sc + float2(t * (0.18 + layer * 0.14), t * 0.06);\n"
"            float2 id = floor(g);\n"
"            float2 f = frac(g) - 0.5;\n"
"            float h = hash21(id + layer * 37.0);\n"
"            float2 off = (float2(h, hash21(id + 91.7)) - 0.5) * 0.65;\n"
"            float d = length(f - off);\n"
"            float tw = 0.55 + 0.45 * sin(t * (2.5 + h * 4.0) + h * 20.0);\n"
"            float star = smoothstep(0.11, 0.015, d) * tw * step(0.58, h);\n"
"            col += lerp(float3(1.0, 0.96, 0.88), uAccent.rgb, h * 0.45) * star * 1.15;\n"
"        }\n"
"    } else if (style == 3) {\n" // Waves
"        for (int i = 0; i < 4; i++) {\n"
"            float fi = (float)i;\n"
"            float wy = 0.28 + fi * 0.18 + 0.06 * sin(uv.x * (5.0 + fi) + t * (1.2 + fi * 0.35) + fi);\n"
"            float mask = smoothstep(0.015, -0.015, uv.y - wy);\n"
"            float3 wc = lerp(uBg0.rgb, uAccent.rgb, (fi + 1.0) / 5.0);\n"
"            col = lerp(col, wc, mask * 0.35);\n"
"            float line_g = exp(-abs(uv.y - wy) * 80.0);\n"
"            col += uAccent.rgb * line_g * 0.28;\n"
"        }\n"
"    } else if (style == 4) {\n" // Retro Grid
"        float2 gp = uv * float2(asp, 1.0) * 10.0 + float2(t * 0.4, t * 0.4);\n"
"        float2 gf = abs(frac(gp - 0.5) - 0.5) / 0.045;\n"
"        float gl = 1.0 - min(min(gf.x, gf.y), 1.0);\n"
"        col += uAccent.rgb * gl * 0.24;\n"
"        float glow = exp(-length(p) * 1.9);\n"
"        col += uAccent.rgb * glow * 0.22;\n"
"    } else if (style == 5) {\n" // Solid
"        col = uBg0.rgb;\n"
"    } else if (style == 6) {\n" // Enterprise Editorial: matte obsidian + subtle micro-grid + cinema light sweep + fine film grain
"        float dist = length(p * float2(0.85, 1.15));\n"
"        col = lerp(uBg1.rgb, uBg0.rgb, saturate(dist * 1.18));\n"
"        // Ultra-subtle architectural hairline grid\n"
"        float2 gp = uv * float2(asp, 1.0) * 14.0;\n"
"        float2 gf = abs(frac(gp - 0.5) - 0.5) * 14.0;\n"
"        float gl = (1.0 - smoothstep(0.012, 0.032, min(gf.x, gf.y))) * 0.032;\n"
"        col += float3(1.0, 1.0, 1.0) * gl * (1.0 - saturate(dist * 0.9));\n"
"        // Subtle moving cinema light sheen overlay\n"
"        float sweep_pos = frac(t * 0.16) * 2.8 - 0.9;\n"
"        float diag = (uv.x * 0.85 + uv.y * 0.35) - sweep_pos;\n"
"        float sheen = exp(-diag * diag * 16.0) * 0.045;\n"
"        col += lerp(float3(1.0, 1.0, 1.0), uAccent.rgb, 0.25) * sheen;\n"
"        // Subtle top-center ambient accent haze\n"
"        float haze = exp(-dot(p - float2(0.0, -0.45), p - float2(0.0, -0.45)) * 2.2) * 0.10;\n"
"        col += uAccent.rgb * haze;\n"
"        // Fine analog film grain (eliminates banding, adds cinema polish)\n"
"        float gr = (hash21(uv * uResTimeBg.xy + frac(t * 7.3) * 100.0) - 0.5) * 0.022;\n"
"        col += gr;\n"
"    } else if (style == 7) {\n" // Warm bone-parchment paper with subtle organic grain (editorial print / risograph feel!)
"        float dist = length(p * float2(0.8, 1.0));\n"
"        col = lerp(uBg0.rgb, uBg1.rgb, saturate(dist * 0.55));\n"
"        float g1 = hash21(floor(uv * uResTimeBg.xy * 0.5) + 13.7) - 0.5;\n"
"        float g2 = hash21(uv * uResTimeBg.xy + 41.3) - 0.5;\n"
"        col += (g1 * 0.018 + g2 * 0.012);\n"
"        // Very subtle horizontal paper fiber hint\n"
"        float fib = sin(uv.y * 520.0 + sin(uv.x * 24.0) * 1.5) * 0.004;\n"
"        col += fib;\n"
"    } else {\n" // Gradient + subtle breathing orbs
"        float2 o1 = float2(-0.35 * asp + 0.15 * cos(t * 0.7), -0.18 + 0.12 * sin(t * 0.9));\n"
"        float2 o2 = float2( 0.32 * asp + 0.12 * sin(t * 0.6),  0.22 + 0.10 * cos(t * 0.8));\n"
"        col += uAccent.rgb * exp(-dot(p - o1, p - o1) * 2.2) * 0.28;\n"
"        col += uBg1.rgb * exp(-dot(p - o2, p - o2) * 2.4) * 0.25;\n"
"    }\n"
"    float vig = 1.0 - uMisc.x * dot(p, p) * 0.65;\n"
"    col *= saturate(vig);\n"
"    return float4(saturate(col), 1.0);\n"
"}\n";

static const char* g_hlsl_layer =
"cbuffer FrameCB : register(b0) {\n"
"    float4 uResTimeBg;\n"
"    float4 uBg0;\n"
"    float4 uBg1;\n"
"    float4 uAccent;\n"
"    float4 uMisc;\n"
"};\n"
"struct GpuLayer {\n"
"    float4 a;\n" // kind, x, y, w
"    float4 b;\n" // h, rot, opacity, glow
"    float4 c;\n" // r, g, b, a
"    float4 d;\n" // r2, g2, b2, extra
"};\n"
"StructuredBuffer<GpuLayer> gLayers : register(t0);\n"
"struct VSOut {\n"
"    float4 pos : SV_POSITION;\n"
"    float2 lp  : TEXCOORD0;\n" // local coords in layer height units
"    nointerpolation uint idx : TEXCOORD1;\n"
"};\n"
"VSOut vs_layer(uint vid : SV_VertexID, uint iid : SV_InstanceID) {\n"
"    GpuLayer L = gLayers[iid];\n"
"    float2 corners[6] = {\n"
"        float2(-1,-1), float2(1,-1), float2(1,1),\n"
"        float2(-1,-1), float2(1,1),  float2(-1,1)\n"
"    };\n"
"    float2 c = corners[vid];\n"
"    float asp = uResTimeBg.x / max(uResTimeBg.y, 1.0);\n"
"    float pad = max(L.b.w * 0.30 + 0.04, 0.04);\n"
"    float hw = max(L.a.w, 0.0008) + pad;\n"
"    float hh = max(L.b.x, 0.0008) + pad;\n"
"    float2 lp = c * float2(hw, hh);\n"
"    float cs = cos(L.b.y); float sn = sin(L.b.y);\n"
"    float2 rp = float2(lp.x * cs - lp.y * sn, lp.x * sn + lp.y * cs);\n"
"    float2 screen_uv = float2(L.a.y + rp.x / asp, L.a.z + rp.y);\n"
"    VSOut o;\n"
"    o.pos = float4(screen_uv.x * 2.0 - 1.0, 1.0 - screen_uv.y * 2.0, 0.0, 1.0);\n"
"    o.lp = lp;\n"
"    o.idx = iid;\n"
"    return o;\n"
"}\n"
"float sdRoundBox(float2 p, float2 b, float r) {\n"
"    float2 q = abs(p) - b + r;\n"
"    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;\n"
"}\n"
"float sdStar5(float2 p, float r, float rf) {\n"
"    const float2 k1 = float2(0.809016994375, -0.587785252292);\n"
"    const float2 k2 = float2(-k1.x, k1.y);\n"
"    p.x = abs(p.x);\n"
"    p -= 2.0 * max(dot(k1, p), 0.0) * k1;\n"
"    p -= 2.0 * max(dot(k2, p), 0.0) * k2;\n"
"    p.x = abs(p.x);\n"
"    p.y -= r;\n"
"    float2 ba = rf * float2(-k1.y, k1.x) - float2(0.0, 1.0);\n"
"    float h = clamp(dot(p, ba) / dot(ba, ba), 0.0, r);\n"
"    return length(p - ba * h) * sign(p.y * ba.x - p.x * ba.y);\n"
"}\n"
"float dot2(float2 v) { return dot(v, v); }\n"
"float sdHeart(float2 p) {\n"
"    p.y = -p.y + 0.48;\n"
"    p.x = abs(p.x);\n"
"    if (p.y + p.x > 1.0) return sqrt(dot2(p - float2(0.25, 0.75))) - sqrt(2.0) / 4.0;\n"
"    return sqrt(min(dot2(p - float2(0.0, 1.0)), dot2(p - 0.5 * max(p.x + p.y, 0.0)))) * sign(p.x - p.y);\n"
"}\n"
"float sdEquiTri(float2 p, float r) {\n"
"    const float k = sqrt(3.0);\n"
"    p.y = -p.y;\n"
"    p.x = abs(p.x) - r;\n"
"    p.y = p.y + r / k;\n"
"    if (p.x + k * p.y > 0.0) p = float2(p.x - k * p.y, -k * p.x - p.y) / 2.0;\n"
"    p.x -= clamp(p.x, -2.0 * r, 0.0);\n"
"    return -length(p) * sign(p.y);\n"
"}\n"
"float sdDiamond(float2 p, float2 b) {\n"
"    float2 q = abs(p);\n"
"    return (q.x / max(b.x, 1e-4) + q.y / max(b.y, 1e-4) - 1.0) * min(b.x, b.y) * 0.707;\n"
"}\n"
"float4 ps_layer(VSOut inp) : SV_TARGET {\n"
"    GpuLayer L = gLayers[inp.idx];\n"
"    int kind = (int)(L.a.x + 0.5);\n"
"    float2 p = inp.lp;\n"
"    float hw = max(L.a.w, 0.0008);\n"
"    float hh = max(L.b.x, 0.0008);\n"
"    float op = saturate(L.b.z);\n"
"    float glow = max(L.b.w, 0.0);\n"
"    float extra = L.d.w;\n"
"    float aa = max(1.5 / max(uResTimeBg.y, 1.0), 0.0012);\n"
"    float d = 10.0;\n"
"    float grad = saturate(0.5 - p.y / (2.0 * hh));\n"
"    float3 base_col = lerp(L.c.rgb, L.d.rgb, grad * 0.55);\n"
"    float t = uResTimeBg.z;\n"
"    if (kind == 0) {\n" // Circle / Ball
"        d = length(p) - min(hw, hh);\n"
"        float spec = exp(-dot(p - float2(-hw * 0.30, -hh * 0.32), p - float2(-hw * 0.30, -hh * 0.32)) / max(hw * hh * 0.14, 1e-4));\n"
"        base_col = saturate(base_col + float3(0.45, 0.45, 0.50) * spec * 0.65);\n"
"    } else if (kind == 1) {\n" // Rounded Rect / Clean Card / Hairline Rule
"        float rad = clamp(extra, 0.0, min(hw, hh) * 0.95);\n"
"        d = sdRoundBox(p, float2(hw, hh), rad);\n"
"        if (glow <= 0.18) {\n"
"            // Enterprise crisp 1px hairline border highlight (no cheesy glow!)\n"
"            float bpx = max(1.2 / max(uResTimeBg.y, 1.0), 0.0014);\n"
"            float edge = smoothstep(bpx * 1.4, 0.0, abs(d + bpx * 0.5));\n"
"            base_col = lerp(L.c.rgb, L.d.rgb, saturate(edge * 0.95));\n"
"        } else {\n"
"            float rim = smoothstep(0.012, 0.0, abs(d + 0.004));\n"
"            base_col = saturate(base_col + 0.14 * rim);\n"
"        }\n"
"    } else if (kind == 2) {\n" // 5-Point Star
"        d = sdStar5(p, min(hw, hh) * 0.96, 0.46);\n"
"    } else if (kind == 3) {\n" // Heart
"        float sc = max(min(hw, hh) * 1.65, 0.01);\n"
"        d = sdHeart(p / sc) * sc;\n"
"    } else if (kind == 4) {\n" // Neon Ring
"        float th = max(extra, 0.012);\n"
"        d = abs(length(p) - min(hw, hh)) - th;\n"
"    } else if (kind == 5) {\n" // Triangle
"        d = sdEquiTri(p + float2(0.0, hh * 0.10), min(hw, hh) * 0.88);\n"
"    } else if (kind == 6) {\n" // Diamond / Gem
"        d = sdDiamond(p, float2(hw, hh));\n"
"        float facet = step(0.0, p.x * p.y) * 0.10;\n"
"        base_col = saturate(base_col + facet);\n"
"    } else if (kind == 8) {\n" // Sparkle Burst Particles
"        float acc = 0.0;\n"
"        float3 scol = base_col;\n"
"        float seed = extra;\n"
"        for (int i = 0; i < 14; i++) {\n"
"            float fi = (float)i;\n"
"            float ang = fi * 2.39996 + seed * 1.7 + t * 0.7;\n"
"            float ph = frac(t * 0.75 + fi * 0.13 + seed * 0.07);\n"
"            float dist = ph * min(hw, hh) * 1.05;\n"
"            float2 sp = float2(cos(ang), sin(ang)) * dist;\n"
"            float pr = max(0.005, (1.0 - ph) * min(hw, hh) * 0.068);\n"
"            float sd = length(p - sp) - pr;\n"
"            float f = smoothstep(aa, -aa, sd) * (1.0 - ph * 0.65);\n"
"            float g = exp(-max(sd, 0.0) * 48.0) * (0.28 + glow * 0.45) * (1.0 - ph * 0.85);\n"
"            float w = saturate(f + g);\n"
"            if (w > acc) { acc = w; scol = (i % 2 == 0) ? L.c.rgb : L.d.rgb; }\n"
"        }\n"
"        float out_a = saturate(acc * op * L.c.a);\n"
"        if (out_a <= 0.002) discard;\n"
"        return float4(scol, out_a);\n"
"    } else if (kind == 9) {\n" // Animated Sine Wave Ribbon
"        float th = max(extra, 0.014);\n"
"        float wy = sin((p.x / max(hw, 0.01)) * 4.5 + t * 4.2) * hh * 0.45;\n"
"        d = abs(p.y - wy) - th;\n"
"        float cap = abs(p.x) - hw;\n"
"        d = max(d, cap);\n"
"    } else if (kind == 10) {\n" // Ink-Outlined 2.5D Tactile Mosaic Block (editorial flat illustration style!)
"        int var = (int)(extra + 0.5);\n"
"        float ink_w = max(2.2 / max(uResTimeBg.y, 1.0), 0.0028);\n"
"        float3 ink_col = float3(0.114, 0.055, 0.071);\n" // #1d0e12 deep dried-blood ink!
"        float3 face_col = L.c.rgb;\n"
"        float3 inner_col = L.d.rgb;\n"
"        float3 side_col = face_col * 0.72;\n"
"        float depth = (var == 4) ? 0.0 : clamp(min(hw, hh) * 0.14, 0.010, 0.022);\n"
"        float fhw = max(hw - depth * 0.5, 0.002);\n"
"        float fhh = max(hh - depth * 0.5, 0.002);\n"
"        float2 fp = p + float2(depth * 0.5, depth * 0.5);\n"
"        float2 sp = p - float2(depth * 0.5, depth * 0.5);\n"
"        float d_front = max(abs(fp.x) - fhw, abs(fp.y) - fhh);\n"
"        float d_back  = max(abs(sp.x) - fhw, abs(sp.y) - fhh);\n"
"        float d_all = (depth > 0.001) ? min(d_front, d_back) : d_front;\n"
"        if (depth > 0.001) {\n"
"            // Clean exact 2.5D bottom-right oblique extrusion connecting front & back corners\n"
"            float tr_cut = (p.x - fhw) + (p.y + fhh);\n"
"            float d_ext = max(max(fp.x - fhw - depth, fp.y - fhh - depth), max(-fp.x - fhw, -fp.y - fhh));\n"
"            float cut_tr = (fp.x - fhw) - (fp.y + fhh);\n"
"            float cut_bl = (fp.y - fhh) - (fp.x + fhw);\n"
"            d_all = min(d_front, max(d_ext, max(cut_tr, cut_bl)));\n"
"        }\n"
"        float cov_all = smoothstep(aa, -aa, d_all);\n"
"        float cov_front = smoothstep(aa, -aa, d_front);\n"
"        if (cov_all <= 0.002) discard;\n"
"        float3 out_rgb = side_col;\n"
"        // Side extrusion fill + ink border\n"
"        if (d_front > 0.0) {\n"
"            float seam = smoothstep(ink_w * 0.6, ink_w * 0.1, abs(d_all));\n"
"            float diag1 = abs((p.x - fhw) - (p.y + fhh)) < ink_w * 0.7 ? 1.0 : 0.0;\n"
"            float diag2 = abs((p.x + fhw) - (p.y - fhh)) < ink_w * 0.7 ? 1.0 : 0.0;\n"
"            out_rgb = side_col;\n"
"            // Crisp right vs bottom bevel tint\n"
"            if (fp.x > fhw && fp.y < fhh) out_rgb = face_col * 0.80;\n"
"            else out_rgb = face_col * 0.62;\n"
"            if (abs(fp.x - fhw - (fp.y - fhh)) < ink_w * 0.85 && fp.x > fhw - ink_w && fp.y > fhh - ink_w) out_rgb = ink_col;\n"
"            out_rgb = lerp(out_rgb, ink_col, seam);\n"
"        }\n"
"        if (cov_front > 0.01) {\n"
"            float3 fc = face_col;\n"
"            if (var == 1) {\n" // Recessed inner frame tile!
"                float inset = min(fhw, fhh) * 0.30;\n"
"                float d_in = max(abs(fp.x) - (fhw - inset), abs(fp.y) - (fhh - inset));\n"
"                if (d_in < 0.0) {\n"
"                    fc = inner_col;\n"
"                    // Subtle inner top-left cast shadow\n"
"                    if (fp.x < -(fhw - inset) + inset * 0.25 || fp.y < -(fhh - inset) + inset * 0.25) fc *= 0.88;\n"
"                }\n"
"                float rline = smoothstep(ink_w * 0.65, ink_w * 0.15, abs(d_in));\n"
"                fc = lerp(fc, ink_col, rline);\n"
"                // Subtle corner miter lines\n"
"                float mx = abs(abs(fp.x) - (fhw - inset * 0.5));\n"
"                if (abs(abs(fp.x) - abs(fp.y)) < ink_w * 0.7 && d_in > 0.0 && fhw == fhh) {\n"
"                    fc = lerp(fc, ink_col, 0.75);\n"
"                }\n"
"            } else if (var == 2) {\n" // Nested concentric squares!
"                float s1 = min(fhw, fhh);\n"
"                for (int k = 1; k <= 3; k++) {\n"
"                    float fk = (float)k * 0.24;\n"
"                    float d_k = max(abs(fp.x) - s1 * (1.0 - fk), abs(fp.y) - s1 * (1.0 - fk));\n"
"                    if (d_k < 0.0 && k == 2) fc = inner_col;\n"
"                    else if (d_k < 0.0 && k == 1) fc = face_col * 0.86;\n"
"                    else if (d_k < 0.0 && k == 3) fc = face_col * 0.94;\n"
"                    float lk = smoothstep(ink_w * 0.65, ink_w * 0.15, abs(d_k));\n"
"                    fc = lerp(fc, ink_col, lk);\n"
"                }\n"
"            } else if (var == 3) {\n" // Corner L-inset architectural detail tile!
"                float m = min(fhw, fhh) * 0.22;\n"
"                float hl = (abs(fp.y + fhh - m) < ink_w * 0.45) && (fp.x > -fhw + m) && (fp.x < fhw - m) ? 1.0 : 0.0;\n"
"                float vl = (abs(fp.x + fhw - m) < ink_w * 0.45) && (fp.y > -fhh + m) && (fp.y < fhh - m) ? 1.0 : 0.0;\n"
"                float sq = (fp.x > fhw - m * 2.1) && (fp.y > fhh - m * 2.1) && (fp.x < fhw) && (fp.y < fhh) ? 1.0 : 0.0;\n"
"                if (sq > 0.5) {\n"
"                    fc = inner_col;\n"
"                    float bsq = max(abs(fp.x - (fhw - m * 1.05)) - m * 1.05, abs(fp.y - (fhh - m * 1.05)) - m * 1.05);\n"
"                    fc = lerp(fc, ink_col, smoothstep(ink_w * 0.6, ink_w * 0.1, abs(bsq)));\n"
"                }\n"
"                fc = lerp(fc, ink_col, max(hl, vl));\n"
"            }\n"
"            float front_ink = smoothstep(ink_w * 0.65, ink_w * 0.15, abs(d_front));\n"
"            fc = lerp(fc, ink_col, front_ink);\n"
"            out_rgb = lerp(out_rgb, fc, cov_front);\n"
"        }\n"
"        return float4(out_rgb, saturate(cov_all * op * L.c.a));\n"
"    } else if (kind == 11) {\n" // Crisp 4-dash dotted crosshair sparkle (+)
"        float ink_w = max(2.1 / max(uResTimeBg.y, 1.0), 0.0026);\n"
"        float r = min(hw, hh);\n"
"        float gap = r * 0.24;\n"
"        float dh = (abs(p.y) < ink_w * 0.52) && (abs(p.x) > gap) && (abs(p.x) < r) ? 1.0 : 0.0;\n"
"        float dv = (abs(p.x) < ink_w * 0.52) && (abs(p.y) > gap) && (abs(p.y) < r) ? 1.0 : 0.0;\n"
"        float a = max(dh, dv) * op * L.c.a;\n"
"        if (a <= 0.01) discard;\n"
"        return float4(L.c.rgb, a);\n"
"    } else {\n"
"        discard;\n"
"    }\n"
"    float fill = smoothstep(aa, -aa, d);\n"
"    float halo = (glow > 0.20) ? exp(-max(d, 0.0) * lerp(26.0, 9.0, saturate(glow))) * glow * 0.55 : 0.0;\n"
"    float alpha = saturate((fill + halo) * op * L.c.a);\n"
"    if (alpha <= 0.002) discard;\n"
"    float3 final_col = (glow > 0.20) ? lerp(L.d.rgb, base_col, saturate(fill)) : base_col;\n"
"    final_col = saturate(final_col + halo * 0.22 * L.c.rgb);\n"
"    return float4(final_col, alpha);\n"
"}\n";

static int ensure_gpu_layer_buf(uint32_t count) {
    if (g_layer_cap >= count && g_layer_buf && g_layer_srv) return 0;
    if (g_layer_srv) { ID3D11ShaderResourceView_Release(g_layer_srv); g_layer_srv = NULL; }
    if (g_layer_buf) { ID3D11Buffer_Release(g_layer_buf); g_layer_buf = NULL; }
    uint32_t cap = count < 128u ? 128u : count * 2u;
    D3D11_BUFFER_DESC bd;
    memset(&bd, 0, sizeof(bd));
    bd.ByteWidth = cap * sizeof(CamgGpuLayer);
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    bd.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
    bd.StructureByteStride = sizeof(CamgGpuLayer);
    if (FAILED(ID3D11Device_CreateBuffer(g_dev, &bd, NULL, &g_layer_buf))) return -1;
    if (FAILED(ID3D11Device_CreateShaderResourceView(g_dev, (ID3D11Resource*)g_layer_buf, NULL, &g_layer_srv))) return -1;
    g_layer_cap = cap;
    return 0;
}

static int ensure_gpu_rt(uint32_t w, uint32_t h) {
    if (g_rt_w == w && g_rt_h == h && g_rt_tex && g_rt_rtv && g_stage_tex) return 0;
    if (g_rt_rtv) { ID3D11RenderTargetView_Release(g_rt_rtv); g_rt_rtv = NULL; }
    if (g_rt_tex) { ID3D11Texture2D_Release(g_rt_tex); g_rt_tex = NULL; }
    if (g_stage_tex) { ID3D11Texture2D_Release(g_stage_tex); g_stage_tex = NULL; }

    D3D11_TEXTURE2D_DESC td;
    memset(&td, 0, sizeof(td));
    td.Width = w;
    td.Height = h;
    td.MipLevels = 1;
    td.ArraySize = 1;
    td.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DEFAULT;
    td.BindFlags = D3D11_BIND_RENDER_TARGET;
    if (FAILED(ID3D11Device_CreateTexture2D(g_dev, &td, NULL, &g_rt_tex))) return -1;
    if (FAILED(ID3D11Device_CreateRenderTargetView(g_dev, (ID3D11Resource*)g_rt_tex, NULL, &g_rt_rtv))) return -1;

    td.Usage = D3D11_USAGE_STAGING;
    td.BindFlags = 0;
    td.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    if (FAILED(ID3D11Device_CreateTexture2D(g_dev, &td, NULL, &g_stage_tex))) return -1;

    g_rt_w = w;
    g_rt_h = h;
    return 0;
}

static const GUID kIID_IDXGIFactory1 = {
    0x770aae78, 0xf26f, 0x4dba, { 0xa8, 0x29, 0x25, 0x3c, 0x83, 0xd1, 0xb3, 0x87 }
};

static void init_gpu_locked(void) {
    if (g_gpu_tried) return;
    g_gpu_tried = 1;

    IDXGIFactory1* fac = NULL;
    IDXGIAdapter1* best = NULL;
    uint64_t best_vram = 0;
    if (SUCCEEDED(CreateDXGIFactory1(&kIID_IDXGIFactory1, (void**)&fac)) && fac) {
        IDXGIAdapter1* ad = NULL;
        for (UINT i = 0; IDXGIFactory1_EnumAdapters1(fac, i, &ad) != DXGI_ERROR_NOT_FOUND; i++) {
            DXGI_ADAPTER_DESC1 desc;
            if (SUCCEEDED(IDXGIAdapter1_GetDesc1(ad, &desc))) {
                if (!(desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)) {
                    uint64_t vr = (uint64_t)desc.DedicatedVideoMemory;
                    if (!best || vr > best_vram) {
                        if (best) IDXGIAdapter1_Release(best);
                        best = ad;
                        best_vram = vr;
                        WideCharToMultiByte(CP_UTF8, 0, desc.Description, -1, g_gpu_name, sizeof(g_gpu_name), NULL, NULL);
                        g_gpu_vram = vr;
                        continue;
                    }
                }
            }
            IDXGIAdapter1_Release(ad);
        }
        IDXGIFactory1_Release(fac);
    }

    D3D_FEATURE_LEVEL fls[] = { D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1 };
    D3D_FEATURE_LEVEL fl_out;
    HRESULT hr = D3D11CreateDevice(
        (IDXGIAdapter*)best,
        best ? D3D_DRIVER_TYPE_UNKNOWN : D3D_DRIVER_TYPE_HARDWARE,
        NULL, 0, fls, 3, D3D11_SDK_VERSION,
        &g_dev, &fl_out, &g_ctx
    );
    if (best) IDXGIAdapter1_Release(best);
    if (FAILED(hr) || !g_dev || !g_ctx) {
        strcpy(g_gpu_name, "CPU Fallback");
        g_gpu_vram = 0;
        return;
    }

    ID3DBlob *vb = NULL, *pb = NULL, *err = NULL;
    hr = D3DCompile(g_hlsl_bg, strlen(g_hlsl_bg), NULL, NULL, NULL, "vs_main", "vs_5_0", 0, 0, &vb, &err);
    if (FAILED(hr)) { if (err) ID3D10Blob_Release(err); return; }
    ID3D11Device_CreateVertexShader(g_dev, ID3D10Blob_GetBufferPointer(vb), ID3D10Blob_GetBufferSize(vb), NULL, &g_vs_full);
    ID3D10Blob_Release(vb); vb = NULL;

    hr = D3DCompile(g_hlsl_bg, strlen(g_hlsl_bg), NULL, NULL, NULL, "ps_bg", "ps_5_0", 0, 0, &pb, &err);
    if (FAILED(hr)) { if (err) ID3D10Blob_Release(err); return; }
    ID3D11Device_CreatePixelShader(g_dev, ID3D10Blob_GetBufferPointer(pb), ID3D10Blob_GetBufferSize(pb), NULL, &g_ps_bg);
    ID3D10Blob_Release(pb); pb = NULL;

    hr = D3DCompile(g_hlsl_layer, strlen(g_hlsl_layer), NULL, NULL, NULL, "vs_layer", "vs_5_0", 0, 0, &vb, &err);
    if (FAILED(hr)) { if (err) ID3D10Blob_Release(err); return; }
    ID3D11Device_CreateVertexShader(g_dev, ID3D10Blob_GetBufferPointer(vb), ID3D10Blob_GetBufferSize(vb), NULL, &g_vs_layer);
    ID3D10Blob_Release(vb); vb = NULL;

    hr = D3DCompile(g_hlsl_layer, strlen(g_hlsl_layer), NULL, NULL, NULL, "ps_layer", "ps_5_0", 0, 0, &pb, &err);
    if (FAILED(hr)) { if (err) ID3D10Blob_Release(err); return; }
    ID3D11Device_CreatePixelShader(g_dev, ID3D10Blob_GetBufferPointer(pb), ID3D10Blob_GetBufferSize(pb), NULL, &g_ps_layer);
    ID3D10Blob_Release(pb); pb = NULL;

    D3D11_BUFFER_DESC cbd;
    memset(&cbd, 0, sizeof(cbd));
    cbd.ByteWidth = sizeof(CamgCbFrame);
    cbd.Usage = D3D11_USAGE_DYNAMIC;
    cbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cbd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    ID3D11Device_CreateBuffer(g_dev, &cbd, NULL, &g_cb_frame);

    D3D11_BLEND_DESC bsd;
    memset(&bsd, 0, sizeof(bsd));
    bsd.RenderTarget[0].BlendEnable = TRUE;
    bsd.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
    bsd.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    bsd.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    bsd.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    bsd.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
    bsd.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    bsd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    ID3D11Device_CreateBlendState(g_dev, &bsd, &g_bs_alpha);

    D3D11_RASTERIZER_DESC rsd;
    memset(&rsd, 0, sizeof(rsd));
    rsd.FillMode = D3D11_FILL_SOLID;
    rsd.CullMode = D3D11_CULL_NONE;
    ID3D11Device_CreateRasterizerState(g_dev, &rsd, &g_rs_none);

    if (ensure_gpu_layer_buf(128) != 0) return;
    g_gpu_ready = 1;
}

int32_t camg_gpu_available(void) {
    InitOnceExecuteOnce(&g_gpu_once, init_gpu_cs, NULL, NULL);
    EnterCriticalSection(&g_gpu_cs);
    init_gpu_locked();
    int32_t ok = g_gpu_ready ? 1 : 0;
    LeaveCriticalSection(&g_gpu_cs);
    return ok;
}

uint64_t camg_gpu_name(uint8_t* out, uint64_t cap) {
    camg_gpu_available();
    size_t n = strlen(g_gpu_name);
    if (!out || cap == 0) return (uint64_t)n;
    if (n > cap) n = (size_t)cap;
    memcpy(out, g_gpu_name, n);
    return (uint64_t)n;
}

uint64_t camg_gpu_vram_bytes(void) {
    camg_gpu_available();
    return g_gpu_vram;
}

// Render background + SDF layers on D3D11 Hardware GPU -> out_bgra (w*h*4 bytes)
// params: [bg_style, time_s, vignette, bg0.r,g,b, bg1.r,g,b, acc.r,g,b] (12 floats)
// layers: count * 16 floats
int32_t camg_gpu_render_bgra(
    uint32_t w, uint32_t h,
    const float* params, uint32_t params_n,
    const float* layers, uint32_t layer_count,
    uint8_t* out_bgra
) {
    if (!out_bgra || w == 0 || h == 0 || !params || params_n < 12) return -1;
    InitOnceExecuteOnce(&g_gpu_once, init_gpu_cs, NULL, NULL);
    EnterCriticalSection(&g_gpu_cs);
    init_gpu_locked();
    if (!g_gpu_ready) {
        LeaveCriticalSection(&g_gpu_cs);
        return -1;
    }
    if (ensure_gpu_rt(w, h) != 0) {
        LeaveCriticalSection(&g_gpu_cs);
        return -2;
    }
    if (layer_count > 0 && ensure_gpu_layer_buf(layer_count) != 0) {
        LeaveCriticalSection(&g_gpu_cs);
        return -3;
    }

    D3D11_MAPPED_SUBRESOURCE ms;
    if (SUCCEEDED(ID3D11DeviceContext_Map(g_ctx, (ID3D11Resource*)g_cb_frame, 0, D3D11_MAP_WRITE_DISCARD, 0, &ms))) {
        CamgCbFrame* cb = (CamgCbFrame*)ms.pData;
        cb->res_w = (float)w;
        cb->res_h = (float)h;
        cb->time_s = params[1];
        cb->bg_style = params[0];
        cb->bg0[0] = params[3]; cb->bg0[1] = params[4]; cb->bg0[2] = params[5]; cb->bg0[3] = 1.0f;
        cb->bg1[0] = params[6]; cb->bg1[1] = params[7]; cb->bg1[2] = params[8]; cb->bg1[3] = 1.0f;
        cb->accent[0] = params[9]; cb->accent[1] = params[10]; cb->accent[2] = params[11]; cb->accent[3] = 1.0f;
        cb->vignette = params[2];
        cb->pad0 = cb->pad1 = cb->pad2 = 0.0f;
        ID3D11DeviceContext_Unmap(g_ctx, (ID3D11Resource*)g_cb_frame, 0);
    }

    if (layer_count > 0 && layers) {
        if (SUCCEEDED(ID3D11DeviceContext_Map(g_ctx, (ID3D11Resource*)g_layer_buf, 0, D3D11_MAP_WRITE_DISCARD, 0, &ms))) {
            memcpy(ms.pData, layers, (size_t)layer_count * sizeof(CamgGpuLayer));
            ID3D11DeviceContext_Unmap(g_ctx, (ID3D11Resource*)g_layer_buf, 0);
        }
    }

    D3D11_VIEWPORT vp;
    vp.TopLeftX = 0.0f; vp.TopLeftY = 0.0f;
    vp.Width = (float)w; vp.Height = (float)h;
    vp.MinDepth = 0.0f; vp.MaxDepth = 1.0f;
    ID3D11DeviceContext_RSSetViewports(g_ctx, 1, &vp);
    ID3D11DeviceContext_RSSetState(g_ctx, g_rs_none);
    ID3D11DeviceContext_OMSetRenderTargets(g_ctx, 1, &g_rt_rtv, NULL);
    ID3D11DeviceContext_OMSetBlendState(g_ctx, NULL, NULL, 0xffffffff);
    ID3D11DeviceContext_IASetPrimitiveTopology(g_ctx, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11DeviceContext_IASetInputLayout(g_ctx, NULL);

    // Pass 1: Animated background shader
    ID3D11DeviceContext_VSSetShader(g_ctx, g_vs_full, NULL, 0);
    ID3D11DeviceContext_PSSetShader(g_ctx, g_ps_bg, NULL, 0);
    ID3D11DeviceContext_PSSetConstantBuffers(g_ctx, 0, 1, &g_cb_frame);
    ID3D11DeviceContext_Draw(g_ctx, 3, 0);

    // Pass 2: Instanced SDF layers with hardware alpha blending
    if (layer_count > 0 && layers) {
        ID3D11DeviceContext_OMSetBlendState(g_ctx, g_bs_alpha, NULL, 0xffffffff);
        ID3D11DeviceContext_VSSetShader(g_ctx, g_vs_layer, NULL, 0);
        ID3D11DeviceContext_PSSetShader(g_ctx, g_ps_layer, NULL, 0);
        ID3D11DeviceContext_VSSetConstantBuffers(g_ctx, 0, 1, &g_cb_frame);
        ID3D11DeviceContext_VSSetShaderResources(g_ctx, 0, 1, &g_layer_srv);
        ID3D11DeviceContext_PSSetShaderResources(g_ctx, 0, 1, &g_layer_srv);
        ID3D11DeviceContext_DrawInstanced(g_ctx, 6, layer_count, 0, 0);
    }

    // Readback to RAM buffer
    ID3D11DeviceContext_CopyResource(g_ctx, (ID3D11Resource*)g_stage_tex, (ID3D11Resource*)g_rt_tex);
    if (SUCCEEDED(ID3D11DeviceContext_Map(g_ctx, (ID3D11Resource*)g_stage_tex, 0, D3D11_MAP_READ, 0, &ms))) {
        const uint8_t* src = (const uint8_t*)ms.pData;
        uint32_t row_bytes = w * 4;
        for (uint32_t y = 0; y < h; y++) {
            memcpy(out_bgra + (size_t)y * row_bytes, src + (size_t)y * ms.RowPitch, row_bytes);
        }
        ID3D11DeviceContext_Unmap(g_ctx, (ID3D11Resource*)g_stage_tex, 0);
        LeaveCriticalSection(&g_gpu_cs);
        return 0;
    }

    LeaveCriticalSection(&g_gpu_cs);
    return -4;
}

// ---------------------------------------------------------------------------
// 3. TrueType Crisp Text Overlay onto BGRA32 buffer (for GPU & Export frames)
// ---------------------------------------------------------------------------
static HDC g_txt_dc = NULL;
static HBITMAP g_txt_bmp = NULL;
static uint8_t* g_txt_bits = NULL;
static uint32_t g_txt_w = 0, g_txt_h = 0;

static void ensure_txt_surface(uint32_t w, uint32_t h) {
    if (g_txt_dc && g_txt_w == w && g_txt_h == h) return;
    if (g_txt_bmp) { DeleteObject(g_txt_bmp); g_txt_bmp = NULL; }
    if (g_txt_dc) { DeleteDC(g_txt_dc); g_txt_dc = NULL; }
    HDC sdc = GetDC(NULL);
    g_txt_dc = CreateCompatibleDC(sdc);
    ReleaseDC(NULL, sdc);
    BITMAPINFO bi;
    memset(&bi, 0, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = (LONG)w;
    bi.bmiHeader.biHeight = -(LONG)h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    g_txt_bmp = CreateDIBSection(g_txt_dc, &bi, DIB_RGB_COLORS, (void**)&g_txt_bits, NULL, 0);
    SelectObject(g_txt_dc, g_txt_bmp);
    g_txt_w = w; g_txt_h = h;
}

// Draw centered anti-aliased TrueType text with soft shadow/glow straight onto BGRA32 frame
void camg_draw_text_bgra(
    uint8_t* bgra, uint32_t w, uint32_t h,
    const uint8_t* text, uint64_t tlen,
    float cx, float cy, float size_px,
    uint8_t r, uint8_t g, uint8_t b, float opacity, float glow
) {
    if (!bgra || !text || tlen == 0 || w == 0 || h == 0 || opacity <= 0.01f) return;
    ensure_txt_surface(w, h);
    if (!g_txt_bits) return;
    memset(g_txt_bits, 0, (size_t)w * h * 4);

    char tb[256];
    size_t cl = tlen < 255 ? (size_t)tlen : 255;
    memcpy(tb, text, cl); tb[cl] = '\0';
    wchar_t wt[256];
    int wn = MultiByteToWideChar(CP_UTF8, 0, tb, -1, wt, 256);
    if (wn <= 1) return;

    int fh = (int)(size_px);
    if (fh < 10) fh = 10;
    if (fh > 260) fh = 260;

    // Clean enterprise typography OR bold ink-outlined retro block typography (glow >= 1.9!)
    int ink_outline = (glow >= 1.9f) ? 1 : 0;
    int weight = ink_outline ? FW_HEAVY : ((glow <= 0.08f) ? FW_NORMAL : (glow <= 0.25f ? FW_SEMIBOLD : FW_BOLD));
    HFONT hf = CreateFontW(
        -fh, 0, 0, 0, weight, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
        ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_SWISS, ink_outline ? L"Consolas" : L"Segoe UI"
    );
    HFONT oldf = (HFONT)SelectObject(g_txt_dc, hf);
    SetBkMode(g_txt_dc, TRANSPARENT);
    SetTextColor(g_txt_dc, RGB(255, 255, 255));

    SIZE sz;
    GetTextExtentPoint32W(g_txt_dc, wt, wn - 1, &sz);
    int tx = (int)(cx - sz.cx * 0.5f);
    int ty = (int)(cy - sz.cy * 0.5f);

    TextOutW(g_txt_dc, tx, ty, wt, wn - 1);
    GdiFlush();
    SelectObject(g_txt_dc, oldf);
    DeleteObject(hf);

    int pad_px = ink_outline ? 8 : 6;
    int x0 = tx - pad_px; if (x0 < 0) x0 = 0;
    int y0 = ty - pad_px; if (y0 < 0) y0 = 0;
    int x1 = tx + sz.cx + pad_px; if (x1 > (int)w) x1 = (int)w;
    int y1 = ty + sz.cy + pad_px; if (y1 > (int)h) y1 = (int)h;

    int op_i = (int)(opacity * 255.0f);
    if (op_i > 255) op_i = 255;

    if (ink_outline) {
        // Solid #1d0e12 ink outline + crisp offset matching the editorial 2.5D art style!
        const int ir = 29, ig = 14, ib = 18;
        int ow = (fh >= 56) ? 3 : 2;
        for (int y = y0; y < y1; y++) {
            for (int x = x0; x < x1; x++) {
                int max_nb = 0;
                for (int dy = -ow; dy <= ow; dy++) {
                    int ny = y + dy;
                    if (ny < 0 || ny >= (int)h) continue;
                    for (int dx = -ow; dx <= ow; dx++) {
                        int nx = x + dx;
                        if (nx < 0 || nx >= (int)w) continue;
                        if (dx * dx + dy * dy <= ow * ow + 1) {
                            int na = g_txt_bits[((size_t)ny * w + nx) * 4 + 1];
                            if (na > max_nb) max_nb = na;
                        }
                    }
                }
                // Slight hard offset shadow bottom-right
                int ox = x - ow, oy = y - ow;
                if (ox >= 0 && oy >= 0 && ox < (int)w && oy < (int)h) {
                    int sa = g_txt_bits[((size_t)oy * w + ox) * 4 + 1];
                    if (sa > max_nb) max_nb = sa;
                }
                if (max_nb > 24) {
                    uint8_t* dst = bgra + ((size_t)y * w + x) * 4;
                    float a = (max_nb * op_i) / 65025.0f;
                    dst[0] = (uint8_t)(dst[0] * (1.0f - a) + ib * a);
                    dst[1] = (uint8_t)(dst[1] * (1.0f - a) + ig * a);
                    dst[2] = (uint8_t)(dst[2] * (1.0f - a) + ir * a);
                    dst[3] = 255;
                }
                int ma = g_txt_bits[((size_t)y * w + x) * 4 + 1];
                if (ma > 0) {
                    uint8_t* dst = bgra + ((size_t)y * w + x) * 4;
                    float a = (ma * op_i) / 65025.0f;
                    dst[0] = (uint8_t)(dst[0] * (1.0f - a) + b * a);
                    dst[1] = (uint8_t)(dst[1] * (1.0f - a) + g * a);
                    dst[2] = (uint8_t)(dst[2] * (1.0f - a) + r * a);
                    dst[3] = 255;
                }
            }
        }
        return;
    }

    int draw_shadow = (glow > 0.35f) ? 1 : 0;

    for (int y = y0; y < y1; y++) {
        for (int x = x0; x < x1; x++) {
            if (draw_shadow) {
                int sx = x - 2, sy = y - 2;
                int sa = 0;
                if (sx >= 0 && sy >= 0 && sx < (int)w && sy < (int)h) {
                    sa = g_txt_bits[((size_t)sy * w + sx) * 4 + 1];
                }
                if (sa > 10) {
                    uint8_t* dst = bgra + ((size_t)y * w + x) * 4;
                    float a = (sa / 255.0f) * opacity * 0.30f;
                    dst[0] = (uint8_t)(dst[0] * (1.0f - a) + b * 0.4f * a);
                    dst[1] = (uint8_t)(dst[1] * (1.0f - a) + g * 0.4f * a);
                    dst[2] = (uint8_t)(dst[2] * (1.0f - a) + r * 0.4f * a);
                }
            }
            int ma = g_txt_bits[((size_t)y * w + x) * 4 + 1];
            if (ma > 0) {
                uint8_t* dst = bgra + ((size_t)y * w + x) * 4;
                float a = (ma * op_i) / 65025.0f;
                dst[0] = (uint8_t)(dst[0] * (1.0f - a) + b * a);
                dst[1] = (uint8_t)(dst[1] * (1.0f - a) + g * a);
                dst[2] = (uint8_t)(dst[2] * (1.0f - a) + r * a);
                dst[3] = 255;
            }
        }
    }
}

// ---------------------------------------------------------------------------
// 4. VirtualAlloc RAM Offload Frame Cache Pool (zero GC, bounded LRU!)
// ---------------------------------------------------------------------------
typedef struct {
    uint8_t* data;
    uint64_t hash;
    uint32_t frame_idx;
    uint32_t w, h;
    uint64_t last_tick;
    int valid;
} CamgRamSlot;

#define CAMG_MAX_RAM_SLOTS 512
static CamgRamSlot g_ram_slots[CAMG_MAX_RAM_SLOTS];
static uint64_t g_ram_budget = 512ULL * 1024ULL * 1024ULL;
static uint64_t g_ram_used = 0;
static uint64_t g_ram_tick = 1;
static uint64_t g_ram_hits = 0;
static uint64_t g_ram_misses = 0;
static uint64_t g_ram_evicts = 0;
static CRITICAL_SECTION g_ram_cs;
static INIT_ONCE g_ram_once = INIT_ONCE_STATIC_INIT;

static BOOL CALLBACK init_ram_cs(PINIT_ONCE o, PVOID p, PVOID* c) {
    (void)o; (void)p; (void)c;
    InitializeCriticalSection(&g_ram_cs);
    memset(g_ram_slots, 0, sizeof(g_ram_slots));
    return TRUE;
}

void camg_ram_set_budget_mb(uint32_t mb) {
    InitOnceExecuteOnce(&g_ram_once, init_ram_cs, NULL, NULL);
    EnterCriticalSection(&g_ram_cs);
    if (mb < 32) mb = 32;
    if (mb > 4096) mb = 4096;
    g_ram_budget = (uint64_t)mb * 1024ULL * 1024ULL;
    LeaveCriticalSection(&g_ram_cs);
}

void camg_ram_clear(void) {
    InitOnceExecuteOnce(&g_ram_once, init_ram_cs, NULL, NULL);
    EnterCriticalSection(&g_ram_cs);
    for (int i = 0; i < CAMG_MAX_RAM_SLOTS; i++) {
        if (g_ram_slots[i].data) {
            VirtualFree(g_ram_slots[i].data, 0, MEM_RELEASE);
            g_ram_slots[i].data = NULL;
        }
        g_ram_slots[i].valid = 0;
        g_ram_slots[i].hash = 0;
    }
    g_ram_used = 0;
    LeaveCriticalSection(&g_ram_cs);
}

static void ram_evict_one_locked(void) {
    int oldest = -1;
    uint64_t min_tick = UINT64_MAX;
    for (int i = 0; i < CAMG_MAX_RAM_SLOTS; i++) {
        if (g_ram_slots[i].valid && g_ram_slots[i].last_tick < min_tick) {
            min_tick = g_ram_slots[i].last_tick;
            oldest = i;
        }
    }
    if (oldest >= 0) {
        uint64_t sz = (uint64_t)g_ram_slots[oldest].w * g_ram_slots[oldest].h * 4ULL;
        if (g_ram_slots[oldest].data) VirtualFree(g_ram_slots[oldest].data, 0, MEM_RELEASE);
        g_ram_slots[oldest].data = NULL;
        g_ram_slots[oldest].valid = 0;
        if (g_ram_used >= sz) g_ram_used -= sz; else g_ram_used = 0;
        g_ram_evicts++;
    }
}

int32_t camg_ram_get(uint64_t hash, uint32_t w, uint32_t h, uint8_t* out_bgra) {
    if (!out_bgra) return 0;
    InitOnceExecuteOnce(&g_ram_once, init_ram_cs, NULL, NULL);
    EnterCriticalSection(&g_ram_cs);
    for (int i = 0; i < CAMG_MAX_RAM_SLOTS; i++) {
        if (g_ram_slots[i].valid && g_ram_slots[i].hash == hash && g_ram_slots[i].w == w && g_ram_slots[i].h == h) {
            memcpy(out_bgra, g_ram_slots[i].data, (size_t)w * h * 4);
            g_ram_slots[i].last_tick = ++g_ram_tick;
            g_ram_hits++;
            LeaveCriticalSection(&g_ram_cs);
            return 1;
        }
    }
    g_ram_misses++;
    LeaveCriticalSection(&g_ram_cs);
    return 0;
}

int32_t camg_ram_has_frame(uint32_t frame_idx, uint64_t hash) {
    InitOnceExecuteOnce(&g_ram_once, init_ram_cs, NULL, NULL);
    EnterCriticalSection(&g_ram_cs);
    for (int i = 0; i < CAMG_MAX_RAM_SLOTS; i++) {
        if (g_ram_slots[i].valid && g_ram_slots[i].frame_idx == frame_idx && g_ram_slots[i].hash == hash) {
            LeaveCriticalSection(&g_ram_cs);
            return 1;
        }
    }
    LeaveCriticalSection(&g_ram_cs);
    return 0;
}

void camg_ram_put(uint64_t hash, uint32_t frame_idx, uint32_t w, uint32_t h, const uint8_t* bgra) {
    if (!bgra || w == 0 || h == 0) return;
    uint64_t sz = (uint64_t)w * h * 4ULL;
    InitOnceExecuteOnce(&g_ram_once, init_ram_cs, NULL, NULL);
    EnterCriticalSection(&g_ram_cs);
    if (sz > g_ram_budget) {
        LeaveCriticalSection(&g_ram_cs);
        return;
    }
    // Replace if same hash exists
    for (int i = 0; i < CAMG_MAX_RAM_SLOTS; i++) {
        if (g_ram_slots[i].valid && g_ram_slots[i].hash == hash && g_ram_slots[i].w == w && g_ram_slots[i].h == h) {
            memcpy(g_ram_slots[i].data, bgra, (size_t)sz);
            g_ram_slots[i].frame_idx = frame_idx;
            g_ram_slots[i].last_tick = ++g_ram_tick;
            LeaveCriticalSection(&g_ram_cs);
            return;
        }
    }
    while (g_ram_used + sz > g_ram_budget) {
        ram_evict_one_locked();
        if (g_ram_used == 0) break;
    }
    int free_i = -1;
    for (int i = 0; i < CAMG_MAX_RAM_SLOTS; i++) {
        if (!g_ram_slots[i].valid) { free_i = i; break; }
    }
    if (free_i < 0) {
        ram_evict_one_locked();
        for (int i = 0; i < CAMG_MAX_RAM_SLOTS; i++) {
            if (!g_ram_slots[i].valid) { free_i = i; break; }
        }
    }
    if (free_i >= 0) {
        uint8_t* mem = (uint8_t*)VirtualAlloc(NULL, (SIZE_T)sz, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        if (mem) {
            memcpy(mem, bgra, (size_t)sz);
            g_ram_slots[free_i].data = mem;
            g_ram_slots[free_i].hash = hash;
            g_ram_slots[free_i].frame_idx = frame_idx;
            g_ram_slots[free_i].w = w;
            g_ram_slots[free_i].h = h;
            g_ram_slots[free_i].last_tick = ++g_ram_tick;
            g_ram_slots[free_i].valid = 1;
            g_ram_used += sz;
        }
    }
    LeaveCriticalSection(&g_ram_cs);
}

// out6: [used_bytes, budget_bytes, slots_used, hits, misses, evicts]
void camg_ram_stats(uint64_t* out6) {
    if (!out6) return;
    InitOnceExecuteOnce(&g_ram_once, init_ram_cs, NULL, NULL);
    EnterCriticalSection(&g_ram_cs);
    uint64_t cnt = 0;
    for (int i = 0; i < CAMG_MAX_RAM_SLOTS; i++) {
        if (g_ram_slots[i].valid) cnt++;
    }
    out6[0] = g_ram_used;
    out6[1] = g_ram_budget;
    out6[2] = cnt;
    out6[3] = g_ram_hits;
    out6[4] = g_ram_misses;
    out6[5] = g_ram_evicts;
    LeaveCriticalSection(&g_ram_cs);
}

// ---------------------------------------------------------------------------
// 5. Fast Native Win32 Studio Window + Double-Buffered ClearType 2D Canvas
// ---------------------------------------------------------------------------
static HWND g_hwnd = NULL;
static HDC g_win_dc = NULL;
static HDC g_mem_dc = NULL;
static HBITMAP g_mem_bmp = NULL;
static uint8_t* g_mem_bits = NULL;
static uint32_t g_win_w = 0, g_win_h = 0;
static int g_win_closed = 0;
static int g_win_cur_x = 0, g_win_cur_y = 0;
static int g_win_lbtn = 0, g_win_rbtn = 0;

// Simple lock-free-style ring queue of UI events for Blood
typedef struct {
    int32_t kind;   // 1=l_down, 2=l_up, 3=move, 4=r_down, 5=r_up, 6=wheel, 7=key, 8=char, 9=dblclick, 10=resize
    int32_t x, y;
    int32_t data;
} CamgEvent;

#define EV_CAP 256
static CamgEvent g_evs[EV_CAP];
static int g_ev_head = 0, g_ev_tail = 0;

static void push_ev(int32_t kind, int32_t x, int32_t y, int32_t data) {
    int next = (g_ev_head + 1) % EV_CAP;
    if (next == g_ev_tail) return;
    g_evs[g_ev_head].kind = kind;
    g_evs[g_ev_head].x = x;
    g_evs[g_ev_head].y = y;
    g_evs[g_ev_head].data = data;
    g_ev_head = next;
}

static LRESULT CALLBACK camg_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_LBUTTONDOWN:
            SetCapture(hwnd);
            g_win_lbtn = 1;
            push_ev(1, GET_X_LPARAM(lp), GET_Y_LPARAM(lp), 0);
            return 0;
        case WM_LBUTTONUP:
            ReleaseCapture();
            g_win_lbtn = 0;
            push_ev(2, GET_X_LPARAM(lp), GET_Y_LPARAM(lp), 0);
            return 0;
        case WM_LBUTTONDBLCLK:
            push_ev(9, GET_X_LPARAM(lp), GET_Y_LPARAM(lp), 0);
            return 0;
        case WM_RBUTTONDOWN:
            SetCapture(hwnd);
            g_win_rbtn = 1;
            push_ev(4, GET_X_LPARAM(lp), GET_Y_LPARAM(lp), 0);
            return 0;
        case WM_RBUTTONUP:
            ReleaseCapture();
            g_win_rbtn = 0;
            push_ev(5, GET_X_LPARAM(lp), GET_Y_LPARAM(lp), 0);
            return 0;
        case WM_MOUSEMOVE:
            g_win_cur_x = GET_X_LPARAM(lp);
            g_win_cur_y = GET_Y_LPARAM(lp);
            push_ev(3, g_win_cur_x, g_win_cur_y, g_win_lbtn | (g_win_rbtn << 1));
            return 0;
        case WM_MOUSEWHEEL: {
            POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
            ScreenToClient(hwnd, &pt);
            push_ev(6, pt.x, pt.y, GET_WHEEL_DELTA_WPARAM(wp));
            return 0;
        }
        case WM_KEYDOWN:
            push_ev(7, (int32_t)wp, (GetKeyState(VK_CONTROL) & 0x8000) ? 1 : 0, (GetKeyState(VK_SHIFT) & 0x8000) ? 1 : 0);
            return 0;
        case WM_CHAR:
            push_ev(8, (int32_t)wp, 0, 0);
            return 0;
        case WM_GETMINMAXINFO: {
            MINMAXINFO* mmi = (MINMAXINFO*)lp;
            HMONITOR mon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
            MONITORINFO mi;
            mi.cbSize = sizeof(mi);
            if (GetMonitorInfoW(mon, &mi)) {
                mmi->ptMaxPosition.x = mi.rcWork.left - mi.rcMonitor.left;
                mmi->ptMaxPosition.y = mi.rcWork.top - mi.rcMonitor.top;
                mmi->ptMaxSize.x = mi.rcWork.right - mi.rcWork.left;
                mmi->ptMaxSize.y = mi.rcWork.bottom - mi.rcWork.top;
                mmi->ptMinTrackSize.x = 960;
                mmi->ptMinTrackSize.y = 600;
            }
            return 0;
        }
        case WM_SIZE:
            push_ev(10, LOWORD(lp), HIWORD(lp), 0);
            return 0;
        case WM_DESTROY:
            g_win_closed = 1;
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProcW(hwnd, msg, wp, lp);
    }
}

static void ensure_win_buf(uint32_t w, uint32_t h) {
    if (w == 0 || h == 0) return;
    if (g_mem_dc && g_win_w == w && g_win_h == h) return;
    if (g_mem_bmp) { DeleteObject(g_mem_bmp); g_mem_bmp = NULL; }
    if (g_mem_dc) { DeleteDC(g_mem_dc); g_mem_dc = NULL; }
    g_mem_dc = CreateCompatibleDC(g_win_dc);
    BITMAPINFO bi;
    memset(&bi, 0, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = (LONG)w;
    bi.bmiHeader.biHeight = -(LONG)h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    g_mem_bmp = CreateDIBSection(g_mem_dc, &bi, DIB_RGB_COLORS, (void**)&g_mem_bits, NULL, 0);
    SelectObject(g_mem_dc, g_mem_bmp);
    g_win_w = w; g_win_h = h;
}

int32_t camg_win_open(const uint8_t* title, uint64_t tlen, uint32_t w, uint32_t h) {
    // Enable Per-Monitor DPI Awareness V2 when available so ultrawide & scaled displays render razor-sharp
    HMODULE u32 = GetModuleHandleW(L"user32.dll");
    if (u32) {
        typedef BOOL (WINAPI *SetDpiCtxFn)(HANDLE);
        SetDpiCtxFn fn = (SetDpiCtxFn)GetProcAddress(u32, "SetProcessDpiAwarenessContext");
        if (!fn || !fn((HANDLE)-4 /* DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 */)) {
            SetProcessDPIAware();
        }
    } else {
        SetProcessDPIAware();
    }
    WNDCLASSEXW wc;
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    wc.lpfnWndProc = camg_wndproc;
    wc.hInstance = GetModuleHandleW(NULL);
    wc.hCursor = LoadCursorW(NULL, MAKEINTRESOURCEW(32512));
    wc.lpszClassName = L"LosslessBloodStudioClass";
    RegisterClassExW(&wc);

    wchar_t wtitle[256];
    char tb[256];
    size_t cl = tlen < 255 ? (size_t)tlen : 255;
    if (title && cl > 0) { memcpy(tb, title, cl); tb[cl] = '\0'; }
    else strcpy(tb, "Lossless Blood Studio");
    MultiByteToWideChar(CP_UTF8, 0, tb, -1, wtitle, 256);

    // Clamp initial window size cleanly inside the monitor's usable work area (never behind taskbar!)
    RECT wa;
    if (!SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0)) {
        wa.left = 0; wa.top = 0;
        wa.right = GetSystemMetrics(SM_CXSCREEN);
        wa.bottom = GetSystemMetrics(SM_CYSCREEN);
    }
    int avail_w = wa.right - wa.left;
    int avail_h = wa.bottom - wa.top;
    int want_w = (int)w;
    int want_h = (int)h;
    if (want_w > avail_w - 40) want_w = avail_w - 40;
    if (want_h > avail_h - 40) want_h = avail_h - 40;

    RECT r = { 0, 0, want_w, want_h };
    DWORD style = WS_OVERLAPPEDWINDOW | WS_VISIBLE;
    AdjustWindowRect(&r, style, FALSE);
    int win_w = r.right - r.left;
    int win_h = r.bottom - r.top;
    if (win_w > avail_w) win_w = avail_w;
    if (win_h > avail_h) win_h = avail_h;
    int sx = wa.left + (avail_w - win_w) / 2;
    int sy = wa.top + (avail_h - win_h) / 2;
    if (sx < wa.left) sx = wa.left;
    if (sy < wa.top) sy = wa.top;

    g_win_closed = 0;
    g_hwnd = CreateWindowExW(
        0, wc.lpszClassName, wtitle, style,
        sx, sy, win_w, win_h, NULL, NULL, wc.hInstance, NULL
    );
    if (!g_hwnd) return -1;

    // Dark crimson titlebar on Windows 11 + immersive dark mode
    BOOL dark = TRUE;
    DwmSetWindowAttribute(g_hwnd, 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &dark, sizeof(dark));
    COLORREF cap_col = RGB(14, 4, 8);
    DwmSetWindowAttribute(g_hwnd, 35 /* DWMWA_CAPTION_COLOR */, &cap_col, sizeof(cap_col));
    COLORREF brd_col = RGB(190, 24, 60);
    DwmSetWindowAttribute(g_hwnd, 34 /* DWMWA_BORDER_COLOR */, &brd_col, sizeof(brd_col));
    COLORREF txt_col = RGB(255, 228, 232);
    DwmSetWindowAttribute(g_hwnd, 36 /* DWMWA_TEXT_COLOR */, &txt_col, sizeof(txt_col));

    g_win_dc = GetDC(g_hwnd);
    RECT cr;
    GetClientRect(g_hwnd, &cr);
    ensure_win_buf((uint32_t)(cr.right - cr.left), (uint32_t)(cr.bottom - cr.top));
    ShowWindow(g_hwnd, SW_SHOW);
    UpdateWindow(g_hwnd);
    return 0;
}

int32_t camg_win_poll(int32_t* out4) {
    MSG msg;
    while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    if (g_win_closed || !IsWindow(g_hwnd)) return -1;
    if (g_ev_tail != g_ev_head && out4) {
        CamgEvent ev = g_evs[g_ev_tail];
        g_ev_tail = (g_ev_tail + 1) % EV_CAP;
        out4[0] = ev.kind; out4[1] = ev.x; out4[2] = ev.y; out4[3] = ev.data;
        return 1;
    }
    return 0;
}

void camg_win_size(int32_t* out2) {
    if (!out2 || !g_hwnd) return;
    RECT rc;
    GetClientRect(g_hwnd, &rc);
    out2[0] = rc.right - rc.left;
    out2[1] = rc.bottom - rc.top;
}

// Fast UI drawing helpers onto backbuffer (for razor-sharp Studio UI!)
void camg_ui_begin(uint32_t w, uint32_t h, uint32_t bg_rgb) {
    ensure_win_buf(w, h);
    if (!g_mem_dc) return;
    HBRUSH br = CreateSolidBrush(RGB((bg_rgb >> 16) & 255, (bg_rgb >> 8) & 255, bg_rgb & 255));
    RECT rc = { 0, 0, (LONG)w, (LONG)h };
    FillRect(g_mem_dc, &rc, br);
    DeleteObject(br);
}

void camg_ui_round_rect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t rad, uint32_t fill_rgb, uint32_t border_rgb) {
    if (!g_mem_dc || w <= 0 || h <= 0) return;
    HBRUSH br = CreateSolidBrush(RGB((fill_rgb >> 16) & 255, (fill_rgb >> 8) & 255, fill_rgb & 255));
    HPEN pen = border_rgb == 0xffffffffu
        ? CreatePen(PS_NULL, 0, 0)
        : CreatePen(PS_SOLID, 1, RGB((border_rgb >> 16) & 255, (border_rgb >> 8) & 255, border_rgb & 255));
    HBRUSH obr = (HBRUSH)SelectObject(g_mem_dc, br);
    HPEN open = (HPEN)SelectObject(g_mem_dc, pen);
    RoundRect(g_mem_dc, x, y, x + w, y + h, rad * 2, rad * 2);
    SelectObject(g_mem_dc, obr);
    SelectObject(g_mem_dc, open);
    DeleteObject(br);
    DeleteObject(pen);
}

void camg_ui_round_rect_thick(int32_t x, int32_t y, int32_t w, int32_t h, int32_t rad, int32_t thick, uint32_t fill_rgb, uint32_t border_rgb) {
    if (!g_mem_dc || w <= 0 || h <= 0) return;
    HBRUSH br = fill_rgb == 0xffffffffu
        ? (HBRUSH)GetStockObject(NULL_BRUSH)
        : CreateSolidBrush(RGB((fill_rgb >> 16) & 255, (fill_rgb >> 8) & 255, fill_rgb & 255));
    HPEN pen = border_rgb == 0xffffffffu
        ? CreatePen(PS_NULL, 0, 0)
        : CreatePen(PS_SOLID, thick > 0 ? thick : 1, RGB((border_rgb >> 16) & 255, (border_rgb >> 8) & 255, border_rgb & 255));
    HBRUSH obr = (HBRUSH)SelectObject(g_mem_dc, br);
    HPEN open = (HPEN)SelectObject(g_mem_dc, pen);
    RoundRect(g_mem_dc, x, y, x + w, y + h, rad * 2, rad * 2);
    SelectObject(g_mem_dc, obr);
    SelectObject(g_mem_dc, open);
    if (fill_rgb != 0xffffffffu) DeleteObject(br);
    DeleteObject(pen);
}

uint32_t camg_win_dpi(void) {
    if (!g_hwnd) return 96;
    HMODULE u32 = GetModuleHandleW(L"user32.dll");
    if (u32) {
        typedef UINT (WINAPI *GetDpiForWindowFn)(HWND);
        GetDpiForWindowFn fn = (GetDpiForWindowFn)GetProcAddress(u32, "GetDpiForWindow");
        if (fn) {
            UINT d = fn(g_hwnd);
            if (d >= 72 && d <= 480) return (uint32_t)d;
        }
    }
    HDC dc = GetDC(g_hwnd);
    int d = GetDeviceCaps(dc, LOGPIXELSX);
    ReleaseDC(g_hwnd, dc);
    return (d >= 72 && d <= 480) ? (uint32_t)d : 96;
}

void camg_ui_fill_grad_v(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t c0, uint32_t c1) {
    if (!g_mem_bits || w <= 0 || h <= 0) return;
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = x + w; if (x1 > (int)g_win_w) x1 = (int)g_win_w;
    int y1 = y + h; if (y1 > (int)g_win_h) y1 = (int)g_win_h;
    int r0 = (c0 >> 16) & 255, g0 = (c0 >> 8) & 255, b0 = c0 & 255;
    int r1 = (c1 >> 16) & 255, g1 = (c1 >> 8) & 255, b1 = c1 & 255;
    for (int py = y0; py < y1; py++) {
        float t = (h > 1) ? (float)(py - y) / (float)(h - 1) : 0.0f;
        uint8_t r = (uint8_t)(r0 + (r1 - r0) * t);
        uint8_t g = (uint8_t)(g0 + (g1 - g0) * t);
        uint8_t b = (uint8_t)(b0 + (b1 - b0) * t);
        uint32_t px = 0xff000000u | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
        uint32_t* row = (uint32_t*)(g_mem_bits + (size_t)py * g_win_w * 4);
        for (int px_i = x0; px_i < x1; px_i++) {
            row[px_i] = px;
        }
    }
}

void camg_ui_circle(int32_t cx, int32_t cy, int32_t r, uint32_t fill_rgb, uint32_t border_rgb) {
    if (!g_mem_dc || r <= 0) return;
    HBRUSH br = CreateSolidBrush(RGB((fill_rgb >> 16) & 255, (fill_rgb >> 8) & 255, fill_rgb & 255));
    HPEN pen = border_rgb == 0xffffffffu
        ? CreatePen(PS_NULL, 0, 0)
        : CreatePen(PS_SOLID, 2, RGB((border_rgb >> 16) & 255, (border_rgb >> 8) & 255, border_rgb & 255));
    HBRUSH obr = (HBRUSH)SelectObject(g_mem_dc, br);
    HPEN open = (HPEN)SelectObject(g_mem_dc, pen);
    Ellipse(g_mem_dc, cx - r, cy - r, cx + r, cy + r);
    SelectObject(g_mem_dc, obr);
    SelectObject(g_mem_dc, open);
    DeleteObject(br);
    DeleteObject(pen);
}

void camg_ui_line(int32_t x1, int32_t y1, int32_t x2, int32_t y2, int32_t thick, uint32_t rgb) {
    if (!g_mem_dc) return;
    HPEN pen = CreatePen(PS_SOLID, thick > 0 ? thick : 1, RGB((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255));
    HPEN open = (HPEN)SelectObject(g_mem_dc, pen);
    MoveToEx(g_mem_dc, x1, y1, NULL);
    LineTo(g_mem_dc, x2, y2);
    SelectObject(g_mem_dc, open);
    DeleteObject(pen);
}

void camg_ui_rect_outline(int32_t x, int32_t y, int32_t w, int32_t h, int32_t thick, uint32_t rgb) {
    if (!g_mem_dc) return;
    HPEN pen = CreatePen(PS_SOLID, thick > 0 ? thick : 1, RGB((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255));
    HBRUSH obr = (HBRUSH)SelectObject(g_mem_dc, GetStockObject(NULL_BRUSH));
    HPEN open = (HPEN)SelectObject(g_mem_dc, pen);
    Rectangle(g_mem_dc, x, y, x + w, y + h);
    SelectObject(g_mem_dc, obr);
    SelectObject(g_mem_dc, open);
    DeleteObject(pen);
}

void camg_ui_text(
    int32_t x, int32_t y, int32_t w, int32_t h,
    const uint8_t* text, uint64_t tlen,
    int32_t font_px, int32_t bold, uint32_t rgb, int32_t align // 0=left, 1=center, 2=right
) {
    if (!g_mem_dc || !text || tlen == 0) return;
    char tb[512];
    size_t cl = tlen < 511 ? (size_t)tlen : 511;
    memcpy(tb, text, cl); tb[cl] = '\0';
    wchar_t wt[512];
    int wn = MultiByteToWideChar(CP_UTF8, 0, tb, -1, wt, 512);
    if (wn <= 1) return;

    HFONT hf = CreateFontW(
        -(font_px > 6 ? font_px : 12), 0, 0, 0,
        bold ? FW_BOLD : FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI"
    );
    HFONT of = (HFONT)SelectObject(g_mem_dc, hf);
    SetBkMode(g_mem_dc, TRANSPARENT);
    SetTextColor(g_mem_dc, RGB((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255));
    RECT rc = { x, y, x + w, y + h };
    UINT fmt = DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS;
    if (align == 1) fmt |= DT_CENTER;
    else if (align == 2) fmt |= DT_RIGHT;
    else fmt |= DT_LEFT;
    DrawTextW(g_mem_dc, wt, wn - 1, &rc, fmt);
    SelectObject(g_mem_dc, of);
    DeleteObject(hf);
}

void camg_ui_blit_bgra(
    const uint8_t* bgra, uint32_t sw, uint32_t sh,
    int32_t dx, int32_t dy, int32_t dw, int32_t dh
) {
    if (!g_mem_dc || !bgra || sw == 0 || sh == 0 || dw <= 0 || dh <= 0) return;
    BITMAPINFO bi;
    memset(&bi, 0, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = (LONG)sw;
    bi.bmiHeader.biHeight = -(LONG)sh;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    SetStretchBltMode(g_mem_dc, HALFTONE);
    StretchDIBits(g_mem_dc, dx, dy, dw, dh, 0, 0, (int)sw, (int)sh, bgra, &bi, DIB_RGB_COLORS, SRCCOPY);
}

void camg_ui_present(void) {
    if (!g_win_dc || !g_mem_dc || g_win_w == 0 || g_win_h == 0) return;
    BitBlt(g_win_dc, 0, 0, (int)g_win_w, (int)g_win_h, g_mem_dc, 0, 0, SRCCOPY);
}

int32_t camg_ui_save_bmp(const uint8_t* path, uint64_t plen) {
    if (!g_mem_bits || g_win_w == 0 || g_win_h == 0 || !path || plen == 0) return -1;
    char pb[1024];
    size_t cl = plen < 1023 ? (size_t)plen : 1023;
    memcpy(pb, path, cl); pb[cl] = '\0';
    FILE* f = fopen(pb, "wb");
    if (!f) return -2;
    uint32_t img_sz = g_win_w * g_win_h * 4;
    BITMAPFILEHEADER bfh;
    memset(&bfh, 0, sizeof(bfh));
    bfh.bfType = 0x4D42;
    bfh.bfSize = sizeof(bfh) + sizeof(BITMAPINFOHEADER) + img_sz;
    bfh.bfOffBits = sizeof(bfh) + sizeof(BITMAPINFOHEADER);
    BITMAPINFOHEADER bih;
    memset(&bih, 0, sizeof(bih));
    bih.biSize = sizeof(bih);
    bih.biWidth = (LONG)g_win_w;
    bih.biHeight = -(LONG)g_win_h;
    bih.biPlanes = 1;
    bih.biBitCount = 32;
    bih.biCompression = BI_RGB;
    bih.biSizeImage = img_sz;
    fwrite(&bfh, 1, sizeof(bfh), f);
    fwrite(&bih, 1, sizeof(bih), f);
    fwrite(g_mem_bits, 1, img_sz, f);
    fclose(f);
    return 0;
}

void camg_win_close(void) {
    if (g_mem_bmp) { DeleteObject(g_mem_bmp); g_mem_bmp = NULL; }
    if (g_mem_dc) { DeleteDC(g_mem_dc); g_mem_dc = NULL; }
    if (g_win_dc && g_hwnd) { ReleaseDC(g_hwnd, g_win_dc); g_win_dc = NULL; }
    if (g_hwnd) { DestroyWindow(g_hwnd); g_hwnd = NULL; }
}

// ---------------------------------------------------------------------------
// 6. Fast FFmpeg Video Pipe (MP4 H.264 / GIF / WebM)
// ---------------------------------------------------------------------------
static FILE* g_ff_pipe = NULL;

int32_t camg_ffmpeg_find(uint8_t* out, uint64_t cap) {
    char buf[1024];
    DWORD n = SearchPathA(NULL, "ffmpeg.exe", NULL, sizeof(buf), buf, NULL);
    if (n == 0) return 0;
    if (out && cap > 0) {
        size_t c = n < cap ? n : (size_t)cap;
        memcpy(out, buf, c);
    }
    return (int32_t)n;
}

int32_t camg_ffmpeg_open(const uint8_t* cmd, uint64_t clen) {
    if (g_ff_pipe) { _pclose(g_ff_pipe); g_ff_pipe = NULL; }
    char cb[2200];
    if (!cmd || clen == 0 || clen >= 2040) return -1;
    // Windows cmd.exe strips outer quotes when a command line begins with '"' and contains another '"'.
    // Wrapping in one extra pair of quotes keeps both exe path and output path intact.
    cb[0] = '"';
    memcpy(cb + 1, cmd, (size_t)clen);
    cb[clen + 1] = '"';
    cb[clen + 2] = '\0';
    g_ff_pipe = _popen(cb, "wb");
    return g_ff_pipe ? 0 : -2;
}

int32_t camg_ffmpeg_write(const uint8_t* bgra, uint64_t bytes) {
    if (!g_ff_pipe || !bgra || bytes == 0) return -1;
    size_t w = fwrite(bgra, 1, (size_t)bytes, g_ff_pipe);
    return w == (size_t)bytes ? 0 : -2;
}

int32_t camg_ffmpeg_close(void) {
    if (!g_ff_pipe) return -1;
    int rc = _pclose(g_ff_pipe);
    g_ff_pipe = NULL;
    return rc;
}
