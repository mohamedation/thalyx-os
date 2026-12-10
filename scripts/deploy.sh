#!/usr/bin/env bash
# Builds thalyx and installs it on a CardputerZero over SSH, next to the stock
# applaunch package. Usage:
#   THALYX_HOST=pi@cardputer.local scripts/deploy.sh            # install and restart
#   THALYX_HOST=pi@cardputer.local scripts/deploy.sh rollback   # back to stock
#   THALYX_HOST=pi@cardputer.local scripts/deploy.sh camera     # the camera app alone
#   THALYX_HOST=pi@cardputer.local scripts/deploy.sh media      # the media app alone
# The camera's helper is C++ against the device's libcamera, so it builds in
# the image container (os/build.sh camd): Docker must be running.
set -euo pipefail

host=${THALYX_HOST:?set THALYX_HOST, for example pi@cardputer.local}
root=$(cd "$(dirname "$0")/.." && pwd)
target=aarch64-unknown-linux-musl
user_unit='systemctl --user'

remote() {
    # The command is built here on purpose and runs on the device. -t gives
    # sudo a terminal, so it can ask for the password.
    # shellcheck disable=SC2029
    ssh -t "$host" "$@"
}

restart_launcher() {
    # A user unit of UID 1000 with linger: thalyx.service on our image,
    # APPLaunch.service with our drop-in on the stock one.
    remote "export XDG_RUNTIME_DIR=/run/user/\$(id -u); $user_unit daemon-reload
        $user_unit reload dbus.service 2>/dev/null || true
        $user_unit try-restart pipewire-pulse.socket wireplumber.service
        if $user_unit cat thalyx.service >/dev/null 2>&1; then
            $user_unit restart thalyx.service
        else
            $user_unit restart APPLaunch.service
        fi"
}

if [ "${1:-}" = rollback ]; then
    remote 'sudo rm -f /etc/systemd/user/APPLaunch.service.d/thalyx.conf \
        /etc/systemd/system/fb_load.service.d/thalyx.conf \
        /etc/systemd/system/user@1000.service.d/thalyx.conf \
        /etc/polkit-1/rules.d/50-thalyx.rules \
        /usr/share/polkit-1/actions/org.thalyx.policy \
        /usr/share/polkit-1/actions/org.cpzero.thalyx.policy \
        /usr/libexec/thalyx-helper /etc/udev/rules.d/61-thalyx-cpu.rules \
        /etc/rpi/swap.conf.d/90-thalyx-swap.conf /etc/sysctl.d/90-thalyx-swap.conf \
        /etc/systemd/zram-generator.conf.d/90-thalyx-swap-size.conf \
        /etc/systemd/zram-generator.conf.d/90-thalyx-swap-compression.conf \
        /etc/NetworkManager/conf.d/90-thalyx-mac.conf \
        /etc/NetworkManager/conf.d/90-thalyx-scan-mac.conf \
        /etc/NetworkManager/conf.d/90-thalyx-dhcp-hostname.conf \
        /etc/NetworkManager/conf.d/90-thalyx-ip6-privacy.conf \
        /etc/NetworkManager/conf.d/90-thalyx-wifi-powersave.conf \
        /etc/NetworkManager/system-connections/thalyx-hotspot.nmconnection \
        /etc/udev/rules.d/61-thalyx-usb-power.rules \
        && sudo systemctl daemon-reload && sudo nmcli general reload conf \
        && sudo nmcli connection reload'
    restart_launcher
    echo "stock launcher restored on $host"
    exit 0
fi

if [ "${1:-}" = camera ]; then
    "$root/os/build.sh" camd
    cargo build --release --target "$target" -p thalyx-camera --manifest-path "$root/Cargo.toml"
    scp -q "$root/target/$target/release/thalyx-camera" "$root/os/out/camd/thalyx-camd" \
        "$root/packaging/applications/camera.desktop" "$root/crates/thalyx-camera/camd/vc4.yaml" \
        "$root/crates/thalyx-camera/camd/vc4-photo.yaml" "$host:/tmp/"
    remote 'set -e
        sudo install -m 755 /tmp/thalyx-camera /usr/bin/thalyx-camera
        sudo install -D -m 755 /tmp/thalyx-camd /usr/libexec/thalyx-camd
        sudo install -D -m 644 /tmp/camera.desktop /usr/share/thalyx/applications/camera.desktop
        sudo install -D -m 644 /tmp/vc4.yaml /usr/share/thalyx-camera/vc4.yaml
        sudo install -D -m 644 /tmp/vc4-photo.yaml /usr/share/thalyx-camera/vc4-photo.yaml
        rm -f /tmp/thalyx-camera /tmp/thalyx-camd /tmp/camera.desktop /tmp/vc4.yaml /tmp/vc4-photo.yaml'
    restart_launcher
    echo "camera installed on $host; measure with: ssh $host /usr/libexec/thalyx-camd --probe ~"
    exit 0
fi

if [ "${1:-}" = media ]; then
    "$root/os/build.sh" mediad
    cargo build --release --target "$target" -p thalyx-media --manifest-path "$root/Cargo.toml"
    scp -q "$root/target/$target/release/thalyx-media" "$root/os/out/mediad/thalyx-mediad" \
        "$root/packaging/applications/media.desktop" "$host:/tmp/"
    remote 'set -e
        sudo apt-get install -y --no-install-recommends libheif1 libheif-plugin-ffmpegdec libraw23 \
            libwebpdemux2 libass9 libavfilter10
        sudo install -m 755 /tmp/thalyx-media /usr/bin/thalyx-media
        sudo install -D -m 755 /tmp/thalyx-mediad /usr/libexec/thalyx-mediad
        sudo install -D -m 644 /tmp/media.desktop /usr/share/thalyx/applications/media.desktop
        rm -f /tmp/thalyx-media /tmp/thalyx-mediad /tmp/media.desktop'
    echo "media installed on $host"
    exit 0
fi

cargo build --release --target "$target" -p thalyx -p thalyx-settings -p thalyx-term -p thalyx-update \
    -p thalyx-store -p thalyx-keyring -p thalyx-files -p thalyx-text -p thalyx-keyboard \
    --manifest-path "$root/Cargo.toml"
out="$root/target/$target/release"

scp -q "$out/thalyx" "$out/thalyx-settings" "$out/thalyx-term" "$out/thalyx-update" "$out/thalyx-store" \
    "$out/thalyx-keyring" "$out/thalyx-files" "$out/thalyx-text" "$out/thalyx-keyboard" \
    "$root/packaging/applications/keyring.desktop" \
    "$root/packaging/applications/keyboard.desktop" \
    "$root/packaging/applications/files.desktop" "$root/packaging/applications/text.desktop" \
    "$root/packaging/applications/store.desktop" \
    "$root/packaging/applications/settings.desktop" \
    "$root/packaging/applications/terminal.desktop" \
    "$root/packaging/applications/update.desktop" \
    "$root/packaging/systemd/APPLaunch.service.d/thalyx.conf" "$host:/tmp/"
scp -q "$root/packaging/systemd/fb_load.service.d/thalyx.conf" "$host:/tmp/fb_load-thalyx.conf"
scp -q "$root/packaging/systemd/user@1000.service.d/thalyx.conf" "$host:/tmp/user1000-thalyx.conf"
scp -q "$root/packaging/polkit/50-thalyx.rules" "$root/packaging/polkit/org.thalyx.policy" "$host:/tmp/"
# The update engine's units, folders and network trigger (docs/updates.md).
# Installed, not enabled: the daily check is Settings' to turn on.
scp -q -r "$root/packaging/systemd/update" "$host:/tmp/thalyx-update-units"
scp -q -r "$root/packaging/systemd/store" "$host:/tmp/thalyx-store-units"
scp -q "$root/packaging/systemd/keyring/thalyx-keyring.tmpfiles" "$host:/tmp/"
scp -q "$root/packaging/systemd/nettools/thalyx-nettools.tmpfiles" "$host:/tmp/"
scp -q -r "$root/packaging/palettes" "$host:/tmp/thalyx-palettes"
# A paused app's null sink must never take a new stream (thalyx audio).
scp -q "$root/os/packages/thalyx-base/root/usr/share/wireplumber/wireplumber.conf.d/50-thalyx-streams.conf" \
    "$host:/tmp/"
# Bluetooth audio without a logind seat.
scp -q "$root/os/packages/thalyx-base/root/usr/share/wireplumber/wireplumber.conf.d/50-thalyx-bluetooth.conf" \
    "$host:/tmp/"
# The sandbox's bus policy and audio rules (docs/isolation.md). Without
# bwrap the shell starts no sandboxed app at all.
base="$root/os/packages/thalyx-base/root/usr"
scp -q "$base/share/dbus-1/session.d/thalyx.conf" "$host:/tmp/thalyx-session.conf"
scp -q "$base/share/wireplumber/scripts/thalyx-nomic.lua" \
    "$base/share/wireplumber/wireplumber.conf.d/50-thalyx-nomic.conf" "$host:/tmp/"
scp -q "$base/share/pipewire/pipewire-pulse.conf.d/50-thalyx-nomic.conf" "$host:/tmp/thalyx-nomic-pulse.conf"
scp -q "$base/lib/systemd/user/pipewire-pulse.socket.d/thalyx.conf" "$host:/tmp/thalyx-pulse-socket.conf"
scp -q "$root/os/packages/thalyx/root/usr/lib/systemd/user/thalyx.service" "$host:/tmp/"
remote 'set -e
    sudo install -m 755 /tmp/thalyx /usr/bin/thalyx
    sudo install -m 755 /tmp/thalyx-settings /usr/bin/thalyx-settings
    sudo install -m 755 /tmp/thalyx-term /usr/bin/thalyx-term
    sudo install -m 755 /tmp/thalyx-update /usr/bin/thalyx-update
    sudo install -m 755 /tmp/thalyx-store /usr/bin/thalyx-store
    sudo install -m 755 /tmp/thalyx-keyring /usr/bin/thalyx-keyring
    sudo install -m 755 /tmp/thalyx-files /usr/bin/thalyx-files
    sudo install -m 755 /tmp/thalyx-text /usr/bin/thalyx-text
    sudo ln -sf thalyx /usr/bin/xdg-open
    sudo install -m 755 /tmp/thalyx-keyboard /usr/bin/thalyx-keyboard
    sudo ln -sf thalyx /usr/bin/thalyx-shell
    # The keyring vault folder, outside the home folder.
    sudo install -m 644 /tmp/thalyx-keyring.tmpfiles /usr/lib/tmpfiles.d/thalyx-keyring.conf
    sudo systemd-tmpfiles --create /usr/lib/tmpfiles.d/thalyx-keyring.conf
    # Running Network tools, for the top bar: there before the shell starts.
    sudo install -m 644 /tmp/thalyx-nettools.tmpfiles /usr/lib/tmpfiles.d/thalyx-nettools.conf
    sudo systemd-tmpfiles --create /usr/lib/tmpfiles.d/thalyx-nettools.conf
    # pkexec runs the helper by this path; a hard link, so it is the same
    # root-owned binary and not a symlink pkexec would refuse.
    sudo install -d /usr/libexec
    sudo ln -f /usr/bin/thalyx /usr/libexec/thalyx-helper
    sudo install -d /usr/share/thalyx/applications /etc/systemd/user/APPLaunch.service.d
    sudo install -m 644 /tmp/store.desktop /tmp/settings.desktop /tmp/terminal.desktop \
        /tmp/update.desktop /tmp/keyring.desktop /tmp/files.desktop /tmp/text.desktop \
        /tmp/keyboard.desktop \
        /usr/share/thalyx/applications/
    cd /tmp/thalyx-update-units
    sudo install -m 644 -t /usr/lib/systemd/system thalyx-update-check.service \
        thalyx-update-daily.service thalyx-update-daily.timer thalyx-update-install.service
    sudo install -D -m 644 thalyx-update.tmpfiles /usr/lib/tmpfiles.d/thalyx-update.conf
    sudo install -D -m 755 90-thalyx-update /usr/lib/NetworkManager/dispatcher.d/90-thalyx-update
    sudo install -D -m 644 -t /usr/share/thalyx/palettes /tmp/thalyx-palettes/*.palette
    sudo install -D -m 644 -t /usr/share/wireplumber/wireplumber.conf.d /tmp/50-thalyx-streams.conf
    sudo install -D -m 644 -t /usr/share/wireplumber/wireplumber.conf.d /tmp/50-thalyx-bluetooth.conf
    sudo apt-get install -y --no-install-recommends bubblewrap libspa-0.2-bluetooth
    sudo install -D -m 644 /tmp/thalyx-session.conf /usr/share/dbus-1/session.d/thalyx.conf
    sudo install -D -m 644 /tmp/thalyx-nomic.lua /usr/share/wireplumber/scripts/thalyx-nomic.lua
    sudo install -D -m 644 -t /usr/share/wireplumber/wireplumber.conf.d /tmp/50-thalyx-nomic.conf
    sudo install -D -m 644 /tmp/thalyx-nomic-pulse.conf \
        /usr/share/pipewire/pipewire-pulse.conf.d/50-thalyx-nomic.conf
    sudo install -D -m 644 /tmp/thalyx-pulse-socket.conf \
        /usr/lib/systemd/user/pipewire-pulse.socket.d/thalyx.conf
    # Our image runs the shell as thalyx.service; it now delegates cgroups.
    if [ -f /usr/lib/systemd/user/thalyx.service ]; then
        sudo install -m 644 /tmp/thalyx.service /usr/lib/systemd/user/thalyx.service
    fi
    cd /tmp/thalyx-store-units
    sudo install -m 644 -t /usr/lib/systemd/system thalyx-store.service
    sudo install -D -m 644 thalyx-store.tmpfiles /usr/lib/tmpfiles.d/thalyx-store.conf
    cd /
    sudo systemd-tmpfiles --create thalyx-update.conf thalyx-store.conf
    sudo install -m 644 /tmp/thalyx.conf /etc/systemd/user/APPLaunch.service.d/thalyx.conf
    sudo install -D -m 644 /tmp/fb_load-thalyx.conf /etc/systemd/system/fb_load.service.d/thalyx.conf
    sudo install -D -m 644 /tmp/user1000-thalyx.conf /etc/systemd/system/user@1000.service.d/thalyx.conf
    sudo install -D -m 644 /tmp/50-thalyx.rules /etc/polkit-1/rules.d/50-thalyx.rules
    sudo install -D -m 644 /tmp/org.thalyx.policy /usr/share/polkit-1/actions/org.thalyx.policy
    # Its name before the rename: two policies on one exec path confuse pkexec.
    sudo rm -f /usr/share/polkit-1/actions/org.cpzero.thalyx.policy
    sudo systemctl daemon-reload
    rm -rf /tmp/thalyx /tmp/thalyx-settings /tmp/thalyx-term /tmp/thalyx-update /tmp/thalyx-store \
        /tmp/thalyx-keyring /tmp/thalyx-files /tmp/keyring.desktop /tmp/files.desktop \
        /tmp/thalyx-store-units /tmp/thalyx-palettes /tmp/store.desktop \
        /tmp/settings.desktop /tmp/terminal.desktop /tmp/update.desktop /tmp/thalyx-update-units \
        /tmp/thalyx.conf /tmp/fb_load-thalyx.conf /tmp/user1000-thalyx.conf /tmp/50-thalyx.rules /tmp/org.thalyx.policy \
        /tmp/50-thalyx-streams.conf /tmp/50-thalyx-bluetooth.conf /tmp/thalyx-session.conf /tmp/thalyx-nomic.lua \
        /tmp/50-thalyx-nomic.conf /tmp/thalyx-nomic-pulse.conf /tmp/thalyx-pulse-socket.conf \
        /tmp/thalyx.service'
restart_launcher
echo "thalyx $(git -C "$root" rev-parse --short HEAD) running on $host"
