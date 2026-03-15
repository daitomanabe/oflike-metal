use std::fmt::{Display, Formatter};
use std::fs;
use std::path::{Path, PathBuf};

use anyhow::{bail, Context, Result};
use serde::{Deserialize, Serialize};

use crate::cli::ProjectKindArg;
use crate::error::OflikeError;

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct Manifest {
    #[serde(default = "default_schema_version")]
    pub schema_version: u32,
    pub project: Project,
    #[serde(default)]
    pub toolchain: Toolchain,
    #[serde(default)]
    pub runtime: Runtime,
    pub entry: Entry,
    #[serde(default)]
    pub layout: Layout,
    #[serde(default)]
    pub features: Features,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct Project {
    pub name: String,
    pub kind: ProjectKind,
    pub bundle_id: String,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct Toolchain {
    #[serde(default)]
    pub backend: BuildBackend,
    #[serde(default = "default_deployment_target")]
    pub deployment_target: String,
    #[serde(default = "default_configuration")]
    pub configuration: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct Runtime {
    #[serde(default = "default_runtime_stack")]
    pub stack: String,
}

impl Default for Runtime {
    fn default() -> Self {
        Self {
            stack: default_runtime_stack(),
        }
    }
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct Entry {
    pub cpp: PathBuf,
    pub app_class: String,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct Layout {
    #[serde(default)]
    pub resources: Vec<PathBuf>,
    #[serde(default)]
    pub data: Vec<PathBuf>,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct Features {
    #[serde(default)]
    pub core: Vec<String>,
    #[serde(default)]
    pub addons: Vec<String>,
    #[serde(default)]
    pub gates: Vec<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
#[serde(rename_all = "kebab-case")]
pub enum ProjectKind {
    App,
    Example,
    Validation,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
#[serde(rename_all = "kebab-case")]
pub enum BuildBackend {
    #[default]
    Xcodebuild,
}

impl Display for ProjectKind {
    fn fmt(&self, f: &mut Formatter<'_>) -> std::fmt::Result {
        let value = match self {
            Self::App => "app",
            Self::Example => "example",
            Self::Validation => "validation",
        };
        write!(f, "{value}")
    }
}

impl Display for BuildBackend {
    fn fmt(&self, f: &mut Formatter<'_>) -> std::fmt::Result {
        match self {
            Self::Xcodebuild => write!(f, "xcodebuild"),
        }
    }
}

impl Manifest {
    pub fn load(path: &Path) -> Result<Self> {
        let raw = fs::read_to_string(path)
            .with_context(|| format!("failed to read manifest `{}`", path.display()))?;
        let manifest: Manifest = toml::from_str(&raw)
            .with_context(|| format!("failed to parse manifest `{}`", path.display()))?;
        manifest.validate_schema()?;
        Ok(manifest)
    }

    pub fn write(&self, path: &Path) -> Result<()> {
        let serialized = toml::to_string_pretty(self).context("failed to serialize manifest")?;
        fs::write(path, serialized)
            .with_context(|| format!("failed to write manifest `{}`", path.display()))
    }

    pub fn validate_schema(&self) -> Result<()> {
        if self.schema_version != 1 {
            return Err(OflikeError::UnsupportedSchema {
                found: self.schema_version,
            }
            .into());
        }
        if self.project.name.trim().is_empty() {
            bail!("project.name must not be empty");
        }
        if self.project.bundle_id.trim().is_empty() {
            bail!("project.bundle_id must not be empty");
        }
        if self.entry.app_class.trim().is_empty() {
            bail!("entry.app_class must not be empty");
        }
        Ok(())
    }

    pub fn validate_layout(&self, project_root: &Path) -> Result<()> {
        let cpp = project_root.join(&self.entry.cpp);
        if !cpp.exists() {
            return Err(OflikeError::MissingPath(cpp).into());
        }

        for resource in self.layout.resources.iter().chain(self.layout.data.iter()) {
            let path = project_root.join(resource);
            if !path.exists() {
                return Err(OflikeError::MissingPath(path).into());
            }
        }

        Ok(())
    }

    pub fn slug(&self) -> String {
        slugify(&self.project.name)
    }

    pub fn from_new_project(
        name: &str,
        kind: ProjectKindArg,
        bundle_id: String,
        app_class: String,
        core_features: Vec<String>,
        addons: Vec<String>,
    ) -> Self {
        Self {
            schema_version: 1,
            project: Project {
                name: name.to_string(),
                kind: kind.into(),
                bundle_id,
            },
            toolchain: Toolchain::default(),
            runtime: Runtime::default(),
            entry: Entry {
                cpp: PathBuf::from(format!("src/{app_class}.cpp")),
                app_class,
            },
            layout: Layout {
                resources: vec![PathBuf::from("resources")],
                data: vec![PathBuf::from("data")],
            },
            features: Features {
                core: if core_features.is_empty() {
                    vec!["window".into(), "graphics-2d".into(), "color".into()]
                } else {
                    core_features
                },
                addons,
                gates: Vec::new(),
            },
        }
    }
}

impl From<ProjectKindArg> for ProjectKind {
    fn from(value: ProjectKindArg) -> Self {
        match value {
            ProjectKindArg::App => Self::App,
            ProjectKindArg::Example => Self::Example,
            ProjectKindArg::Validation => Self::Validation,
        }
    }
}

pub fn resolve_manifest_path(target: &Path) -> Result<PathBuf> {
    if target.is_file() {
        if target.file_name().and_then(|value| value.to_str()) == Some("oflike.toml") {
            return Ok(target.to_path_buf());
        }
        bail!(
            "expected a directory or `oflike.toml`, got `{}`",
            target.display()
        );
    }

    let manifest = target.join("oflike.toml");
    if manifest.exists() {
        return Ok(manifest);
    }

    Err(OflikeError::ManifestNotFound(manifest).into())
}

pub fn slugify(value: &str) -> String {
    let mut out = String::new();
    let mut previous_dash = false;

    for ch in value.chars() {
        if ch.is_ascii_alphanumeric() {
            out.push(ch.to_ascii_lowercase());
            previous_dash = false;
        } else if !previous_dash {
            out.push('-');
            previous_dash = true;
        }
    }

    out.trim_matches('-').to_string()
}

pub fn class_name_from_project(name: &str) -> String {
    let mut result = String::new();
    let mut capitalize = true;
    for ch in name.chars() {
        if ch.is_ascii_alphanumeric() {
            if capitalize {
                result.push(ch.to_ascii_uppercase());
                capitalize = false;
            } else {
                result.push(ch);
            }
        } else {
            capitalize = true;
        }
    }
    if !result.ends_with("App") {
        result.push_str("App");
    }
    result
}

fn default_schema_version() -> u32 {
    1
}

fn default_deployment_target() -> String {
    "13.0".to_string()
}

fn default_configuration() -> String {
    "Debug".to_string()
}

fn default_runtime_stack() -> String {
    "swiftui-metal-cpp".to_string()
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn parse_manifest_roundtrip() {
        let manifest = Manifest::from_new_project(
            "Test App",
            ProjectKindArg::App,
            "com.oflike.test-app".into(),
            "TestApp".into(),
            vec!["graphics-2d".into()],
            vec![],
        );
        let raw = toml::to_string(&manifest).expect("serialize manifest");
        let parsed: Manifest = toml::from_str(&raw).expect("parse manifest");
        assert_eq!(parsed.project.name, "Test App");
        assert_eq!(parsed.entry.app_class, "TestApp");
    }

    #[test]
    fn class_name_is_pascal_case() {
        assert_eq!(class_name_from_project("01_basics"), "01BasicsApp");
        assert_eq!(class_name_from_project("mesh-tools"), "MeshToolsApp");
    }

    #[test]
    fn slugify_normalizes_names() {
        assert_eq!(slugify("01 Basics"), "01-basics");
        assert_eq!(slugify("Mesh Tools"), "mesh-tools");
    }
}
