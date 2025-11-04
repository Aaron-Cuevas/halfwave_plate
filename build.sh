#!/usr/bin/env bash
set -euo pipefail
BREW_PREFIX="$(brew --prefix)"
/usr/bin/clang++ main.cpp -std=c++17 -O2 \
  -I"$BREW_PREFIX/include" -L"$BREW_PREFIX/lib" \
  -framework Cocoa -framework IOKit -framework CoreVideo -framework OpenGL \
  -lglfw -o halfwave
echo "Built ./halfwave"
