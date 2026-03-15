use std::path::PathBuf;

use clap::{Args, Parser, Subcommand, ValueEnum};

#[derive(Debug, Parser)]
#[command(name = "oflike")]
#[command(about = "V2 headless CLI for oflike-metal")]
pub struct Cli {
    #[arg(long, global = true)]
    pub workspace_root: Option<PathBuf>,

    #[command(subcommand)]
    pub command: Command,
}

#[derive(Debug, Subcommand)]
pub enum Command {
    New(NewArgs),
    Build(OperationArgs),
    Run(OperationArgs),
    Test(OperationArgs),
    Validate(ValidateArgs),
    Doctor(DoctorArgs),
}

#[derive(Debug, Clone, Args)]
pub struct NewArgs {
    pub name: String,

    #[arg(long, value_enum, default_value_t = ProjectKindArg::App)]
    pub kind: ProjectKindArg,

    #[arg(long)]
    pub path: Option<PathBuf>,

    #[arg(long)]
    pub bundle_id: Option<String>,

    #[arg(long = "core-feature")]
    pub core_features: Vec<String>,

    #[arg(long = "addon")]
    pub addons: Vec<String>,
}

#[derive(Debug, Clone, Args)]
pub struct OperationArgs {
    #[arg(default_value = ".")]
    pub target: PathBuf,

    #[arg(long, default_value = "Debug")]
    pub configuration: String,

    #[arg(long)]
    pub out_dir: Option<PathBuf>,

    #[arg(long)]
    pub prepare_only: bool,
}

#[derive(Debug, Clone, Args)]
pub struct ValidateArgs {
    #[arg(default_value = ".")]
    pub target: PathBuf,
}

#[derive(Debug, Clone, Args)]
pub struct DoctorArgs {
    #[arg(long)]
    pub strict: bool,
}

#[derive(Debug, Clone, Copy, ValueEnum)]
pub enum ProjectKindArg {
    App,
    Example,
    Validation,
}
