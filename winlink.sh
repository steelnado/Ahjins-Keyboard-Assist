set -e
export ZIG_GLOBAL_CACHE_DIR="$PWD/../zig-cache"
export ZIG_LOCAL_CACHE_DIR="$PWD/../zig-local"
zig="$ZIG"
if [ -z "$zig" ]; then zig=../zigarm/ziglang/zig; fi
python3 - <<'PY'
from pathlib import Path
import re
s=Path('infer.c').read_text()
for lib in ['llama','ggml']:
 symbols=sorted(set(re.findall(r'\b('+lib+r'_\w+)\(',s)))
 Path('../ai/'+lib+'.def').write_text('LIBRARY '+lib+'.dll\nEXPORTS\n'+'\n'.join(symbols)+'\n')
PY
for lib in llama ggml; do
 "$zig" dlltool -m i386:x86-64 -d ../ai/$lib.def -l ../ai/lib$lib.a
done
"$zig" cc -target x86_64-windows-gnu -std=c11 -I../ai/src/include -I../ai/src/ggml/include -O2 -s infer.c "$@" ../ai/libllama.a ../ai/libggml.a -luser32 -lshell32 -ladvapi32 -lgdi32
