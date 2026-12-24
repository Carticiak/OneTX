#!/usr/bin/env bash
# Build the release files for all supported radios:  tools/onetx/release.sh <tag> <official.zip>
#   e.g. tools/onetx/release.sh v2.12.6-onetx-rc1 edgetx-firmware-v2.12.6.zip
# Makes output/release/onetx-firmware-<tag>.zip, laid out like the EdgeTX one: a
# file per radio (named by pack-release.py), fw.json and LICENSE. The radios are those in fw.json.
# The bootloaders come from the official EdgeTX zip. Run it again to continue after a stop.
set -euo pipefail
. "$(dirname "$0")/env.sh"
export EDGETX_VERSION_TAG="${1:?tag}"; ZIP="$(realpath "${2:?official EdgeTX firmware zip}")"
cd "$ROOT"
[ -z "$(git status --porcelain)" ] || { echo "Commit your changes first"; exit 1; }
SHA="$(git rev-parse --short HEAD)"; R="$ROOT/output/release"; S="$R/$EDGETX_VERSION_TAG-$SHA"; mkdir -p "$S" "$R/official"
unzip -qo "$ZIP" -d "$R/official"
for T in $(python3 -c "import json; print(*[t[1][:-1] for t in json.load(open('fw.json'))['targets']])"); do
  ls "$S/$T-$SHA".* >/dev/null 2>&1 && continue
  tools/onetx/build-fw.sh --clean "$T" > "$R/$T.log" 2>&1 || { echo "FAIL $T"; tail -5 "$R/$T.log"; continue; }
  F="$(ls output/onetx-$T-$SHA.*)"; EXT="${F##*.}"
  python3 tools/onetx/stock-bootloader.py "$(ls "$R/official/$T"-*."$EXT")" "$F" "$S/$T-$SHA.$EXT"
  rm -rf "build/fw-$T"
done
N=$(ls "$S" | grep -c -E "\.(bin|uf2)$"); W=$(python3 -c "import json; print(len(json.load(open('fw.json'))['targets']))")
[ "$N" = "$W" ] || { echo "$N of $W radios are ready"; exit 1; }
OUT="$R/onetx-firmware-$EDGETX_VERSION_TAG.zip"; rm -f "$OUT"
python3 tools/onetx/pack-release.py "$S" "$EDGETX_VERSION_TAG" "$OUT"
echo "$OUT"
