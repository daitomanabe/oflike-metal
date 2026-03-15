mod cli;
pub mod commands;
pub mod diagnostics;
pub mod error;
pub mod manifest;
pub mod workspace;

use anyhow::Result;
use clap::Parser;

use crate::cli::{Cli, Command};
use crate::workspace::Workspace;

pub fn run() -> Result<()> {
    let cli = Cli::parse();
    let workspace = Workspace::discover(cli.workspace_root)?;

    match cli.command {
        Command::New(args) => commands::new::run(&workspace, args),
        Command::Build(args) => commands::build::run(&workspace, args),
        Command::Run(args) => commands::run::run(&workspace, args),
        Command::Test(args) => commands::test::run(&workspace, args),
        Command::Validate(args) => commands::validate::run(&workspace, args),
        Command::Doctor(args) => commands::doctor::run(&workspace, args),
    }
}
