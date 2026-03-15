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
        "run",
        &manifest,
        &args.configuration,
        args.out_dir,
    )?;
    println!(
        "prepared run request: {}",
        out_dir.join("operation.toml").display()
    );

    if args.prepare_only {
        return Ok(());
    }

    Err(OflikeError::BootstrapBoundary {
        command: "run",
        reason: "execution backend is intentionally deferred until the V2 runtime shell is wired"
            .into(),
    }
    .into())
}
