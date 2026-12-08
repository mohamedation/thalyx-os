use thalyx_term::app::{Options, Term};

fn main() {
    thalyx_app::run(Term::new(Options::from_args(std::env::args().skip(1))));
}
