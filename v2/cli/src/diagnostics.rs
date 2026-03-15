use std::process::Command;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Status {
    Ok,
    Warn,
    Fail,
}

#[derive(Debug, Clone)]
pub struct Diagnostic {
    pub name: &'static str,
    pub required: bool,
    pub status: Status,
    pub detail: String,
}

impl Diagnostic {
    pub fn label(&self) -> &'static str {
        match self.status {
            Status::Ok => "OK",
            Status::Warn => "WARN",
            Status::Fail => "FAIL",
        }
    }
}

pub fn collect() -> Vec<Diagnostic> {
    vec![
        find_command("xcodebuild", true),
        find_command("xcrun", true),
        find_command("clang++", true),
        find_xcrun_tool("metal", true),
        find_xcrun_tool("metallib", true),
        find_command("swiftc", false),
        find_command("xcodegen", false),
    ]
}

pub fn has_failures(items: &[Diagnostic]) -> bool {
    items
        .iter()
        .any(|item| item.required && item.status == Status::Fail)
}

fn find_command(command: &'static str, required: bool) -> Diagnostic {
    match Command::new("/usr/bin/env")
        .arg("which")
        .arg(command)
        .output()
    {
        Ok(output) if output.status.success() => Diagnostic {
            name: command,
            required,
            status: Status::Ok,
            detail: String::from_utf8_lossy(&output.stdout).trim().to_string(),
        },
        Ok(output) => Diagnostic {
            name: command,
            required,
            status: if required { Status::Fail } else { Status::Warn },
            detail: String::from_utf8_lossy(&output.stderr).trim().to_string(),
        },
        Err(err) => Diagnostic {
            name: command,
            required,
            status: if required { Status::Fail } else { Status::Warn },
            detail: err.to_string(),
        },
    }
}

fn find_xcrun_tool(tool: &'static str, required: bool) -> Diagnostic {
    match Command::new("xcrun").arg("--find").arg(tool).output() {
        Ok(output) if output.status.success() => Diagnostic {
            name: tool,
            required,
            status: Status::Ok,
            detail: String::from_utf8_lossy(&output.stdout).trim().to_string(),
        },
        Ok(output) => Diagnostic {
            name: tool,
            required,
            status: if required { Status::Fail } else { Status::Warn },
            detail: String::from_utf8_lossy(&output.stderr).trim().to_string(),
        },
        Err(err) => Diagnostic {
            name: tool,
            required,
            status: if required { Status::Fail } else { Status::Warn },
            detail: err.to_string(),
        },
    }
}
