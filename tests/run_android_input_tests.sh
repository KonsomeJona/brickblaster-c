#!/usr/bin/env bash
# Linux host tests against real NDK declarations and the patched raylib source.
# Usage: tests/run_android_input_tests.sh <raylib-source-dir> <NDK-sysroot/usr/include>
set -euo pipefail
cd "$(dirname "$0")/.."
raylib_source=$(realpath "$1")
ndk_headers=$(realpath "$2")
bb_test_tmp=$(mktemp -d)
trap 'rm -rf "$bb_test_tmp"' EXIT
python3 - "$raylib_source" "$bb_test_tmp" <<'PY'
from pathlib import Path
import sys
source = (Path(sys.argv[1]) / 'src/platforms/rcore_android.c').read_text()
# Compile the actual input, lifecycle and polling code. The harness stubs
# graphics calls while retaining the complete lifecycle command switch.
start = source.index('#include "android_keyboard.h"')
poll_start = source.index('void PollInputEvents(void)\n{')
poll_end = source.index('// Module Internal Functions Definition', poll_start)
lifecycle_start = source.index('// ANDROID: Process activity lifecycle commands')
lifecycle_end = source.index('// ANDROID: Map Android gamepad button', lifecycle_start)
Path(sys.argv[2], 'callback.c').write_text(source[lifecycle_start:lifecycle_end] + '\n' + source[start:] + '\n' + source[poll_start:poll_end])
PY
# Bionic's availability/nullability annotations do not apply to host test code.
flags=(-std=c99 -fmax-errors=3 -UNDEBUG
    '-D__INTRODUCED_IN(x)=' '-D__INTRODUCED_IN_64(x)=' '-D__INTRODUCED_IN_32(x)='
    '-D__DEPRECATED_IN(...)=' '-D__REMOVED_IN(...)='
    '-D__BIONIC_AVAILABILITY_GUARD(x)=1' -D_Nullable= -D_Nonnull=
    -Iandroid/app/src/main/cpp -I"$raylib_source/src" -idirafter "$ndk_headers")
"${CC:-cc}" "${flags[@]}" tests/test_android_keyboard.c -o "$bb_test_tmp/keyboard"
"$bb_test_tmp/keyboard"
"${CC:-cc}" "${flags[@]}" -DBB_ANDROID_CALLBACK="\"$bb_test_tmp/callback.c\"" \
    tests/test_android_backend.c -o "$bb_test_tmp/backend"
"$bb_test_tmp/backend"
"${CC:-cc}" -std=c99 -UNDEBUG -DPLATFORM_ANDROID -DBRICKBLASTER_MOBILE \
    -ffunction-sections -fdata-sections -Isrc -I"$raylib_source/src" \
    tests/test_pc_input.c src/input_frame.c src/mobile_controls.c \
    -Wl,--gc-sections -lm -o "$bb_test_tmp/pc_input"
"$bb_test_tmp/pc_input"
