use std::path::Path;

use anyhow::Result;

use crate::cli::OperationArgs;
use crate::commands::build::prepare_operation;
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
        "test",
        &manifest,
        &args.configuration,
        args.out_dir,
    )?;
    println!(
        "prepared test request: {}",
        out_dir.join("operation.toml").display()
    );

    if args.prepare_only {
        return Ok(());
    }

    Err(OflikeError::BootstrapBoundary {
        command: "test",
        reason: "test backend orchestration is pending while the V2 engine and validation harness are bootstrapped".into(),
    }
    .into())
}
