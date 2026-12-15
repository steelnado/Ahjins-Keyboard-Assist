#!/bin/sh
set -eu
out="$1"
app="$out/AKS.app/Contents"
mkdir -p "$app/MacOS" "$app/Resources"
cp Word-data.txt "$app/Resources/"
cp MacInfo.plist "$app/Info.plist"
if [ -f AKS.icns ]; then cp AKS.icns "$app/Resources/"; fi
clang -mmacosx-version-min=13.0 -arch arm64 -arch x86_64 -Wall -Wextra -Wno-deprecated-declarations -fobjc-arc -O2 -framework Cocoa -framework Carbon -framework ServiceManagement -framework ApplicationServices mac.m -o "$app/MacOS/AKS"
codesign -s - --force --timestamp=none "$app/.."
codesign --verify --strict --verbose "$app/.."
"$app/MacOS/AKS" --self-test
