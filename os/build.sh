#!/bin/sh
# Builds Thalyx OS in the build container. Same on the Mac and on CI.
#   os/build.sh fetch             download and verify the pinned inputs
#   os/build.sh debs              build our packages
#   os/build.sh camd              the camera helper alone, into os/out/camd
#   os/build.sh modules           the drivers alone, into os/out/modules
#   os/build.sh sdk               the SDK v1 kit for C, C++ and Python, into os/out/sdk
#   os/build.sh image release     build the disk image into os/out/
#   os/build.sh check release     tier 1 checks
#   os/build.sh smoke             first boot of the image in QEMU
#   os/build.sh relock release    accept the packages and units of the last build
#   os/build.sh publish edge      add the built debs to the apt site in os/out/pages/apt
#   os/build.sh resign            sign the apt site again, nothing added
#   os/build.sh store             the Store's catalog from M5's registry
#   os/build.sh shell             a shell in the container
# Work happens on the Docker volume thalyx-work, never on the bind-mounted
# repo: macOS filesystems lose ownership and sparseness.
set -eu

os=$(cd "$(dirname "$0")" && pwd)
root=$(dirname "$os")
lock=$os/lock.json

docker info >/dev/null 2>&1 || {
    echo "Docker is not running. On the Mac, start Docker Desktop." >&2
    exit 1
}

base=$(jq -r .base_image "$lock")
rust=$(jq -r .rust "$lock")
tag=thalyx-build:$(cat "$os/Dockerfile" | { cat; echo "$base $rust"; } | shasum | cut -c1-12)
if ! docker image inspect "$tag" >/dev/null 2>&1; then
    docker build -q -t "$tag" --build-arg BASE="$base" --build-arg RUST_VERSION="$rust" "$os" >/dev/null
fi

# The container can't read a worktree's .git, so the commit comes as env.
SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH:-$(git -C "$root" log -1 --format=%ct)}
THALYX_GIT_REV=$(git -C "$root" rev-parse --short HEAD)
git -C "$root" diff --quiet HEAD || THALYX_GIT_REV=$THALYX_GIT_REV.dirty
# Each of our packages takes its version from the last commit that touched
# its sources, so a push that changes only docs publishes nothing new to
# devices on edge (docs/updates.md). "epoch.rev", or "epoch" alone.
changed() {
    fmt=$1
    shift
    git -C "$root" log -1 --format="$fmt" -- "$@"
}
THALYX_STAMP=$(changed '%ct.%h' crates native assets packaging Cargo.toml Cargo.lock \
    os/packages/thalyx os/packages/thalyx-term os/packages/thalyx-camera os/packages/thalyx-media \
    os/packages/thalyx-desktop)
# thalyx-camera's Depends pins libcamera exactly: a new pin is a new
# version, or the repo keeps the old deb under the same name.
libcamera=$(git -C "$root" log -1 --format='%ct.%h' -G'libcamera' -- os/lock.json)
[ "${libcamera%%.*}" -gt "${THALYX_STAMP%%.*}" ] 2>/dev/null && THALYX_STAMP=$libcamera
case $THALYX_GIT_REV in *.dirty) THALYX_STAMP=$SOURCE_DATE_EPOCH.$THALYX_GIT_REV ;; esac
THALYX_BASE_STAMP=$(changed '%ct' os/packages/thalyx-base os/repo/thalyx.sources \
    os/repo/thalyx.pref os/repo/thalyx-archive-keyring.pgp)
# The kernel set: our driver and its packages, the firmware pins its
# Depends name exactly, and the M5 commit its drivers come from. Other
# lock.json edits (a stock app) must not reinstall it.
max() { local m=0 v; for v; do [ "${v:-0}" -gt "$m" ] && m=$v; done; echo "$m"; }
panel=$(changed '%ct' os/kernel os/packages/thalyx-panel-modules os/packages/thalyx-kernel)
firmware=$(git -C "$root" log -1 --format=%ct \
    -G'(raspi-firmware|firmware-brcm80211|bluez-firmware)' -- os/lock.json)
m5=$(git -C "$root" log -1 --format=%ct -S"$(jq -r \
    '.git[] | select(.name == "m5stack-linux-dtoverlays") | .commit' "$lock")" -- os/lock.json)
THALYX_PANEL_STAMP=$(max "$panel" "$firmware" "$m5")
# thalyx-wifi: its own files and the firmware packages it takes files from.
wifi=$(changed '%ct' os/packages/thalyx-wifi)
wifi_fw=$(git -C "$root" log -1 --format=%ct \
    -G'firmware-(atheros|mediatek|realtek)' -- os/lock.json)
THALYX_WIFI_STAMP=$(max "$wifi" "$wifi_fw")
export SOURCE_DATE_EPOCH THALYX_GIT_REV THALYX_STAMP THALYX_BASE_STAMP THALYX_PANEL_STAMP THALYX_WIFI_STAMP

envs=
for v in SOURCE_DATE_EPOCH THALYX_GIT_REV THALYX_STAMP THALYX_BASE_STAMP THALYX_PANEL_STAMP THALYX_WIFI_STAMP \
    THALYX_LOG TRACE REPO_PREV REPO_KEY REPO_KEEP REPO_DAYS REPO_MAX_MB \
    STORE_PREV STORE_KEYRING STORE_ONLY SMOKE_CARD SMOKE_SECS; do
    envs="$envs -e $v"
done

mkdir -p "$os/out"
tty=
[ -t 0 ] && tty=-it
# mmdebstrap mounts /proc, /sys and /dev in its chroot, which needs
# CAP_SYS_ADMIN and no seccomp or AppArmor mount filter. No loop devices.
# shellcheck disable=SC2086
docker run --rm $tty $envs \
    --cap-add SYS_ADMIN --security-opt apparmor=unconfined --security-opt seccomp=unconfined \
    -v thalyx-work:/work -v "$root:/src:ro" -v "$os/out:/out" \
    "$tag" /src/os/image/build-image.sh "$@"

if [ "${1:-}" = relock ]; then
    v=${2:?variant}
    cp "$os/out/relock/$v"/* "$os/image/variants/$v/"
    rm -rf "$os/out/relock"
    git -C "$root" diff --stat -- "os/image/variants/$v"
fi
