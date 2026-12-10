#!/usr/bin/env bash
# Builds the Flatpak from the Linux download (docs/flatpak.md):
#
#   platforms/linux/flatpak/build.sh <tarball> <out dir> [--install]
#
#   platforms/linux/package.sh build/linux-x64-steamdeck dist
#   platforms/linux/flatpak/build.sh dist/skies-eternal-<version>-linux-x86_64.tar.gz dist
#
# Writes <out dir>/skies-eternal-<version>-linux-x86_64.flatpak, a single-file bundle that
# installs with `flatpak install --user <file>` and fetches the freedesktop runtime from
# Flathub as it does. --install also installs it for this user. Needs flatpak, and
# flatpak-builder or the org.flatpak.Builder Flatpak (on a Steam Deck:
# `flatpak install --user flathub org.flatpak.Builder`); fetches the runtime and SDK from
# Flathub into the user's installation the first time.
set -euo pipefail

app=io.github.itsendymion.skieseternal
here="$(cd "$(dirname "$0")" && pwd)"
tarball="${1:?usage: build.sh <tarball> <out dir> [--install]}"
out="${2:?usage: build.sh <tarball> <out dir> [--install]}"
install="${3:-}"
[ -f "$tarball" ] || { echo "build.sh: no tarball at $tarball; make it with platforms/linux/package.sh" >&2; exit 1; }
name="$(basename "$tarball" .tar.gz)"           # skies-eternal-<version>-linux-x86_64
version="${name#skies-eternal-}"
version="${version%-linux-x86_64}"
mkdir -p "$out"
out="$(cd "$out" && pwd)"

# flatpak-builder itself, or the Flatpak of it (whose sandbox sees the host's files).
if command -v flatpak-builder >/dev/null; then
  builder=(flatpak-builder)
elif flatpak info org.flatpak.Builder >/dev/null 2>&1; then
  builder=(flatpak run org.flatpak.Builder)
else
  echo "build.sh: needs flatpak-builder, or: flatpak install --user flathub org.flatpak.Builder" >&2
  exit 1
fi

# The manifest's folder: it, the desktop entry, the metadata with this release filled in,
# and the tarball under the name the manifest gives it. Kept under the out folder's
# .flatpak-work (not /tmp) so the Builder Flatpak can reach it, and builds after the first
# reuse its cache.
work="$out/.flatpak-work"
stage="$work/manifest"
rm -rf "$stage"
mkdir -p "$stage"
cp "$here/$app.yml" "$here/$app.desktop" "$stage/"
sed -e "s/@VERSION@/$version/" -e "s/@DATE@/$(date -u +%Y-%m-%d)/" "$here/$app.metainfo.xml" > "$stage/$app.metainfo.xml"
cp "$tarball" "$stage/skies-eternal-linux-x86_64.tar.gz"

if command -v desktop-file-validate >/dev/null; then
  desktop-file-validate "$stage/$app.desktop"
fi
if command -v appstreamcli >/dev/null; then
  appstreamcli validate --no-net --explain "$stage/$app.metainfo.xml" || true
fi

flatpak remote-add --user --if-not-exists flathub https://dl.flathub.org/repo/flathub.flatpakrepo
"${builder[@]}" --user --install-deps-from=flathub --force-clean --disable-rofiles-fuse \
  --state-dir="$work/state" --repo="$work/repo" "$work/build" "$stage/$app.yml"
flatpak build-bundle --runtime-repo=https://dl.flathub.org/repo/flathub.flatpakrepo \
  "$work/repo" "$out/$name.flatpak" "$app"
echo "Wrote $out/$name.flatpak ($(du -h "$out/$name.flatpak" | cut -f1))"

if [ "$install" = "--install" ]; then
  flatpak install --user --noninteractive --reinstall "$out/$name.flatpak"
  echo "Installed $app for this user: flatpak run $app"
fi
