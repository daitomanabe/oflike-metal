# KINETIC FLUX — Implementation Design Notes (Draft)

This document is the “how” companion to `KINETIC_FLUX_COLLAB_BRIEF_EN.md`.  
It proposes a concrete architecture for a JUCE plugin that turns **3D physics motion** into **audio modulation** via **Impact (events)** and **Flow (continuous signals)**.

**Status**: Draft v0.3  
**Audience**: collaborators (DSP / physics / UI / systems)  
**Intent**: reduce ambiguity before writing code (interfaces, threading, data formats, MVP choices).

---

## 0) Decisions to make early (so we don’t paint ourselves into a corner)

### 0.1 Product framing (choose one for v0.1)

1. **Instrument-first (recommended for v0.1)**
   - No audio input; internal synth/engine demonstrates Impact+Flow immediately.
2. **Effect/modulator-first**
   - Audio input processed; physics drives effect parameters.

Both share the physics + modulation stack; only the audio engine changes.

### 0.2 Where physics runs (choose one for v0.1)

**Option A — Step physics inside the audio thread (recommended for v0.1)**
- Pros: deterministic, naturally aligned to sample time, no cross-thread handoff for audio, precise-ish event scheduling.
- Cons: CPU cost happens on the audio thread; scene complexity must be bounded.

**Option B — Dedicated physics thread**
- Pros: keeps physics off the audio thread; can run at fixed wall-clock 60 Hz.
- Cons: cross-thread data transfer, scheduling jitter, harder determinism, harder event/sample alignment.

This doc assumes **Option A** for the MVP, with a clean seam to move to Option B later.

### 0.3 Tempo relationship (choose a policy)

Prior art (e.g., Droplets) explicitly supports “tempo affects simulation speed”. We need to decide:
- **Free-run physics**: physics uses real-time dt (tied to audio sample time), independent of BPM.
- **Tempo-coupled physics**: simulation speed scales with BPM (pattern stays “structurally similar” across tempos).
- **Hybrid**: physics is free-run, but *musical constraints* (quantize/scale/probability) make results usable.

For v0.1: recommended **Free-run**, plus optional “Tempo Scale” parameter that multiplies dt (for experimentation).

---

## 1) System Architecture (proposed)

### 1.1 Module overview

**AudioProcessor (real-time)**
- Owns physics world (3D sphere-in-a-box simulation)
- Steps physics at a fixed control interval derived from sample time
- Extracts Flow signals + Impact events
- Applies modulation matrix → audio engine targets
- (Standalone build) optionally emits **MIDI** + **OSC** as an external controller output

**Editor/UI (non-real-time)**
- Renders scene (positions, trails, contacts)
- Edits scene parameters (gravity, walls, object parameters, etc.)
- Edits modulation routing/matrix + transforms
- Reads snapshots (no locking on audio thread)

### 1.2 High-level data flow

```
Audio thread (processBlock)
  ├─ stepPhysicsAtControlRate()
  │    ├─ Physics Step()
  │    ├─ extract Flow snapshot
  │    └─ collect Impact events (bounded)
  ├─ compute Modulation (Flow + Impact)
  ├─ drive Audio Engine (synth/FX)
  └─ publish UI snapshot (atomic/double-buffer)

UI thread (Editor)
  ├─ read UI snapshot (lock-free)
  ├─ draw scene + meters
  └─ write parameters (APVTS / atomics)
```

Key principle: **audio thread owns the physics world** (no contention). UI reads **copies** only.

---

## 2) Timing Model (sample-aligned physics stepping)

### 2.1 Control rate

Define a physics step interval `physicsHz` (default `60.0 Hz`).

- `samplesPerPhysicsStep = sampleRate / physicsHz` (double)
- Maintain `nextPhysicsStepSample` (double, monotonic)
- In each `processBlock`, advance physics while the next step lies within this block.

This makes physics progression:
- deterministic relative to rendered audio,
- stable across host buffer sizes,
- independent of UI frame rate.

### 2.2 Determinism knobs

If we want repeatability:
- fixed timestep (sample-aligned stepping as above)
- deterministic random seed for any stochastic features (wind, probability)
- optional “reset on transport start” (requires reading host playhead state)

---

## 3) Physics World Model (3D)

### 3.1 World units and normalization

Pick a canonical world box (meters):
- world bounds: `[-W, +W] x [-H, +H] x [-D, +D]` (e.g., W=H=D=1.0)
- UI maps pixels ↔ meters via a simple scale.

Normalization conventions (to keep presets portable) should follow the rules already described in
`KINETIC_FLUX_COLLAB_BRIEF_EN.md` (Position in `[-1,+1]`, etc.).

### 3.2 Scene primitives (v0.1)

- Container boundary: rectangle (static body, 4 edge shapes)
- One or more dynamic bodies (balls): sphere-like bodies
- Optional: static obstacles / fields — later feature

### 3.3 Parameters (v0.1 set)

Scene:
- gravity vector (x, y, z)
- restitution (bounciness)
- friction
- linear damping / angular damping
- ball radius, mass (via density), initial velocity

Keep parameters bounded and “musical”: no values that explode energy without explicit user intent.

---

## 4) Signal Extraction (Impact + Flow)

### 4.1 Flow (continuous) signals (per-object)

At each physics step, compute:
- `posX`, `posY`, `posZ` (normalized)
- `velX`, `velY`, `velZ` (optional)
- `speed = |v|` (normalized by `speedRef`, clamp)
- `heading` as `(dirX, dirY, dirZ)` (or angle pair, if desired)
- `angularVelocity` (normalized)
- `proximity` (distance to boundary along heading direction)

### 4.2 Impact (events)

Use collision resolution outputs from the physics step:
- compute an impulse proxy from collision response
- treat it as an Impact event when above threshold (with cooldown / rate-limits)

Each impact event payload (conceptual):
```
ImpactEvent
  double sampleOffsetInBlock   // where to trigger within current block (approx)
  uint32 objectIdA, objectIdB
  float impulse                // normalized
  float incidenceAngle         // optional
  float reflX, reflY           // optional
```

### 4.3 Event hygiene (must-have)

To keep results musical and avoid event spam:
- impulse threshold (ignore tiny contacts)
- cooldown per object or contact pair (10–30 ms)
- global rate limit (max events/sec), with a clear drop strategy

---

## 5) Modulation System

### 5.1 Concepts

- **Sources**:
  - Flow sources (continuous scalars)
  - Impact sources (event triggers + event scalars)
- **Targets**:
  - audio engine parameters (cutoff, pan, drive, grain density…)
  - macro parameters (Energy, Damping, Chaos…)
- **Routes**:
  - `source → target` with transforms and amount

### 5.2 Route transforms (minimum useful set)

Per-route:
- amount (bipolar/unipolar)
- offset
- curve (linear/expo)
- clamp/soft-clip
- lag/slew (important for cutoff/feedback)
For Impact:
- threshold, cooldown (may be global too)
- velocity scaling (map impulse → envelope strength)

### 5.3 Multi-object aggregation

When N>1 objects exist, define a per-source aggregation:
- selected object
- mean / max / RMS
- “most active” (highest energy)

Keep this explicit; implicit “sum of everything” often becomes uncontrollable.

---

## 6) Audio Engine (MVP suggestion)

### 6.1 Minimal instrument engine (recommended)

Implement a small internal synth that makes modulation obvious:
- oscillator (saw/sine)
- 1 filter (SVF or ladder-ish)
- amp envelope (AD or ADSR)
- optional mild saturation

Mappings for demo:
- Impact impulse → env trigger + velocity
- Flow speed → cutoff
- Flow positionX → pan

This validates the core thesis (Impact + Flow) without committing to granular/resonator complexity.

### 6.2 Effect-first alternative

If effect-first:
- input → filter/delay/reverb rack
- Impact triggers short envelope on drive/feedback
- Flow controls cutoff/delay time/pan spread

---

## 7) Threading, State, and UI Snapshots

### 7.1 State storage

- Host-visible parameters: JUCE `AudioProcessorValueTreeState` (APVTS)
- Non-host parameters (matrix routing, large scene layout): store in processor state tree for preset save/restore, but avoid exposing hundreds of automatable parameters in v0.1.

### 7.2 UI snapshot publishing (lock-free)

Audio thread periodically publishes a compact snapshot:
```
UiSnapshot
  uint64 frameIndex
  ObjectState objects[MAX]
  float meters[...]   // e.g. speed, proximity, lastImpact
  ImpactEvent lastImpactForDisplay
```

Implementation options:
- double-buffer + atomic index swap
- SPSC ring buffer of snapshots (UI consumes latest)

No locks on audio thread; no heap allocations per block.

### 7.3 Standalone controller outputs (MIDI + OSC)
This repo’s prototype supports a “controller” use case in the **Standalone** build:
- **MIDI**: generated in `processBlock` and written to the outgoing MIDI buffer (CC stream + impact-triggered notes).
- **OSC**: sent from a background thread that reads the latest published snapshot and transmits at a bounded rate (avoid network IO on the audio thread).

The current message schema is documented in `README.md` and summarized in `KINETIC_FLUX_COLLAB_BRIEF_EN.md`.

---

## 8) MVP Build Order (implementation tasks)

### 8.1 Phase 1 — “Step + Extract + Modulate”
As of the current prototype in this repo:
- JUCE plugin skeleton (AU/VST3/Standalone) ✅
- Custom lightweight **3D sphere-in-a-box** physics ✅
- Sample-aligned physics stepping at 60 Hz ✅
- Flow signals (pos/speed/heading/proximity) extracted + normalized ✅
- Impact events from collision impulse proxy (threshold + cooldown) ✅
- Minimal synth engine + basic mappings ✅
- UI: 2D projection + meters (incl. Z) ✅

### 8.2 Phase 2 — Modulation matrix (small but real)
As of the current prototype in this repo:
- Small matrix (4 routes) ✅
- per-route amount/curve + lag ✅
- preset save/restore via processor state (basic) ✅

### 8.3 Phase 3 — Differentiators
Prototype status:
- proximity via raycast ✅
- deterministic reset / seed ⏳ (recommended next)
- “tempo scale” mode experiments ⏳ (optional)
- Standalone controller outputs (MIDI + OSC) ✅

---

## 9) Open Questions (to answer together)

- Instrument-first or effect-first for v0.1?
- How configurable should the **Standalone MIDI/OSC mapping** be (channel/CC numbers/host+port/schema versioning)?
- Should “heading” be exposed as angles or `(dirX, dirY, dirZ)`?
- What is the default normalization (`speedRef`, `impactRef`, `proxMax`)?
- How hard do we constrain the system (quantize/scale/probability) in v0.1 vs later?
