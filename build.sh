#!/bin/sh
# Builds both versions of CINEMAX from the same C file.
# 1) Terminal program
gcc -Wall -Wextra -std=c99 -O2 cinemax.c -o cinemax
# 2) WebAssembly module used by index.html
clang --target=wasm32 -O2 -nostdlib -Wall -Wextra \
      -Wl,--no-entry -Wl,--strip-all -o cinemax.wasm cinemax.c
