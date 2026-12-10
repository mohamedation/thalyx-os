# Icons migration: Lucide → Phosphor

Track the swap from Lucide (ISC, 24 grid) to Phosphor (MIT, 256 grid).
Compare project (outside this repo): `../thalyx-icon-compare/`.

## Decisions

| Item | Choice | Status |
|---|---|---|
| Icon set | [Phosphor](https://phosphoricons.com) via [phosphor-icons/core](https://github.com/phosphor-icons/core) | chosen |
| Tiny (≤16) weight | Fill | chosen |
| Large (26/36) weight | Fill (same masters) | chosen |
| Public names | Keep today’s Lucide-style strings; map at bake time | chosen |
| Pin | Tag/commit of `phosphor-icons/core` | TODO |
| Mark | Keep `thalyx-components.svg` (Tabler, MIT) | keep |

## Checklist

### 1. Inventory and name map

- [x] List Lucide basenames in `assets/icons` (~126 + mark).
- [x] Draft Lucide → Phosphor table (`../thalyx-icon-compare/map.json`).
- [ ] Review every row in the compare HTML; fix weak matches.
- [ ] Resolve gaps (no Phosphor peer → custom on 256 grid, same weight language).
- [ ] Confirm public strings stay Lucide IDs unless we want an SDK break.

Known weak / review rows (see compare page notes):

| Lucide | Draft Phosphor | Note |
|---|---|---|
| `ethernet-port` | `plugs-connected` | no ethernet jack |
| `folder-up` | `arrow-u-up-left` | no parent-folder; may need custom |
| `menu` | `text-align-justify` | hamburger stand-in |
| `server` | `hard-drives` | no server rack |
| `copy-x` | `copy-simple` | no copy-with-x |
| `rows-2` / `rows-3` | `rows` | same glyph for both |
| `chevron-*` | `caret-*` | Phosphor carets, not chevrons |
| `download` | `download-simple` | or `download` |

### 2. Asset layout

- [x] Temp compare tree: `lucide/`, `phosphor/` (regular), `phosphor-fill/`.
- [ ] Final tree in-repo (after sign-off): only the icons we ship.
- [ ] Dual weight on disk, or one file per public name with bake picking weight.
- [ ] Keep `viewBox="0 0 256 256"`; colour via `currentColor` / black at bake.
- [ ] Do not vendor the whole Phosphor set.

### 3. Bake path (`crates/thalyx-ui/build.rs`)

- [x] Scale `size / 256` (not `/ 24`).
- [x] Drop Lucide `stroke-width="2"` rewrite; Fill paths need none.
- [x] Fill only at every size (no dual weight).
- [x] 14 px still pads from 12. Check next to Terminus by eye.
- [x] Removed dead `stroke_px` in `ICON_SIZES`; keep pixel sharpen for ≤16.
- [x] Comments updated for Phosphor Fill / 256 grid.
- [x] Splash still only bakes `thalyx-components` at 60.

### 4. Runtime / API surface

- [ ] `thalyx_ui::icon` docs; revisit Medium 26 if Fill/Bold changes tile weight.
- [ ] `widgets.rs` Lucide optical vertical tweak: remeasure.
- [ ] SDK comments (`page.rs`, `bars.rs`, `gfx.rs`): “built-in icon name”.
- [ ] App string sites keep working if the bake map preserves Lucide IDs.
- [ ] Settings BT, store categories, files `Type::icon`, desktop menus, shell folder icon.

### 5. Licence and notices

- [ ] `assets/icons/LICENSE`: Phosphor MIT; keep Tabler mark section; drop Lucide/Feather.
- [ ] `crates/thalyx-app/NOTICES.txt` and starter `thalyx-app-NOTICES.txt`.
- [ ] `README.md`, `AGENTS.md`, `docs/design.md`, `docs/sdk.md`, `docs/apps.md`, `docs/image-build.md`.
- [ ] Packaging / skill lines that list ISC for icons.

### 6. Design docs and optical pass

- [ ] Icons section in `docs/design.md` (Phosphor, weights by size, 14 px rule).
- [ ] Regenerate design + app mockups.
- [ ] Eye-check 12/14/16 beside Terminus; 26 tiles; 36 messages; both palettes.
- [ ] If Fill at 26 is heavy, large sizes Regular/Bold only.

### 7. Tests and pixels

- [ ] `cargo test -p thalyx-ui` (every name at every size).
- [ ] Workspace tests.
- [ ] `scripts/frames-hash.sh` before/after: expect full churn; review by eye.
- [ ] Design lint / mockups; C/Python language tours if they lock frames.

### 8. Custom and edge icons

- [ ] Custom SVGs for gaps on the 256 grid matching Bold/Fill.
- [ ] Confirm oddballs: `record`, `eject`, `qr-code`, `sparkles`, `joystick`, `presentation`, …
- [ ] Changelog any public name change for third-party apps.

### 9. Ship

- [ ] `CHANGELOG.md` entry.
- [ ] Optional `scripts/fetch-phosphor.sh` from the pinned tag + map.
- [ ] PR: weight choice, map, before/after mockups at 12 and 26.

## Suggested order

1. Finish the compare HTML review (this doc §1).
2. Pilot `build.rs` on one icon (`folder`) with 256 grid + dual weight.
3. Bulk-replace in-repo assets + bake map.
4. Licence / docs.
5. Mockups + frames-hash review.
6. Changelog + PR.

## Compare project

Path: `/Users/Mohamed/Documents/repos/thalyx-icon-compare/`

```
thalyx-icon-compare/
  lucide/           # current assets/icons SVGs
  phosphor/         # Phosphor regular, named by Phosphor id
  phosphor-fill/    # Phosphor fill, for tiny-size preview
  map.json          # lucide → phosphor (+ notes)
  index.html        # side-by-side table
```

Open `index.html` in a browser (file:// is enough).

## Risk

Fill at 26/36 can look blockier than Lucide outline tiles. Dual weight (Fill tiny / Regular or Bold large) is the main mitigation.
