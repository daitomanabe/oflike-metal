# KINETIC FLUX (Prototype)

This repository currently contains a **JUCE prototype scaffold** for KINETIC FLUX, with a lightweight **3D physics** simulation for modulation/control.

## Docs

- `KINETIC_FLUX_COLLAB_BRIEF_EN.md` — concept + prior art snapshot (EN)
- `IMPLEMENTATION_DESIGN.md` — architecture notes (EN)
- `IMPLEMENTATION_ROADMAP_EN.md` — recommended next milestones (EN)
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

## Standalone Outputs

The **Standalone** app can be used as a physics-driven controller that outputs **MIDI** and **OSC**.

### MIDI output
- The Standalone app creates a **virtual MIDI output** device (macOS) named `KINETIC FLUX`.
  - In your DAW/app, select `KINETIC FLUX` as a MIDI input source.
- **Drum notes** (velocity from impact strength):
  - `36` = Kick
  - `37` = Snare
  - `38` = HiHat
  - `39` = Close Hat
- Mapping: on container impacts, each ball outputs its configured note (`MIDI Note Ball 1..8`), defaulting to `36..43` (`Ball 1..4` = `36..39`).
- Quantize (drum notes):
  - `Quantize Enabled`, `Quantize Grid`, `Quantize Mode`
  - `Quantize BPM` (used when host BPM is unavailable, e.g. Standalone)
- MIDI CC (per ball, optional):
  - Enable with `MIDI CC Enabled`
  - Channel via `MIDI Channel`
  - `MIDI CC Base` maps `base + (ballIndex*6) + 0..5` to `PosX, PosY, PosZ, Speed, Proximity, Impact` (Ball 1 starts at `base`)

### OSC output
- UDP to `127.0.0.1:9000`
- Messages:
  - `/kineticflux/driver` args: `driverIndex(int)`, `ballCount(int)`, `posX(float)`, `posY(float)`, `posZ(float)`, `speed(float)`, `proximity(float)`, `lastImpact(float)`
  - `/kineticflux/balls` args: `ballCount(int)`, `driverIndex(int)`, then repeated per ball: `enabled(int)`, `posX(float)`, `posY(float)`, `posZ(float)`, `speed(float)`
