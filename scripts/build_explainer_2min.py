"""Builds a 2-minute (120s, 3600 frames, 1280x720 @ 30fps) explainer video in
70s De Stijl x 80s Pop Art + Ben-Day Halftone style — 100% via Lossless Blood v6 MCP!
ZERO engine recompiles.

Usage:
  python scripts/build_explainer_2min.py --preview   # Render 10 chapter keyframes only (fast visual QA)
  python scripts/build_explainer_2min.py --render    # Render full 2-minute MP4 via MCP!
"""
import json
import os
import subprocess
import sys
import math

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXE = os.path.join(ROOT, "lossless-blood-v6.exe")
SCRIPT_OUT = os.path.join(ROOT, "output", "explainer_2min_destijl_pop.bvec.json")
MP4_OUT = os.path.join(ROOT, "output", "lossless_blood_explainer_2min.mp4")

os.makedirs(os.path.join(ROOT, "output"), exist_ok=True)

# 70s De Stijl x 80s Pop Art Palette (warm vintage print!)
CREAM   = "#f6f0e2ff"
OFFW    = "#faf6ecff"
INK     = "#121214ff"
RED     = "#e62a3eff"   # De Stijl primary crimson
BLUE    = "#174ea6ff"   # De Stijl primary cobalt
YELLOW  = "#f5c518ff"   # De Stijl cadmium yellow
MAGENTA = "#e01c78ff"   # 80s Pop magenta accent
TEAL    = "#009ea6ff"   # 80s Pop teal accent
MUTED   = "#4b4a45ff"
SHADOW  = "#121214ff"

# Custom live-compiled HLSL 5.0 background shader:
# Vintage cream screenprint paper + subtle 45°-rotated Ben-Day halftone dot bands + fine paper grain!
HLSL_DESTIJL_HALFTONE = """
cbuffer CB : register(b0) { float4 uRes; float4 uBg0; float4 uBg1; };
struct VSOut { float4 pos : SV_POSITION; float2 uv : TEXCOORD0; };
float hash21(float2 p) { p = frac(p * float2(123.34, 456.21)); p += dot(p, p + 45.32); return frac(p.x * p.y); }
float4 main(VSOut inp) : SV_TARGET {
    float2 uv = inp.uv;
    float t = uRes.z;
    float3 paper = lerp(uBg0.rgb, uBg1.rgb, saturate(length((uv - 0.5) * float2(0.85, 1.0)) * 0.6));
    // 45-degree rotated Ben-Day halftone grid
    float2 p = (uv - 0.5) * float2(uRes.w, 1.0) * 34.0;
    float cs = 0.70710678;
    float2 rp = float2(p.x * cs - p.y * cs, p.x * cs + p.y * cs);
    float2 f = frac(rp) - 0.5;
    float edge = smoothstep(0.32, 0.92, length((uv - 0.5) * float2(1.4, 1.6)));
    float breathe = 0.5 + 0.5 * sin(uv.x * 3.0 + uv.y * 2.0 + t * 0.9);
    float rad = edge * lerp(0.10, 0.25, breathe);
    float dot_m = smoothstep(rad + 0.05, rad - 0.05, length(f));
    float3 dot_col = lerp(float3(0.90, 0.16, 0.24), float3(0.09, 0.31, 0.65), step(0.5, frac(uv.x * 0.5 + uv.y * 0.5 + 0.25)));
    paper = lerp(paper, dot_col, dot_m * 0.15);
    // Very fine screenprint paper grain
    float gr = (hash21(floor(uv * uRes.xy * 0.5)) - 0.5) * 0.018;
    return float4(saturate(paper + gr), 1.0);
}
"""


def rect(x, y, w, h, fill=OFFW, stroke=INK, sw=5, r=0, t0=0.0, t1=12.0, **kw):
    o = {"op": "rect", "x": x, "y": y, "w": w, "h": h, "r": r, "fill": fill, "stroke": stroke, "sw": sw, "start": t0, "end": t1}
    o.update(kw)
    return o


def pop_card(x, y, w, h, fill=OFFW, sh=9, sw=5, t0=0.0, t1=12.0, sh_col=INK, **kw):
    """80s Pop Art card with crisp hard offset ink shadow."""
    return {
        "op": "group", "tx": x + w / 2, "ty": y + h / 2, "start": t0, "end": t1,
        "kf": kw.pop("kf", {"scale": [[t0, 0.85, "bouncy"], [t0 + 0.35, 1.0, "bouncy"]]}),
        "children": [
            {"op": "rect", "x": -w / 2 + sh, "y": -h / 2 + sh, "w": w, "h": h, "fill": sh_col, "stroke": sh_col, "sw": 0},
            {"op": "rect", "x": -w / 2, "y": -h / 2, "w": w, "h": h, "fill": fill, "stroke": INK, "sw": sw},
        ],
    }


def txt(text, x, y, size=36, fill=INK, font="Segoe UI", bold=True, align="center", t0=0.0, t1=12.0, **kw):
    o = {"op": "text", "text": text, "x": x, "y": y, "size": size, "fill": fill, "font": font, "bold": bold, "align": align, "start": t0, "end": t1}
    o.update(kw)
    return o


def starburst(cx, cy, r_out, r_in, points=10, fill=YELLOW, stroke=INK, sw=4, t0=0.0, t1=12.0, motion="spin", speed=0.25):
    pts = []
    for i in range(points * 2):
        ang = i * math.pi / points - math.pi / 2
        r = r_out if i % 2 == 0 else r_in
        pts.append([round(math.cos(ang) * r, 2), round(math.sin(ang) * r, 2)])
    return {"op": "poly", "tx": cx, "ty": cy, "pts": pts, "fill": fill, "stroke": stroke, "sw": sw, "start": t0, "end": t1, "motion": motion, "speed": speed}


def halftone_dots(x0, y0, cols, rows, step, r, fill=INK, t0=0.0, t1=12.0, stagger=True):
    """Crisp Pop Art Ben-Day dot accent cluster inside a panel."""
    children = []
    for j in range(rows):
        for i in range(cols):
            # Subtle comic diagonal ramp
            rr = max(1.8, r * (1.0 - (i + j) * 0.08)) if stagger else r
            children.append({"op": "circle", "x": x0 + i * step, "y": y0 + j * step, "r": round(rr, 2), "fill": fill, "stroke": "none", "sw": 0})
    return {"op": "group", "start": t0, "end": t1, "children": children}


def chapter_frame(num_str, label, accent_col, t0, t1):
    """Signature De Stijl structural outer frame + top-left chapter tab (keeps all 10 chapters cohesive!)."""
    return [
        # Bold Mondrian border frame
        rect(28, 28, 1224, 664, fill="none", stroke=INK, sw=7, t0=t0, t1=t1),
        # Top header band divider
        {"op": "line", "x1": 28, "y1": 94, "x2": 1252, "y2": 94, "stroke": INK, "sw": 6, "start": t0, "end": t1},
        # Chapter color block top-left
        rect(28, 28, 92, 66, fill=accent_col, stroke=INK, sw=6, t0=t0, t1=t1),
        txt(num_str, 74, 62, size=34, fill=OFFW if accent_col in (RED, BLUE, MAGENTA, TEAL) else INK, font="Impact", bold=False, t0=t0, t1=t1),
        # Chapter title
        txt(label, 146, 62, size=22, fill=INK, font="Consolas", bold=True, align="left", t0=t0, t1=t1),
        # Brand stamp top-right
        rect(1038, 28, 214, 66, fill=INK, stroke=INK, sw=6, t0=t0, t1=t1),
        txt("LOSSLESS BLOOD", 1145, 62, size=18, fill=YELLOW, font="Consolas", bold=True, t0=t0, t1=t1),
        # Thin animated chapter progress bar along bottom inside frame
        {"op": "rect", "x": 34, "y": 674, "w": 1212, "h": 14, "fill": OFFW, "stroke": INK, "sw": 3, "start": t0, "end": t1},
        {"op": "rect", "tx": 34, "ty": 674, "x": 0, "y": 0, "w": 1212, "h": 14, "fill": accent_col, "stroke": INK, "sw": 0, "start": t0, "end": t1,
         "kf": {"sx": [[t0, 0.005, "linear"], [t1, 1.0, "linear"]]}},
    ]


def build_all_ops():
    ops = []
    # =========================================================================
    # CH 01 (00:00 -> 00:12): TITLE — "WHY THIS WORKS SO WELL"
    # =========================================================================
    t0, t1 = 0.0, 12.0
    ops += chapter_frame("01", "INTRO // THE BIG IDEA", RED, t0, t1)
    # Asymmetric Mondrian primary blocks
    ops += [
        rect(28, 94, 210, 290, fill=YELLOW, stroke=INK, sw=6, t0=t0, t1=t1, kf={"sy": [[0.0, 0.05, "bouncy"], [0.45, 1.0, "bouncy"]]}),
        rect(28, 384, 210, 290, fill=BLUE, stroke=INK, sw=6, t0=t0, t1=t1, kf={"sy": [[0.15, 0.05, "bouncy"], [0.60, 1.0, "bouncy"]]}),
        rect(1038, 94, 214, 210, fill=RED, stroke=INK, sw=6, t0=t0, t1=t1, kf={"sx": [[0.2, 0.1, "bouncy"], [0.65, 1.0, "bouncy"]]}),
        rect(1038, 304, 214, 370, fill=OFFW, stroke=INK, sw=6, t0=t0, t1=t1),
        halftone_dots(1062, 332, 6, 9, 28, 6.5, fill=MAGENTA, t0=0.4, t1=t1),
        halftone_dots(56, 418, 6, 7, 28, 6.5, fill=YELLOW, t0=0.5, t1=t1),
        # Center Hero Pop Art Card
        pop_card(292, 168, 692, 344, fill=OFFW, sh=14, sw=6, t0=0.25, t1=t1),
        starburst(962, 194, 62, 34, points=12, fill=YELLOW, stroke=INK, sw=4, t0=0.55, t1=t1, motion="spin", speed=0.25),
        txt("POP!", 962, 194, size=22, fill=INK, font="Impact", bold=False, t0=0.60, t1=t1),
        txt("LOSSLESS", 638, 286, size=104, fill=INK, font="Impact", bold=False, outline=YELLOW, ow=2.0, sdx=5, sdy=5, shadow=RED, t0=0.45, t1=t1),
        txt("BLOOD", 638, 388, size=104, fill=RED, font="Impact", bold=False, outline=INK, ow=3.5, sdx=5, sdy=5, shadow=BLUE, t0=0.65, t1=t1),
        rect(384, 456, 508, 34, fill=BLUE, stroke=INK, sw=4, t0=0.9, t1=t1),
        txt("WHY THIS ENGINE WORKS SO WELL", 638, 474, size=17, fill=OFFW, font="Consolas", bold=True, t0=1.0, t1=t1),
        txt("70s DE STIJL  ×  80s POP ART  ·  2 MIN EXPLAINER", 638, 578, size=20, fill=INK, font="Consolas", bold=True, t0=1.3, t1=t1),
    ]

    # =========================================================================
    # CH 02 (00:12 -> 00:24): THE OLD PROBLEM
    # =========================================================================
    t0, t1 = 12.0, 24.0
    ops += chapter_frame("02", "THE OLD PROBLEM // RECOMPILE TAX", BLUE, t0, t1)
    ops += [
        rect(28, 94, 594, 580, fill=OFFW, stroke=INK, sw=6, t0=t0, t1=t1),
        rect(622, 94, 630, 580, fill=YELLOW, stroke=INK, sw=6, t0=t0, t1=t1),
        halftone_dots(658, 130, 8, 5, 26, 6.0, fill=RED, t0=12.4, t1=t1),
        txt("OLD WORKFLOW", 325, 168, size=48, fill=RED, font="Impact", bold=False, t0=12.2, t1=t1),
        pop_card(90, 224, 470, 68, fill=CREAM, sh=7, sw=4, t0=12.6, t1=t1),
        txt("1.  Want a new art style?", 118, 258, size=22, fill=INK, font="Consolas", align="left", t0=12.7, t1=t1),
        pop_card(90, 314, 470, 68, fill=CREAM, sh=7, sw=4, t0=13.2, t1=t1),
        txt("2.  Edit engine C / HLSL code", 118, 348, size=22, fill=INK, font="Consolas", align="left", t0=13.3, t1=t1),
        pop_card(90, 404, 470, 68, fill=CREAM, sh=7, sw=4, t0=13.8, t1=t1),
        txt("3.  Recompile binary + restart", 118, 438, size=22, fill=INK, font="Consolas", align="left", t0=13.9, t1=t1),
        pop_card(90, 494, 470, 68, fill=RED, sh=7, sw=4, t0=14.4, t1=t1),
        txt("4.  WAIT... LOST CREATIVE FLOW!", 118, 528, size=21, fill=OFFW, font="Consolas", align="left", t0=14.5, t1=t1),
        # Right comic panel: BIG BOLD STATEMENT + X stamp
        starburst(940, 330, 145, 102, points=14, fill=RED, stroke=INK, sw=6, t0=14.8, t1=t1, motion="pulse", speed=1.1),
        txt("NO", 940, 300, size=76, fill=OFFW, font="Impact", bold=False, outline=INK, ow=3.0, t0=15.0, t1=t1),
        txt("MORE.", 940, 372, size=64, fill=YELLOW, font="Impact", bold=False, outline=INK, ow=3.0, t0=15.2, t1=t1),
        pop_card(696, 514, 488, 92, fill=OFFW, sh=8, sw=5, t0=15.8, t1=t1),
        txt("Creative tools should NEVER", 940, 545, size=24, fill=INK, font="Segoe UI", t0=16.0, t1=t1),
        txt("force you to recompile.", 940, 578, size=24, fill=BLUE, font="Segoe UI", t0=16.2, t1=t1),
    ]

    # =========================================================================
    # CH 03 (00:24 -> 00:36): THE SHIFT — DECOUPLING ENGINE & ART
    # =========================================================================
    t0, t1 = 24.0, 36.0
    ops += chapter_frame("03", "THE BREAKTHROUGH // CODE AS ART", YELLOW, t0, t1)
    ops += [
        rect(28, 94, 1224, 140, fill=BLUE, stroke=INK, sw=6, t0=t0, t1=t1),
        txt("ENGINE  ≠  ART STYLE", 640, 166, size=68, fill=YELLOW, font="Impact", bold=False, outline=INK, ow=3.0, t0=24.3, t1=t1),
        # Left card: Fixed Fast Engine
        pop_card(82, 278, 480, 290, fill=OFFW, sh=12, sw=6, t0=24.9, t1=t1),
        rect(82, 278, 480, 60, fill=INK, stroke=INK, sw=5, t0=24.9, t1=t1),
        txt("ONE BINARY  (STAYS RUNNING)", 322, 308, size=20, fill=YELLOW, font="Consolas", t0=25.0, t1=t1),
        txt("•  D3D11 GPU shader compiler", 118, 386, size=22, fill=INK, font="Segoe UI", align="left", t0=25.4, t1=t1),
        txt("•  Anti-aliased vector surface", 118, 434, size=22, fill=INK, font="Segoe UI", align="left", t0=25.8, t1=t1),
        txt("•  Bounded LRU RAM cache", 118, 482, size=22, fill=INK, font="Segoe UI", align="left", t0=26.2, t1=t1),
        txt("•  FFmpeg H.264 / GIF / WebM", 118, 530, size=22, fill=INK, font="Segoe UI", align="left", t0=26.6, t1=t1),
        # Center pop connector badge
        starburst(640, 422, 62, 40, points=10, fill=MAGENTA, stroke=INK, sw=4, t0=26.8, t1=t1, motion="spin", speed=0.4),
        txt("+", 640, 420, size=64, fill=OFFW, font="Impact", bold=False, outline=INK, ow=2.5, t0=26.8, t1=t1),
        # Right card: Infinite Live Styles
        pop_card(718, 278, 480, 290, fill=RED, sh=12, sw=6, t0=25.3, t1=t1),
        rect(718, 278, 480, 60, fill=YELLOW, stroke=INK, sw=5, t0=25.3, t1=t1),
        txt("INFINITE LIVE SCRIPTS", 958, 308, size=20, fill=INK, font="Consolas", t0=25.4, t1=t1),
        txt("•  70s De Stijl × 80s Pop Art", 754, 386, size=22, fill=OFFW, font="Segoe UI", align="left", t0=27.0, t1=t1),
        txt("•  Swiss editorial & keynotes", 754, 434, size=22, fill=OFFW, font="Segoe UI", align="left", t0=27.4, t1=t1),
        txt("•  Blueprint CAD schematics", 754, 482, size=22, fill=OFFW, font="Segoe UI", align="left", t0=27.8, t1=t1),
        txt("•  Comic halftones & risograph", 754, 530, size=22, fill=OFFW, font="Segoe UI", align="left", t0=28.2, t1=t1),
        rect(200, 600, 880, 46, fill=INK, stroke=INK, sw=4, t0=28.6, t1=t1),
        txt("SEND CODE OVER MCP  →  GET PIXELS IN MILLISECONDS", 640, 623, size=20, fill=OFFW, font="Consolas", t0=28.7, t1=t1),
    ]

    # =========================================================================
    # CH 04 (00:36 -> 00:48): 3-STAGE ARCHITECTURE PIPELINE
    # =========================================================================
    t0, t1 = 36.0, 48.0
    ops += chapter_frame("04", "ARCHITECTURE // SINGLE-PASS PIPELINE", MAGENTA, t0, t1)
    ops += [
        txt("HOW ONE MCP CALL BECOMES VIDEO", 640, 152, size=48, fill=INK, font="Impact", bold=False, sdx=4, sdy=4, shadow=YELLOW, t0=36.3, t1=t1),
        # 4 crisp De Stijl pipeline boxes connected by chunky arrows
        pop_card(66,  256, 250, 260, fill=YELLOW, sh=10, sw=5, t0=36.8, t1=t1),
        txt("STEP 1", 191, 300, size=22, fill=INK, font="Consolas", t0=36.9, t1=t1),
        txt("MCP", 191, 366, size=58, fill=INK, font="Impact", bold=False, t0=37.0, t1=t1),
        txt("camg_run_script", 191, 434, size=18, fill=BLUE, font="Consolas", t0=37.2, t1=t1),
        txt("JSON + HLSL", 191, 468, size=18, fill=INK, font="Segoe UI", t0=37.3, t1=t1),
        # Arrow 1
        {"op": "line", "x1": 324, "y1": 386, "x2": 366, "y2": 386, "stroke": INK, "sw": 8, "start": 37.6, "end": t1},
        {"op": "poly", "pts": [[358, 366], [380, 386], [358, 406]], "fill": RED, "stroke": INK, "sw": 3, "start": 37.6, "end": t1},

        pop_card(380, 256, 250, 260, fill=RED, sh=10, sw=5, t0=37.8, t1=t1),
        txt("STEP 2", 505, 300, size=22, fill=YELLOW, font="Consolas", t0=37.9, t1=t1),
        txt("BLOOD", 505, 366, size=58, fill=OFFW, font="Impact", bold=False, outline=INK, ow=2.5, t0=38.0, t1=t1),
        txt("Keyframes + Easing", 505, 434, size=18, fill=OFFW, font="Segoe UI", t0=38.2, t1=t1),
        txt("Transform Stack", 505, 468, size=18, fill=YELLOW, font="Consolas", t0=38.3, t1=t1),
        # Arrow 2
        {"op": "line", "x1": 638, "y1": 386, "x2": 680, "y2": 386, "stroke": INK, "sw": 8, "start": 38.6, "end": t1},
        {"op": "poly", "pts": [[672, 366], [694, 386], [672, 406]], "fill": BLUE, "stroke": INK, "sw": 3, "start": 38.6, "end": t1},

        pop_card(694, 256, 250, 260, fill=BLUE, sh=10, sw=5, t0=38.8, t1=t1),
        txt("STEP 3", 819, 300, size=22, fill=YELLOW, font="Consolas", t0=38.9, t1=t1),
        txt("GPU+VEC", 819, 366, size=50, fill=OFFW, font="Impact", bold=False, outline=INK, ow=2.5, t0=39.0, t1=t1),
        txt("D3D11 Live Shader", 819, 434, size=18, fill=YELLOW, font="Consolas", t0=39.2, t1=t1),
        txt("GDI+ AA Paths", 819, 468, size=18, fill=OFFW, font="Segoe UI", t0=39.3, t1=t1),
        # Arrow 3
        {"op": "line", "x1": 952, "y1": 386, "x2": 994, "y2": 386, "stroke": INK, "sw": 8, "start": 39.6, "end": t1},
        {"op": "poly", "pts": [[986, 366], [1008, 386], [986, 406]], "fill": TEAL, "stroke": INK, "sw": 3, "start": 39.6, "end": t1},

        pop_card(1008, 256, 206, 260, fill=TEAL, sh=10, sw=5, t0=39.8, t1=t1),
        txt("STEP 4", 1111, 300, size=22, fill=INK, font="Consolas", t0=39.9, t1=t1),
        txt("MP4", 1111, 366, size=62, fill=OFFW, font="Impact", bold=False, outline=INK, ow=2.5, t0=40.0, t1=t1),
        txt("H.264 / GIF", 1111, 434, size=18, fill=INK, font="Consolas", t0=40.2, t1=t1),
        txt("RAM Cached", 1111, 468, size=18, fill=OFFW, font="Segoe UI", t0=40.3, t1=t1),

        # Bottom summary bar
        rect(66, 560, 1148, 74, fill=OFFW, stroke=INK, sw=5, t0=40.0, t1=t1),
        txt("Everything executes in ONE atomic pass — no temp asset juggling, no rebuilds.", 640, 598, size=24, fill=INK, font="Segoe UI", t0=40.2, t1=t1),
    ]

    # =========================================================================
    # CH 05 (00:48 -> 01:00): LIVE HLSL 5.0 SHADERS
    # =========================================================================
    t0, t1 = 48.0, 60.0
    ops += chapter_frame("05", "LIVE GPU SHADERS // D3DCOMPILE", TEAL, t0, t1)
    ops += [
        rect(28, 94, 710, 580, fill=INK, stroke=INK, sw=6, t0=t0, t1=t1),
        rect(738, 94, 514, 580, fill=RED, stroke=INK, sw=6, t0=t0, t1=t1),
        # Live code card on left!
        rect(66, 130, 634, 44, fill=YELLOW, stroke=OFFW, sw=2, t0=48.3, t1=t1),
        txt("live_bg.hlsl  //  compiled at runtime on RTX 3070 Ti", 84, 152, size=16, fill=INK, font="Consolas", align="left", t0=48.4, t1=t1),
        txt("float4 main(VSOut inp) : SV_TARGET {", 74, 224, size=20, fill=TEAL, font="Consolas", align="left", t0=48.6, t1=t1),
        txt("    float2 p = (uv - 0.5) * 34.0;", 74, 266, size=20, fill=OFFW, font="Consolas", align="left", t0=48.9, t1=t1),
        txt("    float2 f = frac(rotate45(p)) - 0.5;", 74, 308, size=20, fill=YELLOW, font="Consolas", align="left", t0=49.2, t1=t1),
        txt("    float r  = edge * lerp(0.10, 0.25, w);", 74, 350, size=20, fill=OFFW, font="Consolas", align="left", t0=49.5, t1=t1),
        txt("    float dot = smoothstep(r, r-0.05, len(f));", 74, 392, size=20, fill=MAGENTA, font="Consolas", align="left", t0=49.8, t1=t1),
        txt("    return float4(lerp(paper, red, dot), 1);", 74, 434, size=20, fill=YELLOW, font="Consolas", align="left", t0=50.1, t1=t1),
        txt("}", 74, 476, size=20, fill=TEAL, font="Consolas", align="left", t0=50.4, t1=t1),
        rect(66, 536, 634, 86, fill=BLUE, stroke=OFFW, sw=3, t0=50.8, t1=t1),
        txt("THAT SHADER IS RUNNING", 383, 566, size=24, fill=YELLOW, font="Impact", bold=False, t0=51.0, t1=t1),
        txt("BEHIND THIS VERY VIDEO RIGHT NOW.", 383, 600, size=18, fill=OFFW, font="Consolas", t0=51.2, t1=t1),
        # Right pop highlights
        pop_card(780, 146, 430, 142, fill=OFFW, sh=9, sw=5, t0=49.4, t1=t1),
        txt("~15 ms", 995, 202, size=62, fill=BLUE, font="Impact", bold=False, t0=49.6, t1=t1),
        txt("LIVE HLSL COMPILE TIME", 995, 256, size=17, fill=INK, font="Consolas", t0=49.7, t1=t1),
        pop_card(780, 322, 430, 142, fill=YELLOW, sh=9, sw=5, t0=50.2, t1=t1),
        txt("ZERO", 995, 378, size=62, fill=INK, font="Impact", bold=False, t0=50.4, t1=t1),
        txt("BINARY RECOMPILES NEEDED", 995, 432, size=17, fill=INK, font="Consolas", t0=50.5, t1=t1),
        pop_card(780, 498, 430, 130, fill=OFFW, sh=9, sw=5, t0=51.0, t1=t1),
        txt("SELF-HEALING", 995, 548, size=38, fill=RED, font="Impact", bold=False, t0=51.2, t1=t1),
        txt("Errors returned over MCP", 995, 594, size=18, fill=INK, font="Segoe UI", t0=51.4, t1=t1),
    ]

    # =========================================================================
    # CH 06 (01:00 -> 01:12): REAL VECTOR PRECISION
    # =========================================================================
    t0, t1 = 60.0, 72.0
    ops += chapter_frame("06", "VECTOR CRAFT // RESOLUTION INDEPENDENT", RED, t0, t1)
    ops += [
        rect(28, 94, 620, 580, fill=OFFW, stroke=INK, sw=6, t0=t0, t1=t1),
        rect(648, 94, 604, 580, fill=BLUE, stroke=INK, sw=6, t0=t0, t1=t1),
        # Live rotating vector specimen box on left!
        {"op": "nested", "tx": 215, "ty": 295, "x": -95, "y": -95, "w": 190, "h": 190, "depth": 14, "rings": 4, "fill": RED, "fill2": YELLOW, "stroke": INK, "sw": 4, "motion": "pulse", "speed": 0.8, "start": 60.3, "end": t1},
        {"op": "frame", "tx": 465, "ty": 295, "x": -95, "y": -95, "w": 190, "h": 190, "depth": 14, "inset": 28, "fill": YELLOW, "inner": BLUE, "stroke": INK, "sw": 4, "motion": "float", "speed": 0.8, "start": 60.6, "end": t1},
        {"op": "arc", "tx": 215, "ty": 525, "r": 74, "start_deg": -90, "sweep_deg": 270, "fill": TEAL, "stroke": INK, "sw": 5, "motion": "spin", "speed": 0.5, "start": 60.9, "end": t1},
        starburst(465, 525, 86, 48, points=12, fill=MAGENTA, stroke=INK, sw=4, t0=61.1, t1=t1, motion="spin", speed=-0.4),
        txt("AA", 465, 526, size=44, fill=OFFW, font="Impact", bold=False, outline=INK, ow=2.5, t0=61.2, t1=t1),
        # Right editorial explanation
        halftone_dots(682, 128, 8, 4, 24, 5.5, fill=YELLOW, t0=60.5, t1=t1),
        txt("ANY SHAPE.", 950, 260, size=66, fill=YELLOW, font="Impact", bold=False, outline=INK, ow=3.0, t0=60.5, t1=t1),
        txt("ANY FONT.", 950, 342, size=66, fill=OFFW, font="Impact", bold=False, outline=INK, ow=3.0, t0=61.0, t1=t1),
        txt("ANY OUTLINE.", 950, 424, size=62, fill=MAGENTA, font="Impact", bold=False, outline=INK, ow=3.0, t0=61.5, t1=t1),
        pop_card(708, 492, 484, 122, fill=OFFW, sh=9, sw=5, t0=62.0, t1=t1),
        txt("Transform stack (push / pop)", 950, 528, size=21, fill=INK, font="Consolas", t0=62.2, t1=t1),
        txt("Mitered 2.5D bevels · 128-pt polygons", 950, 562, size=20, fill=BLUE, font="Segoe UI", t0=62.4, t1=t1),
        txt("Crisp at 720p, 1080p, or 4K.", 950, 592, size=19, fill=RED, font="Segoe UI", t0=62.6, t1=t1),
    ]

    # =========================================================================
    # CH 07 (01:12 -> 01:24): MEASURED HYBRID BENCHMARK CHART
    # =========================================================================
    t0, t1 = 72.0, 84.0
    ops += chapter_frame("07", "PERFORMANCE // REAL BENCHMARKS", YELLOW, t0, t1)
    ops += [
        txt("MEASURED ON RTX 3070 Ti  ·  960 × 540", 640, 148, size=34, fill=INK, font="Impact", bold=False, sdx=3, sdy=3, shadow=YELLOW, t0=72.2, t1=t1),
        # Chart panel
        pop_card(76, 194, 1128, 360, fill=OFFW, sh=12, sw=6, t0=72.4, t1=t1),
        # Bar 1: CPU (36.6 fps) — anchored cleanly at tx=424 so it grows left->right!
        txt("CPU  (16T PoolTasks)", 114, 266, size=22, fill=INK, font="Consolas", align="left", t0=72.8, t1=t1),
        rect(0, 0, 62, 50, fill=BLUE, stroke=INK, sw=4, t0=73.0, t1=t1, tx=424, ty=240, kf={"sx": [[73.0, 0.05, "bouncy"], [73.8, 1.0, "bouncy"]]}),
        txt("36.6 FPS   (27.3 ms)", 506, 266, size=22, fill=BLUE, font="Consolas", align="left", t0=73.5, t1=t1),
        # Bar 2: GPU (633 fps)
        txt("GPU  (D3D11 HLSL 5.0)", 114, 370, size=22, fill=INK, font="Consolas", align="left", t0=73.3, t1=t1),
        rect(0, 0, 360, 50, fill=RED, stroke=INK, sw=4, t0=73.5, t1=t1, tx=424, ty=344, kf={"sx": [[73.5, 0.05, "bouncy"], [74.4, 1.0, "bouncy"]]}),
        txt("633 FPS   (1.58 ms)", 804, 370, size=24, fill=RED, font="Consolas", align="left", t0=74.0, t1=t1),
        # Bar 3: RAM Cache (7,000 fps)
        txt("RAM  (LRU Slab Cache)", 114, 474, size=22, fill=INK, font="Consolas", align="left", t0=73.8, t1=t1),
        rect(0, 0, 720, 52, fill=YELLOW, stroke=INK, sw=5, t0=74.0, t1=t1, tx=424, ty=448, kf={"sx": [[74.0, 0.05, "bouncy"], [75.0, 1.0, "bouncy"]]}),
        txt("7,000 FPS  (0.14 ms)", 784, 475, size=26, fill=INK, font="Consolas", t0=74.6, t1=t1),
        # Bottom punchline strip
        rect(76, 586, 1128, 60, fill=RED, stroke=INK, sw=5, t0=75.2, t1=t1),
        txt("END-TO-END H.264 MP4 EXPORT:  130–180 FPS INCLUDING ENCODING!", 640, 617, size=23, fill=OFFW, font="Consolas", t0=75.4, t1=t1),
    ]

    # =========================================================================
    # CH 08 (01:24 -> 01:36): WHY BLOOD + HYBRID MEMORY WINS
    # =========================================================================
    t0, t1 = 84.0, 96.0
    ops += chapter_frame("08", "SYSTEMS // WHY BLOOD LANGUAGE", BLUE, t0, t1)
    ops += [
        pop_card(66,  148, 360, 440, fill=RED, sh=11, sw=6, t0=84.4, t1=t1),
        txt("01", 246, 212, size=56, fill=YELLOW, font="Impact", bold=False, outline=INK, ow=2.5, t0=84.5, t1=t1),
        txt("ZERO GC", 246, 286, size=44, fill=OFFW, font="Impact", bold=False, outline=INK, ow=2.5, t0=84.7, t1=t1),
        txt("PAUSES", 246, 338, size=44, fill=OFFW, font="Impact", bold=False, outline=INK, ow=2.5, t0=84.8, t1=t1),
        rect(108, 396, 276, 6, fill=INK, stroke=INK, sw=0, t0=85.0, t1=t1),
        txt("Deterministic ownership", 246, 444, size=21, fill=OFFW, font="Segoe UI", t0=85.1, t1=t1),
        txt("means silky frame pacing", 246, 478, size=21, fill=OFFW, font="Segoe UI", t0=85.2, t1=t1),
        txt("with no random stutters.", 246, 512, size=21, fill=YELLOW, font="Segoe UI", t0=85.3, t1=t1),

        pop_card(460, 148, 360, 440, fill=YELLOW, sh=11, sw=6, t0=85.0, t1=t1),
        txt("02", 640, 212, size=56, fill=BLUE, font="Impact", bold=False, outline=INK, ow=2.5, t0=85.1, t1=t1),
        txt("BOUNDED", 640, 286, size=44, fill=INK, font="Impact", bold=False, t0=85.3, t1=t1),
        txt("RAM POOL", 640, 338, size=44, fill=INK, font="Impact", bold=False, t0=85.4, t1=t1),
        rect(502, 396, 276, 6, fill=INK, stroke=INK, sw=0, t0=85.6, t1=t1),
        txt("VirtualAlloc slab cache", 640, 444, size=21, fill=INK, font="Segoe UI", t0=85.7, t1=t1),
        txt("with automatic LRU eviction", 640, 478, size=21, fill=INK, font="Segoe UI", t0=85.8, t1=t1),
        txt("capped at your MB budget.", 640, 512, size=21, fill=RED, font="Segoe UI", t0=85.9, t1=t1),

        pop_card(854, 148, 360, 440, fill=BLUE, sh=11, sw=6, t0=85.6, t1=t1),
        txt("03", 1034, 212, size=56, fill=YELLOW, font="Impact", bold=False, outline=INK, ow=2.5, t0=85.7, t1=t1),
        txt("PARALLEL", 1034, 286, size=44, fill=OFFW, font="Impact", bold=False, outline=INK, ow=2.5, t0=85.9, t1=t1),
        txt("SAFETY", 1034, 338, size=44, fill=OFFW, font="Impact", bold=False, outline=INK, ow=2.5, t0=86.0, t1=t1),
        rect(896, 396, 276, 6, fill=YELLOW, stroke=INK, sw=0, t0=86.2, t1=t1),
        txt("Pure Blood PoolTasks", 1034, 444, size=21, fill=OFFW, font="Segoe UI", t0=86.3, t1=t1),
        txt("splits CPU render bands", 1034, 478, size=21, fill=OFFW, font="Segoe UI", t0=86.4, t1=t1),
        txt("across all cores safely.", 1034, 512, size=21, fill=YELLOW, font="Segoe UI", t0=86.5, t1=t1),

        txt("64-BIT FNV-1a HASHING  →  IDENTICAL FRAMES SKIP WORK INSTANTLY", 640, 632, size=19, fill=INK, font="Consolas", t0=87.0, t1=t1),
    ]

    # =========================================================================
    # CH 09 (01:36 -> 01:48): HUMAN STUDIO + AI AGENT VIA MCP
    # =========================================================================
    t0, t1 = 96.0, 108.0
    ops += chapter_frame("09", "CO-CREATION // HUMAN + AI VIA MCP", TEAL, t0, t1)
    ops += [
        rect(28, 94, 612, 580, fill=YELLOW, stroke=INK, sw=6, t0=t0, t1=t1),
        rect(640, 94, 612, 580, fill=OFFW, stroke=INK, sw=6, t0=t0, t1=t1),
        halftone_dots(56, 128, 6, 4, 24, 5.5, fill=RED, t0=96.4, t1=t1),
        halftone_dots(1078, 536, 6, 4, 24, 5.5, fill=BLUE, t0=96.4, t1=t1),
        # Left: Human
        txt("FOR HUMANS", 334, 210, size=56, fill=INK, font="Impact", bold=False, t0=96.4, t1=t1),
        pop_card(90, 270, 488, 286, fill=OFFW, sh=10, sw=5, t0=96.7, t1=t1),
        txt("Click any sticker to drop it", 334, 326, size=24, fill=INK, font="Segoe UI", t0=96.9, t1=t1),
        txt("Drag to move · Scroll to resize", 334, 376, size=24, fill=BLUE, font="Segoe UI", t0=97.2, t1=t1),
        txt("One-click MAGIC! & Themes", 334, 426, size=24, fill=RED, font="Segoe UI", t0=97.5, t1=t1),
        txt("Simple enough for a 4-year-old.", 334, 492, size=20, fill=INK, font="Consolas", t0=97.8, t1=t1),
        # Right: AI Agents
        txt("FOR AI AGENTS", 946, 210, size=56, fill=MAGENTA, font="Impact", bold=False, outline=INK, ow=2.5, t0=96.6, t1=t1),
        pop_card(702, 270, 488, 286, fill=BLUE, sh=10, sw=5, t0=97.0, t1=t1),
        txt("MCP 2024-11-05 JSON-RPC", 946, 326, size=22, fill=YELLOW, font="Consolas", t0=97.2, t1=t1),
        txt("camg_run_script  (1 pass!)", 946, 376, size=22, fill=OFFW, font="Consolas", t0=97.5, t1=t1),
        txt("camg_set_shader  (live GPU)", 946, 426, size=22, fill=OFFW, font="Consolas", t0=97.8, t1=t1),
        txt("Live hot-reload into Studio!", 946, 492, size=21, fill=YELLOW, font="Segoe UI", t0=98.1, t1=t1),
        # Center badge
        starburst(640, 415, 58, 38, points=10, fill=RED, stroke=INK, sw=4, t0=98.2, t1=t1, motion="spin", speed=0.35),
        txt("&", 640, 415, size=54, fill=OFFW, font="Impact", bold=False, outline=INK, ow=2.5, t0=98.2, t1=t1),
    ]

    # =========================================================================
    # CH 10 (01:48 -> 02:00): FINALE — ONE ENGINE. ANY STYLE.
    # =========================================================================
    t0, t1 = 108.0, 120.0
    ops += chapter_frame("10", "FINALE // ONE ENGINE. ANY STYLE.", RED, t0, t1)
    ops += [
        # Mini style swatch gallery row at top (showing 4 totally different styles rendered without recompiling!)
        pop_card(72,  128, 260, 122, fill=INK, sh=7, sw=4, t0=108.3, t1=t1),
        txt("EDITORIAL", 202, 182, size=30, fill=OFFW, font="Segoe UI", t0=108.4, t1=t1),
        txt("matte obsidian", 202, 220, size=15, fill=YELLOW, font="Consolas", t0=108.5, t1=t1),

        pop_card(366, 128, 260, 122, fill=BLUE, sh=7, sw=4, t0=108.5, t1=t1),
        txt("BLUEPRINT", 496, 182, size=30, fill=OFFW, font="Consolas", t0=108.6, t1=t1),
        txt("cad grid shader", 496, 220, size=15, fill=YELLOW, font="Consolas", t0=108.7, t1=t1),

        pop_card(660, 128, 260, 122, fill=RED, sh=7, sw=4, t0=108.7, t1=t1),
        txt("MOSAIC", 790, 182, size=32, fill=OFFW, font="Consolas", outline=INK, ow=2.5, t0=108.8, t1=t1),
        txt("2.5d ink blocks", 790, 220, size=15, fill=YELLOW, font="Consolas", t0=108.9, t1=t1),

        pop_card(954, 128, 260, 122, fill=YELLOW, sh=7, sw=4, t0=108.9, t1=t1),
        txt("POP ART", 1084, 182, size=32, fill=MAGENTA, font="Impact", bold=False, outline=INK, ow=2.0, t0=109.0, t1=t1),
        txt("halftone dots", 1084, 220, size=15, fill=INK, font="Consolas", t0=109.1, t1=t1),

        # Big iconic finale lockup!
        pop_card(180, 290, 920, 292, fill=OFFW, sh=14, sw=6, t0=109.2, t1=t1),
        halftone_dots(206, 316, 6, 4, 24, 5.5, fill=TEAL, t0=109.5, t1=t1),
        halftone_dots(938, 412, 6, 4, 24, 5.5, fill=MAGENTA, t0=109.5, t1=t1),
        starburst(1078, 308, 70, 50, points=14, fill=YELLOW, stroke=INK, sw=4, t0=109.6, t1=t1, motion="spin", speed=0.3),
        txt("0%", 1078, 296, size=26, fill=INK, font="Impact", bold=False, t0=109.7, t1=t1),
        txt("RECOMPILE", 1078, 322, size=13, fill=RED, font="Consolas", t0=109.7, t1=t1),
        txt("WRITE THE ART.", 640, 386, size=76, fill=INK, font="Impact", bold=False, sdx=4, sdy=4, shadow=YELLOW, t0=109.6, t1=t1),
        txt("KEEP THE ENGINE.", 640, 472, size=76, fill=RED, font="Impact", bold=False, outline=INK, ow=3.0, sdx=4, sdy=4, shadow=BLUE, t0=110.0, t1=t1),
        txt("LOSSLESS BLOOD  ·  120 SECONDS  ·  3,600 FRAMES  ·  ZERO RECOMPILES", 640, 544, size=18, fill=INK, font="Consolas", t0=110.6, t1=t1),
    ]
    return ops


def main():
    preview_only = "--preview" in sys.argv
    script = {
        "width": 1280,
        "height": 720,
        "fps": 30,
        "duration_s": 120.0,
        "bg0": CREAM,
        "bg1": "#e9dfc9ff",
        "shader_hlsl": HLSL_DESTIJL_HALFTONE,
        "ops": build_all_ops(),
    }
    with open(SCRIPT_OUT, "w", encoding="utf-8") as f:
        json.dump(script, f)
    print(f"Wrote {len(script['ops'])} ops ({os.path.getsize(SCRIPT_OUT)} bytes) -> {SCRIPT_OUT}")

    proc = subprocess.Popen(
        [EXE, "--mcp", "--ram-mb", "1024"],
        stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
        text=True, encoding="utf-8", cwd=ROOT,
    )
    seq = 0

    def call(method, params=None):
        nonlocal seq
        seq += 1
        proc.stdin.write(json.dumps({"jsonrpc": "2.0", "id": seq, "method": method, "params": params or {}}) + "\n")
        proc.stdin.flush()
        line = proc.stdout.readline()
        if not line:
            raise RuntimeError("MCP EOF: " + proc.stderr.read())
        return json.loads(line)

    def tool(name, **args):
        r = call("tools/call", {"name": name, "arguments": args})
        if "error" in r:
            raise RuntimeError(r["error"])
        txt_r = r["result"]["content"][0]["text"]
        if r["result"].get("isError"):
            raise RuntimeError(txt_r)
        return json.loads(txt_r)

    call("initialize", {"clientInfo": {"name": "explainer-2min", "version": "1.0"}})

    if preview_only:
        # Render 1 representative mid-frame for each of the 10 chapters!
        for ch in range(10):
            t_mid = ch * 12.0 + 4.8
            out_png = f"output/exp_ch{ch+1:02d}.png"
            r = tool("camg_run_script", script_path=SCRIPT_OUT, time_s=t_mid, render_frame_path=out_png)
            print(f"CH {ch+1:02d} @{t_mid:5.1f}s -> {r['frame_backend']} {r['frame_ms']:.1f}ms (ok={r['ok']})")
    else:
        print("Rendering FULL 2-minute (120s, 3600 frames, 1280x720 H.264 MP4) via MCP...")
        r = tool(
            "camg_run_script",
            script_path=SCRIPT_OUT,
            time_s=4.8,
            render_frame_path="output/exp_poster.png",
            render_video_path=MP4_OUT,
            format="mp4",
        )
        print("DONE:", r)

    proc.stdin.close()
    proc.wait(timeout=180)


if __name__ == "__main__":
    main()
