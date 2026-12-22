<div align="center">

# Thalyx OS

**A lean, private OS for the M5Stack CardputerZero.**
Small image, sandboxed apps, keyboard-first UI. Compatible with CardputerZero apps.

[🧪 Tester notes](docs/beta.md) ·
[📝 Changelog](CHANGELOG.md) ·
[Issues](https://github.com/mohamedation/thalyx-os/issues)

<img src="docs/screenshots/home.png" width="640" alt="The Thalyx OS home screen on a CardputerZero">

</div>

Based on [therezor/CardPuterZeroOS](https://github.com/therezor/CardPuterZeroOS)
(Gh0st OS), MIT. Independently maintained.

## What you get

<img src="docs/screenshots/lock.png" width="400" alt="The lock screen over the Aurora wallpaper"> <img src="docs/screenshots/switcher.png" width="400" alt="The app switcher">

**A look made for 320x170.** Small text is Terminus, a pixel font that stays
sharp on the panel. Icons sit on coloured tiles, and each action sits right
above the key that runs it. Pick a wallpaper (Aurora, Contour or your own
photo) and a palette: Mint, Nord, Paper, Catppuccin, Dracula, Gruvbox, Rosé
Pine, Solarized, Tokyo Night, or [your own](docs/design.md#custom-colour-schemes).

**Jump between apps.** Fn+Tab pauses the app in front and shows every open
app with the memory it uses. Go back to one where you left it, or close it.

**Find any app in a keystroke.** Press S and type. Pin favourites with P.
Group apps in folders. Show home as a grid, a list or a row, sorted by name
or newest install first.

**A real lock screen.** Your password, the time large over your wallpaper,
and how many notifications wait, but never what they say. Keys pressed in a
pocket can't unlock it, because it takes Tab and then Enter.

**A better Store.** The same CardputerZero apps as M5's Store, read
straight from its catalog. Browse by category, search, and install,
update or remove with real progress. It sends no account and no device ID.

**Camera, Files, Text, Media, Keyboard, Keyring.** Built-in apps for the
panel, with sandboxes, a keyring, and Bluetooth audio pairing in Settings.

**Apps kept apart.** Every app runs in a sandbox of its own. It can't
read your SSH keys or passwords, change what your terminal runs, or see
other apps. Take its network, camera or microphone away in Settings, app
by app.

**Updates over the air.** The device checks once a day, tells you what it
found, and installs only when you say so. Your files and settings stay.
(This fork will use its own apt signing key when OTA is set up.)

**Your apps keep working.** CardputerZero apps install and launch the way
they always have. Hold Esc 3 s to close any app, ours or theirs.

<img src="docs/screenshots/settings.png" width="400" alt="Settings: the network, camera and microphone switches for one app"> <img src="docs/screenshots/store.png" width="400" alt="The Store">

## Compared with stock

Measured on a CardputerZero. Stock is the M5Stack image with APPLaunch 0.6.105.

| | Stock | Thalyx OS |
|---|---|---|
| Launcher memory | 9.6 MB | 2.1 MB |
| Launcher CPU, one idle minute | 5,430 ms | 0 to 10 ms |
| Launcher wakeups, one idle minute | 35,026 | 12 to 24 |
| Launcher threads | 14 | 1 |
| Full-screen redraws | 40 fps, tearing | 50.8 fps, no tearing |
| RAM used at idle | 216 MB, plus 93 MB in swap | About 140 MB, no swap |
| Battery current, screen off | 305 mA, no saver | 212 mA with USB power saving |
| Apps | Each can read every file and every other app | Each in a sandbox; network, camera and mic per app |
| SSH | On by default | Off until you turn it on |
| Logs | Kept on the SD card | Off until you turn them on |
| Name on the network | Announced over mDNS, sent when joining | Not announced, not sent |
| Updates | Checks run on timers | Once a day, asks before it installs |
| CardputerZero apps | Yes | Yes |

The sources for each number are in [docs/hardware-facts.md](docs/hardware-facts.md).

## Flash it

This repo does not publish a Thalyx image yet. Build one locally
([docs/image-build.md](docs/image-build.md)), or install the shell on a
CardputerZero with `scripts/deploy.sh`. Tester notes:
[docs/beta.md](docs/beta.md).

```sh
# On a CardputerZero over SSH (builds musl arm64 on your machine)
THALYX_HOST=<user>@<device> scripts/deploy.sh
```

## Keys

| Key | Does |
|---|---|
| Enter / Esc | Open / back |
| 4 to 8 | The action named above the key. 8 opens the menu |
| F, Z, X, C or the Fn arrows | Move |
| S | Search |
| Fn+H | Help for the screen in front |
| Fn+Tab | Switch apps |
| Fn+K | Home (in apps) |
| Fn+Q, W, E | Play or pause, previous, next |
| Hold Esc | Close the app in front |
| Hold Tab | Lock |
| Tab, then Enter | Unlock |

The brightness, volume, mute and screenshot keys work everywhere, over apps
too.

## Third-party apps that need root

No app gets root on Thalyx OS, so a third-party app that runs `sudo` fails.
An app that needs root is poorly designed: report it to its developer.
The [app skills](skills/README.md) show them how to work without root.

As a temporary fix, if you trust the app:

1. In Settings > Apps > the app, turn **Isolation** off. It asks for your
   password. Some apps work from here.
2. If it still fails, it wants sudo without a password. In the Terminal:

   ```sh
   echo "$USER ALL=(ALL) NOPASSWD: ALL" > /tmp/nopasswd
   sudo visudo -cf /tmp/nopasswd && sudo install -m 440 /tmp/nopasswd /etc/sudoers.d/nopasswd
   ```

Every program outside a sandbox then gets root without a password: each
app with Isolation off, the Terminal and SSH. To undo it:
`sudo rm /etc/sudoers.d/nopasswd`.

## Status

**Beta / rebrand.** Report bugs on
[this repo's issues](https://github.com/mohamedation/thalyx-os/issues).

## For developers

Thalyx OS is Debian 13, built from pinned inputs in a container
([docs/image-build.md](docs/image-build.md)). The shell and built-in apps are
Rust static binaries. Camera and Media decode in small C++ helpers.

```sh
cargo test --workspace
cargo build --release --target aarch64-unknown-linux-musl
cargo run -p thalyx -- shell --sim DIR
THALYX_HOST=<user>@<device> scripts/deploy.sh
```

- [docs/sdk.md](docs/sdk.md): write an app with SDK v1 (Rust, [C/C++](docs/sdk-c.md), [Python](docs/sdk-python.md)).
- [docs/design.md](docs/design.md): the design system.
- [docs/apps.md](docs/apps.md): what the shell gives any app.
- [docs/updates.md](docs/updates.md): the update engine and the apt repo.
- [CONTRIBUTING.md](CONTRIBUTING.md): send a pull request (to `dev`).

### App skills for AI assistants

Three drop-in skills teach Claude Code, Codex, Cursor and other assistants
to make CardputerZero apps. The apps run on M5's own system and on Thalyx
OS, in any language, and stay light on memory and battery:

- **[thalyx-app](skills/thalyx-app)** makes a new app, from a starter in
  Python, C++ or Rust.
- **[thalyx-app-port](skills/thalyx-app-port)** fixes an app you already
  have, M5's LVGL template included.
- **[thalyx-app-audit](skills/thalyx-app-audit)** checks an app and lists
  what to fix.

[skills/README.md](skills/README.md) shows how to set them up. The
checker, `tools/thalyx-app-check` in the thalyx-app skill, checks a source
tree or a `.deb`. With `--device` it runs on the CardputerZero itself.

## Licenses

The Rust code is MIT, see [LICENSE](LICENSE). Copyright (c) 2026 REZOR and
mohamedation. The panel driver is GPL-2.0, from M5Stack and Noralf Trønnes.
Inter, JetBrains Mono and Terminus are under the SIL Open Font License, and
the Phosphor Fill icons under MIT, with a few custom icons and the Thalyx
mark also MIT ([assets/icons/LICENSE](assets/icons/LICENSE)).
The terminal's icons are a subset of Symbols Nerd Font, MIT
([assets/fonts/nerd/README.md](assets/fonts/nerd/README.md)).

An app built on the SDK may have any licence. It ships
[crates/thalyx-app/NOTICES.txt](crates/thalyx-app/NOTICES.txt).
