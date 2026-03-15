use std::env;
use std::fs;
use std::path::{Path, PathBuf};

use anyhow::{bail, Context, Result};

#[derive(Debug, Clone)]
pub struct Workspace {
    pub root: PathBuf,
    pub v2_root: PathBuf,
    pub generated_root: PathBuf,
}

impl Workspace {
    pub fn discover(explicit_root: Option<PathBuf>) -> Result<Self> {
        let root = match explicit_root {
            Some(path) => path,
            None => discover_from_current_dir()?,
        };

        let v2_root = root.join("v2");
        if !v2_root.exists() {
            bail!("workspace root `{}` does not contain `v2/`", root.display());
        }

        let generated_root = v2_root.join(".generated");
        fs::create_dir_all(&generated_root)
            .with_context(|| format!("failed to create `{}`", generated_root.display()))?;

        Ok(Self {
            root,
            v2_root,
            generated_root,
        })
    }

    pub fn operation_dir(
        &self,
        operation: &str,
        project_slug: &str,
        configuration: &str,
    ) -> Result<PathBuf> {
        let dir = self
            .generated_root
            .join(operation)
            .join(project_slug)
            .join(configuration.to_ascii_lowercase());
        fs::create_dir_all(&dir)
            .with_context(|| format!("failed to create `{}`", dir.display()))?;
        Ok(dir)
    }
}

fn discover_from_current_dir() -> Result<PathBuf> {
    let cwd = env::current_dir().context("failed to determine current directory")?;
    for candidate in cwd.ancestors() {
        if candidate.join("v2").is_dir() {
            return Ok(candidate.to_path_buf());
        }
    }
    Err(anyhow::anyhow!(
        "could not discover workspace root from `{}`",
        cwd.display()
    ))
}

#[allow(dead_code)]
fn has_v2_layout(path: &Path) -> bool {
    path.join("v2").is_dir()
}
