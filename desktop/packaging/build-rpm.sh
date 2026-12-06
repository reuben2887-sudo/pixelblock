#!/bin/sh
# Build the RPM from a clean source tarball. Needs rpmbuild in PATH.
set -eu

root=$(cd "$(dirname "$0")/.." && pwd)
version=$(sed -n 's/^Version: *//p' "$root/rpm/pixelblock.spec")
name=$(sed -n 's/^Name: *//p' "$root/rpm/pixelblock.spec")
top=${RPM_TOPDIR:-$HOME/GameDev/tools/rpmbuild}
stage=$(mktemp -d)
trap 'rm -rf "$stage"' EXIT

command -v rpmbuild >/dev/null 2>&1 || {
    echo "rpmbuild not found in PATH" >&2
    exit 1
}

mkdir -p "$top/SOURCES" "$top/BUILD" "$top/RPMS" "$top/SRPMS"
rm -f "$top/SOURCES/$name-$version.tar.gz"

mkdir -p "$stage/$name-$version"
(cd "$root" && tar --exclude=./build --exclude=./tools --exclude=./x11-debs -cf - .) |
    tar -C "$stage/$name-$version" -xf -

tar -C "$stage" -czf "$top/SOURCES/$name-$version.tar.gz" "$name-$version"

# --nodeps: the helper is meant to run on non-RPM hosts (Debian/Ubuntu),
# where BuildRequires cannot be resolved from an RPM database.
rpmbuild --nodeps --define "_topdir $top" -bb "$root/rpm/pixelblock.spec"

find "$top/RPMS" -name "$name-$version-*.rpm" -print
