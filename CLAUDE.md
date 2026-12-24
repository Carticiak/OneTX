# OneTX

EdgeTX with a custom interface: tidy like Ethos, soft like Samsung's One UI. The first radio is the RadioMaster TX16S MK3; the goal is all 27 colour touchscreen radios EdgeTX supports. Black-and-white and non-touch radios (including Flysky PA01 and HelloRadioSky V12) are not supported: don't build or release them. Their source stays in the tree so upstream updates merge cleanly. The list is in `tools/onetx/env.sh`; keep `fw.json`, `onetx_fw.yml` and `docs/onetx/release-notes.md` matching it.

The look is specified in `docs/onetx/design.md`, with pictures in `docs/onetx/mockups/`. Read it before UI work. The work plan is in `docs/onetx/roadmap.md`.

## Hard rules

- **Base is EdgeTX v2.12.6.** Never merge `main` or `3.0`. Upstream fixes come only from the `2.12` branch.
- **Keep `VERSION_MAJOR` at "2"** in `CMakeLists.txt`. The source still contains the unfinished 3.0 interface behind `#if VERSION_MAJOR == 2 ... #else`. UI work goes in the `== 2` side.
- **Keep every existing feature.** Change how things are drawn, never what exists: no removing or merging pages, settings, options, layouts or widget slots.
- **Don't touch saved data.** No changes to model/radio data structures, YAML storage or the number of top-bar slots. Existing models and Companion must keep working.
- **Don't touch flight code** (mixer, RF modules, telemetry, failsafe, input reading, boot) for a UI change. If a change seems to need it, stop and ask.
- Fixes taken from newer EdgeTX versions are the exception, when the user asks for them. Cherry-pick with `-x`, keep them in separate commits, and list them in the release notes.
- **Never save a special function EdgeTX 2.12 doesn't know**: it loads as "override channel 1". See `FUNC_DISABLE_KEYS` in `yaml_datastructs_funcs.cpp`.
- **Colours come only from the existing theme slots.** No fixed colours and no new slots, so every EdgeTX theme keeps working.
- **Font stays Roboto.** Don't regenerate fonts.
- Touch and key/scroll-wheel navigation must both work on every page. Touch is optional hardware on some supported radios.

## Building and checking

    tools/onetx/setup.sh                      # install tools (cloud sessions do this automatically)
    tools/onetx/build-fw.sh tx16smk3          # flashable firmware -> output/
    tools/onetx/build-fw.sh --blue tx16smk3   # same, with a blue power button instead of green
    tools/onetx/stock-bootloader.py official.uf2 onetx.uf2 out.uf2   # keep the official bootloader (UF2 radios); do this for files people flash
    tools/onetx/sim.sh build tx16smk3         # simulator
    tools/onetx/sim.sh run tx16smk3 key:m shot:model-setup
    tools/onetx/sim.sh test tx16smk3          # unit tests

First builds take several minutes, so use a 10-minute command timeout. Needs Ubuntu 24.04; on Windows use a cloud session or WSL2.

A UI change is done when the simulator screenshots have been looked at, the unit tests pass, and firmware builds for `tx16smk3`. Say what was checked in the simulator versus on a real radio.

## Where things are

- `radio/src/gui/colorlcd/libui/etx_lv_theme.{h,cpp}`: shared sizes, padding, corner radius and styles. `LAYOUT_SCALE` does the per-screen scaling (800-wide screens are 1.375x). Prefer changes here over editing pages.
- `radio/src/gui/colorlcd/setup_menus/`: page headers and menu structure
- `radio/src/gui/colorlcd/model/`, `radio/`: settings pages
- `radio/src/gui/colorlcd/mainview/`: top bar, trims, sliders, widget zones
- `radio/src/gui/colorlcd/themes/`: theme loading and the default colours

## Git

- Work on a branch from `onetx`, one topic per branch. Keep changes to upstream files small so 2.12.x updates merge cleanly.
- The project is GPLv2: keep upstream copyright headers, and publish source with any firmware release.
- Make release files with `tools/onetx/release.sh <tag> <official EdgeTX zip>`, from a pushed commit. The release text is `docs/onetx/release-notes.md`.
- Don't present builds as official EdgeTX releases.
