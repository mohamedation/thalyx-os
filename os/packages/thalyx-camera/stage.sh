#!/bin/bash
set -euo pipefail
dest=$1
install -D -m 755 "$CARGO_TARGET_DIR/aarch64-unknown-linux-musl/release/thalyx-camera" "$dest/usr/bin/thalyx-camera"
install -D -m 755 "$WORK/camd/thalyx-camd" "$dest/usr/libexec/thalyx-camd"
install -D -m 644 "$SRC/crates/thalyx-camera/camd/vc4.yaml" "$dest/usr/share/thalyx-camera/vc4.yaml"
install -D -m 644 "$SRC/crates/thalyx-camera/camd/vc4-photo.yaml" "$dest/usr/share/thalyx-camera/vc4-photo.yaml"
install -D -m 644 "$SRC/packaging/applications/camera.desktop" \
    "$dest/usr/share/thalyx/applications/camera.desktop"
# The same entry under freedesktop's folder, as thalyx-<name>.desktop: the
# id gio and xdg-mime write into mimeapps.list (docs/apps.md).
install -d "$dest/usr/share/applications"
for f in "$dest"/usr/share/thalyx/applications/*.desktop; do
    n=$(basename "$f")
    ln -s "../thalyx/applications/$n" "$dest/usr/share/applications/thalyx-$n"
done
