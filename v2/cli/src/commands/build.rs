use std::fs;
use std::path::Path;

use anyhow::{Context, Result};

use crate::cli::OperationArgs;
use crate::error::OflikeError;
use crate::manifest::{resolve_manifest_path, Manifest};
use crate::workspace::Workspace;

pub fn run(workspace: &Workspace, args: OperationArgs) -> Result<()> {
    let manifest_path = resolve_manifest_path(Path::new(&args.target))?;
    let manifest = Manifest::load(&manifest_path)?;
    let project_root = manifest_path.parent().expect("manifest parent");
    manifest.validate_layout(project_root)?;

    let out_dir = prepare_operation(
        workspace,
        "build",
        &manifest,
        &args.configuration,
        args.out_dir,
    )?;
    println!(
        "prepared build request: {}",
        out_dir.join("operation.toml").display()
    );
    println!("backend: {}", manifest.toolchain.backend);

    if args.prepare_only {
        return Ok(());
    }

    Err(OflikeError::BootstrapBoundary {
        command: "build",
        reason: "manifest validation and request staging are implemented; backend project generation and xcodebuild execution land in the next runtime pass".into(),
    }.into())
}

pub(crate) fn prepare_operation(
    workspace: &Workspace,
    operation: &str,
    manifest: &Manifest,
    configuration: &str,
    out_dir: Option<std::path::PathBuf>,
) -> Result<std::path::PathBuf> {
    let dir = match out_dir {
        Some(path) => path,
        None => workspace.operation_dir(operation, &manifest.slug(), configuration)?,
    };
    fs::create_dir_all(&dir).with_context(|| format!("failed to create `{}`", dir.display()))?;

    let request = format!(
        "command = \"{operation}\"\n\
project = \"{}\"\n\
configuration = \"{}\"\n\
backend = \"{}\"\n\
manifest = \"{}\"\n",
        manifest.project.name,
        configuration,
        manifest.toolchain.backend,
        manifest.entry.cpp.display(),
    );
    fs::write(dir.join("operation.toml"), request)
        .with_context(|| format!("failed to write operation into `{}`", dir.display()))?;
    Ok(dir)
}
