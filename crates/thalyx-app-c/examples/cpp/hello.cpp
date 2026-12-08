// The smallest app: a title, two lines of text, Esc held to leave. The
// same page as the Rust Hello in docs/sdk.md.
//
//   c++ -std=c++17 hello.cpp -I../../include -L<lib dir> -lthalyx_app -o hello
//   printf 'down esc\nwait 800\nup esc\n' | ./hello --sim frames
#include "thalyx_app.hpp"

struct Hello : thalyx::Page {
    std::string_view title() const override { return "Hello"; }

    void draw(thalyx::Ui &ui) const override {
        ui.heading("Hello, CardputerZero");
        ui.text("This page has the OS bars. Hold Esc to leave.");
    }
};

int main(int argc, char **argv) {
    return thalyx::run(std::make_unique<Hello>(), argc, argv);
}
