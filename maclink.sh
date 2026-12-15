set -eu
ai=../ai
arch=$1
base=$ai/release-$arch
libs="$base/src/libllama.a $base/ggml/src/libggml.a $base/ggml/src/libggml-cpu.a $base/ggml/src/libggml-base.a -lc++ -framework Accelerate -framework Foundation"
if [ "$arch" = arm64 ]; then libs="$base/ggml/src/ggml-metal/libggml-metal.a $libs -framework Metal -framework MetalKit"; fi
shift
clang -arch "$arch" -mmacosx-version-min=13.0 -O3 -Wno-deprecated-declarations -I "$ai/src/include" -I "$ai/src/ggml/include" infer.c "$@" $libs
