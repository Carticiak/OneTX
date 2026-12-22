---
name: build-firmware
description: Build flashable OneTX firmware for one radio or all supported radios. Use when asked to build, compile, package or release firmware.
---
1. For one radio, run `tools/onetx/build-fw.sh <target>` (default `tx16smk3`). Allow 10 minutes for a first build; later ones are incremental. Targets are listed in `tools/onetx/env.sh`.
2. For a build the user will flash, commit first so the file name carries a real commit, then use `--clean` and run `tools/onetx/sim.sh test <target>`.
3. For all 27 supported radios, don't build locally. Run the "OneTX firmware" GitHub workflow with `all_radios` ticked.
4. Report the file name in `output/`, the memory totals, and what was and wasn't tested. A successful build is not a tested build.

Flashing is the user's job. For the TX16S MK3: back up models and settings, keep a stock 2.12.6 file for rollback, copy the `.uf2` to the bootloader drive, and bench-test with props off before flying.
