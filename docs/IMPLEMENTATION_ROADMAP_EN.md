# KINETIC FLUX — Implementation Roadmap (Prototype → v0.2+)

This is a collaborator-facing, implementation-oriented roadmap.  
For concept + prior art, see `KINETIC_FLUX_COLLAB_BRIEF_EN.md`. For architectural notes, see `IMPLEMENTATION_DESIGN.md`.

**Goal of this document**: align on *what we build next*, in a recommended order, with concrete acceptance criteria and a shared mental model of the codebase.

---

## 1) Current Prototype Snapshot (what exists in this repo)

### Build / deps
- **CMake + FetchContent**
  - JUCE: `8.0.12`
- Physics: lightweight custom **3D sphere-in-a-box** simulation (no external physics dependency)
- Formats: **AU / VST3 / Standalone**
- (Standalone) can emit **MIDI + OSC** controller outputs (see `README.md`)

### Real-time architecture (MVP)
- Physics runs **on the audio thread**, stepped at **60 Hz**, using **sample-aligned stepping**.
- Continuous signals are **interpolated per-sample** between physics steps (reduces zipper noise).
- Collision events are gathered from the physics step (impulse proxy), with:
  - thresholding
  - cooldown (prevents rapid-fire spam)
- A simple **mod matrix** drives the internal audio engine.

### Signals (current)
- **Flow (continuous)**: position X/Y/Z, speed, heading X/Y/Z, angular velocity, proximity (raycast).
- **Impact (event-ish)**: impulse-derived trigger → envelope intensity.
- Multi-ball exists (`maxBalls=8`) and the “driver” is currently the **most active ball** (highest speed).

### Audio engine (current)
- Minimal “always-on” voice: sine oscillator → SVF lowpass → stereo pan.
- Output = drone level + impact envelope level.

### UI (current)
- Scene view (2D projection) with **multi-ball rendering** + proximity + Z meter.
- Rotary controls for core physics + audio parameters.
- Mod matrix editor (4 routes).

### Standalone outputs (current)
- **MIDI**: CC stream (physics rate) + impact-triggered notes (output device selectable in the Standalone audio/MIDI settings).
- **OSC**: UDP messages to `127.0.0.1:9000` (`/kineticflux/driver`, `/kineticflux/balls`; schema in `README.md`).

### Key files
- Build: `CMakeLists.txt`
- Audio/params/mod: `Source/PluginProcessor.h`, `Source/PluginProcessor.cpp`
- UI: `Source/PluginEditor.h`, `Source/PluginEditor.cpp`
- Physics: `Source/Physics/PhysicsEngine.h`, `Source/Physics/PhysicsEngine.cpp`

---

## 2) Recommended Next Steps (in order)

### Milestone A — “Dev Hygiene” (keep iteration fast)
Acceptance criteria:
- Clean(er) compile output (external warnings don’t drown our own).
- No obvious JUCE deprecation warnings in our code.
- Clear “docs entry points” for new collaborators.

Suggested tasks:
- Lock down third-party warning noise (JUCE) and keep our warnings on.
- Add lightweight dev notes: how to build, where to change what, basic constraints (RT safety).

### Milestone B — Multi-object UX + signal semantics
Acceptance criteria:
- Users can *understand* what’s controlling what (which ball, which signal).
- Multi-ball mappings feel intentional rather than random.

Suggested tasks:
1. **Object selection / aggregation policies**
   - Global “driver mode”: `Most Active` / `Selected` / `Mean` / `Max` / `RMS`.
   - Optional per-route source aggregation (later).
2. **Make “cause” visible**
   - UI: highlight which ball is currently driving Flow sources.
   - UI: basic meters for Flow sources (speed/pos/proximity) and last Impact.
3. **Scene controls that produce musical motion**
   - Energy management: damping presets, impulse injection, “reset” and “nudge”.

### Milestone C — Mod matrix transforms (make it actually musical)
Acceptance criteria:
- A small number of sources/targets can produce many distinct, usable patches.
- Sensitive targets (cutoff, pitch, feedback) are stable and bounded.

Suggested per-route transforms (minimal but high value):
- `Amount` (bipolar) + `Offset`
- `Curve` (linear/expo-ish)
- `Clamp / Soft-clip`
- `Lag / Slew` (already present; ensure it’s consistent across SR changes)
- Optional: `Quantize` / `S&H` (turn Flow into stepped gestures safely)

Suggested derived sources (often more “musical” than raw values):
- kinetic energy (≈ speed²)
- turn-rate / curvature
- acceleration magnitude (or jerk-lite)
- collision density (events/sec as a slow macro)

### Milestone D — Event timing + tightness
Acceptance criteria:
- Impacts feel “tight enough” for rhythmic use, even with small buffers.
- No event floods; event limiting remains predictable.

Suggested tasks:
- Increase effective timing resolution:
  - optionally allow `physicsHz` = 120/240 (CPU tradeoff)
  - or estimate collision time within a step and schedule impact sample offsets
- Improve impact payload (optional):
  - incidence angle / reflection vector (for spatial throws and timbre switching)

### Milestone E — Audio engine upgrade (still small, but rewarding)
Acceptance criteria:
- Flow modulation produces clearly different textures across scenes.
- Impact feels like an exciter (not just “volume bump”).

Suggested incremental upgrades (choose 1 path first):
1. **Wavetable-ish oscillator**
   - posX/Y drives 2D morph, heading drives phase, speed drives brightness.
2. **Resonator voice**
   - impacts excite a modal/KS resonator; Flow controls damping/material.
3. **Granular stub**
   - enough to validate “travel through a sample” before building a full sampler UI.

### Milestone F — Presets + reproducibility
Acceptance criteria:
- Patches can be shared and recall reliably.
- Optional determinism when needed (for “arrangement-friendly” use).

Suggested tasks:
- Deterministic seed + explicit reset behavior.
- “Reset on transport start” option (host playhead integration).
- Preset browser (even a simple menu + file export at first).

### Milestone G — Standalone controller polish (MIDI/OSC)
Acceptance criteria:
- External integrations don’t depend on hard-coded constants (host/port, CC numbers, note mapping).
- Output schemas are stable enough to build against (or explicitly versioned).

Suggested tasks:
- OSC enable/disable + host/port configuration (and a simple “send rate” control).
- MIDI config: channel, CC numbers, note mapping mode (scale/quantize, range, note length).
- Schema/versioning note in docs (and keep `/kineticflux/...` stable).

---

## 3) Performance + RT-Safety Checklist (keep us honest)

Non-negotiables on the audio thread:
- No locks (`std::mutex`, `CriticalSection`, etc.).
- No memory allocation/free in steady-state.
- No file IO, no logging.
- Bounded work per block (physics step cap, event cap).

Suggested performance budgets (prototype-level):
- `physicsHz`: default 60; allow higher only if scene complexity is bounded.
- `maxBalls`: 8 is fine, but avoid expensive per-ball raycasts if we raise this.
- Impacts: cap events per step and add cooldown/rate limits (already present).

---

## 4) Open Questions (good to resolve early)

- **Instrument vs effect**: do we keep “instrument-first” as the primary product, or pivot to an effect?
- **Tempo coupling**: should physics be free-run, tempo-scaled, or hybrid?
- **Multi-object semantics**: selected ball, most active, or aggregation as default?
- **Determinism**: do we require “repeatable chaos” for v1, or treat it as optional?
- **UI editing**: do we allow drawing obstacles, or keep “parameter-only scenes” first?

---

## 5) References (where to look next)

- Concept + landscape: `KINETIC_FLUX_COLLAB_BRIEF_EN.md`
- Architecture notes: `IMPLEMENTATION_DESIGN.md`
- Code: start at `Source/PluginProcessor.cpp` and `Source/Physics/PhysicsEngine.cpp`
