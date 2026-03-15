# KINETIC FLUX (Prototype)

This repository currently contains a **JUCE prototype scaffold** for KINETIC FLUX, with a lightweight **3D physics** simulation for modulation/control.

## Docs

- `KINETIC_FLUX_COLLAB_BRIEF_EN.md` — concept + prior art snapshot (EN)
- `IMPLEMENTATION_DESIGN.md` — architecture notes (EN)
- `IMPLEMENTATION_ROADMAP_EN.md` — recommended next milestones (EN)
- `MANUAL_EN.md` — user manual (EN)
- `MANUAL_JP.md` — 操作マニュアル (JP)
- `PLANS.md` — original Japanese concept draft (JP)
- `DEVELOPMENT_PLAN.md` — Japanese roadmap draft (JP)

## Build (CMake)

Requirements:
- CMake (3.22+)
- A C++17 compiler
- macOS: Xcode command line tools

Commands:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --config Debug
```

Notes:
- Dependency (**JUCE**) is fetched via CMake `FetchContent` (network required on first configure).

## Motion Modes

- `Motion Mode = Damped`: gravity + damping + collisions (energy decays over time)
- `Motion Mode = Constant Speed`: objects keep a constant speed and reflect within the 3D bounds (no gravity/damping)
  - `Cruise Speed (m/s)` controls the speed used in Constant Speed mode

## Container Shapes

- `Container Shape = Box` (wireframe cube)
- `Container Shape = Sphere` (wireframe sphere rings)
- `Container Shape = Tetrahedron`
- `Container Shape = Octahedron`

## Audio Output (Granular)

This prototype is currently a **physics-driven granular instrument**:
- The 3D wireframe scene is the sequencer: **container impacts trigger grains** (impact strength drives amplitude).
- Drag & drop an audio file onto the scene to replace the granular source (loads up to 30 seconds).
- Mapping:
  - Ball `X` → **pan**
  - Ball `Y` → grain **position** in the source buffer (0..1)
  - Ball `Z` → **pitch offset**
  - Ball **speed** → filter cutoff (when `Filter Enabled`, via `Speed -> Cutoff`)
  - Ball position/motion can modulate FX (distortion drive, delay time, reverb mix) via each FX's mod source
- Main controls (Editor):
  - `Grain Level (dB)`, `Grain Length (ms)`, `Grains Per Impact`
  - `Grain Pitch (st)`, `Grain Pitch Jitter (st)`, `Pitch From Z (st)`, `Grain Pos Jitter`
- Timing:
  - Grain triggers can be quantized via `Quantize Enabled/Grid/Mode/BPM/Swing`.
  - Transport/clock is controlled by `Sequencer Clock` (`Internal`/`Host`/`MIDI Clock`).

### OSC output
- UDP to `127.0.0.1:9000`
- Messages:
  - `/kineticflux/driver` args: `driverIndex(int)`, `ballCount(int)`, `posX(float)`, `posY(float)`, `posZ(float)`, `speed(float)`, `proximity(float)`, `lastImpact(float)`
  - `/kineticflux/balls` args: `ballCount(int)`, `driverIndex(int)`, then repeated per ball: `enabled(int)`, `posX(float)`, `posY(float)`, `posZ(float)`, `speed(float)`
