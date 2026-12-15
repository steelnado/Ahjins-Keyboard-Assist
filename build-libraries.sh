#!/bin/sh
set -eu
cd ../ai
# Avoid embedding the local checkout path in runtime diagnostics.
map_path="\"-ffile-prefix-map=$PWD=.\""
for arch in x86_64 arm64; do
  metal=OFF
  if [ "$arch" = arm64 ]; then metal=ON; fi
  cmake -G Ninja -S src -B "release-$arch" \
    "-DCMAKE_C_FLAGS=${CFLAGS:-} $map_path" "-DCMAKE_CXX_FLAGS=${CXXFLAGS:-} $map_path" \
    "-DCMAKE_OBJC_FLAGS=${OBJCFLAGS:-} $map_path" "-DCMAKE_OBJCXX_FLAGS=${OBJCXXFLAGS:-} $map_path" \
    -DCMAKE_OSX_ARCHITECTURES="$arch" -DCMAKE_OSX_DEPLOYMENT_TARGET=13.0 \
    -DCMAKE_BUILD_TYPE=Release -DGGML_NATIVE=OFF -DGGML_BLAS=OFF \
    -DGGML_METAL="$metal" -DGGML_METAL_EMBED_LIBRARY="$metal" \
    -DGGML_OPENMP=OFF -DGGML_ACCELERATE=ON -DGGML_CCACHE=OFF \
    -DLLAMA_BUILD_COMMON=OFF -DLLAMA_BUILD_TESTS=OFF -DLLAMA_BUILD_TOOLS=OFF \
    -DLLAMA_BUILD_EXAMPLES=OFF -DLLAMA_BUILD_SERVER=OFF -DGGML_BACKEND_DL=OFF \
    -DBUILD_SHARED_LIBS=OFF -DGGML_AVX2=OFF -DGGML_FMA=OFF -DGGML_F16C=OFF
  cmake --build "release-$arch" --target llama -j 4
done
