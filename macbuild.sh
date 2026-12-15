#!/bin/sh
set -eu
out="$1"
app="$out/EDC Autocorrect.app/Contents"
mkdir -p "$app/MacOS" "$app/Resources"
cp MacInfo.plist "$app/Info.plist"
if [ -f EDC.icns ]; then cp EDC.icns "$app/Resources/"; fi
clang -mmacosx-version-min=13.0 -arch arm64 -arch x86_64 -Wall -Wextra -Wno-deprecated-declarations -fobjc-arc -O2 -framework Cocoa -framework Carbon -framework ServiceManagement -framework ApplicationServices mac.m -o "$app/MacOS/EDCAutocorrect"
codesign -s - --force --timestamp=none "$app/.."
codesign --verify --strict --verbose "$app/.."
"$app/MacOS/EDCAutocorrect" --self-test
