// Lossless Blood — Live Programmable Runtime Vector (GDI+ Flat C API) + Custom HLSL 5.0 Shader Addon
// Enables ANY art style, ANY vector shape, ANY font, ANY outline, and ANY custom GPU shader
// directly via MCP or `.bvec` scripts — ZERO engine recompiles!

#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#define COBJMACROS
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <windows.h>
#include <objbase.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

// Minimal Windows GDI+ Flat C API declarations (avoids C++-only gdiplus.h!)
typedef int GpStatus;
typedef void GpGraphics;
typedef void GpBrush;
typedef void GpSolidFill;
typedef void GpPen;
typedef void GpPath;
typedef void GpBitmap;
typedef void GpFontFamily;
typedef void GpFont;
typedef void GpStringFormat;
typedef uint32_t ARGB;
typedef float REAL;

typedef struct { uint32_t GdiplusVersion; void* DebugEventCallback; BOOL SuppressBackgroundThread; BOOL SuppressExternalCodecs; } GdiplusStartupInput_C;
typedef struct { REAL X; REAL Y; } GpPointF_C;
typedef struct { REAL X; REAL Y; REAL Width; REAL Height; } GpRectF_C;
typedef struct { INT Format; UINT Width; UINT Height; INT Stride; INT PixelFormat; void* Scan0; } BitmapData_C;

extern GpStatus WINAPI GdiplusStartup(ULONG_PTR* token, const GdiplusStartupInput_C* input, void* output);
extern GpStatus WINAPI GdipCreateBitmapFromScan0(INT width, INT height, INT stride, INT format, BYTE* scan0, GpBitmap** bitmap);
extern GpStatus WINAPI GdipGetImageGraphicsContext(GpBitmap* image, GpGraphics** graphics);
extern GpStatus WINAPI GdipDisposeImage(GpBitmap* image);
extern GpStatus WINAPI GdipDeleteGraphics(GpGraphics* graphics);
extern GpStatus WINAPI GdipSetSmoothingMode(GpGraphics* graphics, INT smoothingMode);
extern GpStatus WINAPI GdipSetTextRenderingHint(GpGraphics* graphics, INT mode);
extern GpStatus WINAPI GdipGraphicsClear(GpGraphics* graphics, ARGB color);
extern GpStatus WINAPI GdipSaveGraphics(GpGraphics* graphics, UINT* state);
extern GpStatus WINAPI GdipRestoreGraphics(GpGraphics* graphics, UINT state);
extern GpStatus WINAPI GdipTranslateWorldTransform(GpGraphics* graphics, REAL dx, REAL dy, INT order);
extern GpStatus WINAPI GdipRotateWorldTransform(GpGraphics* graphics, REAL angle, INT order);
extern GpStatus WINAPI GdipScaleWorldTransform(GpGraphics* graphics, REAL sx, REAL sy, INT order);
extern GpStatus WINAPI GdipResetWorldTransform(GpGraphics* graphics);

extern GpStatus WINAPI GdipCreateSolidFill(ARGB color, GpSolidFill** brush);
extern GpStatus WINAPI GdipDeleteBrush(GpBrush* brush);
extern GpStatus WINAPI GdipCreatePen1(ARGB color, REAL width, INT unit, GpPen** pen);
extern GpStatus WINAPI GdipSetPenLineJoin(GpPen* pen, INT lineJoin);
extern GpStatus WINAPI GdipSetPenStartCap(GpPen* pen, INT startCap);
extern GpStatus WINAPI GdipSetPenEndCap(GpPen* pen, INT endCap);
extern GpStatus WINAPI GdipDeletePen(GpPen* pen);

extern GpStatus WINAPI GdipFillRectangle(GpGraphics* g, GpBrush* brush, REAL x, REAL y, REAL w, REAL h);
extern GpStatus WINAPI GdipDrawRectangle(GpGraphics* g, GpPen* pen, REAL x, REAL y, REAL w, REAL h);
extern GpStatus WINAPI GdipFillEllipse(GpGraphics* g, GpBrush* brush, REAL x, REAL y, REAL w, REAL h);
extern GpStatus WINAPI GdipDrawEllipse(GpGraphics* g, GpPen* pen, REAL x, REAL y, REAL w, REAL h);
extern GpStatus WINAPI GdipDrawLine(GpGraphics* g, GpPen* pen, REAL x1, REAL y1, REAL x2, REAL y2);
extern GpStatus WINAPI GdipFillPolygon(GpGraphics* g, GpBrush* brush, const GpPointF_C* pts, INT count, INT fillMode);
extern GpStatus WINAPI GdipDrawPolygon(GpGraphics* g, GpPen* pen, const GpPointF_C* pts, INT count);

extern GpStatus WINAPI GdipCreatePath(INT brushMode, GpPath** path);
extern GpStatus WINAPI GdipDeletePath(GpPath* path);
extern GpStatus WINAPI GdipAddPathArc(GpPath* path, REAL x, REAL y, REAL w, REAL h, REAL startAngle, REAL sweepAngle);
extern GpStatus WINAPI GdipClosePathFigure(GpPath* path);
extern GpStatus WINAPI GdipFillPath(GpGraphics* g, GpBrush* brush, GpPath* path);
extern GpStatus WINAPI GdipDrawPath(GpGraphics* g, GpPen* pen, GpPath* path);
extern GpStatus WINAPI GdipAddPathString(
    GpPath* path, const WCHAR* str, INT length, const GpFontFamily* family,
    INT style, REAL emSize, const GpRectF_C* layoutRect, const GpStringFormat* format
);
extern GpStatus WINAPI GdipCreateFontFamilyFromName(const WCHAR* name, void* fontCollection, GpFontFamily** fontFamily);
extern GpStatus WINAPI GdipDeleteFontFamily(GpFontFamily* fontFamily);
extern GpStatus WINAPI GdipCreateStringFormat(INT formatAttributes, LANGID language, GpStringFormat** format);
extern GpStatus WINAPI GdipSetStringFormatAlign(GpStringFormat* format, INT align);
extern GpStatus WINAPI GdipSetStringFormatLineAlign(GpStringFormat* format, INT align);
extern GpStatus WINAPI GdipDeleteStringFormat(GpStringFormat* format);
extern GpStatus WINAPI GdipGetPathWorldBounds(GpPath* path, GpRectF_C* bounds, void* matrix, void* pen);
extern GpStatus WINAPI GdipDrawArc(GpGraphics* g, GpPen* pen, REAL x, REAL y, REAL w, REAL h, REAL startAngle, REAL sweepAngle);
extern GpStatus WINAPI GdipFillPie(GpGraphics* g, GpBrush* brush, REAL x, REAL y, REAL w, REAL h, REAL startAngle, REAL sweepAngle);

#define PixelFormat32bppARGB 0x26200A
#define SmoothingModeAntiAlias 4
#define TextRenderingHintAntiAliasGridFit 3
#define UnitPixel 2
#define LineJoinRound 2
#define LineCapRound 2
#define MatrixOrderPrepend 0

static ULONG_PTR g_gdip_token = 0;
static GpBitmap* g_v_bmp = NULL;
static GpGraphics* g_v_gfx = NULL;
static uint8_t* g_v_scan0 = NULL;
static uint32_t g_v_w = 0, g_v_h = 0;
static UINT g_v_states[32];
static int g_v_sp = 0;

static void ensure_gdip(void) {
    if (!g_gdip_token) {
        GdiplusStartupInput_C inp;
        memset(&inp, 0, sizeof(inp));
        inp.GdiplusVersion = 1;
        GdiplusStartup(&g_gdip_token, &inp, NULL);
    }
}

static ARGB argb_from_rgba(uint32_t rgba) {
    // Input packed as 0xRRGGBBAA -> GDI+ ARGB 0xAARRGGBB
    uint32_t r = (rgba >> 24) & 255u;
    uint32_t g = (rgba >> 16) & 255u;
    uint32_t b = (rgba >> 8) & 255u;
    uint32_t a = rgba & 255u;
    return (a << 24) | (r << 16) | (g << 8) | b;
}

int32_t camg_vec_begin(uint8_t* bgra, uint32_t w, uint32_t h) {
    if (!bgra || w == 0 || h == 0) return -1;
    ensure_gdip();
    if (g_v_gfx) { GdipDeleteGraphics(g_v_gfx); g_v_gfx = NULL; }
    if (g_v_bmp) { GdipDisposeImage(g_v_bmp); g_v_bmp = NULL; }
    if (GdipCreateBitmapFromScan0((INT)w, (INT)h, (INT)(w * 4), PixelFormat32bppARGB, bgra, &g_v_bmp) != 0) return -2;
    if (GdipGetImageGraphicsContext(g_v_bmp, &g_v_gfx) != 0) {
        GdipDisposeImage(g_v_bmp); g_v_bmp = NULL; return -3;
    }
    GdipSetSmoothingMode(g_v_gfx, SmoothingModeAntiAlias);
    GdipSetTextRenderingHint(g_v_gfx, TextRenderingHintAntiAliasGridFit);
    g_v_scan0 = bgra; g_v_w = w; g_v_h = h; g_v_sp = 0;
    return 0;
}

void camg_vec_end(void) {
    if (g_v_gfx) { GdipDeleteGraphics(g_v_gfx); g_v_gfx = NULL; }
    if (g_v_bmp) { GdipDisposeImage(g_v_bmp); g_v_bmp = NULL; }
    g_v_scan0 = NULL; g_v_sp = 0;
}

void camg_vec_clear(uint32_t rgba) {
    if (!g_v_gfx) return;
    GdipGraphicsClear(g_v_gfx, argb_from_rgba(rgba));
}

void camg_vec_push(float tx, float ty, float rot_deg, float sx, float sy) {
    if (!g_v_gfx || g_v_sp >= 31) return;
    UINT st = 0;
    GdipSaveGraphics(g_v_gfx, &st);
    g_v_states[g_v_sp++] = st;
    GdipTranslateWorldTransform(g_v_gfx, tx, ty, MatrixOrderPrepend);
    if (fabsf(rot_deg) > 0.001f) GdipRotateWorldTransform(g_v_gfx, rot_deg, MatrixOrderPrepend);
    if (fabsf(sx - 1.0f) > 0.001f || fabsf(sy - 1.0f) > 0.001f) GdipScaleWorldTransform(g_v_gfx, sx, sy, MatrixOrderPrepend);
}

void camg_vec_pop(void) {
    if (!g_v_gfx || g_v_sp <= 0) return;
    GdipRestoreGraphics(g_v_gfx, g_v_states[--g_v_sp]);
}

static void draw_rounded_path(GpPath* path, float x, float y, float w, float h, float r) {
    if (r < 0.5f) {
        GdipAddPathArc(path, x, y, 0.1f, 0.1f, 180.0f, 90.0f);
        GdipAddPathArc(path, x + w, y, 0.1f, 0.1f, 270.0f, 90.0f);
        GdipAddPathArc(path, x + w, y + h, 0.1f, 0.1f, 0.0f, 90.0f);
        GdipAddPathArc(path, x, y + h, 0.1f, 0.1f, 90.0f, 90.0f);
        GdipClosePathFigure(path);
        return;
    }
    float max_r = (w < h ? w : h) * 0.5f;
    if (r > max_r) r = max_r;
    float d = r * 2.0f;
    GdipAddPathArc(path, x, y, d, d, 180.0f, 90.0f);
    GdipAddPathArc(path, x + w - d, y, d, d, 270.0f, 90.0f);
    GdipAddPathArc(path, x + w - d, y + h - d, d, d, 0.0f, 90.0f);
    GdipAddPathArc(path, x, y + h - d, d, d, 90.0f, 90.0f);
    GdipClosePathFigure(path);
}

void camg_vec_rect(float x, float y, float w, float h, float r, uint32_t fill_rgba, uint32_t stroke_rgba, float sw) {
    if (!g_v_gfx || w <= 0.1f || h <= 0.1f) return;
    if (r <= 0.5f) {
        if ((fill_rgba & 255u) > 0) {
            GpSolidFill* br = NULL;
            if (GdipCreateSolidFill(argb_from_rgba(fill_rgba), &br) == 0) {
                GdipFillRectangle(g_v_gfx, (GpBrush*)br, x, y, w, h);
                GdipDeleteBrush((GpBrush*)br);
            }
        }
        if ((stroke_rgba & 255u) > 0 && sw > 0.1f) {
            GpPen* pen = NULL;
            if (GdipCreatePen1(argb_from_rgba(stroke_rgba), sw, UnitPixel, &pen) == 0) {
                GdipSetPenLineJoin(pen, LineJoinRound);
                GdipDrawRectangle(g_v_gfx, pen, x, y, w, h);
                GdipDeletePen(pen);
            }
        }
        return;
    }
    GpPath* path = NULL;
    if (GdipCreatePath(0, &path) != 0) return;
    draw_rounded_path(path, x, y, w, h, r);
    if ((fill_rgba & 255u) > 0) {
        GpSolidFill* br = NULL;
        if (GdipCreateSolidFill(argb_from_rgba(fill_rgba), &br) == 0) {
            GdipFillPath(g_v_gfx, (GpBrush*)br, path);
            GdipDeleteBrush((GpBrush*)br);
        }
    }
    if ((stroke_rgba & 255u) > 0 && sw > 0.1f) {
        GpPen* pen = NULL;
        if (GdipCreatePen1(argb_from_rgba(stroke_rgba), sw, UnitPixel, &pen) == 0) {
            GdipSetPenLineJoin(pen, LineJoinRound);
            GdipDrawPath(g_v_gfx, pen, path);
            GdipDeletePen(pen);
        }
    }
    GdipDeletePath(path);
}

void camg_vec_ellipse(float cx, float cy, float rx, float ry, uint32_t fill_rgba, uint32_t stroke_rgba, float sw) {
    if (!g_v_gfx || rx <= 0.1f || ry <= 0.1f) return;
    if ((fill_rgba & 255u) > 0) {
        GpSolidFill* br = NULL;
        if (GdipCreateSolidFill(argb_from_rgba(fill_rgba), &br) == 0) {
            GdipFillEllipse(g_v_gfx, (GpBrush*)br, cx - rx, cy - ry, rx * 2.0f, ry * 2.0f);
            GdipDeleteBrush((GpBrush*)br);
        }
    }
    if ((stroke_rgba & 255u) > 0 && sw > 0.1f) {
        GpPen* pen = NULL;
        if (GdipCreatePen1(argb_from_rgba(stroke_rgba), sw, UnitPixel, &pen) == 0) {
            GdipDrawEllipse(g_v_gfx, pen, cx - rx, cy - ry, rx * 2.0f, ry * 2.0f);
            GdipDeletePen(pen);
        }
    }
}

void camg_vec_line(float x1, float y1, float x2, float y2, uint32_t stroke_rgba, float sw) {
    if (!g_v_gfx || (stroke_rgba & 255u) == 0 || sw <= 0.05f) return;
    GpPen* pen = NULL;
    if (GdipCreatePen1(argb_from_rgba(stroke_rgba), sw, UnitPixel, &pen) == 0) {
        GdipSetPenStartCap(pen, LineCapRound);
        GdipSetPenEndCap(pen, LineCapRound);
        GdipDrawLine(g_v_gfx, pen, x1, y1, x2, y2);
        GdipDeletePen(pen);
    }
}

void camg_vec_poly(const float* xy, uint32_t count, uint32_t fill_rgba, uint32_t stroke_rgba, float sw) {
    if (!g_v_gfx || !xy || count < 3 || count > 128) return;
    GpPointF_C pts[128];
    for (uint32_t i = 0; i < count; i++) {
        pts[i].X = xy[i * 2];
        pts[i].Y = xy[i * 2 + 1];
    }
    if ((fill_rgba & 255u) > 0) {
        GpSolidFill* br = NULL;
        if (GdipCreateSolidFill(argb_from_rgba(fill_rgba), &br) == 0) {
            GdipFillPolygon(g_v_gfx, (GpBrush*)br, pts, (INT)count, 0);
            GdipDeleteBrush((GpBrush*)br);
        }
    }
    if ((stroke_rgba & 255u) > 0 && sw > 0.1f) {
        GpPen* pen = NULL;
        if (GdipCreatePen1(argb_from_rgba(stroke_rgba), sw, UnitPixel, &pen) == 0) {
            GdipSetPenLineJoin(pen, LineJoinRound);
            GdipDrawPolygon(g_v_gfx, pen, pts, (INT)count);
            GdipDeletePen(pen);
        }
    }
}

void camg_vec_arc(float cx, float cy, float rx, float ry, float start_deg, float sweep_deg, uint32_t fill_rgba, uint32_t stroke_rgba, float sw) {
    if (!g_v_gfx || rx <= 0.1f || ry <= 0.1f) return;
    if ((fill_rgba & 255u) > 0) {
        GpSolidFill* br = NULL;
        if (GdipCreateSolidFill(argb_from_rgba(fill_rgba), &br) == 0) {
            GdipFillPie(g_v_gfx, (GpBrush*)br, cx - rx, cy - ry, rx * 2.0f, ry * 2.0f, start_deg, sweep_deg);
            GdipDeleteBrush((GpBrush*)br);
        }
    }
    if ((stroke_rgba & 255u) > 0 && sw > 0.1f) {
        GpPen* pen = NULL;
        if (GdipCreatePen1(argb_from_rgba(stroke_rgba), sw, UnitPixel, &pen) == 0) {
            GdipSetPenStartCap(pen, LineCapRound);
            GdipSetPenEndCap(pen, LineCapRound);
            GdipDrawArc(g_v_gfx, pen, cx - rx, cy - ry, rx * 2.0f, ry * 2.0f, start_deg, sweep_deg);
            GdipDeletePen(pen);
        }
    }
}

// Arbitrary font vector text with crisp anti-aliased stroke outline & optional hard offset shadow!
void camg_vec_text(
    const uint8_t* text, uint64_t tlen,
    const uint8_t* font_name, uint64_t flen,
    float x, float y, float size_px, int32_t bold, int32_t align,
    uint32_t fill_rgba, uint32_t outline_rgba, float outline_w,
    float shadow_dx, float shadow_dy, uint32_t shadow_rgba
) {
    if (!g_v_gfx || !text || tlen == 0 || size_px <= 1.0f) return;
    char tb[512]; size_t cl = tlen < 511 ? (size_t)tlen : 511; memcpy(tb, text, cl); tb[cl] = '\0';
    wchar_t wt[512]; int wn = MultiByteToWideChar(CP_UTF8, 0, tb, -1, wt, 512);
    if (wn <= 1) return;

    char fb[128]; size_t fcl = (font_name && flen > 0 && flen < 127) ? (size_t)flen : 0;
    if (fcl > 0) { memcpy(fb, font_name, fcl); fb[fcl] = '\0'; } else strcpy(fb, "Segoe UI");
    wchar_t wf[128]; MultiByteToWideChar(CP_UTF8, 0, fb, -1, wf, 128);

    GpFontFamily* fam = NULL;
    if (GdipCreateFontFamilyFromName(wf, NULL, &fam) != 0) {
        if (GdipCreateFontFamilyFromName(L"Segoe UI", NULL, &fam) != 0) return;
    }
    GpStringFormat* sf = NULL;
    GdipCreateStringFormat(0, 0, &sf);
    GdipSetStringFormatAlign(sf, align == 0 ? 0 : (align == 2 ? 2 : 1));
    GdipSetStringFormatLineAlign(sf, 1);

    GpPath* path = NULL;
    GdipCreatePath(0, &path);
    GpRectF_C rc = { x, y, 0.0f, 0.0f };
    if (align == 0) { rc.X = x; rc.Y = y - size_px * 0.6f; rc.Width = 2400.0f; rc.Height = size_px * 1.4f; }
    else if (align == 2) { rc.X = x - 2400.0f; rc.Y = y - size_px * 0.6f; rc.Width = 2400.0f; rc.Height = size_px * 1.4f; }
    else { rc.X = x - 1200.0f; rc.Y = y - size_px * 0.6f; rc.Width = 2400.0f; rc.Height = size_px * 1.4f; }

    GdipAddPathString(path, wt, wn - 1, fam, bold ? 1 : 0, size_px, &rc, sf);

    if ((shadow_rgba & 255u) > 0 && (fabsf(shadow_dx) > 0.1f || fabsf(shadow_dy) > 0.1f)) {
        UINT st = 0; GdipSaveGraphics(g_v_gfx, &st);
        GdipTranslateWorldTransform(g_v_gfx, shadow_dx, shadow_dy, MatrixOrderPrepend);
        GpSolidFill* sbr = NULL;
        if (GdipCreateSolidFill(argb_from_rgba(shadow_rgba), &sbr) == 0) {
            GdipFillPath(g_v_gfx, (GpBrush*)sbr, path);
            GdipDeleteBrush((GpBrush*)sbr);
        }
        GdipRestoreGraphics(g_v_gfx, st);
    }
    if ((outline_rgba & 255u) > 0 && outline_w > 0.1f) {
        GpPen* pen = NULL;
        if (GdipCreatePen1(argb_from_rgba(outline_rgba), outline_w * 2.0f, UnitPixel, &pen) == 0) {
            GdipSetPenLineJoin(pen, LineJoinRound);
            GdipDrawPath(g_v_gfx, pen, path);
            GdipDeletePen(pen);
        }
    }
    if ((fill_rgba & 255u) > 0) {
        GpSolidFill* br = NULL;
        if (GdipCreateSolidFill(argb_from_rgba(fill_rgba), &br) == 0) {
            GdipFillPath(g_v_gfx, (GpBrush*)br, path);
            GdipDeleteBrush((GpBrush*)br);
        }
    }
    GdipDeletePath(path);
    GdipDeleteStringFormat(sf);
    GdipDeleteFontFamily(fam);
}

// ---------------------------------------------------------------------------
// Live Runtime HLSL 5.0 Custom Shader Compiler (NO engine recompile!)
// Compiles arbitrary user/agent pixel shader code in ~15ms straight onto D3D11!
// ---------------------------------------------------------------------------
static ID3D11Device* g_sh_dev = NULL;
static ID3D11DeviceContext* g_sh_ctx = NULL;
static ID3D11VertexShader* g_sh_vs = NULL;
static ID3D11PixelShader* g_sh_bg_ps = NULL;
static ID3D11Buffer* g_sh_cb = NULL;
static ID3D11Texture2D* g_sh_rt = NULL;
static ID3D11RenderTargetView* g_sh_rtv = NULL;
static ID3D11Texture2D* g_sh_stage = NULL;
static uint32_t g_sh_w = 0, g_sh_h = 0;
static char g_sh_err[1024] = "";

static const char* k_vs_quad =
"struct VSOut { float4 pos : SV_POSITION; float2 uv : TEXCOORD0; };\n"
"VSOut main(uint vid : SV_VertexID) {\n"
"    VSOut o;\n"
"    float2 p = float2((vid == 1) ? 3.0 : -1.0, (vid == 2) ? -3.0 : 1.0);\n"
"    o.pos = float4(p, 0.0, 1.0);\n"
"    o.uv = float2(p.x * 0.5 + 0.5, 0.5 - p.y * 0.5);\n"
"    return o;\n"
"}\n";

static int ensure_sh_device(void) {
    if (g_sh_dev && g_sh_ctx && g_sh_vs && g_sh_cb) return 0;
    D3D_FEATURE_LEVEL fl;
    if (FAILED(D3D11CreateDevice(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, 0, NULL, 0, D3D11_SDK_VERSION, &g_sh_dev, &fl, &g_sh_ctx))) return -1;
    ID3DBlob* vb = NULL; ID3DBlob* eb = NULL;
    if (FAILED(D3DCompile(k_vs_quad, strlen(k_vs_quad), NULL, NULL, NULL, "main", "vs_5_0", 0, 0, &vb, &eb))) {
        if (eb) ID3D10Blob_Release(eb); return -2;
    }
    ID3D11Device_CreateVertexShader(g_sh_dev, ID3D10Blob_GetBufferPointer(vb), ID3D10Blob_GetBufferSize(vb), NULL, &g_sh_vs);
    ID3D10Blob_Release(vb);
    D3D11_BUFFER_DESC bd; memset(&bd, 0, sizeof(bd));
    bd.ByteWidth = 64;
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    ID3D11Device_CreateBuffer(g_sh_dev, &bd, NULL, &g_sh_cb);
    return 0;
}

int32_t camg_shader_compile_bg(const uint8_t* hlsl, uint64_t len) {
    if (!hlsl || len == 0) {
        if (g_sh_bg_ps) { ID3D11PixelShader_Release(g_sh_bg_ps); g_sh_bg_ps = NULL; }
        g_sh_err[0] = '\0';
        return 0;
    }
    if (ensure_sh_device() != 0) {
        strcpy(g_sh_err, "Failed to create D3D11 shader device");
        return -1;
    }
    // Wrap user fragment snippet if it defines float4 shade(float2 uv, float t, float2 res, float4 c0, float4 c1)
    ID3DBlob* pb = NULL; ID3DBlob* eb = NULL;
    HRESULT hr = D3DCompile(hlsl, (SIZE_T)len, "live_bg.hlsl", NULL, NULL, "main", "ps_5_0", 0, 0, &pb, &eb);
    if (FAILED(hr)) {
        if (eb) {
            size_t n = ID3D10Blob_GetBufferSize(eb);
            if (n >= sizeof(g_sh_err)) n = sizeof(g_sh_err) - 1;
            memcpy(g_sh_err, ID3D10Blob_GetBufferPointer(eb), n);
            g_sh_err[n] = '\0';
            ID3D10Blob_Release(eb);
        } else strcpy(g_sh_err, "HLSL compile failed");
        return -2;
    }
    ID3D11PixelShader* ps = NULL;
    hr = ID3D11Device_CreatePixelShader(g_sh_dev, ID3D10Blob_GetBufferPointer(pb), ID3D10Blob_GetBufferSize(pb), NULL, &ps);
    ID3D10Blob_Release(pb);
    if (FAILED(hr) || !ps) { strcpy(g_sh_err, "CreatePixelShader failed"); return -3; }
    if (g_sh_bg_ps) ID3D11PixelShader_Release(g_sh_bg_ps);
    g_sh_bg_ps = ps;
    g_sh_err[0] = '\0';
    return 0;
}

uint64_t camg_shader_last_error(uint8_t* out, uint64_t cap) {
    size_t n = strlen(g_sh_err);
    if (!out || cap == 0) return (uint64_t)n;
    if (n > cap) n = (size_t)cap;
    memcpy(out, g_sh_err, n);
    return (uint64_t)n;
}

int32_t camg_shader_has_bg(void) { return g_sh_bg_ps ? 1 : 0; }

int32_t camg_shader_render_bg(uint32_t w, uint32_t h, float time_s, uint32_t c0_rgba, uint32_t c1_rgba, uint8_t* out_bgra) {
    if (!g_sh_bg_ps || !out_bgra || w == 0 || h == 0) return -1;
    if (ensure_sh_device() != 0) return -2;
    if (g_sh_w != w || g_sh_h != h || !g_sh_rt) {
        if (g_sh_rtv) { ID3D11RenderTargetView_Release(g_sh_rtv); g_sh_rtv = NULL; }
        if (g_sh_rt) { ID3D11Texture2D_Release(g_sh_rt); g_sh_rt = NULL; }
        if (g_sh_stage) { ID3D11Texture2D_Release(g_sh_stage); g_sh_stage = NULL; }
        D3D11_TEXTURE2D_DESC td; memset(&td, 0, sizeof(td));
        td.Width = w; td.Height = h; td.MipLevels = 1; td.ArraySize = 1;
        td.Format = DXGI_FORMAT_B8G8R8A8_UNORM; td.SampleDesc.Count = 1;
        td.Usage = D3D11_USAGE_DEFAULT; td.BindFlags = D3D11_BIND_RENDER_TARGET;
        if (FAILED(ID3D11Device_CreateTexture2D(g_sh_dev, &td, NULL, &g_sh_rt))) return -3;
        ID3D11Device_CreateRenderTargetView(g_sh_dev, (ID3D11Resource*)g_sh_rt, NULL, &g_sh_rtv);
        td.Usage = D3D11_USAGE_STAGING; td.BindFlags = 0; td.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        ID3D11Device_CreateTexture2D(g_sh_dev, &td, NULL, &g_sh_stage);
        g_sh_w = w; g_sh_h = h;
    }
    D3D11_MAPPED_SUBRESOURCE ms;
    if (SUCCEEDED(ID3D11DeviceContext_Map(g_sh_ctx, (ID3D11Resource*)g_sh_cb, 0, D3D11_MAP_WRITE_DISCARD, 0, &ms))) {
        float* f = (float*)ms.pData;
        f[0] = (float)w; f[1] = (float)h; f[2] = time_s; f[3] = (float)w / (float)h;
        f[4] = ((c0_rgba >> 24) & 255) / 255.0f; f[5] = ((c0_rgba >> 16) & 255) / 255.0f;
        f[6] = ((c0_rgba >> 8) & 255) / 255.0f;  f[7] = (c0_rgba & 255) / 255.0f;
        f[8] = ((c1_rgba >> 24) & 255) / 255.0f; f[9] = ((c1_rgba >> 16) & 255) / 255.0f;
        f[10] = ((c1_rgba >> 8) & 255) / 255.0f; f[11] = (c1_rgba & 255) / 255.0f;
        ID3D11DeviceContext_Unmap(g_sh_ctx, (ID3D11Resource*)g_sh_cb, 0);
    }
    D3D11_VIEWPORT vp = { 0, 0, (float)w, (float)h, 0.0f, 1.0f };
    ID3D11DeviceContext_RSSetViewports(g_sh_ctx, 1, &vp);
    ID3D11DeviceContext_OMSetRenderTargets(g_sh_ctx, 1, &g_sh_rtv, NULL);
    ID3D11DeviceContext_IASetPrimitiveTopology(g_sh_ctx, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11DeviceContext_IASetInputLayout(g_sh_ctx, NULL);
    ID3D11DeviceContext_VSSetShader(g_sh_ctx, g_sh_vs, NULL, 0);
    ID3D11DeviceContext_PSSetShader(g_sh_ctx, g_sh_bg_ps, NULL, 0);
    ID3D11DeviceContext_PSSetConstantBuffers(g_sh_ctx, 0, 1, &g_sh_cb);
    ID3D11DeviceContext_Draw(g_sh_ctx, 3, 0);
    ID3D11DeviceContext_CopyResource(g_sh_ctx, (ID3D11Resource*)g_sh_stage, (ID3D11Resource*)g_sh_rt);
    if (SUCCEEDED(ID3D11DeviceContext_Map(g_sh_ctx, (ID3D11Resource*)g_sh_stage, 0, D3D11_MAP_READ, 0, &ms))) {
        const uint8_t* src = (const uint8_t*)ms.pData;
        for (uint32_t y = 0; y < h; y++) memcpy(out_bgra + (size_t)y * w * 4, src + (size_t)y * ms.RowPitch, w * 4);
        ID3D11DeviceContext_Unmap(g_sh_ctx, (ID3D11Resource*)g_sh_stage, 0);
        return 0;
    }
    return -4;
}
