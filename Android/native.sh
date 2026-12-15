#!/bin/sh
set -eu
: "${NDK:?Set NDK to the r28c directory}"
cmake -G Ninja -S . -B build/arm -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE="$NDK/build/cmake/android.toolchain.cmake" -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-28 -DANDROID_STL=c++_static -DLLAMA_SOURCE="${LLAMA_SOURCE:-$PWD/../ai/src}" -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build/arm --target aks --parallel 5
