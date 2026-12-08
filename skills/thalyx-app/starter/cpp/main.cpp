// Hello Zero: a starter app on SDK v1, for stock firmware and Thalyx OS.
//
// A list page with the Thalyx look: the OS bars, a menu on 8, Help on
// Fn+H, a dialog, a job and a setting that lasts. The SDK draws to the
// panel, reads the keys, and exits on SIGTERM. Rename it and build on it.
//
// On a PC, built against the SDK kit for that PC:
//
//   printf 'down\nenter\nwait 300\n' | ./hello-zero --sim frames
#include "thalyx_app.hpp"

#include <string>

namespace {

constexpr const char *AWAKE = "hello-zero.awake";
constexpr const char *NAME = "hello-zero.name";
constexpr uint32_t RENAME = 1;
constexpr uint32_t KEEP_AWAKE = 2;

class Home : public thalyx::Page {
public:
    std::string_view title() const override { return "Hello Zero"; }
    std::string_view icon() const override { return "sparkles"; }
    std::string_view about() const override {
        return "A starter app on SDK v1. Rename it and build on it.";
    }

    void commands(thalyx::Commands &c) const override {
        c.action(RENAME, "Your name").keys("r").opens();
        c.toggle(KEEP_AWAKE, "Keep screen on", awake_).keys("k");
    }

    void start(thalyx::Cx &cx) override {
        awake_ = cx.get_bool(AWAKE).value_or(false);
        name_ = cx.get_str(NAME).value_or("friend");
        cx.keep_awake(awake_);
        // Slow work runs as a job: the page never waits on it.
        cx.spawn({"uname", "-r"}, [this](thalyx::Cx &, const thalyx::JobEvent &e) {
            if (e.kind == thalyx::JobEvent::Line) kernel_ = std::string(e.line);
        });
    }

    void command(uint32_t id, const thalyx::Step &, thalyx::Cx &cx) override {
        if (id == RENAME) rename(cx);
        if (id == KEEP_AWAKE) flip_awake(cx);
    }

    void key(const thalyx::Key &k, thalyx::Cx &cx) override {
        auto a = list_.key(k);
        if (!a) return;
        bool open = a->kind == thalyx::Action::Open;
        if (a->index == 0 && open) cx.toast("Hello, " + name_);
        if (a->index == 1 && open) rename(cx);
        if (a->index == 2) flip_awake(cx);
    }

    void draw(thalyx::Ui &ui) const override {
        ui.list(list_, {
                           thalyx::Row::text("Say hello").icon("sparkles"),
                           thalyx::Row::link("Your name").value(name_).icon("user"),
                           thalyx::Row::toggle("Keep screen on", awake_).icon("sun"),
                           thalyx::Row::info("Kernel", kernel_).icon("cpu"),
                       });
    }

private:
    void rename(thalyx::Cx &cx) {
        auto d = thalyx::Dialog::text("Your name", "name").value(name_).yes("save");
        cx.ask(d, [this](thalyx::Cx &cx, const thalyx::Answer &a) {
            if (!a.yes() || a.text.empty()) return;
            name_ = std::string(a.text);
            cx.set_str(NAME, name_);
        });
    }

    void flip_awake(thalyx::Cx &cx) {
        awake_ = !awake_;
        cx.set_bool(AWAKE, awake_);
        cx.keep_awake(awake_);
    }

    thalyx::List list_;
    bool awake_ = false;
    std::string name_ = "friend";
    std::string kernel_ = "…";
};

} // namespace

int main(int argc, char **argv) { return thalyx::run(std::make_unique<Home>(), argc, argv); }
