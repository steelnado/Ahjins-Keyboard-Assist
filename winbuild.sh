#!/bin/sh
set -eu
out="$1"
mkdir -p "$out"
python3 winres.py
sh winlink.sh -Wall -Wextra -municode -Wl,--subsystem,windows app.c AKA.res -o "$out/AKA.exe"
cp ../ai/win/ggml.dll ../ai/win/ggml-base.dll ../ai/win/ggml-cpu-*.dll ../ai/win/libomp.dll ../ai/win/llama.dll ../ai/win/LICENSE-LLVM-OpenMP "$out/"
cp ../ai/src/LICENSE "$out/llama-license.txt"
cp Word-data.txt ../ai/LFM-License.txt "$out/"
cp ../ai/low.gguf "$out/AKA.gguf"
