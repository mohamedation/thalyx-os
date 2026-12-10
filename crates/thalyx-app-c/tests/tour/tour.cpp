// The tour in C++: lambdas for the dialog, the timer and the jobs.
#include "thalyx_app.hpp"

#include <string>

namespace {

constexpr uint32_t RENAME = 1;
constexpr uint32_t NIGHT = 2;

struct Tour : thalyx::Page {
    thalyx::List list;
    bool night = false, ticked = false;
    int count = 0;
    std::string name = "Ann", line, tool;

    std::string_view title() const override { return "Tour"; }

    void bars(thalyx::Bars &b) const override { b.chip(5, "plus", "More"); }

    void commands(thalyx::Commands &c) const override {
        c.action(RENAME, "Rename").keys("r");
        c.toggle(NIGHT, "Night", night).keys("n");
    }

    void start(thalyx::Cx &cx) override {
        cx.spawn({"echo", "from a job"}, [this](thalyx::Cx &, const thalyx::JobEvent &e) {
            if (e.kind == thalyx::JobEvent::Line) line = std::string(e.line);
        });
        cx.net_tool({"nmap", "-sn", "10.0.0.0/24"}, [this](thalyx::Cx &, const thalyx::JobEvent &e) {
            if (e.kind == thalyx::JobEvent::Line) tool = std::string(e.line);
        });
        cx.after(100, [this](thalyx::Cx &) { ticked = true; });
    }

    void ask(thalyx::Cx &cx) {
        auto d = thalyx::Dialog::text("Rename", "name").value(name).yes("rename");
        cx.ask(d, [this](thalyx::Cx &, const thalyx::Answer &a) {
            if (a.yes()) name = std::string(a.text);
        });
    }

    void key(const thalyx::Key &k, thalyx::Cx &cx) override {
        if (k.soft(5)) {
            count++;
            return;
        }
        auto a = list.key(k);
        if (!a) return;
        if (a->kind == thalyx::Action::Open && a->index == 1) ask(cx);
        if (a->index == 0) night = !night;
    }

    void command(uint32_t id, const thalyx::Step &, thalyx::Cx &cx) override {
        if (id == RENAME) ask(cx);
        if (id == NIGHT) night = !night;
    }

    void draw(thalyx::Ui &ui) const override {
        std::string n = std::to_string(count);
        ui.list(list, {
                          thalyx::Row::toggle("Night", night).icon("sun"),
                          thalyx::Row::link("Rename").value(name),
                          thalyx::Row::info("Count", n),
                          thalyx::Row::info(line, tool),
                          thalyx::Row::text(ticked ? "Ticked" : "Waiting"),
                      });
    }
};

} // namespace

int main(int argc, char **argv) { return thalyx::run(std::make_unique<Tour>(), argc, argv); }
