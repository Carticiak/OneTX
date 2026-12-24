#!/usr/bin/env bash
# Build and drive the simulator without a display.
#   tools/onetx/sim.sh build [target]
#   tools/onetx/sim.sh run   [target] step...
#   tools/onetx/sim.sh test  [target]          (unit tests)
#   tools/onetx/sim.sh reset [target]          (forget the simulated radio's settings)
# Steps, in screen pixels:  tap:X,Y  hold:X,Y  drag:X1,Y1,X2,Y2  key:NAME  wheel:N (negative: back)  wait:SECONDS  shot:NAME
#   Keys are X11 names: Return (ENTER), Escape (RTN), m (MDL), s (SYS), t (TELE), Prior/Next (PAGE)
# Screenshots land in output/shots/<target>/NAME.png at the radio's real resolution.
set -euo pipefail
. "$(dirname "$0")/env.sh"
CMD="${1:?build, run, test or reset}"; shift
T="${1:-tx16smk3}"; [ $# -gt 0 ] && shift
SIZE="$(screen_size "$T")"; W=${SIZE%x*}; H=${SIZE#*x}
B="$ROOT/build/simu-$T"; SD="$ROOT/build/simu-sd-$T"

configure() {
  [ -f "$B/CMakeCache.txt" ] && return
  BUILD_OPTIONS=""; get_target_build_options "$T"; mkdir -p "$B"
  (cd "$ROOT" && cmake --preset simu -B "$B" $BUILD_OPTIONS -DCMAKE_BUILD_TYPE=Debug -DDISABLE_COMPANION=ON) > "$B/configure.log" 2>&1 || { tail -30 "$B/configure.log"; rm -f "$B/CMakeCache.txt"; exit 1; }
}
make_target() { cmake --build "$B" --target "$1" > "$B/build.log" 2>&1 || { grep -nE "error|Killed" "$B/build.log" | head -30; echo "Full log: $B/build.log"; exit 1; }; }

case "$CMD" in
  build) configure; make_target simu; echo "Built $B/simu" ;;
  test)  configure; make_target gtests-radio; (cd "$B" && ./gtests-radio | tail -15) ;;
  reset) rm -rf "$SD" ;;
  run)
    [ -x "$B/simu" ] || { echo "Run '$0 build $T' first"; exit 1; }
    if [ ! -d "$SD" ]; then
      mkdir -p "$SD"; for d in global color "c$SIZE"; do cp -rL "$TOOLS/sdcard/sdcard/$d/." "$SD/"; done
      [ -d "$ROOT/sdcard/onetx" ] && cp -r "$ROOT/sdcard/onetx/." "$SD/"
    fi
    SHOTS="$ROOT/output/shots/$T"; mkdir -p "$SHOTS"
    WW=$((W + 200)); [ $WW -lt 900 ] && WW=900
    WH=$((H + 144)); [ $WH -lt 400 ] && WH=400
    export W H SHOTS B SD WW WH SDL_AUDIODRIVER=dummy LIBGL_ALWAYS_SOFTWARE=1
    exec xvfb-run -a -s "-screen 0 ${WW}x${WH}x24" "$ROOT/tools/onetx/sim-drive.sh" "$@" ;;
  *) echo "Unknown command: $CMD"; exit 1 ;;
esac
