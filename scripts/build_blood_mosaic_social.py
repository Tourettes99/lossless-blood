"""Directs a tactile, ink-outlined 2.5D editorial motion-graphics reel in a matte bloody palette
— inspired by risograph/editorial block art — with lively, rhythmic social-media animation.
Built 100% through Lossless Blood's MCP JSON-RPC 2.0 server!
"""
import json
import os
import subprocess

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXE = os.path.join(ROOT, "lossless-blood-v5.exe")
PROJ = os.path.join(ROOT, "output", "lossless_blood_mosaic.camg.json")
MP4 = os.path.join(ROOT, "output", "lossless_blood_mosaic.mp4")

os.makedirs(os.path.join(ROOT, "output"), exist_ok=True)

# Matte Editorial Bloody Palette (matches reference's flat print aesthetic!)
PAPER_0   = "#f5efe6"
PAPER_1   = "#e7ddd0"
INK       = "#1d0e12"
CRIMSON   = "#cf2e3e"   # hero arterial red
VERMILION = "#df514a"   # warm blood coral
BURGUNDY  = "#701b29"   # deep dried blood
CLOT      = "#46232b"   # oxidized iron slate-blood
BLUSH     = "#dc8b86"   # muted plasma rose
RUST      = "#b6483f"   # dried rust terracotta
BONE      = "#dcc8b4"   # warm aged bone
CREAM     = "#fbf7f1"   # crisp outlined text fill
PLUM      = "#6e4750"   # dusty bruise mauve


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
    kw.setdefault("glow", 0.0)
    return mcp.tool("camg_add_layer", **kw)["id"]


def kf(mcp, lid, time_s, **kw):
    return mcp.tool("camg_add_keyframe", id=lid, time_s=time_s, **kw)


def block(mcp, x, y, w, h, col, col2, variant=0, t_in=0.0, dur=10.0,
          from_dx=0.0, from_dy=0.0, motion="still", speed=1.0, social_pulse=True):
    """Add an ink-outlined 2.5D block that snaps in with bouncy social energy & gently reacts on beat switches."""
    lid = L(
        mcp, kind="block", x=x, y=y, w=w, h=h, color=col, color2=col2,
        extra=float(variant), motion=motion, speed=speed,
        start_s=t_in, end_s=dur, fade_s=0.08 if t_in > 0.0 else 0.0,
    )
    if t_in > 0.0 or from_dx != 0.0 or from_dy != 0.0:
        kf(mcp, lid, t_in, x=x + from_dx, y=y + from_dy, scale=0.25, ease="bouncy")
        kf(mcp, lid, t_in + 0.42, x=x, y=y, scale=1.0, ease="bouncy")
    if social_pulse:
        # Rhythmic social beat "nod" every 2.5s when the center hero flips!
        for beat in (2.5, 5.0, 7.5):
            if beat > t_in + 0.55 and beat < dur - 0.5:
                kf(mcp, lid, beat - 0.08, x=x, y=y, scale=1.0, ease="smooth")
                kf(mcp, lid, beat + 0.14, x=x + (x - 0.5) * 0.08, y=y + (y - 0.5) * 0.08, scale=1.05, ease="bouncy")
                kf(mcp, lid, beat + 0.44, x=x, y=y, scale=1.0, ease="bouncy")
    return lid


def pixel_stairs(mcp, x0, y0, colors, step_sz=0.020, dx_dir=1, dy_dir=-1, t_in=0.5, dur=10.0):
    """Add a cute diagonal stepped pixel staircase of outlined mini squares."""
    asp = 16.0 / 9.0
    for i, col in enumerate(colors):
        px = x0 + i * (step_sz * 1.92 / asp) * dx_dir
        py = y0 + i * (step_sz * 1.92) * dy_dir
        lid = L(
            mcp, kind="block", x=px, y=py, w=step_sz, h=step_sz,
            color=col, color2=col, extra=4.0, motion="wiggle", speed=0.9 + i * 0.15,
            start_s=t_in + i * 0.08, end_s=dur, fade_s=0.06,
        )
        kf(mcp, lid, t_in + i * 0.08, x=px, y=py + 0.04, scale=0.1, ease="bouncy")
        kf(mcp, lid, t_in + i * 0.08 + 0.30, x=px, y=py, scale=1.0, ease="bouncy")


def crosshair(mcp, x, y, size=0.028, color=INK, t_in=0.4, dur=10.0, spin_speed=0.55):
    lid = L(
        mcp, kind="crosshair", x=x, y=y, w=size, h=size,
        color=color, color2=color, motion="spin", speed=spin_speed,
        start_s=t_in, end_s=dur, fade_s=0.1,
    )
    kf(mcp, lid, t_in, scale=0.1, ease="bouncy")
    kf(mcp, lid, t_in + 0.32, scale=1.0, ease="bouncy")
    return lid


def hero_beat(mcp, beat_idx, num_txt, word_txt, sub1, sub2, t0, t1, face_col=CRIMSON, inner_col=CREAM):
    """Stamp a fresh center hero tile with bold ink-outlined wordmark + crisp editorial corner index."""
    # Center hero block snaps down with playful squash-pop!
    h_box = L(
        mcp, kind="block", x=0.50, y=0.50, w=0.22, h=0.22,
        color=face_col, color2=inner_col, extra=0.0,
        start_s=t0, end_s=t1, fade_s=0.06 if beat_idx > 0 else 0.0,
    )
    kf(mcp, h_box, t0, y=0.50 - 0.06 if beat_idx == 0 else 0.50, scale=0.35 if beat_idx == 0 else 0.72, rot_deg=-6.0 if beat_idx % 2 == 0 else 6.0, ease="bouncy")
    kf(mcp, h_box, t0 + 0.34, y=0.50, scale=1.0, rot_deg=0.0, ease="bouncy")
    if t1 < 9.9:
        kf(mcp, h_box, t1 - 0.14, scale=1.0, ease="smooth")
        kf(mcp, h_box, t1, scale=0.84, rot_deg=4.0 if beat_idx % 2 == 0 else -4.0, ease="snap")

    # Tiny index number top-left ("01", "02", "03", "04")
    txt_dark = (face_col == BONE or face_col == BLUSH)
    meta_col = INK if txt_dark else CREAM
    L(mcp, kind="text", text=num_txt, x=0.415, y=0.345, h=0.036, color=meta_col, glow=0.22, start_s=t0 + 0.08, end_s=t1, fade_s=0.08)

    # Small corner crosshair inside hero tile (top-right)
    L(mcp, kind="crosshair", x=0.585, y=0.345, w=0.022, h=0.022, color=meta_col, motion="spin", speed=0.8, start_s=t0 + 0.12, end_s=t1, fade_s=0.08)

    # Bold ink-outlined hero word (glow=2.0 activates solid #1d0e12 outline + retro Consolas!)
    hw = L(mcp, kind="text", text=word_txt, x=0.50, y=0.495, h=0.095, color=CREAM, glow=2.1, start_s=t0 + 0.10, end_s=t1, fade_s=0.06)
    kf(mcp, hw, t0 + 0.10, scale=0.45, ease="bouncy")
    kf(mcp, hw, t0 + 0.42, scale=1.04, ease="bouncy")
    kf(mcp, hw, t0 + 0.65, scale=1.0, ease="smooth")

    # Crisp bottom-left micro editorial caption lines (clear of mini diagonal squares!)
    L(mcp, kind="text", text=sub1, x=0.462, y=0.630, h=0.016, color=meta_col, glow=0.10, start_s=t0 + 0.18, end_s=t1, fade_s=0.1)
    L(mcp, kind="text", text=sub2, x=0.462, y=0.658, h=0.016, color=meta_col, glow=0.10, start_s=t0 + 0.22, end_s=t1, fade_s=0.1)

    # Mini diagonal ink squares bottom-right of hero block
    for i in range(3):
        L(mcp, kind="block", x=0.562 + i * 0.014, y=0.662 - i * 0.023, w=0.011, h=0.011, color=face_col, color2=face_col, extra=4.0, start_s=t0 + 0.20 + i * 0.06, end_s=t1, fade_s=0.08)


def main():
    dur = 10.0
    mcp = McpClient(EXE, PROJ)
    mcp.call("initialize", {"clientInfo": {"name": "blood-mosaic-director", "version": "1.0"}})

    # Warm aged bone-parchment paper background with subtle organic grain
    mcp.tool(
        "camg_new_project",
        title="Lossless Blood — Mosaic Social Reel",
        width=1280,
        height=720,
        fps=30,
        duration_s=dur,
        bg_style="paper",
        bg0=PAPER_0,
        bg1=PAPER_1,
        accent=CRIMSON,
        vignette=0.08,
    )

    # =========================================================================
    # LAYER 1: BACK CLUSTER (Deep interlocking ink-outlined 2.5D bloody blocks)
    # Matches the exact rich asymmetric silhouette of the reference art!
    # =========================================================================
    # Top filler & back connector tiles
    block(mcp, 0.565, 0.225, 0.080, 0.088, PLUM, BURGUNDY, variant=3, t_in=0.14, from_dy=-0.16, motion="float", speed=0.6)
    block(mcp, 0.455, 0.315, 0.060, 0.068, RUST, BLUSH, variant=0, t_in=0.18, from_dy=-0.10)
    block(mcp, 0.515, 0.720, 0.060, 0.075, BONE, VERMILION, variant=0, t_in=0.22, from_dy=0.12)
    block(mcp, 0.615, 0.460, 0.065, 0.075, BLUSH, BURGUNDY, variant=0, t_in=0.20, from_dx=0.10)
    block(mcp, 0.455, 0.790, 0.072, 0.082, BURGUNDY, CLOT, variant=3, t_in=0.26, from_dy=0.14, motion="float", speed=0.5)

    # Mid-left & mid-right architectural frames (recessed + nested concentric!)
    block(mcp, 0.285, 0.545, 0.095, 0.145, BONE, VERMILION, variant=3, t_in=0.12, from_dx=-0.16, motion="float", speed=0.55)
    block(mcp, 0.715, 0.515, 0.100, 0.155, BURGUNDY, CRIMSON, variant=3, t_in=0.16, from_dx=0.16, motion="float", speed=0.60)

    # Outer far-left terracotta L-tile & far-right oxidized iron tile
    block(mcp, 0.210, 0.475, 0.062, 0.082, RUST, BLUSH, variant=3, t_in=0.30, from_dx=-0.18, motion="wiggle", speed=0.55)
    block(mcp, 0.795, 0.525, 0.064, 0.086, PLUM, CLOT, variant=3, t_in=0.34, from_dx=0.18, motion="wiggle", speed=0.50)

    # =========================================================================
    # LAYER 2: SIGNATURE HERO SURROUNDING BLOCKS (Nested + Recessed Frames!)
    # =========================================================================
    # Top-left nested concentric squares (signature icon block!)
    block(mcp, 0.375, 0.315, 0.118, 0.130, BURGUNDY, VERMILION, variant=2, t_in=0.06, from_dx=-0.10, from_dy=-0.12, motion="pulse", speed=0.65)
    # Top-right recessed vermilion frame
    block(mcp, 0.620, 0.315, 0.118, 0.122, VERMILION, BLUSH, variant=1, t_in=0.10, from_dx=0.10, from_dy=-0.12, motion="float", speed=0.6)
    # Bottom-left recessed blush/crimson frame
    block(mcp, 0.382, 0.680, 0.102, 0.115, BLUSH, CRIMSON, variant=1, t_in=0.15, from_dx=-0.10, from_dy=0.12, motion="float", speed=0.65)
    # Bottom-right recessed iron-slate & plum frame
    block(mcp, 0.622, 0.695, 0.112, 0.128, CLOT, PLUM, variant=1, t_in=0.19, from_dx=0.10, from_dy=0.12, motion="pulse", speed=0.55)

    # =========================================================================
    # LAYER 3: MICRO SOCIAL MOSAIC DETAILS (Floating squares, stairs, + sparks)
    # =========================================================================
    # Diagonal pixel staircases (climbing playfully in rhythm!)
    pixel_stairs(mcp, 0.625, 0.215, [CLOT, PLUM, BLUSH, BONE], step_sz=0.015, dx_dir=1, dy_dir=-1, t_in=0.42, dur=dur)
    pixel_stairs(mcp, 0.295, 0.635, [CRIMSON, BONE, BURGUNDY], step_sz=0.018, dx_dir=1, dy_dir=-1, t_in=0.55, dur=dur)
    pixel_stairs(mcp, 0.695, 0.435, [BLUSH, PLUM, CRIMSON], step_sz=0.018, dx_dir=1, dy_dir=1, t_in=0.58, dur=dur)
    pixel_stairs(mcp, 0.345, 0.835, [VERMILION, BONE, CLOT], step_sz=0.014, dx_dir=1, dy_dir=-1, t_in=0.68, dur=dur)

    # Scattered outlined micro-confetti tiles orbiting subtly
    scatter = [
        (0.245, 0.320, 0.036, CLOT),
        (0.200, 0.655, 0.028, VERMILION),
        (0.715, 0.295, 0.030, CLOT),
        (0.775, 0.365, 0.024, CRIMSON),
        (0.755, 0.695, 0.036, BURGUNDY),
        (0.475, 0.165, 0.018, CRIMSON),
        (0.325, 0.770, 0.016, PLUM),
        (0.515, 0.865, 0.018, VERMILION),
        (0.790, 0.665, 0.016, PLUM),
    ]
    for i, (sx, sy, ssz, scol) in enumerate(scatter):
        lid = L(
            mcp, kind="block", x=sx, y=sy, w=ssz, h=ssz,
            color=scol, color2=scol, extra=4.0,
            motion="float" if i % 2 == 0 else "wiggle", speed=0.85 + (i % 3) * 0.22,
            start_s=0.35 + i * 0.05, end_s=dur, fade_s=0.08,
        )
        kf(mcp, lid, 0.35 + i * 0.05, scale=0.1, ease="bouncy")
        kf(mcp, lid, 0.70 + i * 0.05, scale=1.0, ease="bouncy")

    # Crisp rotating dotted crosshair sparkles (+)
    crosshair(mcp, 0.725, 0.795, size=0.040, color=INK, t_in=0.45, dur=dur, spin_speed=0.45)
    crosshair(mcp, 0.335, 0.455, size=0.032, color=INK, t_in=0.50, dur=dur, spin_speed=-0.50)
    crosshair(mcp, 0.265, 0.235, size=0.024, color=CRIMSON, t_in=0.60, dur=dur, spin_speed=0.65)
    crosshair(mcp, 0.815, 0.285, size=0.024, color=BURGUNDY, t_in=0.66, dur=dur, spin_speed=-0.60)

    # Top tiny brand label on parchment margin
    L(mcp, kind="text", text="LOSSLESS // BLOOD", x=0.50, y=0.075, h=0.022, color=INK, glow=0.15, start_s=0.25, end_s=dur, fade_s=0.2)
    L(mcp, kind="text", text="2D MOTION GRAPHICS  ·  GPU + CPU + RAM  ·  MCP", x=0.50, y=0.928, h=0.018, color=CLOT, glow=0.08, start_s=0.45, end_s=dur, fade_s=0.2)

    # =========================================================================
    # LAYER 4: 4 SNAPPY SOCIAL STORY BEATS ON THE CENTER HERO TILE!
    # =========================================================================
    hero_beat(mcp, 0, "01", "START", "PRESS START TO PLAY", "MOTION // BLOOD", 0.00, 2.50, face_col=CRIMSON, inner_col=CREAM)
    hero_beat(mcp, 1, "02", "FAST",  "633 FPS GPU // D3D11", "7,000 FPS RAM CACHE", 2.50, 5.00, face_col=BONE, inner_col=CRIMSON)
    hero_beat(mcp, 2, "03", "MCP",   "13 AI AGENT TOOLS", "LIVE STUDIO HOT-RELOAD", 5.00, 7.50, face_col=CLOT, inner_col=BLUSH)
    hero_beat(mcp, 3, "04", "BLOOD", "LOSSLESS // 2D STUDIO", "BUILT IN PURE BLOOD", 7.50, 10.00, face_col=BURGUNDY, inner_col=CREAM)

    # Save project JSON
    mcp.tool("camg_save_project", path=PROJ)

    # Render 4 beat snapshots (one per social beat!)
    beats = [
        ("mosaic_b1_start.png", 1.35),
        ("mosaic_b2_fast.png",  3.80),
        ("mosaic_b3_mcp.png",   6.30),
        ("mosaic_b4_blood.png", 8.85),
    ]
    for fname, t in beats:
        r = mcp.tool("camg_render_frame", time_s=t, output_path=f"output/{fname}", engine="auto")
        print(f"Frame {fname} @{t}s -> {r}")

    # Render full 10.0s 1280x720 30 FPS social MP4 reel!
    vid = mcp.tool("camg_render_video", output_path=MP4, format="mp4", engine="auto", open_viewer=False)
    print("Video export:", vid)
    mcp.close()


if __name__ == "__main__":
    main()
