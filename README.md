<div align="center">

# stonebreak.dev

**Homepage for [Stonebreak Labs](https://stonebreak.dev), built in C11 on [Igni](https://igni.stonebreak.dev).**  
One C11 codebase compiling to a native Linux binary (Wayland + Vulkan) and a freestanding WebAssembly build (WebGPU / WebGL2), with a real-time 3D SDF raymarcher.

*By [Stonebreak Labs](https://github.com/stonebreak-labs)*

[![ISO C11](https://img.shields.io/badge/ISO_C11-pure_app-00a3d9?style=flat-square)](#layout)
[![Platforms](https://img.shields.io/badge/Wayland%2BVulkan_%7C_WebGPU_%7C_WebGL2-272a2f?style=flat-square)](#layout)
[![CI](https://github.com/stonebreak-labs/stonebreak.dev/actions/workflows/ci.yml/badge.svg?style=flat-square)](https://github.com/stonebreak-labs/stonebreak.dev/actions/workflows/ci.yml)
[![License](https://img.shields.io/badge/MIT-2ea043?style=flat-square)](LICENSE)

**[stonebreak.dev](https://stonebreak.dev)** · **[Igni](https://igni.stonebreak.dev)** · **[Quick Start](#quick-start)** · **[Testing](#testing)** · **[Layout](#layout)**

<img src="site/og-image.png" alt="Stonebreak Labs 3D raymarched crest over a dark basalt monolith and molten lava basin" width="100%" />

*Drag to orbit, scroll to zoom, double-click to reset, right-click or press `Ctrl+K` for commands, or open the Shader Studio drawer (`E`) to edit and recompile the 3D shader live.*

</div>

## Overview

`stonebreak.dev` is a single-page C11 app using [Igni](https://igni.stonebreak.dev) directly, with no JS framework, no bundler, and no hero video. The same `src/` code builds as a native Wayland + Vulkan desktop app and as a freestanding `wasm32` (`-nostdlib`) page for GitHub Pages.

- **3D SDF raymarcher (`shaders/stonebreak_hero.frag`):** Single-source Vulkan GLSL 450 fragment shader compiled with Igni `v0.5.0`'s `igni shader compile --wasm-from-glsl` (DEFLATE-packed SPIR-V on native, runtime-transpiled via `ig_shader_register_glsl()` into WebGPU WGSL and WebGL2 GLSL ES 3.00 in WebAssembly). Renders the fractured basalt monolith (ridged FBM rock normal detail, GGX specular, subsurface crack glow), blackbody magma (`950K` to `3200K`) lighting the surrounding stone, refractive glacial ice (`IOR 1.31` Fresnel + Beer-Lambert absorption), grid-tiled embers, AgX tone mapping, and blue-noise dithering.
- **Interactive controls:** 360° click-drag orbit with momentum, smooth scroll-wheel zoom, right-click 3D canvas context menu, single-source `ig_keymap_t` shortcuts (`R` Replay, `P` Pause/Resume at 0% idle GPU, `0` Reset Camera, `F` Settle, `E` Live Shader Studio, `T` Dark/Light theme), slide-in frosted Shader Studio drawer that compiles edited GLSL 450 in place, `Ctrl+F` Find-in-Page, `Ctrl+K` Command Palette, and `Ctrl+Shift+I` Element Inspector.
- **Runtime scaling & accessibility:** Animation transforms are computed once per frame in C11 and packed into 96 uniform floats. Dynamic resolution scaling steps down below 30 FPS on weaker GPUs, and `prefers-reduced-motion` or software renderers jump straight to the settled static frame.

<a id="quick-start"></a>
## Quick Start

Builds against a sibling checkout of [`stonebreak-labs/igni`](https://github.com/stonebreak-labs/igni) (set `IGNI_DIR=/path/to/igni` to override).

### Prerequisites (Linux)

```bash
# Arch Linux
sudo pacman -S base-devel clang lld shaderc pkgconf wayland wayland-protocols \
  vulkan-headers vulkan-icd-loader libxkbcommon freetype2 harfbuzz fontconfig libpng

# Ubuntu / Debian
sudo apt install build-essential clang lld glslc pkg-config libwayland-dev \
  libwayland-bin wayland-protocols libvulkan-dev libxkbcommon-dev \
  libfreetype-dev libharfbuzz-dev libfontconfig-dev libpng-dev mesa-vulkan-drivers

# Fedora
sudo dnf install gcc clang lld glslc make pkgconf-pkg-config wayland-devel \
  wayland-protocols-devel vulkan-headers vulkan-loader-devel libxkbcommon-devel \
  freetype-devel harfbuzz-devel fontconfig-devel libpng-devel
```

*Optional: install `wasm-opt` (Binaryen) for `-Oz` WASM post-processing locally. CI and Pages runs use it automatically.*

### Build & Run

```bash
# 1. Clone both repos side-by-side
git clone https://github.com/stonebreak-labs/igni.git
git clone https://github.com/stonebreak-labs/stonebreak.dev.git

# 2. Build Igni v0.5.0 libs, CLI tool, and wasm32 objects
make -C igni -j$(nproc) WASM_LD=wasm-ld dev wasm-sdk-objs

# 3. Build stonebreak.dev (native binary, hot-reload .so, and site/stonebreak.wasm)
cd stonebreak.dev
make -j$(nproc) all

# 4. Run natively
./bin/stonebreak-dev
```

To serve the WebAssembly build locally:

```bash
python3 -m http.server 8080 -d site
```

<a id="testing"></a>
## Workbench & Testing

Development and verification use Igni's `igni` CLI (no Node or Playwright):

```bash
# Hot-reload workbench (watches src/ and shaders/)
make workbench

# Strict-hygiene static lint, 72-case stress-text WCAG matrix, and headless audit
make lint verify audit

# Native Vulkan vs. Chromium/Gecko geometry, zoom-out DPR, and pixel parity check
make verify-parity
```

<a id="layout"></a>
## Layout

- **`src/`** — C11 app (`main.c`, `stonebreak_scene.h`, `stonebreak_shader.h`, `stonebreak_mod.c`) using Igni's built-in `IG_SHADER_PLAYGROUND` for live single-source GLSL 450 editing & hot-swapping across Vulkan, WebGPU, and WebGL2.
- **`shaders/`** — Single-source 3D SDF fragment shader (`stonebreak_hero.frag`), compiled via `igni shader compile --wasm-from-glsl` (DEFLATE-packed Vulkan SPIR-V natively, single-source GLSL 450 transpiled at runtime via `ig_shader_register_glsl()` into WebGPU WGSL and WebGL2 GLSL ES 3.00 in WebAssembly).
- **`site/`** — Static web shell (`index.html`, `og-image.png`, `CNAME`, `.nojekyll`). Generated `.wasm`, host JS, and shader copies are gitignored and rebuilt by CI/Pages.
- **`.github/workflows/`** — CI (`ci.yml`), GitHub Pages (`pages.yml`), and release builds (`release.yml`).

See [AGENTS.md](AGENTS.md) for engineering guardrails.

## License

MIT License. Copyright © 2026 Stonebreak Labs. See [LICENSE](LICENSE).
