# SDK v1 in Python

`thalyx_app` is the SDK (`sdk.md`) for Python: pure Python over
`libthalyx_app`, the C library under every SDK app (`sdk-c.md`). A Python
app gets the same pages, OS bars, chips, menu, Help, lists, dialogs and
look as a Rust one, on Thalyx OS and on stock firmware. It needs no
compiler, no Pillow and nothing from pip.

`sdk.md` is the guide to what each part does; this page says how Python
reaches it. `lifecycle.md` has the order the hooks come in. The package
is `crates/thalyx-app-c/python/thalyx_app`, and it is typed.

## The same calls as C++

Each call takes the parameters `thalyx_app.hpp` gives it, in the same
order, with the same defaults: `ui.notice(icon, tone, text, note)`,
`ui.field(field, placeholder, focused)`, `Field(masked=False)`. Where C++
has two forms of one name, Python takes both: `cx.toast(text)` and
`cx.toast(tone, text)`, `cx.ask(id, dialog)` and `cx.ask(dialog, then)`.
Python differs only where the language does:

- What C++ sets with a chained call is a keyword: `Row.link("About",
  value="1.0", icon="info")`, `Item("Notes", tag=("New", g.Tone.INFO))`,
  `Dialog.text("Rename", "name", value=name)`, `c.action(fn, "Find",
  keys="n")`.
- A read with no arguments is a property: `field.text`, `list.selected`,
  `cx.in_front`, `cx.data_dir`, `answer.yes`, `key.char`.
- A command, a chip, a dialog, a timer or a job takes a function where
  C++ takes one, and an id where C++ takes an id.
- `run(page, app_id)` takes the app's id, since a script's program name
  is `python3`.

## Hello

```python
import thalyx_app as g


class Hello(g.Page):
    def title(self) -> str:
        return "Hello"

    def draw(self, ui: g.Ui) -> None:
        ui.heading("Hello, CardputerZero")
        ui.text("This page has the OS bars. Hold Esc to leave.")


if __name__ == "__main__":
    raise SystemExit(g.run(Hello(), app_id="hello"))
```

`app_id` names the app's data folder (`cx.data_dir`) and the app to the
shell. Without it the program's name stands in, which for a script is
`python3`: give one.

Run it on a PC with the SDK kit for that PC (`sdk-c.md`, The kit). Keys
come from stdin, one per line, and each new frame lands in `frames`:

```sh
export PYTHONPATH=$KIT/python THALYX_APP_LIB=$KIT/lib/libthalyx_app.dylib
printf 'down esc\nwait 800\nup esc\n' | python3 hello.py --sim frames
```

## Where the library comes from

`thalyx_app` loads `libthalyx_app` from `$THALYX_APP_LIB`, then beside the
package, then the system's library folders. A `.deb` ships the package
with `libthalyx_app.so.1` from the arm64 kit inside it, in the app's own
folder, so it runs on stock firmware, where no package of ours is. The
`.deb` is then `Architecture: arm64`. `skills/thalyx-app/starter/python`
does this: `THALYX_SDK=path/to/kit ./build-deb.sh`.

## A page

Subclass `Page` and override what the page needs. `title` and `draw`
come first; every other hook has the default `sdk.md` gives it.

| Method | Called when |
|---|---|
| `title()`, `draw(ui)` | Before each frame |
| `icon()`, `context()`, `about()`, `status()` | Before each frame, for the top bar and Help |
| `bars(b)`, `commands(c)`, `typing()` | Before each frame and each key |
| `start(cx)`, `stop(cx)` | The page opens; it closes or the app quits. Save state in `stop` |
| `covered(cx)`, `uncovered(cx)` | Help, the menu or a dialog comes over it; the page above it closed |
| `front(front, cx)` | The app comes to the front, or goes behind |
| `key(key, cx)`, `back(cx)` | A key; Esc or 4 (return False to stay) |
| `command(id, step, cx)`, `answer(id, answer, cx)` | A command or a dialog given by id |
| `timer(t, cx)`, `job(j, event, cx)`, `ready(w, cx)` | A timer, a job or a watched fd with no function of its own |
| `opened(paths, cx)`, `network_changed(cx)`, `low_memory(level, cx)`, `locked(on, cx)`, `pointer(e, cx)` | As in `sdk.md` |

The hooks for every frame change no state. They cross from the library
only when the page overrides them, so a page that leaves them alone
costs nothing for them.

`cx.push(OtherPage())` opens a page on top; Esc closes it. `cx.done()`
closes this page, `cx.quit()` ends the app.

## Keys

`key.kind` is one of `Key.UP`, `DOWN`, `LEFT`, `RIGHT`, `ENTER`, `TAB`,
`BACKSPACE`, `DELETE`, `SOFT`, `CHAR`, `CTRL`, `ALT` and `OTHER`.
`key.char` is the character typed, `key.soft` the chip's number key and
`key.ctrl` the letter with Ctrl:

```python
def key(self, key: g.Key, cx: g.Cx) -> None:
    if key.soft == 5:
        self.count -= 1
    elif key.char == "r":
        self.reload(cx)
```

## Bars and commands

```python
def bars(self, b: g.Bars) -> None:
    b.chip(5, "minus", "Less").chip(6, "rotate-cw", "Reset", g.Chip.DANGER)
    b.chip_runs(7, "plus", "More", self.more)

def commands(self, c: g.Commands) -> None:
    c.group("View")
    c.toggle(self.flip_night, "Night", self.night, keys="b")
    c.action(self.find, "Find", keys="n", chip=(7, "search", "Find"), opens=True)

def flip_night(self, cx: g.Cx, step: g.Step) -> None:
    self.night = not self.night
```

A command takes a function `fn(cx, step)` or an id that comes to
`command`. A choice hears `step.kind` as `Step.PREV` or `Step.NEXT`. The
options are `sdk.md`'s builder calls as keywords: `keys`, `chip`, `hint`,
`mode`, `keys_only`, `repeats`, `confirm`, `closes`, `opens`, `enabled`.
Key specs, chip words and modes are kept once each: keep them to a fixed
set.

## Lists

```python
class Prefs(g.Page):
    def __init__(self) -> None:
        self.list = g.List()
        self.sounds = True

    def title(self) -> str:
        return "Preferences"

    def key(self, key: g.Key, cx: g.Cx) -> None:
        a = self.list.key(key)
        if a and a.index == 0:
            self.sounds = not self.sounds
        elif a and a.index == 1 and a.kind == g.Action.OPEN:
            cx.toast("Version 1.0")

    def draw(self, ui: g.Ui) -> None:
        ui.list(self.list, [
            g.Row.toggle("Key sounds", self.sounds, icon="volume-2"),
            g.Row.link("About", icon="info"),
        ])
```

`Row` has `text`, `link`, `info`, `toggle`, `choice`, `level`, `pick`,
`tag` and `signal`, with `icon`, `note`, `disabled`, `dim`, `plain`,
`blank`, `danger`, `armed` and `marked` as keywords. `ui.apps` and
`ui.tiles` draw `Item`s as home's list and grid do. `Scroll` and
`ui.scroll_text` scroll a long text.

## Text fields and dialogs

A page with a `Field` returns True from `typing` while it has focus,
passes it keys, and draws it with `ui.field`. `field.key(key)` returns
`Edit.SUBMIT` on Enter, and `Edit.OTHER` for a key that only moved the
caret: stop there, or a list under a search moves too.

```python
def rename(self, cx: g.Cx, step: g.Step) -> None:
    cx.ask(g.Dialog.text("Rename", "name", value=self.name, yes="rename"), self.renamed)

def renamed(self, cx: g.Cx, answer: g.Answer) -> None:
    if answer.yes:
        self.name = answer.text
```

`Dialog.confirm`, `text`, `password` and `device_password` ask; `value`,
`line`, `yes`, `no`, `error`, `also`, `danger` and `hold` shape them.
`cx.ask(RENAME, dialog)` sends the answer to `answer` with that id
instead. `field.set(text)` fills a field; `field.text` reads it.

## Jobs and timers

Hooks run on the loop and must return at once. Slow work is a job:

```python
def start(self, cx: g.Cx) -> None:
    cx.spawn(["uname", "-r"], self.got)
    cx.after(cx.to_next_minute(), self.tick)

def got(self, cx: g.Cx, e: g.JobEvent) -> None:
    if e.kind == g.JobEvent.LINE:
        self.kernel = e.line
    elif e.kind == g.JobEvent.DONE and e.code != 0:
        self.kernel = "unknown"
```

Each line comes as `JobEvent.LINE`, then the end as `JobEvent.DONE`
with the exit code, None when a signal ended it. `cx.spawn_with_input(argv,
data)` writes `data` to the job's stdin; its events come to `job`.

Closing a page ends its timers and sends SIGTERM to its jobs. The
library reaps every child, so `subprocess` would never see its own end:
use `cx.spawn`. No threads and no `time.sleep`: the loop sleeps until a
key, a job, a timer or a watched fd (`cx.watch`).

### Network tools

An app with `X-Thalyx-Permissions=nettools`, once the user grants it,
runs Kali's network tools as jobs with the two network caps
(`sdk.md`, Network tools):

```python
cx.net_tool(["nmap", "-sn", "192.168.1.0/24"], fn=self.got)
cx.net_tool(["airodump-ng", "-w", "cap", "wlan1"], iface="wlan1", monitor=True)
```

The library asks for the password. A refusal is a line, then exit 210 to
215. `cx.net_tool_folder` is where the tool starts and writes.

## Settings and files

`cx.get_str`, `get_int`, `get_bool` and their `set_` calls read and
write the shared config, `~/.config/cardputerzero/config.json`. Start
keys with the app's id and a dot. `cx.data_dir` is the app's own folder.
Passwords go in the keyring through the Python `keyring` package, never
in a file.

## Errors

An exception that leaves a hook ends the app as SIGTERM would: every
page hears `stop`, top first, then `run` raises it again. `thalyx_app.quit()`
ends the app from any hook. `run` raises `RuntimeError` when the library
refuses to start: another SDK major, or an app already running.

## Packaging

`skills/thalyx-app/starter/python` is a starter. Its `.desktop` file:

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
Install it. `X-Thalyx-SDK=1` says the app is built on SDK v1. Stock firmware hides an
entry without `Icon`. The control file says `Architecture: arm64` and
`Depends: python3 (>= 3.11), libc6, libgcc-s1`.

The library carries the SDK's fonts, icons and code, so the `.deb` ships
their licences: the kit's `NOTICES.txt`, as
`/usr/share/doc/<package>/thalyx-app-NOTICES.txt`. The starter's
`build-deb.sh` installs it, with every file of the app's folder. Any
licence suits the app itself, closed source included (`sdk.md`,
Licences).

## What it covers

What the C ABI covers (`sdk-c.md`, What the C ABI covers), in Python's
shape. It grows on the `sdk-v1` branch with the C ABI, by additions
only. `thalyx_app.SDK` is 1; the package refuses a library of another
major.
