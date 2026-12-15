#!/bin/sh
set -eu
: "${SDK:?Set SDK to platforms/android-35}" "${BT:?Set BT to build-tools/35.0.0}" "${NDK:?Set NDK}" "${AKS_KEYSTORE:?Select a private keystore path}" "${AKS_PASS:?Set a keystore password}"
MODEL="${MODEL:-../ai/low.gguf}"
export AKS_PASS
mkdir -p build/classes build/dex build/pack/lib/arm64-v8a build/pack/assets
"$BT/aapt2" compile --dir res -o build/res.zip
"$BT/aapt2" link -o build/base.apk -I "$SDK/android.jar" --manifest AndroidManifest.xml -A assets build/res.zip
javac -encoding UTF-8 -source 8 -target 8 -bootclasspath "$BT/core-lambda-stubs.jar:$SDK/android.jar" -d build/classes src/*.java
"$BT/d8" --release --min-api 28 --lib "$SDK/android.jar" --output build/dex build/classes/app/ahjin/aks/*.class
"$NDK/toolchains/llvm/prebuilt/darwin-x86_64/bin/llvm-strip" -o build/pack/lib/arm64-v8a/libaks.so build/arm/libaks.so
cp build/dex/classes.dex build/pack/
cp "$MODEL" build/pack/assets/model.gguf
cd build/pack
COPYFILE_DISABLE=1 zip -q -0 ../base.apk assets/model.gguf lib/arm64-v8a/libaks.so classes.dex
cd ../..
"$BT/zipalign" -f -P 16 4 build/base.apk build/aligned.apk
if [ ! -f "$AKS_KEYSTORE" ]; then
    (umask 077; keytool -genkeypair -storetype PKCS12 -keystore "$AKS_KEYSTORE" -alias aks -storepass:env AKS_PASS -keypass:env AKS_PASS -keyalg RSA -keysize 3072 -validity 10000 -dname "CN=AKS Local Android")
fi
"$BT/apksigner" sign --ks "$AKS_KEYSTORE" --ks-pass env:AKS_PASS --out build/AKS.apk build/aligned.apk
"$BT/apksigner" verify --verbose build/AKS.apk
