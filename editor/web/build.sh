#!/usr/bin/env bash
set -euo pipefail
editor_root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
web_build=${1:-/tmp/brickblaster-web}
if ! command -v emcmake >/dev/null; then
    source "${EMSDK:-$HOME/emsdk}/emsdk_env.sh" >/dev/null
fi
emcmake cmake -S "$editor_root" -B "$web_build" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF "${@:2}"
cmake --build "$web_build" --target brickblaster-editor -j 6
