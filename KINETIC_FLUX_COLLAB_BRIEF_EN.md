# KINETIC FLUX — Concept, Technical Notes, and Prior-Art Snapshot (EN)

This document is an English-facing brief based on the original Japanese draft in `PLANS.md`. Its purpose is **alignment and discussion** with collaborators (idea, key technical elements, and an initial landscape snapshot). It is **not** a final spec or an implementation task list.

**Status**: Draft v0.3 (collaboration brief)  
**Primary goal**: Make the concept *legible* and *buildable* by clarifying what is new, what is hard, and what to research next.  
**Non-goals (for now)**: final UI spec, final DSP choices, production-ready performance budgets, confirmed prior-art feature claims.

### Glossary (working)
- **Impact**: discrete collision-derived events (triggers, impulses)
- **Flow**: continuous motion-derived modulation (automation/LFO-like signals)
- **Scene**: the 3D physics world (bounds, obstacles, forces, objects), typically rendered as a 2D projection with depth cues
- **Object**: a moving entity in the scene (ball, puck, etc.)

### What collaborators should take away
- A clear “why”: why physics is not just a gimmick here (Impact + Flow layering)
- A clear “how”: the minimum technical approach that makes it sound good (smoothing, event handling, RT safety)
- A clear “next”: what to research and what to decide before building

---

## 1) Elevator Pitch

**KINETIC FLUX** is a physics-driven modulation instrument:  
**collisions create discrete musical events (“Impact”)** and **movement trajectories create continuous modulation signals (“Flow”)**.  
Instead of drawing automation or relying on periodic LFOs, the performer “designs physics” and lets the system generate **inevitable, law-driven motion curves** that continuously shape sound.

### 1.1 TL;DR (in one screen)
- **The novelty**: continuous trajectory = modulation (not only collision triggers)
- **The musical promise**: non-periodic, physically plausible motion curves that feel “alive”
- **The practical promise**: less automation drawing; more “design a system and play it”
- **The technical crux**: smooth 60fps physics into audio-rate control without zipper noise, and handle collisions as RT-safe events

---

## 2) Core Concept (Point + Line)

Most “physics music tools” focus on **points**: *a collision happens → trigger a sound*.  
KINETIC FLUX expands this to include **lines**: *an object’s ongoing motion → becomes automation/LFO-like modulation*.

### Design pillars
1. **Trajectory as Modulation (Flow)**
   - Gravity, acceleration, damping, bounces, and curved paths become non-periodic, physically-plausible modulation.
2. **Dual-layer dynamics (Impact + Flow)**
   - **Impact**: sharp transients, triggers, abrupt timbral changes  
   - **Flow**: evolving tone, continuous morphing, drone/ambient motion
3. **Generative Vector Synthesis**
   - Classic “XY joystick control” is automated by physics: position in a space (XY + depth) becomes a generative controller.

### 2.1 Product definition (working)
“A physics canvas that outputs a **hybrid modulation layer** (Impact events + Flow curves), mapped via a matrix to an internal synth/effect engine or to external parameters.”

### 2.2 Design principles (to keep the concept coherent)
- **Causality is visible**: users should see *why* a sound changed (which object, which signal)
- **Musical safety**: signals should be bounded; event floods and runaway feedback should be prevented by design
- **Reproducible chaos**: allow deterministic playback (seed + fixed timestep) *when desired*
- **Expressivity > complexity**: prefer fewer, meaningful signals + good transforms over dozens of raw numbers

---

## 2.5 What makes this different (quick differentiation)

Many existing approaches (tools, patches, prototypes) treat physics as a **rhythmic trigger generator**.  
KINETIC FLUX treats physics as a **continuous control law**.

The key differentiation is the **dual layer**:
- **Impact layer** produces rhythm/gesture articulation (events)
- **Flow layer** produces evolving timbre and macro-motion (continuous curves)

---

## 3) Interaction Model (What the user *does*)

- A 3D physics scene (bounds/obstacles) contains one or more moving objects (e.g., balls).
- Users design motion by adjusting gravity, restitution, friction, object count, and geometry.
- Each object continuously outputs **Flow signals** (movement-derived parameters).
- Collisions output **Impact events** (contact-derived parameters).
- A modulation matrix maps these sources into synth/effect targets.

Example patch idea:
- `Speed` → Filter cutoff / FM amount (brighter as it accelerates, darker at the apex)
- `Position X/Y/Z` → Wavetable scan / panning / “depth” macro (vector-synth-like movement)
- `Proximity` → Feedback / “tension” buildup right before impact
- `Impact Force` → Envelope trigger + drive

### 3.1 Workflow modes (discussion point)
Two product framings are plausible; deciding early helps scope the audio engine:

1. **Instrument-first**
   - Internal sound sources are the “main event” (granular, resonator, wavetable-ish)
   - Host automation is optional; physics is the primary performer
2. **Effect/modulator-first**
   - Audio input is processed; physics drives filters, delays, spectral effects, etc.
   - The plugin behaves like a “physics modulation rack”

Either way, the physics/modulation layer can be shared; only the audio engine differs.

### 3.2 Performance controls (how humans “play” it)
Beyond setting static parameters, consider a minimal set of gestures that feel instrument-like:
- **Impulse / Nudge**: add velocity to selected objects (mouse click, MIDI note, macro)
- **Spawn / Reset**: re-seed the scene (with deterministic option)
- **Gravity tilt**: rotate gravity vector (macro control / automation)
- **Energy / Damping macros**: one knob that meaningfully changes motion character

### 3.3 Scene vocabulary (what users can actually design)
To keep the concept expressive without turning into a physics sandbox “game editor”, it helps to define a small, musical vocabulary:

- **Boundaries**: box / circle / polygon container (material parameters: bounce, friction)
- **Obstacles**: a few static shapes + (optional) one animated “paddle” type
- **Forces/fields** (optional set): gravity vector, linear drag, attractor/repulsor point, vortex
- **Objects**: balls/pucks with mass, radius, material; optional grouping (“A/B” teams)
- **Constraints** (advanced): spring/joint/rail primitives for pendulums and orbits

### 3.4 UI concept (causality-first)
If “physics as modulation” is the product, the UI must make cause/effect obvious:

- **Canvas**: objects + trails; collisions flash; optional overlay for proximity rays; depth cues for Z
- **Inspector**: per-object meters for key Flow signals + latest Impact event readout
- **Matrix**: route list with transforms (amount/curve/clamp/lag, event threshold/cooldown)
- **Macros**: a small set of “musical” knobs (Energy, Chaos, Gravity Tilt, Damping)

### 3.5 “Hero scenes” (preset candidates)
These are not specs—just shared mental models to align the team:
- **Orbiter**: attractor point creates spirals; turn-rate drives phaser; speed drives brightness
- **Pinball Drone**: low gravity, high bounce; proximity builds feedback before each hit
- **Pendulum Choir**: spring/pendulum motion; position drives wavetable scan; impacts add transient exciter
- **Tight Box IDM**: small box, high speed; collisions trigger envelopes; Flow animates timbre between hits

### 3.6 Standalone controller mode (MIDI + OSC)
KINETIC FLUX can also be treated as a standalone “physics controller”: run the app, design motion, and route its outputs to external synths/visuals/lighting systems.

Current prototype outputs (**Standalone build**):
- **MIDI**: a continuous CC stream + impact-triggered notes (choose an output device in the app’s audio/MIDI settings)
- **OSC**: UDP telemetry for the driver object + per-object list (prototype default: `127.0.0.1:9000`)

MIDI (prototype mapping):
- `CC1` = driver **Speed** (0…127)
- `CC2` = driver **Position Z** (0…127)
- On each **Impact**: `NoteOn/NoteOff` (pitch from **Position Y** around C4, velocity from impact strength, fixed length ~200 ms)

OSC (prototype schema; consider versioning later):
- `/kineticflux/driver` args: `driverIndex(int)`, `ballCount(int)`, `posX(float)`, `posY(float)`, `posZ(float)`, `speed(float)`, `proximity(float)`, `lastImpact(float)`
- `/kineticflux/balls` args: `ballCount(int)`, `driverIndex(int)`, then per ball: `enabled(int)`, `posX(float)`, `posY(float)`, `posZ(float)`, `speed(float)`

Design notes:
- Keep outputs normalized/clamped (portable across scenes).
- Keep outbound traffic bounded (e.g., 60 Hz), and keep network IO off the audio thread.

---

## 4) Modulation Model

### 4.1 Flow modulators (continuous)
Signals emitted continuously while objects are moving. Intended as **automation/LFO substitutes**.

| Source (physics) | Data type | Typical audio targets (examples) |
| --- | --- | --- |
| **Speed (velocity magnitude)** | 0…max (normalized) | Filter cutoff, FM index, brightness, waveshaper drive |
| **Position X/Y/Z** | -1…+1 (normalized) | Wavetable position, scan position, pan, depth macro |
| **Heading vector / angle** | direction (2D or 3D) | Phaser phase, spatial rotation, modulation routing |
| **Proximity (to walls/others)** | distance → 0…1 | Feedback, resonance, “tension” macro, pre-impact rise |
| **Angular velocity** | -max…+max | Grain density, shimmer amount, texture/noise mix |

### 4.2 Impact modulators (discrete)
Signals emitted only at collision time. Intended as **envelope triggers / event modulation**.

| Source (physics) | Data type | Typical audio targets (examples) |
| --- | --- | --- |
| **Impact force** | magnitude | Env decay, drive, transient amount, exciter strength |
| **Incidence angle** | angle | Timbre mode selection, noise↔tone blend, spectral tilt |
| **Reflection vector** | direction | Delay pan/throw, spatial gesture, post-hit routing |

### 4.3 Derived signals (recommended to make it more “musical”)
Raw physics values are useful but not always musically direct. A small set of derived signals can create stronger mappings:
- **Kinetic energy** (≈ speed²): feels like “intensity”
- **Potential energy** (height vs gravity): feels like “tension before release”
- **Acceleration / jerk**: highlights sudden changes without needing collisions
- **Curvature / turn-rate**: emphasizes orbiting and swirling motion
- **Collision rate / density**: macro rhythm descriptor (events per second)

### 4.4 Mapping transforms (what makes the matrix actually usable)
Even a small matrix becomes far more musical if each route supports a few standard transforms:
- **Range + curve**: linear/expo/log mapping, bipolar/unipolar conversion
- **Clamp / soft-clip**: prevent outliers from blowing up the sound
- **Lag / slew**: per-route smoothing for sensitive targets (cutoff, pitch, feedback)
- **Quantize / S&H** (optional): turn Flow into stepped gestures without zipper noise
- **Event shaping** for Impact: threshold, cooldown, velocity scaling

### 4.5 Multi-object aggregation (when N>1)
If multiple objects exist, routes need an aggregation rule:
- **Per-object**: pick one object (selected/soloed)
- **Mixdown**: mean/sum/max/RMS across objects
- **“Most active”**: object with highest energy or closest proximity
These choices can be exposed as a simple selector per source group.

### 4.6 Normalization conventions (proposal; prevents later pain)
To keep mappings portable across scenes and presets, define a canonical normalized domain:
- **Position X/Y/Z**: map scene bounds to `[-1, +1]` (center = 0)
- **Speed / energy**: normalize by a user-visible reference (`speedRef`) and clamp to `[0, 1]`
- **Heading**: either (A) expose `(dirX, dirY, dirZ)` in `[-1, +1]`, or (B) expose angles in `[-1, +1]` where `-1=−π`, `+1=+π`
- **Proximity**: expose as `[0, 1]` where `1` means “very close” (e.g., `prox = 1 - clamp(dist / proxMax)`)
- **Impact force**: normalize by a reference (`impactRef`) + clamp, plus optional soft-clip to tame outliers

Keeping these rules stable early will make presets and the modulation matrix far easier to reason about.

---

## 5) Audio Engine Directions (Concept-level)

Early prototypes can use a simple internal synth to validate modulation quality; later iterations can emphasize engines that “reward” continuous physical control.

### 5.0 Prototype audio goal (what we must validate first)
Before committing to granular/resonator complexity, validate that:
- Flow modulation is smooth and stable (no zipper noise, no parameter “buzz”)
- Impact events feel tight and controllable (no double-triggers, no floods)
- Cause/effect is readable (users understand which motion created which sound)

### A) Granular sampler (“travel through a sample”)
- Mental model: an object moves *inside* a waveform/soundfile.
- Example mappings:
  - `Speed` → scan speed / pitch drift
  - `Position` → scan position / stereo placement
  - `Angular velocity` → grain density

### B) Physical-modeling resonator
- Impact acts as an **exciter** (trigger), while Flow shapes **damping/material** over time.
- Goal: percussive hits that evolve into living drones/textures.

### C) “Audio FX rack” mode (if effect-first)
Even without an internal synth, the concept remains strong if physics drives:
- Filter cutoff/resonance, wavefolder/drive, phaser/flanger depth
- Delay time/feedback/pan throw, reverb size/damping
- Spectral tilt, band split, morphing between two processing states

---

## 6) Technical Notes (Feasibility and Key Challenges)

### 6.1 Proposed stack
- **Framework**: JUCE (C++) — https://github.com/juce-framework/JUCE
- **Physics**: lightweight custom **3D sphere** simulation (prototype); later: evaluate Bullet/Jolt/PhysX if needed

### 6.2 Bridging 60fps physics ↔ audio rate (zipper-noise prevention)
Main issue: physics updates at ~60fps, audio runs at 44.1k/48k/96kHz.  
Naively applying 60fps values to audio parameters causes stepping (“zipper noise”).

Approach (baseline):
- Store **previous + current** physics states per signal.
- During audio processing, generate smooth control values via **linear interpolation** (per sample or per small sub-block).
- Apply **slew limiting / 1-pole smoothing** to jittery signals (especially velocity-derived values).

Suggested default policy (to discuss):
- **Interpolation** is always on for Flow signals.
- **Additional smoothing** is target-dependent (more on frequency/feedback, less on pan/scan position).
- **Hard limits** exist at the signal layer (normalize + clamp), not only at the DSP layer.

### 6.3 Real-time safety (threading and data flow)
- The prototype currently steps physics on the **audio thread** at a fixed timestep (sample-aligned `physicsHz`), to keep timing deterministic and avoid cross-thread jitter.
- Audio thread must avoid locks and dynamic allocation.
- Recommended pattern:
  - **Flow**: publish a compact snapshot for UI/OSC (double-buffer + atomic swap, or an SPSC ring)  
  - **Impact**: lock-free FIFO of collision events (timestamp/value), consumed in audio; optionally mirrored to UI/OSC as “latest impact”

#### Minimal data-flow sketch
```
Audio thread (processBlock)
  ├─ Physics step (sample-aligned 60 Hz)
  ├─ Impact events (FIFO) ────────────────┐
  ├─ Flow snapshot (atomic publish) ──────┼─> DSP (audio)
  └─ UI/OSC snapshot (atomic publish) ────┘

UI thread reads latest snapshot (no locks on audio thread)
OSC thread reads latest snapshot → UDP send (bounded rate)
```

### 6.4 Event flood control (Impact hygiene)
Physics contact callbacks can generate “too many” events (micro-bounces, jitter contacts).  
To keep it musical:
- **Threshold** on impact magnitude (ignore tiny contacts)
- **Cooldown** per object or per contact pair (e.g., 10–30 ms)
- Optional **rate limiter** (max events/sec) with “drop oldest” or “drop quietest” strategy

### 6.5 Proximity (“pre-impact tension”) via raycasting
- Cast a ray along the heading direction and measure distance to the nearest wall/obstacle.
- Convert distance into a 0…1 control signal for tension/feedback/resonance buildups.

### 6.6 Doppler-style motion cues (optional advanced feature)
- Compute relative velocity to a listener point (e.g., screen center).
- Apply subtle pitch modulation using a variable delay line or resampling to simulate motion.

### 6.7 Determinism & reproducibility (important for DAW use)
If users want repeatable renders:
- Fixed timestep physics (e.g., 1/60s) and deterministic random seed
- “Reset on transport” option (scene resets when host playback starts)
- Optional **host-sync modes**: free-run vs reset-per-bar vs tempo-quantized impacts (if we want rhythmic tightness)
- Explicit handling of sample-rate changes and host buffer size changes
Note: true bit-identical determinism across platforms may be hard; “musically consistent” determinism may be enough.

### 6.8 Performance considerations (early guardrails)
- Raycasts per object per frame can be expensive; keep it bounded (e.g., 1–3 rays/object)
- Granular voices can explode CPU; define a hard cap and a quality mode
- Prefer O(N) per frame designs; avoid accidental O(N²) with many objects + many rays

### 6.9 Key risks & mitigations (summary)
- **Zipper noise / stepping** → always interpolate Flow; apply per-target smoothing defaults
- **Event spam** → thresholds, cooldowns, and rate limits at the event layer
- **Runaway loudness** (feedback, resonance, FM) → hard bounds + soft-clip + output limiter in early builds
- **“Looks cool, sounds random”** → invest in mapping transforms + clear causality UI
- **Non-reproducible renders** → fixed timestep + seed + reset-on-transport option

---

## 7) Prior Art / Landscape Notes (Initial research)

The goal of this section is practical: identify adjacent products and extract concrete lessons (what works, what’s missing, what risks to avoid). This is **not** a complete market survey.

### 7.0 Sources used (so far)
- **Apple App Store metadata** (via iTunes Search/Lookup) for iOS/AUv3 tools (feature descriptions, positioning)
- **Wikipedia** as a quick reference for legacy hardware categories (Kaoss Pad, vector synths)

### A) Physics-based MIDI generators (verified examples)

These examples strongly overlap with the “Impact” half of KINETIC FLUX (collision → event).

#### BounceBud Physics Based MIDI (Cem Olcay, iOS)
- Concept: bouncing balls collide with on-screen “keyboard” keys; collisions output **MIDI notes**
- Strengths: very direct cause/effect; multiple outputs; parameters for ball count/speed/size; scene interaction (“shoot walls”)
- Gap vs KINETIC FLUX: primarily **point-based triggers**; does not center **trajectory-as-continuous modulation (Flow)**; no internal audio engine (MIDI-only)
- Link: https://apps.apple.com/us/app/bouncebud-physics-based-midi/id6464171933

#### Physicles (Rodrigo Roman, iOS AU MIDI plugins)
- Concept: a container of **physics-based AU MIDI** plugins that generate MIDI via collisions
- Included modules (per store description): “Physicle Bouncy” (balls bounce in a polygon; collision with edges generates MIDI), “Physicle Gravity” (beat-based ball spawners; collisions with user-drawn segments generate MIDI)
- Gap vs KINETIC FLUX: still mainly **collision/event** generation; not framed as a general “Flow modulation” system; MIDI-only
- Link: https://apps.apple.com/us/app/physicles/id1409156444

#### Droplets (finneganeganegan, plugin / standalone)
- Concept: droplets fall at musical intervals; collisions with “bars” trigger notes and generate patterns
- Notable features (per developer/store pages): quantization options, tempo-linked simulation speed, scale selection, wind/gravity controls, probability, preset saving, MIDI out, MIDI learn; also ships with an internal synth engine (plus a MIDI-only version)
- Gap vs KINETIC FLUX: appears centered on a specific “droplet + bars” instrument metaphor; does not obviously expose a generalized **Flow-as-modulation** layer (continuous motion → modulators) as a first-class concept
- Links:
  - https://finneganeganegan.xyz/droplets
  - https://finneganeganegan.gumroad.com/l/Droplets

### B) XY touch controllers (manual vector control)

#### KORG Kaoss Pad (hardware)
- Relevance: establishes a familiar “XY gesture → sound” mental model
- Gap vs KINETIC FLUX: gestures are human-performed; KINETIC FLUX makes gestures **physics-performed** (autonomous within constraints)
- Reference: https://en.wikipedia.org/wiki/Kaoss_Pad

### C) Vector synthesis (morphing by position)

#### Prophet VS / Korg Wavestation (hardware)
- Relevance: “position in a plane” as a musical morphing control is a proven paradigm
- Gap vs KINETIC FLUX: typically controlled by joystick/LFO/sequence; KINETIC FLUX adds **physics-driven trajectories** plus **Impact events**
- References:
  - https://en.wikipedia.org/wiki/Prophet_VS
  - https://en.wikipedia.org/wiki/Korg_Wavestation

### 7.1 Comparison table (living document)
Use this table to keep comparisons concrete and avoid “vibe-based” differentiation.

| Name | Category | Platform | What it does well | Missing (vs KINETIC FLUX) | Notes / links |
| --- | --- | --- | --- | --- | --- |
| BounceBud Physics Based MIDI | physics-based MIDI sequencer | iOS (app / AUv3 host workflows) | Clear collision→MIDI mapping; multi-out; interactive obstacles | Flow-as-modulation; internal audio engine; generalized modulation matrix | https://apps.apple.com/us/app/bouncebud-physics-based-midi/id6464171933 |
| Physicles | physics-based AU MIDI plugins | iOS (AU MIDI) | Multiple physics “playgrounds”; collisions → MIDI; beat-based spawners | Flow-as-modulation; internal audio engine; deeper mapping transforms | https://apps.apple.com/us/app/physicles/id1409156444 |
| Droplets | physics-based sequencer | Standalone + VST3 + AU | Strong “physics sequencer” metaphor; quantize/scale/tempo-linked sim; internal synth + MIDI out | Flow-as-modulation (continuous motion → modulators); more general scene vocabulary (beyond droplets/bars) | https://finneganeganegan.xyz/droplets |
| Kaoss Pad | XY controller | hardware | Immediate XY performance | Physics-driven autonomy; Impact/Flow layering | https://en.wikipedia.org/wiki/Kaoss_Pad |
| Prophet VS | vector synth | hardware | Joystick morphing | Physics-driven trajectories; Impact events | https://en.wikipedia.org/wiki/Prophet_VS |
| Wavestation | vector-ish | hardware | Vector scanning / sequencing | Physics-driven trajectories; Impact events | https://en.wikipedia.org/wiki/Korg_Wavestation |

### 7.2 What to look for (research questions)
- Is the system **event-only** (Impact), or does it provide **continuous** motion-derived control (Flow)?
- How does it communicate **causality** (which motion maps to which parameter)?
- How does it avoid stepping/aliasing in control signals (smoothing/interpolation)?
- Does it offer **repeatability** (seed, reset-on-transport, tempo sync)?
- What workflows does the form factor enable (plugin vs app vs hardware)?

### 7.3 Early takeaways (how this should shape KINETIC FLUX)

Based on the verified examples above:
- **Tempo linkage matters**: at least one close neighbor (Droplets) explicitly ties simulation speed to tempo to preserve patterns; KINETIC FLUX should decide early how physics relates to tempo (free-run vs tempo-coupled).
- **Scale/quantize are “baseline UX”**: physics patterns become more usable when constrained musically (scale selection, quantization, probability).
- **MIDI-only vs internal audio** is a product choice: BounceBud/Physicles are MIDI-only; Droplets offers internal sound + MIDI. KINETIC FLUX can position as instrument, effect, or both—but the choice affects scope.
- **Differentiation to defend**: make **Flow-as-modulation** first-class (not just triggers), with a clear modulation matrix + transforms + smoothing so results feel intentional, not random.

---

## 8) Target Use Cases (Why this is musically useful)

1. **Living ambient / drone**
   - low friction, continuous motion; `Speed` drives brightness while `Position` animates timbre
2. **Glitch / IDM**
   - tight spaces + high speed; complex collisions + continuous modulation for machine-like patterns
3. **Generative foley / texture design**
   - procedural wind/impact gestures suitable for sound design and post workflows

---

## 9) Open Questions (Good to decide early)

- Plugin format and platform scope (AU/VST3, macOS only vs cross-platform)
- Maximum object count and CPU budget (especially for granular/physical-model engines)
- Parameter normalization conventions (-1…+1 vs 0…1, scaling curves, clamping/softclip rules)
- UI priority: “physics-first” vs “matrix-first”
- Sample content strategy (bundled material vs user-provided only)

---

## 10) Suggested Next Steps (Research + alignment, not implementation)

- Validate the **prior-art list** with references (feature sets, strengths/weaknesses, differentiation).
- Define a **canonical modulation signal spec** (ranges, smoothing defaults, event payload).
- Agree on a first “demo story”: one scene + one preset that best communicates “Impact + Flow”.
- Draft a minimal UI wireframe (physics view + modulation matrix + key macros).

---

## 11) Collaboration checklist (what we need from each discipline)

- **DSP/audio**: recommend the smallest audio engine that best demonstrates “Impact + Flow” (instrument vs effect)
- **Physics/systems**: advise on 3D simulation, event extraction, determinism pitfalls
- **UI/UX**: propose a layout that makes causality obvious (physics view + inspector + matrix)
- **Product**: pick a “hero use case” (ambient drone, glitch rhythm, sound design) to guide MVP decisions

---

## Appendix A) Event payload sketch (Impact)

This is a *conceptual* schema to align discussions; exact fields depend on the physics engine and our needs.

```text
ImpactEvent
  sampleOffset (or timestamp)
  objectIdA, objectIdB
  impulseMagnitude (normalized)
  contactPoint (x,y,z) [optional]
  normalVector (x,y,z)
  incidenceAngle
  reflectionVector (x,y,z)
```
