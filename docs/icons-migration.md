# Icons migration: Lucide → Phosphor

Track the swap from Lucide (ISC, 24 grid) to Phosphor Fill (MIT, 256 grid).
Compare project (outside this repo): `../thalyx-icon-compare/`.

## Decisions

| Item | Choice | Status |
|---|---|---|
| Icon set | [Phosphor](https://phosphoricons.com) Fill via [phosphor-icons/core](https://github.com/phosphor-icons/core) | done |
| Weight | Fill at every size | done |
| Public names | Keep Lucide-style strings; Phosphor files renamed on import | done |
| Mark | `thalyx-components.svg`, original Thalyx logo (MIT) | done |
| Custom | `copy-x`, `ethernet-port`, `folder-up`, `rows-3` (MIT) | done |

## Checklist

### 1. Inventory and name map

- [x] List Lucide basenames in `assets/icons` (~126 + mark).
- [x] Draft Lucide → Phosphor table (`../thalyx-icon-compare/map.json`).
- [x] Custom SVGs for gaps on the 256 grid.
- [x] Public strings stay Lucide-style IDs.

### 2. Asset layout

- [x] Fill SVGs in `assets/icons`, one file per public name.
- [x] `viewBox="0 0 256 256"`; `fill="currentColor"`.
- [x] Subset only (not the whole Phosphor set).

### 3. Bake path (`crates/thalyx-ui/build.rs`)

- [x] Scale `size / 256`.
- [x] No stroke-width rewrite.
- [x] Fill only; 14 px pads from 12; sharpen ≤16.
- [x] Splash bakes `thalyx-components` at 60.

### 4. Runtime / API surface

- [x] Docs and comments say built-in / Phosphor, not Lucide.
- [x] Call sites keep Lucide-style string ids.

### 5. Licence and notices

- [x] `assets/icons/LICENSE`: Phosphor MIT + custom Thalyx icons.
- [x] `crates/thalyx-app/NOTICES.txt` and starter `thalyx-app-NOTICES.txt`.
- [x] `README.md`, `AGENTS.md`, `docs/design.md`, `docs/sdk.md`, `docs/apps.md`, `docs/image-build.md`.
- [x] Packaging / skill lines (no ISC for icons).

### 6. Design docs and optical pass

- [x] Icons section in `docs/design.md`.
- [x] Mockups regenerated; README `docs/screenshots` refreshed from them.
- [x] Eye-check passed (Fill at all sizes).

### 7. Tests and pixels

- [x] `cargo test -p thalyx-ui` icon bake tests.
- [ ] Workspace tests (optional full run).
- [ ] `scripts/frames-hash.sh` if you want a new baseline.

### 8. Ship

- [ ] `CHANGELOG.md` entry.
- [ ] PR when ready.

## Compare project

Path: `/Users/Mohamed/Documents/repos/thalyx-icon-compare/`

```
thalyx-icon-compare/
  lucide/           # old Lucide SVGs
  phosphor/         # Phosphor regular
  phosphor-fill/    # Phosphor fill
  assets/           # cleaned Fill pack (copied into the repo)
  map.json          # lucide → phosphor (+ notes)
  index.html        # side-by-side table
```
