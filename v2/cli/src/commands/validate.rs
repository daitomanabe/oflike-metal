use std::path::Path;

use anyhow::Result;

use crate::cli::ValidateArgs;
use crate::manifest::{resolve_manifest_path, Manifest};
use crate::workspace::Workspace;

pub fn run(_workspace: &Workspace, args: ValidateArgs) -> Result<()> {
    let manifest_path = resolve_manifest_path(Path::new(&args.target))?;
    let manifest = Manifest::load(&manifest_path)?;
    let project_root = manifest_path.parent().expect("manifest parent");
    manifest.validate_layout(project_root)?;

    println!("manifest:      {}", manifest_path.display());
    println!("project:       {}", manifest.project.name);
    println!("kind:          {}", manifest.project.kind);
    println!("bundle id:     {}", manifest.project.bundle_id);
    println!("backend:       {}", manifest.toolchain.backend);
    println!("runtime stack: {}", manifest.runtime.stack);
    println!("cpp entry:     {}", manifest.entry.cpp.display());
    println!("app class:     {}", manifest.entry.app_class);
    println!("core features: {}", render_list(&manifest.features.core));
    println!("addons:        {}", render_list(&manifest.features.addons));
    println!("gates:         {}", render_list(&manifest.features.gates));
    println!("status:        ok");
    Ok(())
}

fn render_list(values: &[String]) -> String {
    if values.is_empty() {
        "(none)".to_string()
    } else {
        values.join(", ")
    }
}
