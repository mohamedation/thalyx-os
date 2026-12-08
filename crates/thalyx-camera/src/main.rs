fn main() -> std::process::ExitCode {
    if std::env::args().nth(1).as_deref() == Some("--fake-helper") {
        return thalyx_camera::fake::main();
    }
    thalyx_app::run(thalyx_camera::app::Camera::new())
}
