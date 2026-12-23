#!/usr/bin/env bash
# Build flashable firmware:  tools/onetx/build-fw.sh [target]   (default tx16smk3)
# Incremental. Result goes to output/. Use --clean for a from-scratch build.
# --blue makes the power button light blue instead of green (EdgeTX option POWER_LED_BLUE).
set -euo pipefail
. "$(dirname "$0")/env.sh"
CLEAN=0; BLUE=""
while [ "${1:-}" = "--clean" ] || [ "${1:-}" = "--blue" ]; do
  if [ "$1" = "--clean" ]; then CLEAN=1; else BLUE="-blue"; fi; shift
done
T="${1:-tx16smk3}"; screen_size "$T" >/dev/null
B="$ROOT/build/fw-$T$BLUE"; [ $CLEAN = 1 ] && rm -rf "$B"
BUILD_OPTIONS=""; get_target_build_options "$T"
[ -n "$BLUE" ] && BUILD_OPTIONS+=" -DPOWER_LED_BLUE=ON"
export EDGETX_VERSION_SUFFIX="${EDGETX_VERSION_SUFFIX:-onetx}"
mkdir -p "$B" "$ROOT/output"
cmake -S "$ROOT" -B "$B" $BUILD_OPTIONS -DCMAKE_BUILD_TYPE=Release -DCMAKE_RULE_MESSAGES=OFF -Wno-dev > "$B/configure.log" 2>&1 || { tail -30 "$B/configure.log"; exit 1; }
cmake --build "$B" --target arm-none-eabi-configure >> "$B/configure.log" 2>&1 || { tail -30 "$B/configure.log"; exit 1; }
# Configure again, or an incremental build keeps the version of an older commit
cmake "$B/arm-none-eabi" >> "$B/configure.log" 2>&1 || { tail -30 "$B/configure.log"; exit 1; }
cmake --build "$B/arm-none-eabi" --target firmware-size > "$B/build.log" 2>&1 || { grep -nE "error|Error|Killed" "$B/build.log" | head -30; echo "Full log: $B/build.log"; exit 1; }
grep -A8 "^Totals" "$B/build.log" || true
D=""; git -C "$ROOT" diff --quiet HEAD -- radio cmake CMakeLists.txt || D="-dirty"
for ext in uf2 bin; do
  if [ -f "$B/arm-none-eabi/firmware.$ext" ]; then
    OUT="$ROOT/output/onetx-$T$BLUE-$(git -C "$ROOT" rev-parse --short HEAD)$D.$ext"
    cp "$B/arm-none-eabi/firmware.$ext" "$OUT"; ls -la "$OUT"; break
  fi
done
