use anyhow::{bail, Result};

use crate::cli::DoctorArgs;
use crate::diagnostics::{collect, has_failures};
use crate::workspace::Workspace;

pub fn run(workspace: &Workspace, args: DoctorArgs) -> Result<()> {
    println!("workspace: {}", workspace.root.display());
    println!("v2 root:    {}", workspace.v2_root.display());
    println!();

    let diagnostics = collect();
    for item in &diagnostics {
        let mode = if item.required {
            "required"
        } else {
            "optional"
        };
        println!(
            "[{:<4}] {:<10} ({mode}) {}",
            item.label(),
            item.name,
            item.detail
        );
    }

    if has_failures(&diagnostics) {
        bail!("doctor found missing required tools");
    }

    if args.strict && diagnostics.iter().any(|item| item.label() == "WARN") {
        bail!("doctor strict mode failed because optional tools are missing");
    }

    Ok(())
}
