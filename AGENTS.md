# stonebreak.dev — Engineering Guardrails

> **Docs Map:** Read [README.md](README.md) for overview, prerequisites, quick start, and release layout. Chronological history lives in `git log`.

`stonebreak.dev` is the flagship front page for **Stonebreak Labs** (`stonebreak-labs`). It exists to *demonstrate* the lab's philosophy directly in the browser: real-time GPU craft, first-principles optical physics, and zero bloat.

## Repository Map

- **`src/`** — Pure ISO C11 application (`main.c`, `stonebreak_scene.h`, `stonebreak_shader.h`, `stonebreak_mod.c`) built directly on sibling **[Igni](../igni)** (`libigni_core.a` + `libigni_native.a` natively, freestanding `wasm32` objects for browser builds, and `IG_SHADER_PLAYGROUND` for live single-source GLSL 450 editing).
- **`shaders/`** — Single-source GLSL 450 optical shaders (`stonebreak_hero.frag`), compiled via `../igni/bin/igni shader compile --wasm-from-glsl` into `build/shaders/stonebreak_hero.h` (DEFLATE-packed SPIR-V on native Vulkan, runtime-transpiled into WebGPU WGSL and WebGL2 GLSL ES 3.00 in WebAssembly). Never hand-edit generated headers under `build/shaders/`.
- **`site/`** — Static GitHub Pages shell (`index.html`, `og-image.png`, `CNAME`, `.nojekyll`). Generated `stonebreak.wasm`, split browser runtime JS modules (`igni_host.js`, `igni_webgpu.js`, `igni_webgl2.js`, `igni_web_os.js`), and backend shaders are built by `make wasm` and gitignored.
- **`.github/workflows/`** — Automated CI (`ci.yml`), GitHub Pages deployment (`pages.yml`), and Linux release binaries (`release.yml`).

## Consumer Igni `v0.5.0` & `Makefile` Verification Loop

Use the sibling consumer CLI (`../igni/bin/igni`, override with `IGNI_DIR=/path/to/igni`) and `Makefile` targets:

- **Orient:** `../igni/bin/igni index src`, `outline <file>`, `refs <sym>`, `callers <fn>`, `signals`, `doc show <sym>`, and `schema --compact` (TOON default; `--json` opt-in).
- **Build & Live Studio:** `make all` (`native`, `mod`, `wasm` — or `../igni/bin/igni build`), and `make workbench` (`../igni/bin/igni workbench --module build/stonebreak_mod.so --watch src --watch shaders --build-cmd "make mod" --live`).
- **One-Shot Mechanical, Stress-Text & Shader Gates:**
  - `make lint` (`../igni/bin/igni lint --strict-hygiene` on `src/*` + `../igni/bin/igni shader check shaders/stonebreak_hero.frag`).
  - `../igni/bin/igni check ./bin/stonebreak-dev --routes "#settled" --stress-text --screenshots-dir /tmp/chk` (inspect `/tmp/chk/contact_sheet.png` plus 1:1 Dark/Light crops via `read_file`).
  - `make check` (`lint`, 72-case `verify`, and `audit`), `../igni/bin/igni doctor --wasm site`, and `make verify-parity` (pure-C11 `igni verify --bin ./bin/stonebreak-dev --wasm site` gating native Vulkan vs. Chromium/Gecko geometry lockstep, zoom-out DPR clamping, and pixel MAE).

## Non-Negotiable Principles

1. **100% Dogfooded on Igni (Zero Bloat / Zero JS Frameworks):** Build in pure ISO C11 on **[Igni](../igni)** (`Wayland+Vulkan` native + freestanding `wasm32` WebGPU/WebGL2). No React, no Three.js, no bundlers, and no hero video assets. Read and follow `~/.agents/skills/igni-craft/SKILL.md`, `~/.agents/skills/igni-components/SKILL.md`, and `~/.agents/skills/igni-shaders/SKILL.md` before designing, editing, or reviewing UI or shader code.
2. **First-Principles Optical Physics:** Work strictly in linear light internally, use physically motivated BRDFs (rough GGX basalt, blackbody magma incandescence, Fresnel + Beer-Lambert refractive glacial ice), tone-map cleanly (ACES / AgX) with blue-noise dithering, and convert to sRGB once at the end. No washed-out neon glow or harsh clipping.
3. **Adaptive GPU Performance:** Bound raymarch step counts, use tight bounding volumes and early-out sphere tests, and apply Dynamic Resolution Scaling cleanly so high-refresh desktop GPUs, iGPUs, and mobile devices stay smooth without cooking batteries.
4. **Accessible & Verified in the Build:** Every screen and overlay (`igni.stonebreak.dev`, GitHub, `hello@stonebreak.dev`) must pass strict-hygiene lint, stress-text WCAG 2.2 AA+ contrast and zero-overflow checks across desktop and mobile viewports (`12/16/20 px` fonts, Dark & Light themes), full keyboard navigation, and `prefers-reduced-motion` static fallback.
5. **Prove Visually Before Claiming Done:** Verify rendered frames both natively (Wayland + Vulkan) and in headless Chromium (`wasm32` WebGPU/WebGL2) across desktop (`1920×1080`, `1280×720`) and mobile (`390×844`) viewports, checking zero console/shader errors, frame time, `.wasm` payload size, and visual PNG crops via `read_file`, plus a clean `make verify-parity`.
6. **Local-First & Never Push Without Approval:** Never run `git push` or modify live Cloudflare DNS or GitHub Pages settings without explicit user approval.
