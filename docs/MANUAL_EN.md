# KINETIC FLUX — User Manual (EN)

A **physics-driven granular instrument** where a 3D wireframe scene is the sequencer.

**Status**: Prototype  
**Builds**: AU / VST3 / Standalone (JUCE)  
**Design language**: FIL (technical / minimalist / dark-first)

> For best readability, view this document in **dark mode**.

---

## 0) Quick Start

1. Build and run (Standalone) or load the plugin in your DAW.  
2. Press **Play** (required in DAW/host by default).  
3. Watch balls collide with the wireframe container: **impacts trigger grains**.  
4. Drag & drop an audio file onto the scene to replace the source sample.  
5. Use the right-side tabs to shape motion + sound + FX.

---

## 1) What This Is

**KINETIC FLUX** turns motion into sound:

- **Impact (events)**: container collisions trigger grain bursts.
- **Flow (continuous)**: ball position/speed modulates panning, pitch, and FX.

The 3D scene is the sequencer. There is intentionally **no traditional step grid**.

---

## 2) UI Layout (16:9)

**Main canvas (left)**: 3D wireframe + balls (this is the “sequencer”).  
**Control tabs (right)**:

- `Scene` — motion mode, shape, ball count, tempo scale, cooldown
- `Granular` — grain density/length/pitch/jitter
- `Quantize` — grid timing and swing
- `Filter` / `Dist` / `Delay` / `Reverb` — per-effect pages

---

## 3) Signal Flow (Audio)

```text
[Physics 60 Hz]
  ├─ Impact events ──► [Granular Engine] ─► [Filter] ─► [Dist] ─► [Delay] ─► [Reverb] ─► OUT (stereo)
  └─ Flow values  ───────────────────────────────────────────────────────► (FX modulation / mapping)
```

Notes:
- Only **container hits** (not ball–ball hits) trigger grains in the current prototype.
- The FX chain is **post-granular** (global per voice/output, not per-grain).

---

## 4) Drag & Drop (Sample Loading)

Drop an audio file onto the scene:

- Supported (typical): `wav`, `aif/aiff`, `flac`, `ogg`, `mp3`, `m4a`, `caf`
- Max load length: **30 seconds** (longer files are truncated)
- The header shows: `Sample: <name>`
- If no file is loaded, a built-in sample is used (`Built-in`)

---

## 5) Ball → Sound Mapping (Default)

The instrument maps the current ball state into sound parameters:

| Motion signal | Range | Mapped to |
| --- | --- | --- |
| **Position X** | -1…+1 | **Pan** (left/right) |
| **Position Y** | -1…+1 | Grain **sample position** (0…1) |
| **Position Z** | -1…+1 | **Pitch offset** (via `Z->Pitch`) |
| **Speed** | 0…1 | Filter cutoff (when `Filter Enabled`, via `Speed -> Cutoff`) |

Additional modulation for FX (per effect page):
- **Mod sources**: `Radius`, `Pos X`, `Pos Y`, `Pos Z`, `Speed`, `Proximity`

---

## 6) Scene (Motion / Physics)

### Motion Mode
- **Constant Speed**: balls keep a constant speed and reflect inside the container (recommended default).
- **Damped**: gravity + damping + collisions (energy decays over time).

### Container Shape
- `Box`, `Sphere`, `Tetrahedron`, `Octahedron` (wireframe)

### Scene controls (tab: `Scene`)
| Control | Meaning |
| --- | --- |
| `Balls` | 1…8 balls |
| `Tempo` | scales the physics timestep (higher = faster motion + more impacts) |
| `Cooldown` | minimum time between registered impacts (reduces retrigger density) |
| `Speed` | cruise speed (only in Constant Speed mode) |
| `Gx/Gy/Gz`, `Restit.`, `Friction` | only in Damped mode |

---

## 7) Granular

Tab: `Granular`

| Control | Meaning |
| --- | --- |
| `Level (dB)` | overall grain output |
| `Length (ms)` | grain duration |
| `Burst` | grains per impact |
| `Pitch (st)` | base pitch offset |
| `Pitch Jit (st)` | random pitch variation per grain |
| `Z->Pitch (st)` | how much Z affects pitch |
| `Pos Jit` | random variation of grain sample position |

---

## 8) Quantize

Tab: `Quantize`

- `Enable`: quantizes impact triggers to a musical grid
- `Grid`: 1/4 … 1/32 (includes triplets)
- `Mode`: `Forward` or `Nearest`
- `BPM`: used when not following host/MIDI clock
- `Swing`: applied on non-triplet grids

---

## 9) Effects (Position / Motion Controlled)

Each effect has its own page on the right. The idea is: **the ball’s motion plays the FX**.

### Filter
Tab: `Filter`

| Control | Meaning |
| --- | --- |
| `Enabled` | on/off |
| `Type` | low-pass / high-pass |
| `Cutoff (Hz)` | base cutoff |
| `Reso` | resonance |
| `Min Hz`, `Max Hz` | speed→cutoff mapping range |
| `Speed->` | crossfade: 0 = static cutoff, 1 = fully speed-driven |

### Distortion
Tab: `Dist`

| Control | Meaning |
| --- | --- |
| `Enabled` | on/off |
| `Drive (dB)` | base drive |
| `Pos->Db` | modulation depth (added to Drive) |
| `Source` | which motion signal drives the modulation |
| `Mix` | dry/wet blend |

### Delay
Tab: `Delay`

| Control | Meaning |
| --- | --- |
| `Enabled` | on/off |
| `Time (ms)` | base delay time |
| `Pos->Ms` | modulation depth (added to Time) |
| `Source` | which motion signal drives the modulation |
| `Fbk` | feedback amount |
| `Mix` | dry/wet blend |

Notes:
- Delay time is clamped to an internal max of ~**3 seconds**.

### Reverb
Tab: `Reverb`

| Control | Meaning |
| --- | --- |
| `Enabled` | on/off |
| `Mix` | base reverb wetness |
| `Pos->` | modulation depth (added to Mix) |
| `Source` | which motion signal drives the modulation |
| `Room` | room size |
| `Damp` | damping |
| `Width` | stereo width |

---

## 10) Standalone vs Plug-in (Important)

### Transport / “Why is there no sound?”
- **Plug-in (AU/VST3)** defaults to **Host clock**: you must press **Play** in the DAW to run the engine.
- **Standalone** defaults to **Internal clock**: it runs immediately.

### OSC (Standalone only)
The standalone build sends telemetry (UDP) to `127.0.0.1:9000`:

- `/kineticflux/driver` args: `driverIndex`, `ballCount`, `posX`, `posY`, `posZ`, `speed`, `proximity`, `lastImpact`
- `/kineticflux/balls` args: `ballCount`, `driverIndex`, then per ball: `enabled`, `posX`, `posY`, `posZ`, `speed`

---

## 11) Troubleshooting

| Symptom | Checks |
| --- | --- |
| No sound in DAW | Start host transport; confirm track is not muted; increase `Level (dB)` |
| Too many triggers | Increase `Cooldown`; reduce `Tempo`; reduce `Burst` |
| Too static / not enough motion | Increase `Tempo` or `Speed`; increase `Balls` |
| Harsh / unstable FX | Reduce `Drive`, `Fbk`, or FX `Mix`; reduce modulation depths (`Pos->...`) |

