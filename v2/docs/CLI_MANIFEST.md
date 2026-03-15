# `oflike.toml` Manifest

## Goals
- One repo-tracked source of truth per app/example.
- No committed generated project files.
- Explicit declaration of runtime stack, backend, entrypoint, resources, and feature gates.

## Schema
```toml
schema_version = 1

[project]
name = "01_basics"
kind = "example"
bundle_id = "com.oflike.examples.01-basics"

[toolchain]
backend = "xcodebuild"
deployment_target = "13.0"
configuration = "Debug"

[runtime]
stack = "swiftui-metal-cpp"

[entry]
cpp = "src/BasicApp.cpp"
app_class = "BasicApp"

[layout]
resources = ["resources"]
data = ["data"]

[features]
core = ["graphics-2d", "color", "window"]
addons = []
gates = []
```

## Sections
- `schema_version`
  Integer schema guard. V2 starts at `1`.
- `[project]`
  Stable identity used for build folder naming and bundle defaults.
- `[toolchain]`
  Backend selection. V2 bootstrap only supports `xcodebuild`.
- `[runtime]`
  Fixed stack declaration. Current value is `swiftui-metal-cpp`.
- `[entry]`
  Primary C++ entry translation unit and exported app class name.
- `[layout]`
  Repo-tracked resource and data folders.
- `[features]`
  Core capabilities, addon declarations, and feature-gate names.

## CLI Contract
- `oflike new`
  Creates a new manifest-driven V2 app scaffold.
- `oflike validate`
  Parses the manifest and verifies required on-disk layout.
- `oflike doctor`
  Checks required macOS toolchain pieces.
- `oflike build --prepare-only`
  Validates the target and writes a build request into `v2/.generated/build/...`.
- `oflike run --prepare-only`
  Writes a run request into `v2/.generated/run/...`.
- `oflike test --prepare-only`
  Writes a test request into `v2/.generated/test/...`.

## Generated State
- `v2/.generated/build/<project>/<configuration>/operation.toml`
- `v2/.generated/run/<project>/<configuration>/operation.toml`
- `v2/.generated/test/<project>/<configuration>/operation.toml`

These files are disposable and never become part of the public API.
