#!/bin/sh
# Builds the SDK v1 kit for C, C++ and Python apps on the device: the
# library for arm64 glibc (Debian trixie), the headers, a pkg-config file,
# the Python package and NOTICES.txt, packed as thalyx-app-sdk-1-arm64.tar.gz
# in OUT.
#
#   crates/thalyx-app-c/kit.sh OUT
#
# Run it where cargo builds for aarch64-unknown-linux-gnu natively: the
# image container (os/build.sh sdk), an arm64 CI runner, or an arm64
# Linux PC. glibc only moves forward, so a build against an older glibc
# than trixie's 2.41 runs there too.
set -eu

out=$(mkdir -p "$1" && cd "$1" && pwd)
crate=$(cd "$(dirname "$0")" && pwd)
# KIT_TARGET=aarch64-apple-darwin packs a kit for the Mac: a dry run of
# this script, and the library for host runs under --sim.
target=${KIT_TARGET:-aarch64-unknown-linux-gnu}
name=thalyx-app-sdk-1-${KIT_NAME:-arm64}
# The device's CPU, as .cargo/config.toml sets for musl: Cortex-A53
# without the crypto extension it lacks.
export CARGO_TARGET_AARCH64_UNKNOWN_LINUX_GNU_RUSTFLAGS="-C target-cpu=cortex-a53 -C target-feature=-aes,-sha2"

cargo build -q --release --locked --target "$target" --manifest-path "$crate/Cargo.toml" -p thalyx-app-c
# What a static link of the library needs from the system, as rustc says.
# rustc says it only when it builds, so a cfg of the moment makes it.
libs=$(cargo rustc -q --release --locked --target "$target" --manifest-path "$crate/Cargo.toml" \
    -p thalyx-app-c --crate-type staticlib -- --print native-static-libs \
    --cfg "thalyx_kit_$(date +%s)" 2>&1 | sed -n 's/.*native-static-libs: //p' | tail -1)
[ -n "$libs" ] || { echo "kit.sh: rustc named no native libraries" >&2; exit 1; }
built=${CARGO_TARGET_DIR:-$crate/../../target}/$target/release

kit=$out/$name
rm -rf "$kit"
mkdir -p "$kit/include" "$kit/lib/pkgconfig" "$kit/python"
cp "$crate/include/thalyx_app.h" "$crate/include/thalyx_app.hpp" "$kit/include/"
cp "$built/libthalyx_app_c.a" "$kit/lib/libthalyx_app.a"
case $target in
*-apple-*) cp "$built/libthalyx_app_c.dylib" "$kit/lib/libthalyx_app.dylib" ;;
*)
    # The soname build.rs sets; the plain name links a shared build.
    cp "$built/libthalyx_app_c.so" "$kit/lib/libthalyx_app.so.1"
    ln -s libthalyx_app.so.1 "$kit/lib/libthalyx_app.so"
    ;;
esac
cp -R "$crate/python/thalyx_app" "$kit/python/"
find "$kit/python" -name __pycache__ -prune -exec rm -rf {} +
cp -R "$crate/examples" "$kit/examples"
# The licences of what the library carries, for an app's .deb.
cp "$crate/../thalyx-app/NOTICES.txt" "$kit/NOTICES.txt"
# Static by default: an app then carries the SDK and runs on stock
# firmware too, where no package of ours is.
cat > "$kit/lib/pkgconfig/thalyx_app.pc" <<PC
prefix=\${pcfiledir}/../..
includedir=\${prefix}/include
libdir=\${prefix}/lib

Name: thalyx_app
Description: SDK v1 for CardputerZero apps on Thalyx OS and stock firmware
Version: 1
Cflags: -I\${includedir}
Libs: \${libdir}/libthalyx_app.a $libs
PC

tar -C "$out" -czf "$out/$name.tar.gz" "$name"
echo "$out/$name.tar.gz"
