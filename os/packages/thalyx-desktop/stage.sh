#!/bin/bash
set -euo pipefail
dest=$1
install -D -m 755 "$CARGO_TARGET_DIR/aarch64-unknown-linux-musl/release/thalyx-desktop" \
    "$dest/usr/bin/thalyx-desktop"
install -D -m 644 "$SRC/packaging/applications/desktop.desktop" \
    "$dest/usr/share/thalyx/applications/desktop.desktop"
install -d "$dest/usr/share/applications"
ln -s ../thalyx/applications/desktop.desktop "$dest/usr/share/applications/thalyx-desktop.desktop"
# The virtual panels device apps run on, from thalyx-panel-modules: loaded
# at boot while the Desktop is installed.
install -d "$dest/usr/lib/modules-load.d"
echo thalyx-vfb > "$dest/usr/lib/modules-load.d/thalyx-vfb.conf"
# The device's typefaces, for GTK, sway and foot through fontconfig.
install -D -m 644 "$SRC/assets/fonts/Inter.ttf" "$dest/usr/share/fonts/truetype/thalyx/Inter.ttf"
install -D -m 644 "$SRC/assets/fonts/JetBrainsMono.ttf" \
    "$dest/usr/share/fonts/truetype/thalyx/JetBrainsMono.ttf"
# The image keeps only copyright files under /usr/share/doc.
doc="$dest/usr/share/doc/thalyx-desktop"
install -d "$doc"
{
    echo "Inter: SIL Open Font License 1.1"
    echo
    cat "$SRC/assets/fonts/Inter-OFL.txt"
    echo
    echo "JetBrains Mono: SIL Open Font License 1.1"
    echo
    cat "$SRC/assets/fonts/JetBrainsMono-OFL.txt"
} > "$doc/copyright"
