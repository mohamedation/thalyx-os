fn main() -> std::process::ExitCode {
    if std::env::args().nth(1).as_deref() == Some("--fake-helper") {
        return thalyx_media::fake::main();
    }
    // The file the shell starts us with comes to Page::opened.
    thalyx_app::run(thalyx_media::app::Media::new(None))
}
