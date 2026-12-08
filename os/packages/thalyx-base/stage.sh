#!/bin/bash
# Our apt source, its pin and the archive key, once the key exists
# (os/repo/README.md). Without it the image has no Thalyx OS source: a source
# apt can't check would fail every update check.
set -euo pipefail
dest=$1
repo=$SRC/os/repo
if [ -f "$repo/thalyx-archive-keyring.pgp" ]; then
    install -D -m 644 "$repo/thalyx-archive-keyring.pgp" \
        "$dest/usr/share/keyrings/thalyx-archive-keyring.pgp"
    install -D -m 644 "$repo/thalyx.sources" "$dest/etc/apt/sources.list.d/thalyx.sources"
    install -D -m 644 "$repo/thalyx.pref" "$dest/etc/apt/preferences.d/thalyx.pref"
else
    echo "thalyx-base: no os/repo/thalyx-archive-keyring.pgp, so no Thalyx OS source" >&2
fi
