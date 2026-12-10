#!/usr/bin/env bash
# Signs "Skies Eternal.app" ad hoc (docs/macos.md): dcaudio first, then the app, whose
# signature seals the Info.plist and the resources. Ad hoc means no certificate, so the
# signature names nobody; Apple silicon runs nothing unsigned, and Gatekeeper asks the
# player once (README.txt).
#
#   platforms/macos/sign-app.sh "<path>/Skies Eternal.app"
set -euo pipefail
app="${1:?usage: sign-app.sh <app>}"
# Extended attributes (a quarantine flag, Finder's) make codesign refuse the bundle.
xattr -cr "$app"
if [ -e "$app/Contents/MacOS/dcaudio" ]; then
  codesign --force --sign - --timestamp=none --identifier io.github.itsendymion.skieseternal.dcaudio \
    "$app/Contents/MacOS/dcaudio"
fi
codesign --force --sign - --timestamp=none --identifier io.github.itsendymion.skieseternal "$app"
codesign --verify --strict --verbose=1 "$app"
