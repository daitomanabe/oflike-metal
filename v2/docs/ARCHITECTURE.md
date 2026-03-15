# V2 Architecture

## Rewrite Rules
- Work on branch `codex/rebuild-v2` until cutover.
- Treat the legacy tree as read-only reference material.
- Do not add new repo-tracked `.xcodeproj`, `project.yml`, `bin/`, or `build/` directories.
- All generated state goes under `v2/.generated/`.

## Six Layers
1. `engine/`
   Pure C++ runtime, state, math, draw commands, resources, and openFrameworks-compatible surface area.
2. `runtime/macos/`
   SwiftUI shell, MTKView ownership, Metal device lifecycle, event translation, window control.
3. `cli/`
   Rust entry point for `new`, `build`, `run`, `test`, `validate`, `doctor`.
4. `examples/`
   Source-of-truth examples, each with a local `oflike.toml` manifest and no committed project files.
5. `validation/`
   Manual and automated regression harnesses including the V2 replacement for `ApiValidation`.
6. `addons/`
   `core/` addons join the normal build graph; `apple/` addons are feature-gated and dependency-aware.

## Build Model
- Repo-tracked truth: source files, resources, docs, `oflike.toml`.
- Runtime backend: internal `xcodebuild` invocation driven by the CLI.
- Optional internal generators may exist, but they are implementation details behind the CLI.
- Each CLI operation writes a request artifact under `v2/.generated/<command>/...` before backend execution.

## Input Model
- Drag-and-drop always transports both position and resolved file paths.
- Keyboard input is split into:
  - logical text input
  - physical key identity
- US-layout-specific keycode-to-ASCII translation is forbidden.

## Graphics State Rules
- Color, blend mode, matrix, line width, FBO, camera, lighting, and material scope must be restorable.
- Any API that mutates global draw state must support push/pop or equivalent save/restore semantics.
- Renderer backends consume immutable draw commands; they do not reach back into app state.

## Addon Policy
- `addons/core`: OSC, GUI, XML, SVG, Network.
- `addons/apple`: Vision/OpenCV, Sharp, Neural.
- Apple addons must declare dependency probes and produce `skip/unavailable` instead of destabilizing the base build.
