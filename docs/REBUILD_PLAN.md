# Rebuild Plan

## Goal

このリポジトリは「既存実装を参照しつつ、正規レイアウトを固定して段階的に積み直す」方針で再構築する。
現時点では `addons/` を正規系、`archive/` を退避系とし、`src/oflike/addons` は互換参照が残る legacy として扱う。

## Canonical Layout

- `src/core/`
  - Context, lifecycle, event dispatch
- `src/platform/`
  - SwiftUI, bridge, app entry
- `src/render/`
  - renderer abstraction and Metal backend
- `src/oflike/`
  - openFrameworks-compatible API layer
- `addons/core/`
  - 移行済みの core addons
- `addons/apple_native/`
  - Apple native addons
- `apps/`
  - validation and generated apps
- `examples/`
  - manual validation samples
- `tests/`
  - unit / integration / performance checks
- `archive/`
  - conflicted copies, unused planning docs, legacy snapshots

## What Stays vs What Moves

| Status | Path | Reason |
|---|---|---|
| Keep | `src/core`, `src/platform`, `src/render`, `src/oflike` | 再構築の本体 |
| Keep | `addons/core`, `addons/apple_native` | addon の正規配置 |
| Keep for now | `src/oflike/addons` | 互換 include がまだ残っているため即削除しない |
| Archive now | `*conflicted copy*` | merge artifact であり正規実装ではない |
| Archive now | `unused/APIFIXPLANS.md` | 現行 rebuild では参照元がない |
| Future archive | build outputs under `bin/`, `build/`, `build_temp/` | 再生成可能な生成物 |

## Execution Phases

### Phase 0: Freeze Structure

- `addons/` を唯一の addon 実装置き場として固定する
- `CMakeLists.txt` から `src/oflike/addons` をビルド対象から外す
- conflicted copies を `archive/` に退避する

### Phase 1: Minimal Boot Path

- SwiftUI entry
- `MetalView` -> `SwiftBridge`
- `Context` init
- `MetalRenderer` init
- clear + single draw command

Definition of done:

- 1つの validation app が起動する
- `setup/update/draw` が 1 loop 通る
- `ofGetWidth/Height` が `setup()` 時点で有効

### Phase 2: 2D Baseline

- matrix stack
- color / blend / primitives
- text rendering baseline
- image draw baseline

### Phase 3: Resource Layer

- texture lifecycle
- image load/save
- FBO allocation / begin / end / readback
- shader binding contract

### Phase 4: 3D Baseline

- camera
- mesh / VBO
- material / lighting
- depth / culling

### Phase 5: Addon Migration

- `ofxOsc`
- `ofxNetwork`
- `ofxGui`
- `ofxSvg`
- `ofxXmlSettings`
- Apple native addons are migrated one module at a time

### Phase 6: Validation Cleanup

- examples include path migration
- docs path migration
- tests aligned to canonical layout
- legacy `src/oflike/addons` removal

## Immediate TODO

- 例と docs に残っている `src/addons/...` / `src/oflike/addons/...` 参照を順次 `addons/...` に寄せる
- `setup()` より前に window size を `Context` に流す
- `ofTexture` / `ofFbo` の API 契約違反を潰す
- build outputs を `.gitignore` / cleanup script 側へ寄せる
