# Sourced by the other scripts.
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
TOOLS="${ONETX_TOOLS:-$HOME/.onetx-tools}"
export PATH="$TOOLS/xpack-arm-none-eabi-gcc-14.2.1-1.1/bin:$PATH"

# Each compiler job can need ~2 GB, so limit by memory as well as cores.
_mem=$(awk '/MemTotal/ {print int($2/1024/1024/2)}' /proc/meminfo)
_jobs=$(nproc); [ "$_mem" -lt "$_jobs" ] && _jobs=$_mem; [ "$_jobs" -lt 1 ] && _jobs=1
export CMAKE_BUILD_PARALLEL_LEVEL="${CMAKE_BUILD_PARALLEL_LEVEL:-$_jobs}"

# The 27 supported radios (colour touchscreens), by screen size.
C800x480="tx16smk3"
C480x272="tx16s t16 t18 t18h7 x10 x10express x12s f16 v15 v16 c14 h17"
C480x320="tx15 gx15 t15 t15h7 t15pro t22 pl18 pl18ev pl18u st16"
C320x480="nv14 el18 nb4p"
C320x240="gx10"
screen_size() {
  local s v; for s in 800x480 480x272 480x320 320x480 320x240; do
    v="C$s"; case " ${!v} " in *" $1 "*) echo "$s"; return;; esac
  done
  echo "OneTX does not support this radio: $1 (colour touchscreen radios only)" >&2; return 1
}
. "$ROOT/tools/build-common.sh"
