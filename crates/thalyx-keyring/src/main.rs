fn main() {
    thalyx_app::run(thalyx_keyring::app::Home::new(
        thalyx_keyring::backend::connect(),
    ));
}
