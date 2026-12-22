# Thalyx OS

**Thalyx OS**, a lean OS for the M5Stack CardputerZero. Based on Gh0st OS
(CardPuterZeroOS), MIT. This workspace is its Rust shell (the launcher) and
the apps that ship with it. The shell replaces the stock C++/LVGL APPLaunch
and keeps its app contract. The image side is in `docs/image-build.md`.

## Writing style

Applies to chat replies, commit messages, docs and code comments.

- **No em dashes.** Not `—`, not `-` standing in for one. Use a full stop, a
  comma, a colon, or brackets.
- **Say it once.** No restating the request, no summary of what you just wrote.
- **Short words and short sentences.** Split anything past about 25 words.
- **Cut hedging.** Drop "just", "simply", "basically", "essentially", "probably".
- **Comments are minimal.** Say why, not what.

## Hardware

Raspberry Pi CM0 (4x Cortex-A53, 512 MB). ST7789V 320x170 RGB565 on SPI, driven
by DRM `panel-mipi-dbi-m` with fbdev emulation at `/dev/fb_lcd`. TCA8418
keyboard on evdev (`/dev/input/by-path/platform-3f804000.i2c-event`). BQ27220
battery in `/sys/class/power_supply`. The board, measurements and sources
are in `docs/hardware-facts.md`.

## Layout

- `crates/thalyx-ui`: RGB565 canvas, fonts and icons baked by `build.rs`, widgets,
  theme.
- `crates/thalyx-shell`: the home screen (grid, list or row, nav and search modes),
  the switcher, the dock and the mouse (`src/mouse.rs`). `examples/mockups.rs`
  renders its screens to PNG.
- `crates/thalyx-core`: syscalls, event loop, input, config, apps, children,
  the sandbox each app runs in (`src/sandbox.rs`, `docs/isolation.md`) and
  the Network tools wire and paths (`src/nettools.rs`, `docs/kali.md`).
  `examples/sandboxed.rs` runs a command in an app's sandbox.
- `crates/thalyx-dbus`: our D-Bus codec and connection. SASL EXTERNAL, the
  wire format with every spec limit checked, fd passing, one poll loop and
  no threads. `tests/fuzz.rs` mutates real messages.
- `crates/thalyx-keyringd`: the keyring, `thalyx keyring`. The vault, the
  Secret Service and the shell link. `docs/keyring.md` is its guide.
- `crates/thalyx-keyring`: the Keyring app, an SDK app with its own binary.
  `examples/mockups.rs` renders its screens into `mockups/keyring` from the
  real Secret Service (`tests/common/fake.rs`).
- `crates/thalyx-session`: `thalyx session`, Notifications, ScreenSaver, the
  XDG portal and the clipboard on the session bus. It also connects paired
  Bluetooth audio devices when the adapter powers on.
- `crates/thalyx-app`: the app SDK, SDK v1. Pages, OS bars, soft keys,
  lists, jobs, a sim backend and a test driver. It keeps its own version,
  apart from the OS (`CHANGELOG.md`), and promises every public item;
  `tests/surface.rs` names the `gfx`, `rt` and `dbus` ones. A
  third-party app depends on it alone; ours also use `thalyx-ui` and
  `thalyx-core` for what it doesn't promise. The guide
  is `docs/sdk.md`, which is also the crate's rustdoc, so its examples
  compile in `cargo test`.
- `crates/thalyx-app-c`: SDK v1 for C, C++ and Python. `libthalyx_app`, the
  C ABI over `thalyx-app`; `include/thalyx_app.h` written by hand and
  `thalyx_app.hpp` over it; `python/thalyx_app` on ctypes. `tests/languages.rs`
  holds the hellos and a tour in each language to the Rust ones, frame for
  frame. `kit.sh` packs the arm64 kit (`os/build.sh sdk`).
- `crates/thalyx-settings`: Settings, an SDK app with its own binary. The page
  model is in `src/model`, the controller in `src/app.rs`.
  `examples/mockups.rs` renders every page into `mockups/settings`.
- `crates/thalyx-term`: the terminal, an SDK app with its own binary. `src/vt`
  is the emulator on `vte`; `docs/terminal.md` is its guide.
- `crates/thalyx-update`: Updates, an SDK app with its own binary. It shows
  what the update engine found and asks thalyx-helper to check or install.
  `examples/mockups.rs` renders its pages into `mockups/update-app`.
- `crates/thalyx-store`: the Store, an SDK app with its own binary. It lists
  CardputerZero apps from M5's catalog, which the engine reads straight
  from M5 (`thalyx_core::registry`), and asks thalyx-helper to install them. `examples/mockups.rs` renders its screens
  into `mockups/store`.
- `crates/thalyx-camera`: Camera, an SDK app with its own binary. It drives
  `thalyx-camd` (`camd/`, C++ against libcamera, built in the image
  container) over a socket pair and a frame ring. `src/fake.rs` stands in
  for the helper on a host. `examples/mockups.rs` renders its screens into
  `mockups/camera`.
- `crates/thalyx-media`: Media, an SDK app with its own binary: pictures,
  video and music. `thalyx-mediad` (`mediad/`, C++ on FFmpeg, libheif,
  LibRaw, libwebpdemux and libass, built in the image container) decodes
  every file. `src/fake.rs` stands in for it on a host.
  `examples/mockups.rs` renders its screens into `mockups/media`.
- `native/av`: the C++ both helpers share: the JPEG reader, the player,
  the link and the frame ring.
- `crates/thalyx-text`: Text, an SDK app with its own binary. A code and text
  editor that reads only what is on screen, so a gigabyte file opens at
  once. `examples/bench.rs` times it; `docs/text.md` is its guide.
- `crates/thalyx-files`: Files, an SDK app with its own binary. One pane with
  two sides, archives as folders, SFTP, FTP(S) and WebDAV servers with their
  passwords in the keyring. `src/engine.rs` is what the page asks of its
  worker, `src/fake.rs` a worker for tests. `examples/mockups.rs` renders its
  screens into `mockups/files`.
- `crates/thalyx-keyboard`: Keyboard, an SDK app with its own binary. The
  device as a keyboard, mouse and remote for a computer or phone, over
  Bluetooth LE (BlueZ, `src/link/ble.rs`) or USB (`thalyx-helper usb-hid
  hold`, `src/link/usb.rs`). `src/engine.rs` turns keys into HID reports,
  `src/link/fake.rs` stands in for both links. `examples/mockups.rs` renders
  its screens into `mockups/keyboard`; `docs/keyboard.md` is its guide.
- `crates/thalyx-desktop`: the HDMI desktop, its own package in the
  image, and Desktop, the SDK app on the panel that runs it. sway on card0
  with the device's look: `src/sway.rs` writes sway's config from the
  palette and speaks its IPC, `src/look.rs` the GTK, editor and foot
  colours, `src/session.rs` runs sway, `src/app.rs` is the page (windows,
  apps, keys and mouse on the TV), `src/bar.rs` the TV's top bar and its
  menus and `src/topbar.rs` them live, `src/tree.rs` sway's tree through
  `src/json.rs`, a small JSON reader, `src/panel.rs` a device app on a
  `thalyx-vfb` virtual panel, `src/real.rs` its TV and `src/fake.rs` a fake
  one. `examples/mockups.rs` renders its screens into `mockups/desktop`;
  `docs/desktop.md` is its guide.
- `crates/thalyx-wayland`: our Wayland client, as `thalyx-dbus` is for D-Bus.
  The wire format with every length checked, one poll loop, and the wlroots
  protocols the desktop uses: windows (list, focus, close), a virtual
  keyboard and pointer, the display's power, the lock, idle, and surfaces
  of our own (toplevels, layer-shell, the pointer over them).
  `tests/fuzz.rs` mutates real events; `examples/windows.rs` drives a
  running compositor.
- `crates/thalyx`: one multi-call binary. The name it runs under picks the
  program. `thalyx update` is the update engine and `thalyx store` the
  Store's, both run as root by systemd. `thalyx audio` parks a paused
  app's streams on a null sink, run by the shell.
- `skills/`: three drop-in AI skills for third-party app developers
  (`skills/README.md` is the people's guide). `thalyx-app` builds: rules,
  the contract in short, dependencies, architecture, services, packaging,
  M5's LVGL template, starters in Python, C++ and Rust on the SDK and one
  in Python that draws itself (`starter/`), and `tools/thalyx-app-check`,
  which checks a source tree or `.deb` (`--device` on a board).
  `thalyx-app-port` brings an app into line, `thalyx-app-audit` reviews
  one.
- `os/store/mirror.py`: CI's mirror of M5's registry, a signed catalog on
  our Pages for older engines (`os/build.sh store`).
- `assets/`: Inter, JetBrains Mono and Terminus (OFL; the Terminus BDFs are
  kept as published), Phosphor Fill icons (MIT) and our mark, and the terminal's Nerd
  Font icons (a subset, `assets/fonts/nerd/README.md`).
- `docs/design.md`: the design system. Frame, colour roles, type, the top bar,
  chips over keys 5-8, keys, dialogs, feedback. `crates/thalyx-ui/examples/design.rs`
  renders its pictures.
- `docs/apps.md`: what the shell gives an app, and the shell link. Everything past
  home is an app built to it, ours and stock alike.
- `docs/lifecycle.md`: a page's and an app's life in the SDK: start,
  covered, uncovered, front, pause, resume and stop, in order.
- `docs/sdk-c.md`, `docs/sdk-python.md`: the SDK from C and C++, and from
  Python. The kit, the boundary's rules, packaging, and what the C ABI
  covers.
- `docs/updates.md`: the update engine, the Updates app, notifications and
  our apt repo on GitHub Pages (`os/repo/publish.sh`).
- `docs/testing.md`: the test layers, the design lint, and what a change
  must add.
- `docs/store.md`: the Store, how it reads M5's catalog, what is and isn't
  checked, the engine and the screens.
- `docs/setup.md`: first-boot setup, the steps and how it hands over to the
  shell.
- `docs/camera.md`: the camera, its quality ceiling, the helper protocol
  and the milestones.
- `docs/hotspot.md`: the Wi-Fi access point, why it takes wlan0, its security
  and its tests.
- `docs/isolation.md`: the sandbox and cgroup every app runs in, what the
  user can take away, who runs outside, the bus policy and the limits.
- `docs/keyring.md`: the keyring and session services, the vault, prompts,
  password changes and the limits.
- `docs/files.md`: Files, its two sides, keys, servers, passwords, archives,
  the worker and the file chooser.
- `docs/portal.md`: the XDG portal `thalyx session` serves: FileChooser and
  OpenURI, requests, who may ask.
- `docs/keyboard.md`: Keyboard, its screens and modes, the keys, Bluetooth,
  the USB gadget and the helper's protocol.
- `docs/text.md`: Text, opening big files, editing, unsaved edits, keys,
  saving, colour, budgets and limits.
- `docs/media.md`: Media, its views and keys, the formats, the helper and
  its messages, and the limits.
- `docs/desktop.md`: the HDMI desktop, what runs, the look, keys, the apps
  and their size.
- `docs/panel-driver.md`: how a frame reaches the panel, how the driver times
  sends against the scan, the present ioctl that paces animations, and the
  overlays it lays over an app.
- `packaging/`: the systemd drop-in that swaps the stock launcher binary, and
  our `.desktop` entries. The `thalyx` package installs from here too.
- `os/`: the image build. `os/build.sh` runs it in a container, `os/lock.json`
  pins every input, `os/packages/` holds our debs. How: `docs/image-build.md`.
  `os/kernel/` holds our modules: the panel driver, `thalyx-power`, and
  `thalyx-vfb`, the Desktop's virtual panels.
- `scripts/deploy.sh`, `scripts/measure.sh`: install on a device, measure it.
- `scripts/frames-hash.sh`: hash every mockup, to diff before and after a
  refactor that must not change a pixel.
  `scripts/flash.sh`: write an image to an SD card.

## Rules

- **Performance first.** 512 MB, an SPI panel, a battery. No timer runs while
  idle unless it shows something (the clock ticks once a minute). Nothing polls
  in the background: use inotify, netlink, uevents, signalfd. The one system
  timer is the daily update check, which Settings turns off.
- **Draw cheap, flush less.** A frame redraws the 320x170 back buffer (about
  a millisecond); the flush then writes only the rows that changed, which is
  where SPI time goes. After an app or the boot splash, write every row.
- **No threads at idle.** One `poll` loop. Slow helpers are child processes
  whose pipes join the loop.
- **Geometry and colour live in `theme.rs`.** Widgets never hardcode either.
- **Keep the stock app contract.** `.desktop` files in
  `/usr/share/APPLaunch/applications`, cwd `/usr/share/APPLaunch`, the
  `LV_LINUX_*` and `APPLAUNCH_LINUX_*` env, ESC held 3 s sends SIGTERM to the
  group, SIGKILL 3 s later. No app reads another's keys: the shell types
  into an SDK app over the link and into a sandboxed app's own keyboard, and
  holds the device's keyboard (`EVIOCGRAB`) while one of those is in front,
  and while it is in front itself with apps paused, dark, or locked. Only a
  stock app outside a sandbox, or granted Direct keyboard, reads the
  device's keyboard, ungrabbed.
- **Shared config.** `~/.config/cardputerzero/config.json` is read by stock
  apps too. Keep unknown keys. Our keys use a `thalyx.` prefix. Stock apps
  write it too, so keys an app must not set (`config::is_secure`: the
  terminal, the lock, app grants) live in `~/.config/thalyx/settings.json`,
  which a sandbox only reads.
- New dependencies need a reason. Today: `libc`, `png`, `ab_glyph`,
  `qrcodegen` (the hotspot's QR code; no dependencies of its own), and in the
  terminal `vte` (the DEC parser, without std so its OSC buffer is bounded) and
  `unicode-width` (wcwidth). In the keyring: `argon2`, `chacha20poly1305`
  and `zeroize`, RustCrypto's, because crypto is never ours to write. Build
  only: `resvg`. On the image, `bubblewrap` runs each app's sandbox:
  sandbox setup is as subtle as crypto, and Flatpak's launcher is audited.
  The camera helper is C++
  because libcamera has no C API: it links libcamera and libjpeg-turbo, both
  on the stock image already, and for sound and playback ffmpeg's libraries
  (the image has ffmpeg for the terminal and Store apps) and libpulse
  (PipeWire's client library).
  The media helper is C++ for the same libraries, with libheif (HEIC grids
  and rotation, which FFmpeg leaves to the caller), LibRaw (a camera RAW's
  preview), libwebpdemux (animated WebP) and libass (subtitles); all but
  libwebpdemux, and libavfilter, load only when a file needs them. Its
  picture, player and link code is the camera helper's, in `native/av`.
  The desktop package brings sway, swaybg and Xwayland, and light
  apps that share GTK 3: no daemons behind them. They cost disk, not
  memory, until the desktop opens.

## Build and test

```sh
cargo test --workspace
cargo clippy --workspace --all-targets -- -D warnings
cargo build --release --target aarch64-unknown-linux-musl   # static, rust-lld
```

`.github/workflows/ci.yml` runs these and `cargo fmt --check` on a push to
main or a PR that touches the code, assets, docs or `os/store`. Core, the
shell and the SDK deny `unwrap` outside tests: release builds abort on a
panic.

The image (Docker Desktop running; details in `docs/image-build.md`):

```sh
os/build.sh fetch && os/build.sh debs && os/build.sh image release && os/build.sh check release
```

Mockups. Both env vars are optional: without `THALYX_STOCK` app tiles fall back
to letter badges, and without `THALYX_CJK_FONT` CJK text draws as empty boxes.

```sh
THALYX_STOCK=<launcher>/projects/APPLaunch/APPLaunch \
THALYX_CJK_FONT=$THALYX_STOCK/share/font/NotoSansCJK-Regular.ttc \
cargo run -p thalyx-shell --example mockups   # writes mockups/*.png
```

## Device loop

```sh
THALYX_HOST=pi@<device> scripts/deploy.sh            # build, install, restart
THALYX_HOST=pi@<device> scripts/deploy.sh rollback   # back to stock
THALYX_HOST=pi@<device> scripts/measure.sh thalyx       # PSS, wakeups, CPU idle
THALYX_HOST=pi@<device> scripts/measure.sh boot        # the last boot, to the first frame
THALYX_HOST=pi@<device> scripts/tear-test.sh 10    # full-screen stripes at the panel rate
THALYX_HOST=pi@<device> scripts/tear-test.sh 10 4 overlay2   # the same under two overlays
```

`THALYX_LOG=debug` logs the first frame time and, for each frame, the rows flushed and
the wake-to-draw, draw and flush times. SDK apps log each wake and what caused it (`signal`,
`shell`, `keys`, `portal`, `net`, `job`, `watch`, or none for a timer). The shell doesn't pass
`THALYX_LOG` on: set it in a wrapper around the app's binary.

## Host runs

`thalyx shell --sim DIR`, and `--sim DIR` on any SDK app such as
`thalyx-settings`, runs the real loop on any host: keys come from a script
on stdin (format in `crates/thalyx-core/src/script.rs`), frames land in DIR as
PNGs. Point it at test apps and a scratch home so nothing real changes:

```sh
HOME=/tmp/thalyx-home THALYX_APPS_OURS=... THALYX_APPS_STOCK=... THALYX_ICON_ROOT=... \
THALYX_LOG=debug cargo run -p thalyx -- shell --sim /tmp/frames < session.txt
```

The shell starts on the lock screen. A session opens with `tab` then `enter`,
or sets `"thalyx.lock.password": false` in the scratch config.json before
the first run (the shell then moves it to `.config/thalyx/settings.json`).
Under `--sim` apps start unsandboxed.
`THALYX_PASSWD` and `THALYX_CHKPWD` swap `passwd -S` and `unix_chkpwd` for test
scripts.
`THALYX_CLOCK=9:41` fixes the top bar's clock, so frames come out the same
on every run.
`THALYX_SIZE=320x240` gives `--sim`, the mockups and the test driver a
screen of that size, the shell's too.
Under `--sim` the shell leaves USB drives alone unless `THALYX_SYS` names a
fake sysfs tree (with a `mountinfo` file) and `THALYX_DRIVE_HELPER` a
stand-in for `thalyx-helper drive`.
