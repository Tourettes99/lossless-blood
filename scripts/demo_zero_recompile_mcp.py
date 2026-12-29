"""Proves Lossless Blood v6 ZERO-RECOMPILE power:
Launches `lossless-blood-v6.exe --mcp` ONCE and renders 3 COMPLETELY DIFFERENT art styles
(1. Bloody Risograph 2.5D Mosaic + MP4, 2. Blueprint CAD, 3. Halftone Swiss Poster)
purely via single-pass `camg_run_script` calls with live-compiled HLSL 5.0 shaders!
"""
import json
import os
import subprocess

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXE = os.path.join(ROOT, "lossless-blood-v6.exe")

os.makedirs(os.path.join(ROOT, "output"), exist_ok=True)


class McpClient:
    def __init__(self, exe):
        self.proc = subprocess.Popen(
            [exe, "--mcp", "--ram-mb", "1024"],
            stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
            text=True, encoding="utf-8", cwd=ROOT,
        )
        self.seq = 0

    def call(self, method, params=None):
        self.seq += 1
        self.proc.stdin.write(json.dumps({"jsonrpc": "2.0", "id": self.seq, "method": method, "params": params or {}}) + "\n")
        self.proc.stdin.flush()
        line = self.proc.stdout.readline()
        if not line:
            raise RuntimeError(f"MCP EOF: {self.proc.stderr.read()}")
        return json.loads(line)

    def tool(self, name, **args):
        res = self.call("tools/call", {"name": name, "arguments": args})
        if "error" in res:
            raise RuntimeError(f"MCP error: {res['error']}")
        txt = res["result"]["content"][0]["text"]
        if res["result"].get("isError"):
            raise RuntimeError(f"Tool error in {name}: {txt}")
        return json.loads(txt)

    def close(self):
        try:
            self.proc.stdin.close()
        except Exception:
            pass
        self.proc.wait(timeout=30)


# --- Custom HLSL 5.0 Shader #1: Warm Textured Bone-Parchment Paper ---
HLSL_PAPER = """
cbuffer CB : register(b0) { float4 uRes; float4 uBg0; float4 uBg1; };
struct VSOut { float4 pos : SV_POSITION; float2 uv : TEXCOORD0; };
float hash21(float2 p) { p = frac(p * float2(123.34, 456.21)); p += dot(p, p + 45.32); return frac(p.x * p.y); }
float4 main(VSOut inp) : SV_TARGET {
    float2 uv = inp.uv;
    float d = length((uv - 0.5) * float2(uRes.w * 0.65, 1.0));
    float3 col = lerp(uBg0.rgb, uBg1.rgb, saturate(d * 0.72));
    float g = (hash21(floor(uv * uRes.xy * 0.5) + 7.1) - 0.5) * 0.022;
    float fib = sin(uv.y * 480.0 + sin(uv.x * 20.0) * 1.6) * 0.004;
    return float4(saturate(col + g + fib), 1.0);
}
"""

# --- Custom HLSL 5.0 Shader #2: Architectural Blueprint Drafting Grid ---
HLSL_BLUEPRINT = """
cbuffer CB : register(b0) { float4 uRes; float4 uBg0; float4 uBg1; };
struct VSOut { float4 pos : SV_POSITION; float2 uv : TEXCOORD0; };
float4 main(VSOut inp) : SV_TARGET {
    float2 uv = inp.uv;
    float2 px = uv * uRes.xy;
    float minor = step(fmod(px.x, 24.0), 1.0) + step(fmod(px.y, 24.0), 1.0);
    float major = step(fmod(px.x, 120.0), 1.3) + step(fmod(px.y, 120.0), 1.3);
    float d = length((uv - 0.5) * float2(1.0, 1.1));
    float3 col = lerp(uBg1.rgb, uBg0.rgb, saturate(d * 0.95));
    col += float3(0.45, 0.78, 1.0) * (saturate(minor) * 0.06 + saturate(major) * 0.14);
    float sweep = exp(-pow(uv.x - frac(uRes.z * 0.18) * 1.6 + 0.3, 2.0) * 35.0) * 0.08;
    col += float3(0.5, 0.85, 1.0) * sweep;
    return float4(saturate(col), 1.0);
}
"""

# --- Custom HLSL 5.0 Shader #3: Animated Bloody Risograph Halftone Dots ---
HLSL_HALFTONE = """
cbuffer CB : register(b0) { float4 uRes; float4 uBg0; float4 uBg1; };
struct VSOut { float4 pos : SV_POSITION; float2 uv : TEXCOORD0; };
float4 main(VSOut inp) : SV_TARGET {
    float2 uv = inp.uv;
    float2 g = uv * float2(uRes.w, 1.0) * 34.0;
    float2 f = frac(g) - 0.5;
    float wave = 0.5 + 0.5 * sin(uv.x * 5.0 - uRes.z * 1.6 + uv.y * 2.5);
    float r = lerp(0.08, 0.36, saturate(uv.y * 0.8 + wave * 0.35));
    float dotm = smoothstep(r + 0.04, r - 0.04, length(f));
    float3 col = lerp(uBg0.rgb, uBg1.rgb, dotm * 0.88);
    return float4(saturate(col), 1.0);
}
"""


def build_style_mosaic():
    ink = "#1d0e12ff"
    crimson = "#cf2e3eff"
    vermil = "#df514aff"
    burg = "#701b29ff"
    clot = "#46232bff"
    blush = "#dc8b86ff"
    bone = "#dcc8b4ff"
    cream = "#fbf7f1ff"
    rust = "#b6483fff"
    plum = "#6e4750ff"

    def bx(op, x, y, w, h, col, col2=None, d=14, ins=24, rings=4, t_in=0.0, motion="float", ph=0.0):
        o = {
            "op": op, "tx": x + w / 2, "ty": y + h / 2, "x": -w / 2, "y": -h / 2, "w": w, "h": h,
            "fill": col, "stroke": ink, "sw": 2.4, "depth": d, "motion": motion, "speed": 0.7, "phase": ph,
            "start": t_in, "end": 8.0, "fade": 0.05 if t_in > 0 else 0.0,
            "kf": {"scale": [[t_in, 0.25, "bouncy"], [t_in + 0.38, 1.0, "bouncy"]]},
        }
        if op == "frame":
            o["inner"] = col2 or blush; o["inset"] = ins
        elif op == "nested":
            o["fill2"] = col2 or vermil; o["rings"] = rings
        return o

    ops = [
        bx("box25d", 630, 88,  112, 128, plum,    d=12, t_in=0.14, ph=0.5),
        bx("box25d", 522, 178, 86,  102, rust,    d=10, t_in=0.18, motion="still"),
        bx("box25d", 825, 290, 150, 210, burg,    d=14, t_in=0.16, ph=1.2),
        bx("box25d", 315, 310, 148, 196, bone,    d=14, t_in=0.12, ph=2.1),
        bx("box25d", 205, 292, 92,  120, rust,    d=12, t_in=0.28, motion="wiggle", ph=0.3),
        bx("box25d", 972, 325, 96,  128, plum,    d=12, t_in=0.32, motion="wiggle", ph=1.7),
        bx("box25d", 532, 535, 118, 112, burg,    d=12, t_in=0.22, ph=2.7),
        bx("nested", 400, 145, 180, 186, burg,    vermil, d=14, rings=4, t_in=0.06, motion="pulse", ph=0.2),
        bx("frame",  700, 165, 174, 172, vermil,  blush,  d=14, ins=26, t_in=0.10, ph=0.9),
        bx("frame",  430, 405, 152, 168, blush,   crimson, d=14, ins=24, t_in=0.15, ph=1.9),
        bx("frame",  710, 425, 172, 178, clot,    plum,   d=14, ins=26, t_in=0.19, ph=2.4),
        # Center Hero Block (animated beat-pop group!)
        {
            "op": "group", "tx": 640, "ty": 360, "motion": "pulse", "speed": 0.9,
            "kf": {"scale": [[0.0, 0.35, "bouncy"], [0.42, 1.0, "bouncy"], [3.8, 1.0, "smooth"], [4.05, 1.06, "bouncy"], [4.35, 1.0, "bouncy"]]},
            "children": [
                {"op": "box25d", "x": -132, "y": -132, "w": 264, "h": 264, "depth": 15, "fill": crimson, "stroke": ink, "sw": 2.6},
                {"op": "text", "text": "01", "font": "Consolas", "x": -108, "y": -98, "size": 24, "align": "left", "bold": True, "fill": cream},
                {"op": "crosshair", "x": 96, "y": -96, "r": 14, "gap": 4, "stroke": cream, "sw": 2.0, "motion": "spin", "speed": 0.7},
                {"op": "text", "text": "START", "font": "Consolas", "x": 0, "y": -4, "size": 68, "align": "center", "bold": True, "fill": cream, "outline": ink, "ow": 3.5, "sdx": 3, "sdy": 3, "shadow": ink},
                {"op": "text", "text": "ZERO // RECOMPILE", "font": "Consolas", "x": -108, "y": 84, "size": 13, "align": "left", "bold": True, "fill": cream},
                {"op": "text", "text": "LIVE VECTOR CODE", "font": "Consolas", "x": -108, "y": 103, "size": 13, "align": "left", "bold": True, "fill": cream},
                {"op": "rect", "x": 66, "y": 98, "w": 16, "h": 16, "fill": crimson, "stroke": ink, "sw": 1.8},
                {"op": "rect", "x": 82, "y": 82, "w": 16, "h": 16, "fill": crimson, "stroke": ink, "sw": 1.8},
                {"op": "rect", "x": 98, "y": 66, "w": 16, "h": 16, "fill": crimson, "stroke": ink, "sw": 1.8},
            ],
        },
        # Corner pixel staircases & rotating crosshairs
        {"op": "rect", "x": 790, "y": 115, "w": 18, "h": 18, "fill": clot, "stroke": ink, "sw": 2.0, "motion": "bob", "phase": 0.1},
        {"op": "rect", "x": 808, "y": 97,  "w": 18, "h": 18, "fill": plum, "stroke": ink, "sw": 2.0, "motion": "bob", "phase": 0.4},
        {"op": "rect", "x": 826, "y": 79,  "w": 18, "h": 18, "fill": blush, "stroke": ink, "sw": 2.0, "motion": "bob", "phase": 0.7},
        {"op": "crosshair", "tx": 945, "ty": 565, "r": 22, "gap": 6, "stroke": ink, "sw": 2.2, "motion": "spin", "speed": 0.5},
        {"op": "crosshair", "tx": 340, "ty": 215, "r": 18, "gap": 5, "stroke": crimson, "sw": 2.0, "motion": "spin", "speed": -0.6},
        {"op": "poly", "pts": [[1080, 210], [1112, 232], [1098, 268], [1062, 246]], "fill": vermil, "stroke": ink, "sw": 2.2, "motion": "wiggle"},
        {"op": "text", "text": "LOSSLESS // BLOOD  ·  ZERO-RECOMPILE VECTOR ENGINE", "font": "Consolas", "x": 640, "y": 672, "size": 14, "align": "center", "bold": True, "fill": clot},
    ]
    return {"width": 1280, "height": 720, "fps": 30, "duration_s": 6.0, "bg0": "#f5efe6ff", "bg1": "#e5dacbff", "shader_hlsl": HLSL_PAPER, "ops": ops}


def build_style_blueprint():
    white = "#f0f9ffff"
    cyan = "#7dd3fcff"
    dim = "#38bdf877"
    ops = [
        {"op": "rect", "x": 64, "y": 54, "w": 1152, "h": 612, "fill": "none", "stroke": cyan, "sw": 2.0},
        {"op": "rect", "x": 76, "y": 66, "w": 1128, "h": 588, "fill": "none", "stroke": dim, "sw": 1.0},
        {"op": "circle", "tx": 640, "ty": 345, "r": 210, "fill": "none", "stroke": dim, "sw": 1.5, "motion": "pulse"},
        {"op": "arc", "tx": 640, "ty": 345, "r": 165, "start_deg": -90, "sweep_deg": 240, "fill": "none", "stroke": cyan, "sw": 3.0, "motion": "spin", "speed": 0.45},
        {"op": "arc", "tx": 640, "ty": 345, "r": 135, "start_deg": 40, "sweep_deg": 180, "fill": "none", "stroke": white, "sw": 1.5, "motion": "spin", "speed": -0.6},
        {"op": "line", "x1": 380, "y1": 345, "x2": 900, "y2": 345, "stroke": dim, "sw": 1.0},
        {"op": "line", "x1": 640, "y1": 100, "x2": 640, "y2": 590, "stroke": dim, "sw": 1.0},
        {"op": "crosshair", "x": 640, "y": 345, "r": 32, "gap": 8, "stroke": white, "sw": 2.0},
        {"op": "text", "text": "SCHEMATIC // 06", "font": "Consolas", "x": 108, "y": 108, "size": 20, "align": "left", "bold": True, "fill": cyan},
        {"op": "text", "text": "LIVE HLSL + VECTOR", "font": "Consolas", "x": 640, "y": 345, "size": 52, "align": "center", "bold": True, "fill": white},
        {"op": "text", "text": "ZERO ENGINE RECOMPILE", "font": "Consolas", "x": 640, "y": 402, "size": 18, "align": "center", "bold": False, "fill": cyan},
        {"op": "line", "x1": 815, "y1": 230, "x2": 945, "y2": 155, "stroke": white, "sw": 1.4},
        {"op": "line", "x1": 945, "y1": 155, "x2": 1120, "y2": 155, "stroke": white, "sw": 1.4},
        {"op": "text", "text": "D3D11 RUNTIME SHADER", "font": "Consolas", "x": 952, "y": 138, "size": 13, "align": "left", "bold": True, "fill": white},
    ]
    return {"width": 1280, "height": 720, "fps": 30, "duration_s": 4.0, "bg0": "#08203eff", "bg1": "#103a6dff", "shader_hlsl": HLSL_BLUEPRINT, "ops": ops}


def build_style_halftone():
    ink = "#14090cff"
    cream = "#fff6ebff"
    red = "#e11d48ff"
    ops = [
        {"op": "poly", "tx": 640, "ty": 360, "pts": [[-460, -180], [420, -230], [490, 170], [-420, 220]], "fill": cream, "stroke": ink, "sw": 5.0, "motion": "wiggle", "speed": 0.5, "amp": 0.35},
        {"op": "poly", "tx": 640, "ty": 360, "pts": [[-445, -165], [405, -215], [475, 155], [-405, 205]], "fill": "none", "stroke": red, "sw": 2.5, "motion": "wiggle", "speed": 0.5, "amp": 0.35},
        {"op": "circle", "tx": 225, "ty": 195, "r": 58, "fill": red, "stroke": ink, "sw": 4.0, "motion": "bob"},
        {"op": "text", "text": "ONE CALL.", "font": "Impact", "x": 640, "y": 310, "size": 108, "align": "center", "bold": False, "fill": ink, "outline": cream, "ow": 2.0, "sdx": 7, "sdy": 7, "shadow": red},
        {"op": "text", "text": "ANY ART STYLE.", "font": "Impact", "x": 640, "y": 428, "size": 76, "align": "center", "bold": False, "fill": red, "outline": ink, "ow": 3.0},
        {"op": "rect", "x": 385, "y": 500, "w": 510, "h": 44, "r": 22, "fill": ink, "stroke": ink, "sw": 2.0},
        {"op": "text", "text": "NO RECOMPILE  //  MCP DRIVEN", "font": "Consolas", "x": 640, "y": 522, "size": 18, "align": "center", "bold": True, "fill": cream},
    ]
    return {"width": 1280, "height": 720, "fps": 30, "duration_s": 4.0, "bg0": "#f8ebe0ff", "bg1": "#cf2e3eff", "shader_hlsl": HLSL_HALFTONE, "ops": ops}


def main():
    mcp = McpClient(EXE)
    info = mcp.call("initialize", {"clientInfo": {"name": "zero-recompile-demo", "version": "1.0"}})
    print("Connected ONCE to:", info["result"]["serverInfo"])

    # 1. Bloody Risograph 2.5D Mosaic (frame + full 6s MP4!)
    r1 = mcp.tool(
        "camg_run_script",
        script=build_style_mosaic(),
        save_script_path="output/style_mosaic.bvec.json",
        time_s=1.4,
        render_frame_path="output/live_style_mosaic.png",
        render_video_path="output/live_blood_mosaic.mp4",
        format="mp4",
    )
    print("1. Mosaic (same binary!):", r1)

    # 2. Architectural Blueprint CAD (SAME running MCP process, ZERO recompile!)
    r2 = mcp.tool(
        "camg_run_script",
        script=build_style_blueprint(),
        save_script_path="output/style_blueprint.bvec.json",
        time_s=1.6,
        render_frame_path="output/live_style_blueprint.png",
    )
    print("2. Blueprint (same binary!):", r2)

    # 3. Animated Halftone Swiss Comic Poster (SAME running MCP process, ZERO recompile!)
    r3 = mcp.tool(
        "camg_run_script",
        script=build_style_halftone(),
        save_script_path="output/style_halftone.bvec.json",
        time_s=1.2,
        render_frame_path="output/live_style_halftone.png",
    )
    print("3. Halftone (same binary!):", r3)

    mcp.close()


if __name__ == "__main__":
    main()
