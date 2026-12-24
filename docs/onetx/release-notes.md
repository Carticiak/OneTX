# OneTX release notes

## First release (draft)

OneTX is an unofficial fork of EdgeTX 2.12.6 with a tidier interface. It isn't made or supported by the EdgeTX team.

### Supported radios

OneTX supports colour touchscreen radios only. If your radio isn't in this list, don't install OneTX on it.

- **Fatfish:** F16
- **Flysky:** EL18, NB4+, NV14, PL18, PL18EV, PL18U, ST16
- **FrSky:** Horus X10, Horus X10 Express, Horus X12s
- **HelloRadioSky:** V15, V16
- **iFlight:** Commando 14
- **Jumper:** T15, T15 H7, T15 Pro, T16, T18, T18 H7, T22
- **RadioMaster:** GX10, GX15, TX15, TX16S, TX16S MK3
- **Senduwing:** H17

### Unsupported radios

These work with EdgeTX 2.12.6, but there is no OneTX firmware for them. Please stay on [EdgeTX](https://edgetx.org).

Colour screen, no touchscreen: Flysky PA01, HelloRadioSky V12.

Black-and-white screen:

- **FrSky:** QX7 Access, X9D Plus 2019, X9E, X9E Hall
- **HelloRadioSky:** V14, V14LCD
- **iFlight:** Commando 8
- **Jumper:** Bumblebee, T12 MAX, T14, T20, T20 V2, T-Pro S, T-Pro V2
- **RadioMaster:** Boxer, GX12, MT12, Pocket, TX12MK2, Zorro

### What's new

- BurntKermit is the default theme. It has a plain dark background; to use a picture, put `background_800x480.png` (your screen's size) in `THEMES/BurntKermit` on the SD card. EdgeTX Default is still built in, and other EdgeTX themes still work.
- Header bars are dark and follow the theme, with a line separating them from the page.
- Default widget text changes colour to stay readable on the theme behind it. Colours you chose yourself are kept.
- The top bar, settings tabs and page headers use evenly spaced rounded tiles, with a back arrow on settings pages. Value and Timer widgets are centred in their tile, and Value's "Left" alignment shows as centred there.
- TX16S MK3: settings pages are listed by name in a menu on the left instead of a row of icons.
- Other radios: tap the page title to pick a settings page by name, or use the arrows beside it. This replaces the row of icons and leaves more room for the page.
- Manage Models shows the models across the full width, like the app drawer of a phone. Labels and sorting are behind a Labels button.
- Settings are grouped on rounded cards, with the current value on the right of each row. Tap anywhere on a row to change it. The selected row has a ring around the whole row.
- Long pages always stop on whole rows, with the first row at the same height and round corners on every card, and have an arrow at the bottom when there's more below and one at the top when there's more above. Tap an arrow to move a page. Every scrolling list works this way except drop-down menus.
- TX16S MK3: "Large menu text" in Radio Settings makes the page names on the left as large as the text on the pages.
- Main screen: built-in widgets are cards. Timers have a bar for the time left, and telemetry values show their minimum and maximum when there's room. Trims and sliders are plain tracks. New screens leave out the flight mode name; turn it on in the screen's options.
- Lua scripts see the same control sizes, zones on the main screen and dialog sizes as in EdgeTX.
- Pop-up menus, dialogs and lists are rounded.
- Warning screens are redrawn as cards, still with a red edge around the whole screen.
- Pre-start checklist: readable in dark themes, larger tick boxes, and you can tap the whole line.
- Fixed widgets sometimes being partly drawn after startup or a model change.
- Disabled options are dimmed instead of pale, so they no longer stand out in dark themes.
- Rounder corners, taller controls and centred text in fields and lists.

- Colour-LED radios: "Status LED" in Radio Settings sets the colours of the power button light, and its brightness on most H7 radios.
- "No Keys" special function: a switch that locks the keys.
- Deleting an input or mix line asks first.
- Holding a top bar widget opens its settings.
- Moving a trim wakes the backlight like the sticks do, not like a key.
- ELRS/Crossfire: several flight batteries show up as separate sensors, if the receiver sends them.

### Fixes from newer EdgeTX versions

These aren't in EdgeTX 2.12.6. The number is the EdgeTX pull request.

- The radio could lock up, with only the sticks still working, when a demanding model kept the mixer too busy (#8285, with #8295).
- The flight mode is settled before the first outputs are sent (#8168).
- If the radio settings can't be read, the current model is no longer replaced by a blank one (#8189).
- A missing failsafe on the external module is reported when the internal module is a MULTI (#8281).
- Instant trim works for sticks that feed inputs with different trim settings (#7151).
- Text and number fields no longer read past the end of their text (#8264).
- FrSky PXX1 and PXX2 telemetry requests from Lua scripts (#8203, #8210).
- USB joystick after creating a model (#8247), and keys sent twice to some Lua tools (#8179).

### Known issues

- Lua widgets on the main screen that use the theme's default text colour can be hard to read in BurntKermit.

### Going back to EdgeTX 2.12

EdgeTX 2.12 shows a "No Keys" function as a "No Touch" that is switched off. It ignores the Status LED settings.

### Before you install

Back up your models and radio settings, and keep a copy of your current firmware. Afterwards, bench-test every model with the propellers off before flying.
