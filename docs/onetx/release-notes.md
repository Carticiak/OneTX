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
- Long pages end on a whole row, with an arrow at the bottom when there's more below and one at the top when there's more above. Tap an arrow to move a page.
- TX16S MK3: "Large menu text" in Radio Settings makes the page names on the left as large as the text on the pages.
- Main screen: built-in widgets are cards. Timers have a bar for the time left, and telemetry values show their minimum and maximum when there's room. Trims and sliders are plain tracks. New screens leave out the flight mode name; turn it on in the screen's options.
- Lua scripts see the same control sizes, zones on the main screen and dialog sizes as in EdgeTX.
- Pop-up menus, dialogs and lists are rounded.
- Warning screens are redrawn as cards, still with a red edge around the whole screen.
- Pre-start checklist: readable in dark themes, larger tick boxes, and you can tap the whole line.
- Fixed widgets sometimes being partly drawn after startup or a model change.
- Disabled options are dimmed instead of pale, so they no longer stand out in dark themes.
- Fixed two EdgeTX crashes: a quick key set to Model Notes on a model with no notes, and one set to a screen the model doesn't have.
- Rounder corners, taller controls and centred text in fields and lists.

### Known issues

- Lua widgets on the main screen that use the theme's default text colour can be hard to read in BurntKermit.

### Before you install

Back up your models and radio settings, and keep a copy of your current firmware. Afterwards, bench-test every model with the propellers off before flying.
