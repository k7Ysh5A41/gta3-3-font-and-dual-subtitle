#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
mkdir -p out
zig cc -target x86_64-windows-gnu -mcx16 -O2 -s -shared VI-Bilingual.c -o out/VI-Bilingual_by_k7Ysh5A_41.dll
zig cc -target x86_64-windows-gnu -O2 -s Generator.c -o out/Generator.exe
