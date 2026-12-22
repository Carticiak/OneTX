---
name: check-ui
description: See the real OneTX interface by running the firmware in the simulator and taking screenshots. Use after any change to colour-screen UI code, before calling it done.
---
1. `tools/onetx/sim.sh build <target>`
2. `tools/onetx/sim.sh run <target> <steps>`, then Read the PNGs it prints. Steps are described at the top of `tools/onetx/sim.sh`.
   - The first run for a target shows two storage warnings and calibration. Get past them with `wait:2 key:Return wait:3 key:Return wait:3 tap:35,30`. Settings persist after that; `sim.sh reset` clears them.
   - On the MK3, `key:m` opens Model Settings, and `tap:35,30` goes back.
3. Compare with `docs/onetx/mockups/` and the rules in `docs/onetx/design.md`.
4. Check touch AND keys: walk the page with arrow keys and Return, and confirm the focused item is obvious.
5. For shared styles or layout constants, repeat on one radio per screen size: `tx16smk3` (800x480), `tx16s` (480x272), `tx15` (480x320), `el18` (320x480), `pa01` (320x240).

The simulator can't show real drawing speed, touch feel or colour. Say so rather than claiming those were checked.
