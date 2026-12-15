#!/bin/sh
set -eu
out="$1"
app="$out/AKS.app/Contents"
mkdir -p "$app/MacOS" "$app/Resources"
cp Word-data.txt AKS.icns ../ai/LFM-License.txt "$app/Resources/"
cp ../ai/src/LICENSE "$app/Resources/llama-license.txt"
cp ../ai/low.gguf "$app/Resources/AKS.gguf"
cp MacInfo.plist "$app/Info.plist"
for arch in arm64 x86_64;do
 sh maclink.sh "$arch" -fobjc-arc -Wall -Wextra -framework Cocoa -framework Carbon -framework ServiceManagement -framework ApplicationServices mac.m -o "$out/$arch"
done
lipo -create "$out/arm64" "$out/x86_64" -output "$app/MacOS/AKS"
codesign -s - --force --timestamp=none "$app/.."
codesign --verify --strict --verbose "$app/.."
"$app/MacOS/AKS" --self-test
