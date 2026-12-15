#!/bin/sh
set -eu
out="$1"
app="$out/AKA.app/Contents"
mkdir -p "$app/MacOS" "$app/Resources"
cp Word-data.txt AKA.icns ../ai/LFM-License.txt "$app/Resources/"
cp ../ai/src/LICENSE "$app/Resources/llama-license.txt"
cp ../ai/low.gguf "$app/Resources/AKA.gguf"
cp MacInfo.plist "$app/Info.plist"
for arch in arm64 x86_64;do
 sh maclink.sh "$arch" -fobjc-arc -Wall -Wextra -framework Cocoa -framework Carbon -framework ServiceManagement -framework ApplicationServices mac.m -o "$out/$arch"
done
lipo -create "$out/arm64" "$out/x86_64" -output "$app/MacOS/AKA"
codesign -s - --force --timestamp=none "$app/.."
codesign --verify --strict --verbose "$app/.."
"$app/MacOS/AKA" --self-test
