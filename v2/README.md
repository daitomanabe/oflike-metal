# oflike-metal V2

This directory hosts the parallel V2 rewrite.

Principles:
- V2 is isolated from the legacy tree until cutover.
- `oflike.toml` is the only repo-tracked build manifest.
- The Rust `oflike` CLI is the only supported developer entry point.
- Generated projects and build outputs live under `v2/.generated/` and are never committed.

Bootstrap status:
- Phase 0/1 scaffold is present.
- CLI foundation exists with `new`, `validate`, and `doctor` implemented.
- `build`, `run`, and `test` currently prepare backend requests but intentionally stop before project generation/runtime wiring.
