#!/usr/bin/env bash
# Installs everything needed to build OneTX firmware and run the simulator.
# Ubuntu 24.04 (Claude Code cloud sessions, or WSL2 on Windows). Safe to re-run.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
TOOLS="${ONETX_TOOLS:-$HOME/.onetx-tools}"
GCC_DIR="xpack-arm-none-eabi-gcc-14.2.1-1.1"
GCC_URL="https://github.com/xpack-dev-tools/arm-none-eabi-gcc-xpack/releases/download/v14.2.1-1.1/$GCC_DIR-linux-x64.tar.gz"
GCC_SHA="ed8c7d207a85d00da22b90cf80ab3b0b2c7600509afadf6b7149644e9d4790a6"
SDCARD_COMMIT="962438adceacc8caf7d430a6caa85791e5e5efaf"
SUDO=""; [ "$(id -u)" = 0 ] || SUDO="sudo"
mkdir -p "$TOOLS"

PKGS="build-essential cmake ninja-build git gawk file curl python3-pip clang libclang-dev libsdl2-dev libgtest-dev xvfb xdotool imagemagick"
if ! dpkg -s $PKGS >/dev/null 2>&1; then
  $SUDO apt-get update -qq || true   # an unrelated broken third-party source must not stop us
  $SUDO apt-get install -y -qq --no-install-recommends $PKGS >/dev/null
fi

python3 -c "import asciitree, jinja2, PIL, clang.cindex, lz4, elftools, pydantic" 2>/dev/null ||
  python3 -m pip install -q --break-system-packages asciitree jinja2 pillow clang lz4 pyelftools pydantic

if [ ! -x "$TOOLS/$GCC_DIR/bin/arm-none-eabi-gcc" ]; then
  curl -fsSL --retry 3 -o "$TOOLS/gcc.tgz" "$GCC_URL"
  echo "$GCC_SHA  $TOOLS/gcc.tgz" | sha256sum -c --quiet
  tar xzf "$TOOLS/gcc.tgz" -C "$TOOLS" && rm "$TOOLS/gcc.tgz"
fi

if [ "$(git -C "$TOOLS/sdcard" rev-parse HEAD 2>/dev/null)" != "$SDCARD_COMMIT" ]; then
  git init -q "$TOOLS/sdcard"
  git -C "$TOOLS/sdcard" fetch -q --depth 1 https://github.com/EdgeTX/edgetx-sdcard "$SDCARD_COMMIT"
  git -C "$TOOLS/sdcard" checkout -q FETCH_HEAD
fi

git -C "$ROOT" submodule update --init --recursive --depth 1 -q
echo "OneTX build tools ready ($TOOLS)"
