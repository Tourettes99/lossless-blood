"""Directs a clean, minimal, enterprise-grade 2D motion graphics spot via Lossless Blood MCP.
Zero clipart, zero neon rainbow glow, zero muddy shadows — pure editorial restraint:
matte obsidian + subtle film grain + architectural hairline overlays + crisp typography.
"""
import json
import os
import subprocess

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXE = os.path.join(ROOT, "lossless-blood-v4.exe")
PROJ = os.path.join(ROOT, "output", "lossless_blood_enterprise.camg.json")
MP4 = os.path.join(ROOT, "output", "lossless_blood_enterprise.mp4")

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
            raise RuntimeError(f"MCP EOF on {method}: {self.proc.stderr.read()}")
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


def L(mcp, **kw):
    kw.setdefault("motion", "still")
    return mcp.tool("camg_add_layer", **kw)["id"]


def kf(mcp, lid, time_s, **kw):
    return mcp.tool("camg_add_keyframe", id=lid, time_s=time_s, **kw)


def add_corner_ticks(mcp, dur):
    # Razor-thin 1px architectural L-corner frame ticks (aspect-corrected for 16:9!)
    asp = 16.0 / 9.0
    col = "#3f3f46"
    col2 = "#52525b"
    t = 0.0011       # half-thickness in height units (~1.6px total)
    ln = 0.018       # half-length in height units
    ln_x = ln / asp  # half-length in normalized x units
    t_x = t / asp
    # Anchor outer corners at (0.045, 0.068) .. (0.955, 0.932)
    ox, oy = 0.045, 0.068
    for (sx, sy) in [(-1, -1), (1, -1), (-1, 1), (1, 1)]:
        cx = 0.5 + sx * (0.5 - ox)
        cy = 0.5 + sy * (0.5 - oy)
        hx = cx - sx * ln_x
        vy = cy - sy * ln
        L(mcp, kind="rect", x=hx, y=cy, w=ln, h=t, extra=0.0, color=col, color2=col2, glow=0.0, opacity=0.85, start_s=0.0, end_s=dur)
        L(mcp, kind="rect", x=cx - sx * t_x, y=vy, w=t, h=ln, extra=0.0, color=col, color2=col2, glow=0.0, opacity=0.85, start_s=0.0, end_s=dur)


def main():
    dur = 12.0
    mcp = McpClient(EXE, PROJ)
    mcp.call("initialize", {"clientInfo": {"name": "enterprise-spot", "version": "1.0"}})

    # Matte obsidian editorial backdrop — subtle architectural micro-grid + cinema sheen + fine film grain
    mcp.tool(
        "camg_new_project",
        title="Lossless Blood — Keynote Spot",
        width=1280,
        height=720,
        fps=30,
        duration_s=dur,
        bg_style="editorial",
        bg0="#09090b",
        bg1="#131317",
        accent="#e11d48",
        vignette=0.35,
    )

    # Persistent minimal cinema overlay: corner ticks + subtle top wordmark + razor-thin bottom progress rule
    add_corner_ticks(mcp, dur)
    L(mcp, kind="circle", x=0.072, y=0.095, w=0.0055, h=0.0055, color="#e11d48", color2="#e11d48", glow=0.0, opacity=0.95, start_s=2.4, end_s=9.8, fade_s=0.3)
    L(mcp, kind="text", text="LOSSLESS BLOOD", x=0.145, y=0.095, h=0.019, color="#d4d4d8", glow=0.05, opacity=0.85, start_s=2.4, end_s=9.8, fade_s=0.3)
    L(mcp, kind="text", text="01  /  1280×720  ·  30 FPS", x=0.845, y=0.095, h=0.017, color="#71717a", glow=0.0, opacity=0.85, start_s=0.2, end_s=11.8, fade_s=0.3)

    # Thin bottom progress track + smooth crimson indicator bar
    L(mcp, kind="rect", x=0.5, y=0.932, w=0.74, h=0.0011, extra=0.0, color="#27272a", color2="#27272a", glow=0.0, opacity=0.85, start_s=0.0, end_s=dur)
    prog = L(mcp, kind="rect", x=0.10, y=0.932, w=0.032, h=0.0020, extra=0.001, color="#e11d48", color2="#f43f5e", glow=0.0, opacity=1.0, start_s=0.0, end_s=dur)
    kf(mcp, prog, 0.0, x=0.10, y=0.932, ease="linear")
    kf(mcp, prog, dur, x=0.90, y=0.932, ease="linear")

    # Subtle animated vertical hairline light-sweep overlay
    sweep = L(mcp, kind="rect", x=0.0, y=0.5, w=0.0010, h=0.40, extra=0.0, color="#e11d48", color2="#ffffff", glow=0.0, opacity=0.10, start_s=0.2, end_s=11.8)
    kf(mcp, sweep, 0.2, x=0.08, y=0.5, opacity=0.0, ease="smooth")
    kf(mcp, sweep, 2.2, x=0.92, y=0.5, opacity=0.12, ease="smooth")
    kf(mcp, sweep, 4.8, x=0.08, y=0.5, opacity=0.0, ease="smooth")
    kf(mcp, sweep, 7.6, x=0.92, y=0.5, opacity=0.12, ease="smooth")
    kf(mcp, sweep, 10.2, x=0.5, y=0.5, opacity=0.0, ease="smooth")

    # =========================================================================
    # SCENE 1 (0.0s -> 2.4s): CALM, ICONIC INTRO
    # =========================================================================
    s1_eye = L(mcp, kind="text", text="INTRODUCING", x=0.5, y=0.355, h=0.022, color="#e11d48", glow=0.15, start_s=0.15, end_s=2.45, fade_s=0.35)
    kf(mcp, s1_eye, 0.15, y=0.375, opacity=0.0, ease="smooth")
    kf(mcp, s1_eye, 0.65, y=0.355, opacity=1.0, ease="smooth")

    s1_h = L(mcp, kind="text", text="Lossless Blood", x=0.5, y=0.475, h=0.115, color="#fafafa", glow=0.22, start_s=0.30, end_s=2.45, fade_s=0.35)
    kf(mcp, s1_h, 0.30, y=0.505, opacity=0.0, ease="smooth")
    kf(mcp, s1_h, 0.85, y=0.475, opacity=1.0, ease="smooth")

    s1_rule = L(mcp, kind="rect", x=0.5, y=0.585, w=0.09, h=0.0020, extra=0.001, color="#e11d48", color2="#e11d48", glow=0.0, start_s=0.55, end_s=2.4, fade_s=0.3)
    kf(mcp, s1_rule, 0.55, scale=0.15, opacity=0.0, ease="smooth")
    kf(mcp, s1_rule, 1.05, scale=1.0, opacity=1.0, ease="smooth")

    s1_sub = L(mcp, kind="text", text="2D motion graphics. Engineered for speed.", x=0.5, y=0.645, h=0.030, color="#a1a1aa", glow=0.0, start_s=0.65, end_s=2.45, fade_s=0.35)
    kf(mcp, s1_sub, 0.65, y=0.665, opacity=0.0, ease="smooth")
    kf(mcp, s1_sub, 1.15, y=0.645, opacity=1.0, ease="smooth")

    # =========================================================================
    # SCENE 2 (2.4s -> 4.8s): CLEAN TYPOGRAPHIC STATEMENT
    # =========================================================================
    s2_t1 = L(mcp, kind="text", text="Zero bloat.", x=0.5, y=0.415, h=0.092, color="#71717a", glow=0.20, start_s=2.45, end_s=4.85, fade_s=0.30)
    kf(mcp, s2_t1, 2.45, y=0.445, opacity=0.0, ease="smooth")
    kf(mcp, s2_t1, 2.90, y=0.415, opacity=1.0, ease="smooth")

    s2_t2 = L(mcp, kind="text", text="Zero dropped frames.", x=0.5, y=0.545, h=0.092, color="#fafafa", glow=0.22, start_s=2.95, end_s=4.85, fade_s=0.30)
    kf(mcp, s2_t2, 2.95, y=0.575, opacity=0.0, ease="smooth")
    kf(mcp, s2_t2, 3.40, y=0.545, opacity=1.0, ease="smooth")

    s2_rule = L(mcp, kind="rect", x=0.5, y=0.645, w=0.26, h=0.0020, extra=0.0, color="#e11d48", color2="#f43f5e", glow=0.0, start_s=3.25, end_s=4.8, fade_s=0.28)
    kf(mcp, s2_rule, 3.25, scale=0.05, ease="smooth")
    kf(mcp, s2_rule, 3.85, scale=1.0, ease="smooth")

    # =========================================================================
    # SCENE 3 (4.8s -> 7.6s): APPLE-STYLE CLEAN METRICS (Hairline Dividers Only!)
    # =========================================================================
    s3_eye = L(mcp, kind="text", text="MEASURED PERFORMANCE  ·  960 × 540", x=0.5, y=0.28, h=0.021, color="#a1a1aa", glow=0.05, start_s=4.85, end_s=7.65, fade_s=0.3)

    # Top & bottom hairline rules framing the metric band
    L(mcp, kind="rect", x=0.5, y=0.36, w=0.72, h=0.0014, extra=0.0, color="#27272a", color2="#3f3f46", glow=0.0, opacity=0.9, start_s=4.88, end_s=7.65, fade_s=0.3)
    L(mcp, kind="rect", x=0.5, y=0.67, w=0.72, h=0.0014, extra=0.0, color="#27272a", color2="#3f3f46", glow=0.0, opacity=0.9, start_s=4.88, end_s=7.65, fade_s=0.3)
    # Vertical hairline dividers
    L(mcp, kind="rect", x=0.355, y=0.515, w=0.0014, h=0.11, extra=0.0, color="#27272a", color2="#3f3f46", glow=0.0, opacity=0.9, start_s=4.95, end_s=7.65, fade_s=0.3)
    L(mcp, kind="rect", x=0.645, y=0.515, w=0.0014, h=0.11, extra=0.0, color="#27272a", color2="#3f3f46", glow=0.0, opacity=0.9, start_s=4.95, end_s=7.65, fade_s=0.3)

    # Metric 1: GPU
    m1 = L(mcp, kind="text", text="633 fps", x=0.215, y=0.465, h=0.070, color="#fafafa", glow=0.22, start_s=4.95, end_s=7.65, fade_s=0.3)
    kf(mcp, m1, 4.95, y=0.49, opacity=0.0, ease="smooth")
    kf(mcp, m1, 5.40, y=0.465, opacity=1.0, ease="smooth")
    L(mcp, kind="text", text="Direct3D 11 GPU", x=0.215, y=0.562, h=0.025, color="#e11d48", glow=0.05, start_s=5.08, end_s=7.65, fade_s=0.3)
    L(mcp, kind="text", text="1.58 ms per frame", x=0.215, y=0.610, h=0.020, color="#71717a", glow=0.0, start_s=5.12, end_s=7.65, fade_s=0.3)

    # Metric 2: RAM (Center)
    m2 = L(mcp, kind="text", text="7,000 fps", x=0.50, y=0.465, h=0.076, color="#fafafa", glow=0.22, start_s=5.18, end_s=7.65, fade_s=0.3)
    kf(mcp, m2, 5.18, y=0.49, opacity=0.0, ease="smooth")
    kf(mcp, m2, 5.62, y=0.465, opacity=1.0, ease="smooth")
    L(mcp, kind="text", text="RAM frame cache", x=0.50, y=0.562, h=0.025, color="#e11d48", glow=0.05, start_s=5.30, end_s=7.65, fade_s=0.3)
    L(mcp, kind="text", text="0.14 ms cache hit", x=0.50, y=0.610, h=0.020, color="#71717a", glow=0.0, start_s=5.34, end_s=7.65, fade_s=0.3)

    # Metric 3: CPU
    m3 = L(mcp, kind="text", text="16 threads", x=0.785, y=0.465, h=0.068, color="#fafafa", glow=0.22, start_s=5.40, end_s=7.65, fade_s=0.3)
    kf(mcp, m3, 5.40, y=0.49, opacity=0.0, ease="smooth")
    kf(mcp, m3, 5.84, y=0.465, opacity=1.0, ease="smooth")
    L(mcp, kind="text", text="Parallel Blood CPU", x=0.785, y=0.562, h=0.025, color="#e11d48", glow=0.05, start_s=5.52, end_s=7.65, fade_s=0.3)
    L(mcp, kind="text", text="27.3 ms software path", x=0.785, y=0.610, h=0.020, color="#71717a", glow=0.0, start_s=5.56, end_s=7.65, fade_s=0.3)

    L(mcp, kind="text", text="Hardware H.264 export: 366 HD frames in 2.3 seconds", x=0.5, y=0.755, h=0.024, color="#a1a1aa", glow=0.0, start_s=5.65, end_s=7.65, fade_s=0.3)

    # =========================================================================
    # SCENE 4 (7.6s -> 9.8s): CLEAN ELEVATED GLASS CARD — MCP WORKFLOW
    # =========================================================================
    card = L(mcp, kind="rect", x=0.5, y=0.50, w=0.58, h=0.22, extra=0.022, color="#121216", color2="#2f2f38", glow=0.0, opacity=0.94, start_s=7.62, end_s=9.85, fade_s=0.3)
    kf(mcp, card, 7.62, y=0.53, opacity=0.0, ease="smooth")
    kf(mcp, card, 8.05, y=0.50, opacity=0.94, ease="smooth")

    # Tiny subtle crimson status dot inside card top-left
    L(mcp, kind="rect", x=0.5, y=0.335, w=0.04, h=0.0022, extra=0.001, color="#e11d48", color2="#e11d48", glow=0.0, start_s=7.78, end_s=9.82, fade_s=0.28)
    L(mcp, kind="text", text="NATIVE MCP SERVER", x=0.5, y=0.39, h=0.021, color="#e11d48", glow=0.1, start_s=7.78, end_s=9.82, fade_s=0.28)
    s4_h = L(mcp, kind="text", text="Direct by hand. Or by agent.", x=0.5, y=0.495, h=0.062, color="#fafafa", glow=0.22, start_s=7.86, end_s=9.85, fade_s=0.28)
    kf(mcp, s4_h, 7.86, y=0.52, opacity=0.0, ease="smooth")
    kf(mcp, s4_h, 8.28, y=0.495, opacity=1.0, ease="smooth")
    L(mcp, kind="text", text="13 JSON-RPC tools  ·  Live studio hot-reload  ·  Zero external dependencies", x=0.5, y=0.60, h=0.023, color="#a1a1aa", glow=0.0, start_s=8.0, end_s=9.85, fade_s=0.28)

    # =========================================================================
    # SCENE 5 (9.8s -> 12.0s): CALM, ICONIC END CARD
    # =========================================================================
    L(mcp, kind="rect", x=0.5, y=0.365, w=0.036, h=0.0022, extra=0.001, color="#e11d48", color2="#e11d48", glow=0.0, start_s=9.9, end_s=12.0, fade_s=0.35)
    s5_h = L(mcp, kind="text", text="Lossless Blood", x=0.5, y=0.475, h=0.115, color="#fafafa", glow=0.22, start_s=9.95, end_s=12.0, fade_s=0.35)
    kf(mcp, s5_h, 9.95, y=0.505, opacity=0.0, ease="smooth")
    kf(mcp, s5_h, 10.45, y=0.475, opacity=1.0, ease="smooth")
    L(mcp, kind="text", text="2D motion graphics in pure Blood.", x=0.5, y=0.598, h=0.030, color="#a1a1aa", glow=0.0, start_s=10.15, end_s=12.0, fade_s=0.35)
    L(mcp, kind="text", text="Windows  ·  Direct3D 11  ·  MCP 2024-11-05", x=0.5, y=0.678, h=0.019, color="#52525b", glow=0.0, start_s=10.35, end_s=12.0, fade_s=0.35)

    mcp.tool("camg_save_project", path=PROJ)

    beats = [
        ("ent_s1_intro.png", 1.4),
        ("ent_s2_statement.png", 3.9),
        ("ent_s3_metrics.png", 6.4),
        ("ent_s4_mcp.png", 8.8),
        ("ent_s5_endcard.png", 11.1),
    ]
    for fname, t in beats:
        r = mcp.tool("camg_render_frame", time_s=t, output_path=f"output/{fname}", engine="auto")
        print(f"Frame {fname} @{t}s -> {r}")

    vid = mcp.tool("camg_render_video", output_path=MP4, format="mp4", engine="auto", open_viewer=False)
    print("Video export:", vid)
    mcp.close()


if __name__ == "__main__":
    main()
