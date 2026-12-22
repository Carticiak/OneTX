# OneTX design

Agreed with mockups drawn for the TX16S MK3 (800x480). Pixel values are for that screen; other sizes scale down.

## Colour

Everything maps to an existing theme slot.

| Part | Slot |
|---|---|
| Page background | SECONDARY3 |
| Cards, menu card | PRIMARY2 |
| Body text | PRIMARY1 |
| Values, secondary text | PRIMARY1 mixed 62% over PRIMARY2 |
| Section labels, timer progress bar | SECONDARY1 |
| Dividers, trim and slider tracks | SECONDARY2 |
| Selected menu item, EdgeTX button, trim and slider thumbs | FOCUS |
| Text on the selected menu item, trim grip lines | PRIMARY2 |
| Top bar and page headers | QM_BG, with QM_FG text |
| Logo inside the EdgeTX button | QM_BG |
| Top-bar chips, back button | QM_FG mixed 13% over QM_BG |

Stock uses SECONDARY1 for headers. OneTX uses the quick-menu pair on purpose, so the bar can be dark. Themes that don't define QM_BG/QM_FG fall back as stock does.

## Spacing

- 16: screen edges, between menu and content, inside cards, around the back button
- 12: between cards in a column
- 8: between small items in a row
- 5: around and between the main screen's top-bar slots
- Rows, menu items and main buttons are 52 tall.

## Shape

Corners: cards 18, buttons and menu items 16, small chips 12 to 14, trim thumbs 7. The mockups show squircles; LVGL 8.2 only draws circular corners, so start with those. Custom squircles are optional and last. No shadows, blur, gradients or transparency on pages that update constantly.

## Main screen

- Top bar is a full-width dark band with a 1 px line below. Keep its stock height (62 on the MK3) and the 7 base slots, because Lua widgets and saved models depend on them. Users can widen a widget across several slots, so chips must follow the saved widths.
- The EdgeTX logo stays in the top-left button.
- Widget zones are cards. Lua widgets draw their own content inside, unchanged. All stock layouts remain.
- Trim thumbs keep two grip lines, running across the direction of travel.
- Sliders, the 6-position switch and the flight mode stay.

## Settings pages

- Dark header: back button, small group name, large page title.
- Left menu card listing every page in the group, 1 px inset dividers between items, selected item filled with FOCUS.
- Right side: rounded cards of rows. Label on the left, value and chevron on the right, 1 px inset dividers.
- **Scrolling lists never show a half-cut row.** Show whole rows, then a down chevron. The chevron disappears when the list reaches the end.
- Dense pages (Mixes, Logical Switches, channel monitor) may use tighter rows in the same style.
- 320-wide screens can't fit the left menu. They need a narrow version, which isn't designed yet.

## Default theme

BurntKermit, after Mission Planner. It's built into the firmware (`burntKermitColors` in `themes/theme_manager.cpp`) as theme 0. "EdgeTX Default" stays as the second built-in theme, and `defaultColors` stays stock because it fills in colours missing from older theme files.

Screens are RGB565, so greys must be multiples of 8 or they pick up a blue or green tint.

Known gap: stock headers use SECONDARY1, so they're bright green until the QM_BG/QM_FG change in roadmap stage 1. That change also has to handle text drawn on the bar: built-in and Lua top-bar widgets use PRIMARY2, which is dark in this theme.
