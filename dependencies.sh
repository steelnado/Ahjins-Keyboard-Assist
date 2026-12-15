#!/bin/sh
set -eu
mkdir -p ../ai
cd ../ai
fetch() {
  name=$1
  url=$2
  digest=$3
  if [ ! -f "$name" ]; then
    curl --fail --location --retry 3 "$url" -o "$name.part"
    echo "$digest  $name.part" | shasum -a 256 -c -
    mv "$name.part" "$name"
  fi
  echo "$digest  $name" | shasum -a 256 -c -
}
repo=https://huggingface.co/LiquidAI/LFM2.5-350M-GGUF
rev=657e078c94084481950a2d555a941481f715536b
fetch low.gguf "$repo/resolve/$rev/LFM2.5-350M-QAD-Q4_0.gguf" 3d10b6ab8fc91a919534b9558e266255aca0bbc7f6d015963599aa9e74e05b1d
fetch LFM-License.txt "$repo/raw/$rev/LICENSE" 5188f2b355da20647257a3156db5834c794e5fb5e6d8dc4d4cdbb3180e75b85b
fetch src.tar.gz https://codeload.github.com/ggml-org/llama.cpp/tar.gz/refs/tags/b13267 527e65059a250fa0249b828711ef286ea24d06e935cb9f8b84dc844af27c8c51
fetch win.zip https://github.com/ggml-org/llama.cpp/releases/download/b13267/llama-b13267-bin-win-cpu-x64.zip d1ece60cfb215e689e3e75bbfafd9e12f32a063d293e1a8b319710325bc30d01
mkdir -p src win
tar -xzf src.tar.gz -C src --strip-components=1
unzip -qo win.zip -d win
