# SDK v1 in C and C++

`libthalyx_app` is the Rust SDK (`sdk.md`) behind a C ABI. A C or C++ app
gets the same pages, OS bars, chips, menu, Help, lists, dialogs and look
as a Rust one, on Thalyx OS and on stock firmware. `thalyx_app.h` is the C
header. `thalyx_app.hpp` sits on it: C++17, header only.

`sdk.md` is the guide to what each part does. This page says how C and
C++ reach it. `lifecycle.md` has the order the hooks come in, and
`design.md` the look. The crate is `crates/thalyx-app-c`.

## The kit

Apps build against the SDK kit, `thalyx-app-sdk-1-arm64.tar.gz`:

```text
include/thalyx_app.h, thalyx_app.hpp
lib/libthalyx_app.a                 link this: the app carries the SDK
lib/libthalyx_app.so.1              the same, shared, for Python
lib/pkgconfig/thalyx_app.pc         the static link line
python/thalyx_app/                  the Python package (sdk-python.md)
examples/                          the hellos in C, C++ and Python
NOTICES.txt                        the licences an app must ship
```

The library is built for arm64 glibc, Debian trixie, as the device
runs. Three ways to get it:

- CI keeps it as the artifact `thalyx-app-sdk-1-arm64`, for pushes to
  `main`, `sdk-v1` and `sdk`, and for pull requests.
- `os/build.sh sdk` builds it in the image container, against trixie
  itself, into `os/out/sdk`.
- `crates/thalyx-app-c/kit.sh OUT` builds it on any arm64 Linux.

`kit.sh` packs a kit for the machine you develop on too, for runs under
`--sim`: `KIT_TARGET=aarch64-apple-darwin KIT_NAME=mac` on a Mac, or
`KIT_TARGET=x86_64-unknown-linux-gnu KIT_NAME=x86_64` on a PC.

There is no package of the SDK on the image. Stock firmware has no apt
source of ours, so an app that needed one would not install there. A C
or C++ app links the static library, which adds a megabyte or two, and
a Python app ships the `.so` beside its code.

## Hello

The Rust Hello in `sdk.md`, in C:

```c
#include "thalyx_app.h"

static void title(void *user, thalyx_text *out) {
    (void)user;
    thalyx_text_set(out, THALYX_LIT("Hello"));
}

static void draw(void *user, thalyx_ui *ui) {
    (void)user;
    thalyx_ui_heading(ui, THALYX_LIT("Hello, CardputerZero"));
    thalyx_ui_text(ui, THALYX_LIT("This page has the OS bars. Hold Esc to leave."));
}

static const thalyx_page_vtable hello = {
    .size = sizeof(thalyx_page_vtable),
    .title = title,
    .draw = draw,
};

int main(int argc, char **argv) {
    return thalyx_run_args(&hello, NULL, argc, argv);
}
```

And in C++:

```cpp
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
```

Run it on a PC with the kit for that PC. Keys come from stdin, one per
line, in the format of `thalyx_core::script`, and each new frame lands in
`frames` as a PNG:

```sh
export PKG_CONFIG_PATH=$KIT/lib/pkgconfig
c++ -std=c++17 hello.cpp $(pkg-config --cflags --libs thalyx_app) -o hello
printf 'down esc\nwait 800\nup esc\n' | ./hello --sim frames
```

## Build for the device

The device is arm64 with glibc. Build there, or on any arm64 Linux, with
the arm64 kit. On a Mac with Docker, a trixie container does it:

```sh
docker run --rm --platform linux/arm64 -v "$PWD:/app" -w /app debian:trixie \
    sh -c 'apt-get update -qq && apt-get install -y -qq g++ make pkg-config &&
           make THALYX_SDK=/app/thalyx-app-sdk-1-arm64'
```

From an x86 PC, cross with Debian's or Ubuntu's `g++-aarch64-linux-gnu`:
`make CXX=aarch64-linux-gnu-g++ THALYX_SDK=...`. A glibc older than
trixie's 2.41 is fine: a binary built against it runs on a newer one.

`pkg-config --libs thalyx_app` gives the static library and the system
libraries it needs, as rustc listed them when the kit was built. To link
the shared library instead, pass `-L$KIT/lib -lthalyx_app` and ship
`libthalyx_app.so.1` with the app.

## The boundary

- **Strings** are UTF-8, a pointer and a length (`thalyx_str`), never NUL
  terminated. `THALYX_LIT("x")` makes one from a literal. The library
  copies what it keeps, so a string need only live through the call.
  Bytes that aren't UTF-8 draw as U+FFFD; paths stay bytes.
- **Strings handed out** (an answer, a job's line, a setting, a field's
  text) stay valid until the hook returns, or the next call on the same
  handle that hands one out. A field's text lives until the field
  changes. Copy to keep.
- **Handles given to a hook** (`thalyx_ui`, `thalyx_cx`, `thalyx_bars`,
  `thalyx_commands`, `thalyx_text`) are valid only during that hook.
- **Hooks that return text** fill an out string with `thalyx_text_set`.
- **Ownership.** `user` is the page's own pointer. From `thalyx_run` or
  `thalyx_cx_push` on, the library owns it and calls `destroy` once when
  the page is gone. `thalyx_list_new` and its kind are the app's to free.
- **NULL hooks** do what the Rust SDK's defaults do.
- **Growth.** Structs the app fills start with `size`: set it to
  `sizeof`. A later SDK v1 appends fields and hooks; the library reads
  only what `size` covers, so an app built against an older header
  works on a newer library. Enums are `uint32_t`; ignore values this
  header doesn't name.
- **Checks.** Every call checks its pointers and lengths and does
  nothing with a NULL. A pointer freed twice, or a length past its
  buffer, is the app's bug. No panic or exception crosses the boundary:
  a bug inside the library aborts the process.
- **One app per process**, on the thread that called `thalyx_run`.
  `thalyx_run` returns once every page has stopped. `thalyx_quit()` ends
  the app from any hook, even `draw`, as SIGTERM would.

C++ wraps all of this. `thalyx::Page` owns its state; `thalyx::List`,
`Grid`, `Field` and `Scroll` free themselves. Text goes in as
`std::string_view`. An exception that leaves a hook ends the app, and
`thalyx::run` throws it again once every page has stopped.

## A page

A C page is a `thalyx_page_vtable` and its `user` pointer. A C++ page
derives from `thalyx::Page`. The hooks are `Page`'s (`sdk.md`, Pages):

| C hook | C++ | Called when |
|---|---|---|
| `title`, `draw` | `title()`, `draw(Ui&)` | Before each frame |
| `icon`, `context`, `about`, `status` | the same | Before each frame, for the top bar and Help |
| `bars`, `commands`, `typing` | the same | Before each frame and each key |
| `start`, `stop` | `start(Cx&)`, `stop(Cx&)` | The page opens; it closes or the app quits |
| `covered`, `uncovered` | the same | Help, the menu or a dialog comes over it; the page above it closed |
| `front` | `front(bool, Cx&)` | The app comes to the front, or goes behind |
| `key`, `back` | the same | A key; Esc or 4 (return false to stay) |
| `command` | `command(id, Step, Cx&)` | A command ran |
| `answer` | `answer(id, Answer, Cx&)` | A dialog closed |
| `timer`, `job`, `ready` | the same | A timer fired; a job printed a line or ended; a watched fd is readable |
| `opened`, `network_changed`, `low_memory`, `locked`, `pointer` | the same | As in `sdk.md` |

`draw` and the other hooks run for every frame change no state. In C++
they are `const`.

## Bars and commands

```c
static void bars(void *user, thalyx_bars *b) {
    thalyx_bars_chip(b, 5, THALYX_LIT("minus"), THALYX_LIT("Less"), 0);
    thalyx_bars_chip(b, 6, THALYX_LIT("rotate-cw"), THALYX_LIT("Reset"), THALYX_CHIP_DANGER);
}

static void commands(void *user, thalyx_commands *c) {
    struct reader *r = user;
    thalyx_commands_group(c, THALYX_LIT("View"));
    thalyx_commands_toggle(c, NIGHT, THALYX_LIT("Night"), r->night);
    thalyx_commands_keys(c, THALYX_LIT("b"));
    thalyx_commands_action(c, FIND, THALYX_LIT("Find"));
    thalyx_commands_keys(c, THALYX_LIT("n"));
    thalyx_commands_chip(c, 7, THALYX_LIT("search"), THALYX_LIT("Find"));
}
```

A chip's key comes to `key` as `THALYX_KEY_SOFT` with the number in
`code`, unless `thalyx_bars_chip_runs` gives it a command. Each command
add starts a new one, and the calls after it shape it, as the builder
calls do in Rust. In C++ they chain:

```cpp
void commands(thalyx::Commands &c) const override {
    c.group("View");
    c.toggle(NIGHT, "Night", night).keys("b");
    c.action(FIND, "Find").keys("n").chip(7, "search", "Find");
}
```

Key specs, groups, modes, hints and chip words are kept once each for the
life of the process. Draw them from a fixed set, not from text that
changes. `thalyx_commands_keys` returns false for a word that names no key.

## Lists

The page keeps a `thalyx_list` for the selection and builds rows in
`draw`:

```c
static void key(void *user, thalyx_cx *cx, const thalyx_key *k) {
    struct prefs *p = user;
    thalyx_action a;
    if (!thalyx_list_key(p->list, k, &a)) return;
    if (a.index == 0) p->sounds = !p->sounds;
    if (a.index == 1 && a.kind == THALYX_ACTION_OPEN) thalyx_cx_toast(cx, THALYX_LIT("Version 1.0"));
}

static void draw(void *user, thalyx_ui *ui) {
    struct prefs *p = user;
    thalyx_row rows[2] = {
        {.size = sizeof(thalyx_row), .kind = THALYX_ROW_TOGGLE, .label = THALYX_LIT("Key sounds"),
         .icon = THALYX_LIT("volume-2"), .flags = p->sounds ? THALYX_ROW_ON : 0},
        {.size = sizeof(thalyx_row), .kind = THALYX_ROW_LINK, .label = THALYX_LIT("About"),
         .icon = THALYX_LIT("info")},
    };
    thalyx_ui_list(ui, p->list, rows, 2);
}
```

In C++ the rows are built as in Rust, and `List` frees itself:

```cpp
void key(const thalyx::Key &k, thalyx::Cx &cx) override {
    auto a = list.key(k);
    if (a && a->index == 0) sounds = !sounds;
    if (a && a->index == 1 && a->kind == thalyx::Action::Open) cx.toast("Version 1.0");
}

void draw(thalyx::Ui &ui) const override {
    ui.list(list, {thalyx::Row::toggle("Key sounds", sounds).icon("volume-2"),
                   thalyx::Row::link("About").icon("info")});
}
```

A row points at its strings until `ui.list` returns. `thalyx_ui_apps` and
`thalyx_ui_tiles` draw `thalyx_item`s as home's list and grid do.
`thalyx_scroll` and `thalyx_ui_scroll_text` scroll a long text.

## Text fields and dialogs

A page with a `thalyx_field` returns true from `typing` while it has
focus, passes it keys with `thalyx_field_key`, and draws it with
`thalyx_ui_field`. `THALYX_EDIT_SUBMIT` is Enter. `THALYX_EDIT_OTHER` is a
key that moved the caret and left the text as it was: Left, Right, Home,
End, or Delete at the end. Stop there, or a list under a search moves too.

A dialog is a card over the page. Fill a `thalyx_dialog` and ask:

```c
thalyx_dialog d = {.size = sizeof d, .kind = THALYX_DIALOG_TEXT,
                  .title = THALYX_LIT("Rename"), .placeholder = THALYX_LIT("name"),
                  .yes = THALYX_LIT("rename")};
thalyx_cx_ask(cx, RENAME, &d);
```

The answer comes to `answer` with that id: `THALYX_ANSWER_YES` and the
text, or `THALYX_ANSWER_NO`. C++ takes a lambda instead:

```cpp
cx.ask(thalyx::Dialog::text("Rename", "name").yes("rename"),
       [this](thalyx::Cx &, const thalyx::Answer &a) {
           if (a.yes()) name = std::string(a.text);
       });
```

## Jobs and timers

`thalyx_cx_spawn` runs a program, no shell, in the app's own loop. Its
lines and its end come to `job`. `thalyx_cx_after` and `thalyx_cx_every`
start timers that come to `timer`. Closing a page ends its timers and
sends SIGTERM to its jobs. In C++ each takes a lambda:

```cpp
void start(thalyx::Cx &cx) override {
    cx.spawn({"uname", "-r"}, [this](thalyx::Cx &, const thalyx::JobEvent &e) {
        if (e.kind == thalyx::JobEvent::Line) kernel = std::string(e.line);
    });
    cx.after(cx.to_next_minute(), [this](thalyx::Cx &) { tick(); });
}
```

The library reaps every child. Start programs with `spawn`, never
`fork` and `waitpid`. Start no threads: the loop sleeps until a key, a
job, a timer or a watched fd (`thalyx_cx_watch`).

### Network tools

An app with `X-Thalyx-Permissions=nettools`, once the user grants it,
runs Kali's network tools as jobs with the two network caps
(`sdk.md`, Network tools). `thalyx_cx_net_tool(cx, argv, argc)` runs one;
`thalyx_cx_net_tool_on(cx, iface, monitor, argv, argc)` readies a Wi-Fi
interface first. The library asks for the password. A refusal is a
line, then exit 210 to 215. `thalyx_cx_net_tool_folder` is where the tool
writes. In C++:

```cpp
cx.net_tool({"nmap", "-sn", "192.168.1.0/24"}, [this](thalyx::Cx &, const thalyx::JobEvent &e) {
    if (e.kind == thalyx::JobEvent::Line) last = std::string(e.line);
});
```

## Drawing your own

`thalyx_ui_area` is the page's rect, `thalyx_ui_take` the next rows of the
flow. Take colours by role (`thalyx_ui_color`, `THALYX_COLOR_ACCENT`) and
faces from the theme (`THALYX_FACE_BODY`), never by hand, so the app
follows the palette. `thalyx_ui_fill`, `thalyx_ui_round_rect`,
`thalyx_ui_draw_text` and `thalyx_ui_blit565` draw; `thalyx_ui_hit` marks a
spot a pointer press comes to `pointer` from.

## Packaging

`skills/thalyx-app/starter/cpp` is a starter: the app, a `Makefile` over
the kit's pkg-config file, and `build-deb.sh`. The `.deb` holds the
binary, the `.desktop` file and a PNG icon:

```ini
[Desktop Entry]
Type=Application
Name=Hello Zero
Exec=/usr/share/APPLaunch/bin/hello-zero
Icon=share/images/hello-zero.png
X-Thalyx-SDK=1
X-Thalyx-Screen=any
X-Thalyx-Permissions=
```

`X-Thalyx-Screen=any` and `X-Thalyx-Permissions` are as in `sdk.md`,
Install it. `X-Thalyx-SDK=1` says the app is built on SDK v1 (`sdk.md`, Versions).
Stock firmware hides an entry without `Icon`. The control file says
`Architecture: arm64` and `Depends: libc6, libgcc-s1, libstdc++6`.

The library carries the SDK's fonts, icons and code, so the `.deb` ships
their licences: the kit's `NOTICES.txt`, as
`/usr/share/doc/<package>/thalyx-app-NOTICES.txt`. The starter's
`build-deb.sh` installs it. Any licence suits the app itself, closed
source included (`sdk.md`, Licences).

## What the C ABI covers

The calls a typical app uses: pages and their hooks, the bars and chips,
commands, the text calls of `Ui`, lists, apps and tiles of `thalyx_item`,
text fields, long text, key hints, notices, progress, colours, faces,
fills, text and pixels of the page's own, dialogs, toasts, notices,
busy, jobs, timers, watched fds, settings, `data_dir`, the clipboard,
sounds, opening apps and files, and the pointer.

Not yet: forms, search, steps, sliders, headers, columns and regions,
raw keys, the portal's file chooser, notices with chips, pictures and
the media views, helpers and sidecars, D-Bus, the keyring (use
libsecret), and the test driver. They come on the `sdk-v1` branch, as
additions: new calls, new hooks at the end of `thalyx_page_vtable`, new
fields at the end of the structs.

## Versions

`THALYX_SDK_MAJOR` in the header is 1, and so is `thalyx_sdk_major()` in
the library. `thalyx_run` is a macro that passes the header's major;
`thalyx_run_v` refuses another with `THALYX_ERR_MAJOR`. The shared
library's soname is `libthalyx_app.so.1`. A later major gets a new
header, a new soname and its own branch, `sdk-v2`.
