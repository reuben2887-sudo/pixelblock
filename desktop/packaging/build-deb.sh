#!/bin/sh
# Build the Debian package. Needs dpkg-deb.
set -eu

root=$(cd "$(dirname "$0")/.." && pwd)
cd "$root"

version=$(sed -n 's/^Version: *//p' packaging/control)
stage=build/deb

rm -rf "$stage"
mkdir -p "$stage/DEBIAN"
cp packaging/control "$stage/DEBIAN/control"
cp packaging/postinst "$stage/DEBIAN/postinst"
chmod 755 "$stage/DEBIAN/postinst"

make
make install DESTDIR="$root/$stage" >/dev/null

dpkg-deb --build --root-owner-group "$stage" "$root/pixelblock_${version}_amd64.deb"
sha256sum "$root/pixelblock_${version}_amd64.deb"
