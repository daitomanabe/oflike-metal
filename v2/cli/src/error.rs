use std::path::PathBuf;

use thiserror::Error;

#[derive(Debug, Error)]
pub enum OflikeError {
    #[error("unsupported manifest schema_version `{found}`; expected `1`")]
    UnsupportedSchema { found: u32 },

    #[error("manifest not found at `{0}`")]
    ManifestNotFound(PathBuf),

    #[error("required path missing: `{0}`")]
    MissingPath(PathBuf),

    #[error("command `{command}` reached bootstrap boundary: {reason}")]
    BootstrapBoundary {
        command: &'static str,
        reason: String,
    },
}
