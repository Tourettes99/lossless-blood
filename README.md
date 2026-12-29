# Lossless Blood — 2D Motion Graphics Studio in Blood

**Effortless 2D motion graphics studio + hybrid GPU / Multi-Core CPU / RAM Offload render pipeline + MCP 2024-11-05 server.**

Built so simple that even a 4-year-old can drop stickers, pick candy colors, hit **MAGIC!**, and export a glowing cartoon or promo video in seconds — while giving pros and AI agents full keyframe curves, easing, D3D11 HLSL 5.0 shaders, multi-core Blood CPU parallel rendering, and bounded `VirtualAlloc` RAM frame caching.

## Hybrid Render Pipeline (GPU + CPU + RAM)
1. **Scene Evaluation & Canonical Hashing (Blood CPU)**: evaluates keyframes (Linear, Smooth, Bouncy, Elastic, Snap) + procedural motion presets (Still, Bounce, Spin, Float, Zoom, Wiggle, Orbit, Slide, Pulse) and computes a 64-bit FNV-1a frame hash.
2. **RAM Offload Cache (`VirtualAlloc` Bounded LRU Pool)**: checks system RAM before rendering. Identical frames return in **~0.14 ms/frame (~7,000 FPS)** with automatic LRU eviction and live hit/miss telemetry.
3. **Direct3D 11 Hardware GPU (HLSL 5.0) + Live Shader Compiler (`D3DCompile`)**: selects the highest-VRAM discrete GPU and renders animated backgrounds (Glow, Aurora, Stars, Waves, Grid, Solid, Editorial, Paper — or **custom HLSL 5.0 pixel shaders** hot-compiled at runtime via `camg_set_shader`) + instanced anti-aliased SDF stickers (Ball, Card, Star, Heart, Ring, Wedge, Gem, Sparkle, Wave, Ink Block, Crosshair) + soft glow halos in **~1.5 ms/frame (~630 FPS at 960×540 on RTX 3070 Ti)**.
4. **Zero-Recompile Programmable Vector Engine (`native/camg_vector.c` + `src/vector_dsl.blood`)**: executes declarative vector ops + keyframes (transforms, rects, rounded rects, ellipses, arcs, lines, polygons, outlined typography, flat offset shadows) in a single pass via GDI+ with zero engine recompilation — switch between completely different art styles in one MCP session.
5. **Multi-Core Parallel CPU Fallback (Pure Blood `std.tasks.PoolTasks`)**: splits frames into disjoint horizontal bands with `par_for_chunks_mut` across all CPU threads, matching the HLSL SDF math.
6. **Fast Export**: pipes raw BGRA32 straight to `ffmpeg` for H.264 **MP4**, palette-optimized **GIF**, and VP9 **WebM**, with a pure-Blood **APNG** (256-entry CRC32 LUT) fallback requiring zero external tools.

## Quick Start
```powershell
# Build (optimized native executable)
.\build.ps1 -Opt -Out ".\lossless-blood.exe"

# Launch the Studio GUI
.\lossless-blood.exe

# Run live GPU vs CPU vs RAM Cache benchmark
.\lossless-blood.exe --bench

# Export a showcase video (MP4, GIF, WebM, or pure-Blood APNG)
.\lossless-blood.exe --demo output\lossless_blood_demo.mp4 --template neon_pulse

# Render a single high-res frame PNG
.\lossless-blood.exe --frame output\bouncy_hello.png --template bouncy_hello

# Run MCP JSON-RPC 2.0 server over stdio (live hot-reload into open Studio!)
.\lossless-blood.exe --mcp --project live_project.camg.json
```

## MCP Configuration (AI Agents)
```json
{
  "mcpServers": {
    "lossless-blood": {
      "command": "C:\\path\\to\\lossless-blood\\lossless-blood.exe",
      "args": ["--mcp", "--project", "live_project.camg.json"]
    }
  }
}
```

### MCP Tools (15)
`camg_new_project` · `camg_apply_template` · `camg_list_templates` · `camg_add_layer` · `camg_update_layer` · `camg_remove_layer` · `camg_add_keyframe` · `camg_get_scene` · `camg_render_frame` · `camg_render_video` · `camg_save_project` · `camg_load_project` · `camg_open_studio` · `camg_set_shader` · `camg_run_script`

## Showcases & Scripts
All showcase videos in `output/` were generated directly via the MCP server:
- `output/lossless_blood_explainer_2min.mp4` — 2-minute (3,600 frames, 1280×720) 70s De Stijl × 80s Pop Art + Ben-Day halftone explainer built with `scripts/build_explainer_2min.py` (`output/explainer_2min_destijl_pop.bvec.json`).
- `output/live_blood_mosaic.mp4` — Zero-recompile live vector mosaic reel built with `scripts/demo_zero_recompile_mcp.py` (`output/style_mosaic.bvec.json`, `output/style_blueprint.bvec.json`, `output/style_halftone.bvec.json`).
- `output/lossless_blood_mosaic.mp4` — Animated 2.5D ink-outlined bloody mosaic social spot (`scripts/build_blood_mosaic_social.py`).
- `output/lossless_blood_enterprise.mp4` — Minimal editorial keynote spot (`scripts/build_enterprise_spot.py`).
- `output/lossless_blood_commercial.mp4` — Multi-scene 2D motion commercial (`scripts/build_commercial_via_mcp.py`).
- `output/lossless_blood_demo.mp4` — Built-in template showcase render.

## Keyboard & Mouse Shortcuts
- **Left-drag sticker**: move anywhere on stage
- **Right-drag sticker**: rotate
- **Mouse wheel on stage**: resize selected sticker
- **Double-click stage**: pop a sparkle burst!
- **`Space`**: Play / Pause
- **`Ctrl+Z` / `Ctrl+Y`**: Undo / Redo
- **`Delete`**: Remove selected sticker
