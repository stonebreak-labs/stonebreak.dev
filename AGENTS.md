# stonebreak.dev — Engineering Guardrails

> **Docs Map:** Read [README.md](README.md) for architecture, build commands, and verification workflow.

`stonebreak.dev` is the flagship front page for **Stonebreak Labs** (`stonebreak-labs`). It exists to *demonstrate* the lab's philosophy directly in the browser: real-time GPU craft, optical physics, and zero bloat.

## Non-Negotiable Principles

1. **100% Dogfooded on Ignite UI (Zero Bloat / Zero JS Frameworks):** Build the application in pure ISO C11 using **[Ignite UI](../ignite-ui)** (`libigniteui`, freestanding `wasm32` WebGPU/WebGL2 + native Wayland/Vulkan preview). No React, no Three.js, no bundlers, no giant video assets. Read and follow `../ignite-ui/skills/ignite-ui-craft/SKILL.md` (and `~/.agents/skills/ignite-ui-craft/SKILL.md`) before designing, editing, or reviewing UI code.
2. **First-Principles Optical Physics:** Work strictly in linear light internally, use physically motivated BRDFs (rough GGX basalt, blackbody magma incandescence, Fresnel + Beer-Lambert refractive glacial ice), tone-map cleanly (ACES / AgX) with blue-noise dithering, and convert to sRGB once at the end. No washed-out neon game-art glow or harsh clipping.
3. **Adaptive GPU Performance:** Bound raymarch step counts, use tight bounding volumes / early-out sphere tests, and adapt resolution cleanly so both high-refresh desktop GPUs and low-power iGPUs/mobile devices stay silky smooth without cooking batteries.
4. **Accessible & Verified in the Build:** Every screen and overlay (`ignite-ui.dev`, GitHub, `hello@stonebreak.dev`) MUST pass `igni lint`, `igni verify` (WCAG 2.2 AA+ contrast, zero overflow across desktop & mobile viewports × `12/16/20 px` fonts × themes), full keyboard navigation, and `prefers-reduced-motion` static fallback.
5. **Prove Visually Before Claiming Done:** Verify rendered frames both natively (Wayland+Vulkan) and in headless Chromium (`wasm32` WebGPU/WebGL2) across desktop (`1920×1080`, `1280×720`) and mobile (`390×844`) viewports — checking `0` console/shader errors, frame time, `.wasm` payload size, and visual PNG crops via `read_file`. Run `make verify-parity` (pure-C11 `igni verify --wasm`) to mechanically gate native-vs-browser geometry lockstep, zoom-out DPR clamping, Vulkan-vs-WASM pixel MAE, and zero-error Chromium/Zen runtime before finishing.
6. **Local-First & Never Push Without Approval:** Never run `git push` or modify live Cloudflare DNS / GitHub Pages settings without explicit user approval.
