#!/bin/sh
# Builds hello-zero_<version>_<arch>.deb in this folder, with the SDK
# inside: the thalyx_app package and libthalyx_app.so.1 from the SDK kit.
# Needs dpkg-deb (Debian, Ubuntu, WSL, or `brew install dpkg` on a Mac).
#
#   THALYX_SDK=path/to/thalyx-app-sdk-1-arm64 ./build-deb.sh
#
# Every file of the app goes in, sub-folders too; MAIN is the one the
# launcher runs.
set -eu
cd "$(dirname "$0")"
kit=${THALYX_SDK:?set THALYX_SDK to the unpacked thalyx-app-sdk-1-arm64 kit}
[ -f "$kit/lib/libthalyx_app.so.1" ] || { echo "no arm64 library in $kit" >&2; exit 1; }
main=${MAIN:-app.py}
pkg=$(sed -n 's/^Package: //p' DEBIAN/control)
ver=$(sed -n 's/^Version: //p' DEBIAN/control)
arch=$(sed -n 's/^Architecture: //p' DEBIAN/control)
root=$(mktemp -d)
trap 'rm -rf "$root"' EXIT
chmod 0755 "$root"  # mktemp makes it 0700, and the deb's ./ would carry that

app=$root/usr/share/APPLaunch/apps/$pkg
install -d "$root/DEBIAN" \
  "$root/usr/share/APPLaunch/applications" \
  "$app/vendor/thalyx_app" \
  "$root/usr/share/APPLaunch/bin" \
  "$root/usr/share/APPLaunch/share/images" \
  "$root/usr/share/doc/$pkg"
install -m 0644 DEBIAN/control "$root/DEBIAN/control"
install -m 0644 "$pkg.desktop" "$root/usr/share/APPLaunch/applications/$pkg.desktop"
tar -cf - --exclude ./DEBIAN --exclude ./vendor --exclude ./build-deb.sh \
  --exclude ./README.md --exclude ./icon.png --exclude "./*.desktop" --exclude "./*.deb" \
  --exclude ./.gitignore --exclude ./frames --exclude __pycache__ \
  --exclude ./.venv --exclude .DS_Store --exclude "./*.md" . | tar -xf - -C "$app"
install -m 0644 "$kit"/python/thalyx_app/*.py "$kit/python/thalyx_app/py.typed" "$app/vendor/thalyx_app/"
# Beside the package, where thalyx_app looks first.
install -m 0644 "$kit/lib/libthalyx_app.so.1" "$app/vendor/thalyx_app/libthalyx_app.so.1"
install -m 0644 icon.png "$root/usr/share/APPLaunch/share/images/$pkg.png"
# The SDK's fonts, icons and code come with their licences.
install -m 0644 "$kit/NOTICES.txt" "$root/usr/share/doc/$pkg/thalyx-app-NOTICES.txt"
cat > "$root/usr/share/APPLaunch/bin/$pkg" <<SH
#!/bin/sh
exec python3 /usr/share/APPLaunch/apps/$pkg/$main "\$@"
SH
chmod 0755 "$root/usr/share/APPLaunch/bin/$pkg"

dpkg-deb --root-owner-group --build "$root" "${pkg}_${ver}_${arch}.deb"
