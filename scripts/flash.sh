#!/bin/sh
# Writes a Thalyx OS image to an SD card. Destroys what is on it.
#   macOS: scripts/flash.sh IMAGE.img.xz /dev/diskN
#          Find N with `diskutil list` (external / removable disk).
#   Linux: scripts/flash.sh IMAGE.img.xz /dev/sdX
#          Whole disk only (not a partition). Prefer a removable device.
set -eu
img=${1:?image .img.xz}
disk=${2:?disk, for example /dev/disk4 or /dev/sdX}

case $img in
    *.img.xz) ;;
    *) echo "expected an .img.xz, got $img" >&2; exit 1 ;;
esac
[ -f "$img" ] || { echo "missing image: $img" >&2; exit 1; }

confirm() {
    printf 'Erase %s and write %s? Type yes: ' "$disk" "$(basename "$img")"
    read -r answer
    [ "$answer" = yes ] || exit 1
}

flash_macos() {
    case $disk in
        /dev/disk[0-9]*) ;;
        *) echo "expected /dev/diskN, got $disk" >&2; exit 1 ;;
    esac
    diskutil info "$disk" | grep -qE 'Device Location: +External|Removable Media: +Removable' || {
        echo "$disk is not an external or removable disk; refusing" >&2
        exit 1
    }
    diskutil info "$disk" | grep -E 'Device / Media Name|Disk Size'
    confirm
    diskutil unmountDisk "$disk"
    # The raw device is several times faster than the buffered one.
    xz -dc "$img" | sudo dd of="${disk%disk*}rdisk${disk##*disk}" bs=4m
    sync
    diskutil eject "$disk"
}

flash_linux() {
    case $disk in
        /dev/sd[a-z]|/dev/sd[a-z][a-z]|/dev/mmcblk[0-9]|/dev/mmcblk[0-9][0-9]|/dev/nvme[0-9]n[0-9]|/dev/vd[a-z])
            ;;
        /dev/sd*[0-9]*|/dev/mmcblk*p[0-9]*|/dev/nvme*p[0-9]*)
            echo "expected a whole disk (e.g. /dev/sdX), not a partition: $disk" >&2
            exit 1
            ;;
        *)
            echo "expected /dev/sdX, /dev/mmcblkN, or similar, got $disk" >&2
            exit 1
            ;;
    esac
    [ -b "$disk" ] || { echo "not a block device: $disk" >&2; exit 1; }

    name=${disk#/dev/}
    sys=/sys/block/$name
    [ -d "$sys" ] || { echo "no sysfs for $disk" >&2; exit 1; }

    # Refuse the disk that holds the root filesystem.
    root_src=$(findmnt -n -o SOURCE / 2>/dev/null || true)
    case $root_src in
        "$disk"|${disk}p[0-9]*|${disk}[0-9]*)
            echo "$disk holds /; refusing" >&2
            exit 1
            ;;
    esac

    removable=$(cat "$sys/removable" 2>/dev/null || echo 0)
    size=$(cat "$sys/size" 2>/dev/null || echo 0)
    # size is 512-byte sectors.
    mib=$((size / 2048))
    model=$(tr -s ' ' <"$sys/device/model" 2>/dev/null || echo unknown)
    echo "Device: $disk  ${mib} MiB  model=$model  removable=$removable"
    if [ "$removable" != 1 ]; then
        echo "Warning: kernel does not mark $disk as removable." >&2
    fi
    confirm

    # Unmount any mounted partitions on this disk.
    parts=$(lsblk -ln -o NAME,MOUNTPOINT "$disk" | awk 'NF == 2 { print $1 }')
    for part in $parts; do
        sudo umount "/dev/$part" || {
            echo "could not unmount /dev/$part" >&2
            exit 1
        }
    done

    xz -dc "$img" | sudo dd of="$disk" bs=4M status=progress conv=fsync
    sync
    if command -v eject >/dev/null 2>&1; then
        sudo eject "$disk" 2>/dev/null || true
    fi
}

case $(uname -s) in
    Darwin) flash_macos ;;
    Linux) flash_linux ;;
    *) echo "unsupported OS: $(uname -s)" >&2; exit 1 ;;
esac
echo "done: $img on $disk"
