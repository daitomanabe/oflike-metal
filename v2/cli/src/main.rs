fn main() {
    if let Err(err) = oflike::run() {
        eprintln!("error: {err}");
        std::process::exit(1);
    }
}
