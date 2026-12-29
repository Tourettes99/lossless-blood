"""Drives Lossless Blood's live MCP stdio server to build & render a 12.2s, 6-scene 2D motion graphics commercial."""
import json
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXE = os.path.join(ROOT, "lossless-blood.exe")
PROJ = os.path.join(ROOT, "output", "lossless_blood_commercial.camg.json")
MP4 = os.path.join(ROOT, "output", "lossless_blood_commercial.mp4")

os.makedirs(os.path.join(ROOT, "output"), exist_ok=True)


class McpClient:
    def __init__(self, exe, project_path):
        self.proc = subprocess.Popen(
            [exe, "--mcp", "--project", project_path, "--ram-mb", "1024"],
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
            encoding="utf-8",
            cwd=ROOT,
        )
        self.seq = 0

    def call(self, method, params=None):
        self.seq += 1
        msg = {"jsonrpc": "2.0", "id": self.seq, "method": method, "params": params or {}}
        self.proc.stdin.write(json.dumps(msg) + "\n")
        self.proc.stdin.flush()
        line = self.proc.stdout.readline()
        if not line:
            err = self.proc.stderr.read()
            raise RuntimeError(f"MCP EOF on {method}: {err}")
        return json.loads(line)

    def tool(self, name, **args):
        res = self.call("tools/call", {"name": name, "arguments": args})
        if "error" in res:
            raise RuntimeError(f"MCP error in {name}: {res['error']}")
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


def add_layer(mcp, **kw):
    return mcp.tool("camg_add_layer", **kw)["id"]


def kf(mcp, lid, time_s, **kw):
    return mcp.tool("camg_add_keyframe", id=lid, time_s=time_s, **kw)


def main():
    mcp = McpClient(EXE, PROJ)
    init = mcp.call("initialize", {"clientInfo": {"name": "commercial-director", "version": "1.0"}})
    print("MCP Connected:", init["result"]["serverInfo"])

    hw = mcp.tool("camg_list_templates")["hardware"]
    print("Hardware:", hw)

    # Create crisp 1280x720 30 FPS 12.2-second commercial project
    mcp.tool(
        "camg_new_project",
        title="Lossless Blood — Commercial",
        width=1280,
        height=720,
        fps=30,
        duration_s=12.2,
        theme_idx=0,  # Blood obsidian/crimson
        bg_style="aurora",
    )

    # Persistent subtle corner brand badge (top-left, throughout Scenes 2-5)
    add_layer(mcp, kind="circle", x=0.042, y=0.075, w=0.016, h=0.016, color="#ff1f4b", color2="#fb7185", glow=0.75, motion="pulse", speed=1.4, start_s=2.0, end_s=10.2, fade_s=0.25)
    add_layer(mcp, kind="text", text="LOSSLESS BLOOD", x=0.145, y=0.075, h=0.024, color="#ffe4e6", glow=0.2, motion="still", start_s=2.0, end_s=10.2, fade_s=0.25)

    # Progress comet along very bottom across whole commercial
    pbar = add_layer(mcp, kind="rect", x=0.04, y=0.985, w=0.065, h=0.006, extra=0.003, color="#ff1f4b", color2="#fbbf24", glow=0.7, motion="still", start_s=0.0, end_s=12.2)
    kf(mcp, pbar, 0.0, x=0.04, y=0.985, scale=1.0, ease="linear")
    kf(mcp, pbar, 12.2, x=0.96, y=0.985, scale=1.0, ease="linear")

    # =========================================================================
    # SCENE 1 (0.0s -> 2.1s): THE HOOK — "MOTION GRAPHICS / REBORN."
    # =========================================================================
    s1_r1 = add_layer(mcp, kind="ring", x=0.5, y=0.5, w=0.38, h=0.38, extra=0.014, color="#ff1f4b", color2="#9f1239", glow=1.1, motion="spin", speed=0.8, start_s=0.0, end_s=2.1, fade_s=0.22)
    kf(mcp, s1_r1, 0.0, scale=0.35, ease="bouncy")
    kf(mcp, s1_r1, 0.65, scale=1.05, ease="bouncy")
    kf(mcp, s1_r1, 2.05, scale=1.35, opacity=0.0, ease="snap")

    s1_r2 = add_layer(mcp, kind="ring", x=0.5, y=0.5, w=0.26, h=0.26, extra=0.008, color="#fb7185", color2="#ff1f4b", glow=0.85, motion="pulse", speed=1.6, start_s=0.1, end_s=2.1, fade_s=0.2)
    kf(mcp, s1_r2, 0.1, scale=0.25, ease="elastic")
    kf(mcp, s1_r2, 0.85, scale=1.0, ease="smooth")

    add_layer(mcp, kind="sparkle", x=0.5, y=0.5, w=0.55, h=0.55, color="#ff1f4b", color2="#fbbf24", glow=1.0, extra=11.0, motion="still", start_s=0.0, end_s=2.1, fade_s=0.25)
    add_layer(mcp, kind="circle", x=0.22, y=0.28, w=0.038, h=0.038, color="#ff1f4b", color2="#fbbf24", glow=0.9, motion="orbit", speed=1.3, start_s=0.0, end_s=2.1, fade_s=0.2)
    add_layer(mcp, kind="circle", x=0.78, y=0.72, w=0.030, h=0.030, color="#fb7185", color2="#fff1f2", glow=0.8, motion="orbit", speed=1.1, start_s=0.0, end_s=2.1, fade_s=0.2)

    s1_eye = add_layer(mcp, kind="text", text="MOTION GRAPHICS", x=0.5, y=0.33, h=0.042, color="#fb7185", glow=0.4, motion="still", start_s=0.15, end_s=2.05, fade_s=0.2)
    kf(mcp, s1_eye, 0.15, y=0.27, opacity=0.0, ease="smooth")
    kf(mcp, s1_eye, 0.55, y=0.33, opacity=1.0, ease="bouncy")

    s1_hero = add_layer(mcp, kind="text", text="REBORN.", x=0.5, y=0.50, h=0.175, color="#fff1f2", glow=0.95, motion="still", start_s=0.28, end_s=2.1, fade_s=0.18)
    kf(mcp, s1_hero, 0.28, scale=0.55, opacity=0.0, ease="bouncy")
    kf(mcp, s1_hero, 0.72, scale=1.06, opacity=1.0, ease="bouncy")
    kf(mcp, s1_hero, 1.5, scale=1.0, opacity=1.0, ease="smooth")
    kf(mcp, s1_hero, 2.08, scale=1.18, opacity=0.0, ease="snap")

    s1_bar = add_layer(mcp, kind="rect", x=0.5, y=0.67, w=0.28, h=0.011, extra=0.006, color="#ff1f4b", color2="#fb7185", glow=0.9, motion="still", start_s=0.48, end_s=2.05, fade_s=0.18)
    kf(mcp, s1_bar, 0.48, scale=0.08, ease="snap")
    kf(mcp, s1_bar, 0.90, scale=1.0, ease="bouncy")

    # =========================================================================
    # SCENE 2 (2.0s -> 4.1s): THE CONTRAST — "NO BLOAT. / NO LAG. / PURE SPEED."
    # =========================================================================
    # Deep dramatic backdrop card wipe
    s2_bg = add_layer(mcp, kind="rect", x=0.5, y=0.5, w=0.92, h=0.52, extra=0.01, color="#16040a", color2="#2f0714", glow=0.1, opacity=0.92, motion="still", start_s=1.98, end_s=4.15, fade_s=0.18)
    kf(mcp, s2_bg, 1.98, x=0.5, y=0.5, scale=1.0, ease="smooth")

    # Diagonal-feel kinetic accent bars
    s2_lbar = add_layer(mcp, kind="rect", x=0.11, y=0.5, w=0.014, h=0.32, extra=0.007, color="#ff1f4b", color2="#9f1239", glow=0.9, motion="still", start_s=2.05, end_s=4.1, fade_s=0.18)
    kf(mcp, s2_lbar, 2.05, y=0.82, scale=0.3, ease="snap")
    kf(mcp, s2_lbar, 2.45, y=0.50, scale=1.0, ease="bouncy")

    s2_t1 = add_layer(mcp, kind="text", text="NO BLOAT.", x=0.5, y=0.30, h=0.105, color="#fb7185", glow=0.55, motion="still", start_s=2.12, end_s=4.1, fade_s=0.18)
    kf(mcp, s2_t1, 2.12, x=0.22, opacity=0.0, ease="snap")
    kf(mcp, s2_t1, 2.52, x=0.50, opacity=1.0, ease="bouncy")

    s2_t2 = add_layer(mcp, kind="text", text="NO LAG.", x=0.5, y=0.49, h=0.118, color="#fff1f2", glow=0.7, motion="still", start_s=2.48, end_s=4.1, fade_s=0.18)
    kf(mcp, s2_t2, 2.48, x=0.78, opacity=0.0, ease="snap")
    kf(mcp, s2_t2, 2.88, x=0.50, opacity=1.0, ease="bouncy")

    s2_pill = add_layer(mcp, kind="rect", x=0.5, y=0.71, w=0.34, h=0.068, extra=0.055, color="#ff1f4b", color2="#e11d48", glow=0.95, motion="pulse", speed=1.4, start_s=2.92, end_s=4.1, fade_s=0.2)
    kf(mcp, s2_pill, 2.92, scale=0.35, opacity=0.0, ease="bouncy")
    kf(mcp, s2_pill, 3.28, scale=1.0, opacity=1.0, ease="bouncy")

    s2_t3 = add_layer(mcp, kind="text", text="PURE SPEED.", x=0.5, y=0.71, h=0.058, color="#fff1f2", glow=0.3, motion="still", start_s=2.98, end_s=4.1, fade_s=0.18)
    kf(mcp, s2_t3, 2.98, scale=0.55, opacity=0.0, ease="bouncy")
    kf(mcp, s2_t3, 3.34, scale=1.0, opacity=1.0, ease="bouncy")

    add_layer(mcp, kind="wave", x=0.5, y=0.88, w=0.82, h=0.045, extra=0.012, color="#ff1f4b", color2="#fbbf24", glow=0.9, motion="still", start_s=2.1, end_s=4.1, fade_s=0.25)

    # =========================================================================
    # SCENE 3 (4.05s -> 6.65s): THE HYBRID ENGINE — 3 Feature Cards (GPU/RAM/CPU)
    # =========================================================================
    s3_eye = add_layer(mcp, kind="text", text="HYBRID RENDER ENGINE", x=0.5, y=0.17, h=0.055, color="#fff1f2", glow=0.55, motion="still", start_s=4.12, end_s=6.6, fade_s=0.2)
    kf(mcp, s3_eye, 4.12, y=0.12, opacity=0.0, ease="smooth")
    kf(mcp, s3_eye, 4.45, y=0.17, opacity=1.0, ease="bouncy")

    # Connecting glowing wave behind cards
    add_layer(mcp, kind="wave", x=0.5, y=0.52, w=0.80, h=0.12, extra=0.015, color="#e11d48", color2="#38bdf8", glow=0.85, motion="still", start_s=4.15, end_s=6.6, fade_s=0.25)

    # Card 1: GPU
    c1 = add_layer(mcp, kind="rect", x=0.185, y=0.51, w=0.205, h=0.205, extra=0.04, color="#230710", color2="#5c0b22", glow=0.85, motion="still", start_s=4.2, end_s=6.6, fade_s=0.2)
    kf(mcp, c1, 4.2, y=0.72, scale=0.65, opacity=0.0, ease="bouncy")
    kf(mcp, c1, 4.65, y=0.51, scale=1.0, opacity=1.0, ease="bouncy")
    add_layer(mcp, kind="circle", x=0.185, y=0.38, w=0.040, h=0.040, color="#ff1f4b", color2="#fb7185", glow=0.9, motion="pulse", speed=1.4, start_s=4.35, end_s=6.6, fade_s=0.2)
    add_layer(mcp, kind="text", text="GPU", x=0.185, y=0.49, h=0.068, color="#fff1f2", glow=0.5, motion="still", start_s=4.35, end_s=6.6, fade_s=0.2)
    add_layer(mcp, kind="text", text="633 FPS", x=0.185, y=0.59, h=0.046, color="#ff5e7e", glow=0.5, motion="still", start_s=4.45, end_s=6.6, fade_s=0.2)
    add_layer(mcp, kind="text", text="D3D11 HLSL 5.0", x=0.185, y=0.66, h=0.024, color="#f4c2cc", glow=0.1, motion="still", start_s=4.5, end_s=6.6, fade_s=0.2)

    # Card 2: RAM (Center Hero Highlight)
    c2 = add_layer(mcp, kind="rect", x=0.50, y=0.51, w=0.225, h=0.225, extra=0.04, color="#2a1606", color2="#78350f", glow=1.05, motion="still", start_s=4.42, end_s=6.6, fade_s=0.2)
    kf(mcp, c2, 4.42, y=0.74, scale=0.65, opacity=0.0, ease="bouncy")
    kf(mcp, c2, 4.88, y=0.51, scale=1.0, opacity=1.0, ease="bouncy")
    add_layer(mcp, kind="diamond", x=0.50, y=0.37, w=0.043, h=0.050, color="#fbbf24", color2="#fef08a", glow=1.0, motion="spin", speed=0.8, start_s=4.55, end_s=6.6, fade_s=0.2)
    add_layer(mcp, kind="text", text="RAM", x=0.50, y=0.49, h=0.076, color="#fffbeb", glow=0.6, motion="still", start_s=4.55, end_s=6.6, fade_s=0.2)
    add_layer(mcp, kind="text", text="7,000 FPS", x=0.50, y=0.60, h=0.050, color="#fbbf24", glow=0.6, motion="still", start_s=4.65, end_s=6.6, fade_s=0.2)
    add_layer(mcp, kind="text", text="ZERO-GC LRU CACHE", x=0.50, y=0.675, h=0.024, color="#fde68a", glow=0.1, motion="still", start_s=4.7, end_s=6.6, fade_s=0.2)

    # Card 3: CPU
    c3 = add_layer(mcp, kind="rect", x=0.815, y=0.51, w=0.205, h=0.205, extra=0.04, color="#091a2e", color2="#0e4a70", glow=0.85, motion="still", start_s=4.65, end_s=6.6, fade_s=0.2)
    kf(mcp, c3, 4.65, y=0.72, scale=0.65, opacity=0.0, ease="bouncy")
    kf(mcp, c3, 5.10, y=0.51, scale=1.0, opacity=1.0, ease="bouncy")
    add_layer(mcp, kind="star", x=0.815, y=0.38, w=0.044, h=0.044, color="#38bdf8", color2="#e0f2fe", glow=0.95, motion="spin", speed=1.2, start_s=4.78, end_s=6.6, fade_s=0.2)
    add_layer(mcp, kind="text", text="CPU", x=0.815, y=0.49, h=0.068, color="#f0f9ff", glow=0.5, motion="still", start_s=4.78, end_s=6.6, fade_s=0.2)
    add_layer(mcp, kind="text", text="16 THREADS", x=0.815, y=0.59, h=0.042, color="#38bdf8", glow=0.5, motion="still", start_s=4.88, end_s=6.6, fade_s=0.2)
    add_layer(mcp, kind="text", text="BLOOD POOLTASKS", x=0.815, y=0.66, h=0.024, color="#bae6fd", glow=0.1, motion="still", start_s=4.95, end_s=6.6, fade_s=0.2)

    add_layer(mcp, kind="text", text="MP4 H.264 EXPORT: 120 FRAMES IN 0.8s", x=0.5, y=0.85, h=0.036, color="#fb7185", glow=0.35, motion="pulse", speed=0.9, start_s=5.1, end_s=6.6, fade_s=0.25)

    # =========================================================================
    # SCENE 4 (6.55s -> 8.85s): PURE 2D CRAFT — Geometric Symphony
    # =========================================================================
    add_layer(mcp, kind="rect", x=0.5, y=0.5, w=0.95, h=0.54, extra=0.01, color="#260612", color2="#5e0d2a", glow=0.0, opacity=0.92, motion="still", start_s=6.55, end_s=8.85, fade_s=0.2)
    add_layer(mcp, kind="ring", x=0.5, y=0.5, w=0.40, h=0.40, extra=0.016, color="#ff1f4b", color2="#fbbf24", glow=1.1, motion="pulse", speed=1.3, start_s=6.6, end_s=8.85, fade_s=0.2)
    add_layer(mcp, kind="ring", x=0.5, y=0.5, w=0.29, h=0.29, extra=0.010, color="#fff1f2", color2="#fb7185", glow=0.85, motion="spin", speed=0.9, start_s=6.65, end_s=8.85, fade_s=0.2)
    add_layer(mcp, kind="sparkle", x=0.5, y=0.5, w=0.52, h=0.52, color="#fbbf24", color2="#ff1f4b", glow=1.0, extra=29.0, motion="still", start_s=6.6, end_s=8.85, fade_s=0.22)

    add_layer(mcp, kind="heart", x=0.17, y=0.32, w=0.095, h=0.095, color="#ff1f4b", color2="#fda4af", glow=0.95, motion="pulse", speed=1.6, start_s=6.68, end_s=8.85, fade_s=0.2)
    add_layer(mcp, kind="star", x=0.83, y=0.30, w=0.095, h=0.095, color="#fbbf24", color2="#fffbeb", glow=1.0, motion="spin", speed=1.4, start_s=6.72, end_s=8.85, fade_s=0.2)
    add_layer(mcp, kind="diamond", x=0.19, y=0.72, w=0.080, h=0.095, color="#38bdf8", color2="#e0f2fe", glow=0.9, motion="wiggle", speed=1.3, start_s=6.76, end_s=8.85, fade_s=0.2)
    add_layer(mcp, kind="triangle", x=0.81, y=0.72, w=0.085, h=0.085, color="#34d399", color2="#d1fae5", glow=0.85, motion="bounce", speed=1.3, start_s=6.80, end_s=8.85, fade_s=0.2)

    s4_card = add_layer(mcp, kind="rect", x=0.5, y=0.50, w=0.45, h=0.17, extra=0.055, color="#120308", color2="#3b0718", glow=0.95, opacity=0.92, motion="still", start_s=6.72, end_s=8.85, fade_s=0.2)
    kf(mcp, s4_card, 6.72, scale=0.4, opacity=0.0, ease="bouncy")
    kf(mcp, s4_card, 7.18, scale=1.0, opacity=0.92, ease="bouncy")

    s4_h = add_layer(mcp, kind="text", text="100% 2D CRAFT", x=0.5, y=0.46, h=0.072, color="#fff1f2", glow=0.55, motion="still", start_s=6.85, end_s=8.85, fade_s=0.2)
    kf(mcp, s4_h, 6.85, scale=0.7, opacity=0.0, ease="bouncy")
    kf(mcp, s4_h, 7.22, scale=1.0, opacity=1.0, ease="bouncy")
    add_layer(mcp, kind="text", text="HAND-MADE OR AI-DIRECTED", x=0.5, y=0.58, h=0.032, color="#fda4af", glow=0.2, motion="still", start_s=7.0, end_s=8.85, fade_s=0.2)

    # =========================================================================
    # SCENE 5 (8.8s -> 10.25s): MCP AI CO-PILOT — Radar & Live Hot-Reload
    # =========================================================================
    add_layer(mcp, kind="rect", x=0.5, y=0.5, w=0.95, h=0.54, extra=0.01, color="#09040b", color2="#1c081a", glow=0.0, opacity=0.95, motion="still", start_s=8.78, end_s=10.25, fade_s=0.18)
    s5_r1 = add_layer(mcp, kind="ring", x=0.5, y=0.5, w=0.35, h=0.35, extra=0.008, color="#38bdf8", color2="#ff1f4b", glow=0.95, motion="still", start_s=8.82, end_s=10.25, fade_s=0.2)
    kf(mcp, s5_r1, 8.82, scale=0.3, ease="snap")
    kf(mcp, s5_r1, 9.5, scale=1.18, ease="smooth")
    s5_r2 = add_layer(mcp, kind="ring", x=0.5, y=0.5, w=0.22, h=0.22, extra=0.010, color="#ff1f4b", color2="#38bdf8", glow=0.95, motion="pulse", speed=2.0, start_s=8.88, end_s=10.25, fade_s=0.2)
    kf(mcp, s5_r2, 8.88, scale=0.3, ease="bouncy")
    kf(mcp, s5_r2, 9.25, scale=1.0, ease="bouncy")

    add_layer(mcp, kind="circle", x=0.30, y=0.40, w=0.028, h=0.028, color="#38bdf8", color2="#ffffff", glow=1.0, motion="orbit", speed=1.8, start_s=8.85, end_s=10.25, fade_s=0.18)
    add_layer(mcp, kind="circle", x=0.70, y=0.60, w=0.028, h=0.028, color="#ff1f4b", color2="#fff1f2", glow=1.0, motion="orbit", speed=1.5, start_s=8.85, end_s=10.25, fade_s=0.18)

    s5_h = add_layer(mcp, kind="text", text="MCP NATIVE", x=0.5, y=0.46, h=0.105, color="#fff1f2", glow=0.85, motion="still", start_s=8.90, end_s=10.25, fade_s=0.16)
    kf(mcp, s5_h, 8.90, scale=0.6, opacity=0.0, ease="bouncy")
    kf(mcp, s5_h, 9.26, scale=1.02, opacity=1.0, ease="bouncy")
    add_layer(mcp, kind="text", text="13 TOOLS  |  LIVE HOT-RELOAD", x=0.5, y=0.62, h=0.036, color="#7dd3fc", glow=0.4, motion="still", start_s=9.05, end_s=10.25, fade_s=0.18)

    # =========================================================================
    # SCENE 6 (10.2s -> 12.2s): HERO FINALE + CALL TO ACTION
    # =========================================================================
    s6_r1 = add_layer(mcp, kind="ring", x=0.5, y=0.46, w=0.41, h=0.41, extra=0.015, color="#ff1f4b", color2="#9f1239", glow=1.15, motion="pulse", speed=1.2, start_s=10.2, end_s=12.2, fade_s=0.22)
    kf(mcp, s6_r1, 10.2, scale=0.45, ease="bouncy")
    kf(mcp, s6_r1, 10.75, scale=1.0, ease="bouncy")
    add_layer(mcp, kind="ring", x=0.5, y=0.46, w=0.31, h=0.31, extra=0.008, color="#fbbf24", color2="#ff1f4b", glow=0.95, motion="spin", speed=0.7, start_s=10.25, end_s=12.2, fade_s=0.22)
    add_layer(mcp, kind="sparkle", x=0.5, y=0.46, w=0.55, h=0.55, color="#ff1f4b", color2="#fbbf24", glow=1.0, extra=77.0, motion="still", start_s=10.22, end_s=12.2, fade_s=0.25)
    add_layer(mcp, kind="wave", x=0.5, y=0.87, w=0.88, h=0.055, extra=0.013, color="#ff1f4b", color2="#fb7185", glow=0.95, motion="still", start_s=10.22, end_s=12.2, fade_s=0.25)

    s6_t1 = add_layer(mcp, kind="text", text="LOSSLESS", x=0.5, y=0.36, h=0.135, color="#fff1f2", glow=0.85, motion="still", start_s=10.28, end_s=12.2, fade_s=0.18)
    kf(mcp, s6_t1, 10.28, y=0.30, scale=0.7, opacity=0.0, ease="bouncy")
    kf(mcp, s6_t1, 10.72, y=0.36, scale=1.0, opacity=1.0, ease="bouncy")

    s6_t2 = add_layer(mcp, kind="text", text="BLOOD", x=0.5, y=0.53, h=0.125, color="#ff476c", glow=1.1, motion="pulse", speed=1.2, start_s=10.42, end_s=12.2, fade_s=0.18)
    kf(mcp, s6_t2, 10.42, scale=0.6, opacity=0.0, ease="bouncy")
    kf(mcp, s6_t2, 10.85, scale=1.04, opacity=1.0, ease="bouncy")

    s6_cta = add_layer(mcp, kind="rect", x=0.5, y=0.74, w=0.27, h=0.058, extra=0.05, color="#ff1f4b", color2="#be123c", glow=1.0, motion="pulse", speed=1.4, start_s=10.75, end_s=12.2, fade_s=0.2)
    kf(mcp, s6_cta, 10.75, scale=0.4, opacity=0.0, ease="bouncy")
    kf(mcp, s6_cta, 11.15, scale=1.0, opacity=1.0, ease="bouncy")
    add_layer(mcp, kind="text", text="BUILD FASTER", x=0.5, y=0.74, h=0.042, color="#fff1f2", glow=0.3, motion="still", start_s=10.82, end_s=12.2, fade_s=0.2)
    add_layer(mcp, kind="text", text="PURE BLOOD  |  GPU + CPU + RAM  |  MCP", x=0.5, y=0.84, h=0.025, color="#fda4af", glow=0.15, motion="still", start_s=10.95, end_s=12.2, fade_s=0.2)

    # Save .camg.json project file
    mcp.tool("camg_save_project", path=PROJ)

    # Render 6 storyboard verification frames (1 per scene!)
    beats = [
        ("ad_s1_hook.png", 1.1),
        ("ad_s2_contrast.png", 3.4),
        ("ad_s3_engine.png", 5.6),
        ("ad_s4_craft.png", 7.8),
        ("ad_s5_mcp.png", 9.6),
        ("ad_s6_finale.png", 11.4),
    ]
    for fname, t in beats:
        r = mcp.tool("camg_render_frame", time_s=t, output_path=f"output/{fname}", engine="auto")
        print(f"Frame {fname} @{t}s -> {r}")

    # Render FULL 1280x720 30 FPS H.264 MP4 Commercial!
    vid = mcp.tool("camg_render_video", output_path=MP4, format="mp4", engine="auto", open_viewer=False)
    print("Video export:", vid)

    mcp.close()


if __name__ == "__main__":
    main()
