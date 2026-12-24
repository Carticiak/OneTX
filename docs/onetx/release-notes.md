# OneTX v2.12.6-onetx-rc1

OneTX is EdgeTX 2.12.6 with a tidier interface. This is the first test release. It's an unofficial fork, not made or supported by the EdgeTX team, so please don't report OneTX problems to them.

> [!WARNING]
> This is a pre-release for testers. It has been flown on one radio, a RadioMaster TX16S MK3. On all other radios it has only been built, or tried in a simulator: nobody has run it on the real thing yet. Expect bugs, and don't make your only radio the test radio.

> [!NOTE]
> Back up your models and radio settings before you install. Afterwards, bench-test every model with the propellers off before you fly it.

## Download

Download `onetx-firmware-v2.12.6-onetx-rc1.zip` below and unzip it. It holds one file per radio, with the radio's name in the file name. Use only the file for your exact radio.

| Brand | Radio | File |
|---|---|---|
| Fatfish | F16 | `Fatfish-F16-OneTX-rc1.bin` |
| Flysky | EL18 | `Flysky-EL18-OneTX-rc1.bin` |
| | NB4+ | `Flysky-NB4-Plus-OneTX-rc1.bin` |
| | NV14 | `Flysky-NV14-OneTX-rc1.bin` |
| | PL18 | `Flysky-PL18-OneTX-rc1.bin` |
| | PL18EV | `Flysky-PL18EV-OneTX-rc1.bin` |
| | PL18U | `Flysky-PL18U-OneTX-rc1.bin` |
| | ST16 | `Flysky-ST16-OneTX-rc1.uf2` |
| FrSky | Horus X10 | `FrSky-Horus-X10-OneTX-rc1.bin` |
| | Horus X10 Express | `FrSky-Horus-X10-Express-OneTX-rc1.bin` |
| | Horus X12s | `FrSky-Horus-X12s-OneTX-rc1.bin` |
| HelloRadioSky | V15 | `HelloRadioSky-V15-OneTX-rc1.uf2` |
| | V16 | `HelloRadioSky-V16-OneTX-rc1.bin` |
| iFlight | Commando 14 | `iFlight-Commando-14-OneTX-rc1.uf2` |
| Jumper | T15 | `Jumper-T15-OneTX-rc1.bin` |
| | T15 H7 | `Jumper-T15-H7-OneTX-rc1.uf2` |
| | T15 Pro | `Jumper-T15-Pro-OneTX-rc1.uf2` |
| | T16 | `Jumper-T16-OneTX-rc1.bin` |
| | T18 | `Jumper-T18-OneTX-rc1.bin` |
| | T18 H7 | `Jumper-T18-H7-OneTX-rc1.uf2` |
| | T22 | `Jumper-T22-OneTX-rc1.uf2` |
| RadioMaster | GX10 | `RadioMaster-GX10-OneTX-rc1.uf2` |
| | GX15 | `RadioMaster-GX15-OneTX-rc1.uf2` |
| | TX15 | `RadioMaster-TX15-OneTX-rc1.uf2` |
| | TX16S (also MKII) | `RadioMaster-TX16S-OneTX-rc1.bin` |
| | TX16S MK3 | `RadioMaster-TX16S-MK3-OneTX-rc1.uf2` |
| Senduwing | H17 | `Senduwing-H17-OneTX-rc1.uf2` |

**If your radio isn't in this list, don't install OneTX on it.** Black-and-white radios, and the Flysky PA01 and HelloRadioSky V12, aren't supported. Please stay on [EdgeTX](https://edgetx.org).

## Instructions for testers

### 1. Before you start

1. Update to **EdgeTX 2.12.6** first, with its SD card files, and check that your radio works. OneTX uses the same SD card files.
2. Connect the radio by USB, choose **USB Storage**, and copy the **whole SD card** to your computer. This is your way back.
3. Download the [official EdgeTX 2.12.6 firmware](https://github.com/EdgeTX/edgetx/releases/tag/v2.12.6) too, and keep the file for your radio.
4. Charge the radio.

### 2. Install

**If your file ends in `.uf2`:**

1. With the radio off, hold both horizontal trims inward and press the power button. If that doesn't open the bootloader, see [the list for each radio](https://manual.edgetx.org/edgetx-how-to/access-dfu-and-bootloader-mode).
2. Connect it to the computer with a USB-A to USB-C cable. USB-C to USB-C cables may not work.
3. Copy the OneTX file for your radio to the **EDGETX_UF2** drive. The radio shows the progress. Don't unplug it.
4. When it's done, eject the drive. The radio restarts by itself.

**If your file ends in `.bin`:**

1. Copy the OneTX file for your radio to the **FIRMWARE** folder on the SD card.
2. Turn the radio off. Hold both horizontal trims inward and press the power button. If that doesn't open the bootloader, see [the list for each radio](https://manual.edgetx.org/edgetx-how-to/access-dfu-and-bootloader-mode).
3. Choose **Write Firmware**, pick the file, and hold ENTER to write it.
4. Choose **Exit**. The radio restarts.

You don't need to flash the bootloader: the files contain the official EdgeTX 2.12.6 one. OneTX isn't in EdgeTX Buddy or Companion's download list, so use the files from this page.

### 3. Check that it's safe (propellers off)

Do this for every model you plan to fly:

- [ ] SYS > About EdgeTX shows `v2.12.6-onetx-rc1`
- [ ] Your models are all there, with the right names and settings
- [ ] Every channel moves the right way, with the right travel, in the channel monitor and on the model
- [ ] Every switch, pot, slider and trim does what it did before
- [ ] Flight modes, arming and throttle cut work
- [ ] Failsafe: turn the radio off with the model on, and check what it does
- [ ] Telemetry, alarms and voice callouts work
- [ ] The radio turns off normally, and starts again with the same model

Stop and go back to EdgeTX if anything here is wrong. For the first flight, pick a simple model you don't mind losing, and do a range check first.

### 4. Try the interface

- Scroll through long pages with the wheel, the arrows and your finger. Look for cut-off text, jumps and flicker.
- Open the pages you use most, change something, and check that it's saved after a restart.
- Try your own theme, your widgets and your Lua scripts.
- Try "No Keys" on a switch, and the Status LED page if your radio has it.
- Connect USB, open the SD card, and copy a file.

### 5. Report what you find

Open an [issue](https://github.com/Carticiak/OneTX/issues), also if everything worked: for most radios you'd be the first. Please include:

- your exact radio
- the full name of the file you installed
- what you did, what happened, and what you expected
- a photo or short video
- whether official EdgeTX 2.12.6 does the same
- the model file from the `MODELS` folder, if it's about one model (remove anything private, such as a registration ID)

### 6. Go back to EdgeTX

Install the official EdgeTX 2.12.6 file in the same way as in step 2. Your models stay on the SD card. If something looks wrong, copy your backup back.

EdgeTX 2.12 shows a "No Keys" function as a "No Touch" that is switched off, and it ignores the Status LED settings.

## Changes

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

## Known limitations and issues

- Lua widgets on the main screen that use the theme's default text colour can be hard to read in BurntKermit.
- The "About" page and the start-up screen still say EdgeTX.
- Lua tools that draw their own pages keep their EdgeTX look.

## Installation guide

The steps above are a short version of the [EdgeTX manual](https://manual.edgetx.org/installing-and-updating-edgetx).

## Thanks

OneTX is built on the work of the [EdgeTX contributors](https://github.com/EdgeTX/edgetx/graphs/contributors), and is under the same GPL v2 license. The source of this release is in this repository.
