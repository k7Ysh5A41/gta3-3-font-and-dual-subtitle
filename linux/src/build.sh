#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
flags=(-std=gnu11 -O2 -fvisibility=hidden -fPIC -shared -pthread -Wall -Wno-unused-function -Wl,-z,defs,-z,relro,-z,now)
gcc "${flags[@]}" bilingual.c -o ../VI-Bilingual_by_k7Ysh5A_41.so
gcc "${flags[@]}" font.c -o ../VI-FontMap_by_k7Ysh5A_41.so -lcrypto
