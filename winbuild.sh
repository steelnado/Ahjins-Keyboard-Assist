#!/bin/sh
set -eu
python3 winres.py
if [ -z "${ZIG-}" ]; then ZIG=zig; fi
"$ZIG" cc -target x86_64-windows-gnu -std=c11 -Wall -Wextra -Werror -O2 -s -municode -Wl,--subsystem,windows app.c AKS.res -o "$1" -luser32 -lshell32 -ladvapi32 -lgdi32
