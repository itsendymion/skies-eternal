#!/usr/bin/env bash
# Adds Skies Eternal to this user's applications menu, from wherever this folder was
# unpacked: Steam's "Add a Non-Steam Game" then lists it, with its icon. Run it again
# after moving the folder. --remove takes the entry away again.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
apps="${XDG_DATA_HOME:-$HOME/.local/share}/applications"
icons="${XDG_DATA_HOME:-$HOME/.local/share}/icons/hicolor"

if [ "${1:-}" = "--remove" ]; then
  rm -f "$apps/skies-eternal.desktop"
  for size in 64 128 256 512; do
    rm -f "$icons/${size}x${size}/apps/skies-eternal.png"
  done
  echo "Removed Skies Eternal from the applications menu."
  exit 0
fi

# The build is for CPUs from 2013 on (x86-64-v3: AVX2 and FMA), which every Steam Deck is.
if [ -r /proc/cpuinfo ] && ! grep -qw avx2 /proc/cpuinfo; then
  echo "Warning: this CPU has no AVX2, which this build needs; the game will not start on it." >&2
fi

mkdir -p "$apps"
for size in 64 128 256 512; do
  mkdir -p "$icons/${size}x${size}/apps"
  cp "$here/icons/skies-eternal-$size.png" "$icons/${size}x${size}/apps/skies-eternal.png"
done
sed -e "s|^Exec=.*|Exec=\"$here/skies-eternal\"|" -e "s|^Icon=.*|Icon=$here/icons/skies-eternal-256.png|" \
  "$here/skies-eternal.desktop" > "$apps/skies-eternal.desktop"
echo "Path=$here" >> "$apps/skies-eternal.desktop"
chmod +x "$apps/skies-eternal.desktop" "$here/skies-eternal"
command -v update-desktop-database >/dev/null && update-desktop-database -q "$apps" || true
echo "Added Skies Eternal to the applications menu ($apps/skies-eternal.desktop)."
echo "In Steam: Games > Add a Non-Steam Game to My Library, tick Skies Eternal, Add Selected Programs."
