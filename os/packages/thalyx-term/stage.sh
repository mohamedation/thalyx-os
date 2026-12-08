#!/bin/bash
set -euo pipefail
dest=$1
install -D -m 755 "$CARGO_TARGET_DIR/aarch64-unknown-linux-musl/release/thalyx-term" "$dest/usr/bin/thalyx-term"
install -D -m 644 "$SRC/packaging/applications/terminal.desktop" \
    "$dest/usr/share/thalyx/applications/terminal.desktop"
# The same entry under freedesktop's folder, as thalyx-<name>.desktop: the
# id gio and xdg-mime write into mimeapps.list (docs/apps.md).
install -d "$dest/usr/share/applications"
for f in "$dest"/usr/share/thalyx/applications/*.desktop; do
    n=$(basename "$f")
    ln -s "../thalyx/applications/$n" "$dest/usr/share/applications/thalyx-$n"
done
