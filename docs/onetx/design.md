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

Corners: cards 18, buttons and menu items 16, small chips 12 to 14, trim thumbs 7. The mockups show squircles; LVGL 8.2 only draws circular corners, so start with those. Custom squircles are optional and last. No shadows, blur or gradients. **No animations or motion effects of any kind.**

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
- Screens narrower than 800 don't fit the left menu; see Side menu for what they have instead.

## Default theme

BurntKermit, after Mission Planner. It's built into the firmware (`burntKermitColors` in `themes/theme_manager.cpp`) as theme 0. "EdgeTX Default" stays as the second built-in theme, and `defaultColors` stays stock because it fills in colours missing from older theme files.

Screens are RGB565, so greys must be multiples of 8 or they pick up a blue or green tint.

Header bars use QM_BG with a SECONDARY2 line under them (`etx_header_bar()`), and their text and icons use QM_FG. The selected tab and EdgeTX button are FOCUS with a QM_BG icon.

Everything on a header bar is a tile (`etx_header_tile()`): QM_FG at 13% over the bar, sized by `HEADER_TILE` with `HEADER_GAP` on every side (52 and 5 on the MK3).

Widget text left at the default PRIMARY2 is swapped for a readable color: QM_FG in the top bar, PRIMARY1 on the main screen, (built-in widgets sit on a card, so a background picture no longer matters). Colors the user picked themselves are kept. Lua widgets get the same swap in the top bar only.

Known gaps:
- Lua widgets on the main screen that draw in PRIMARY2 are dark on dark in BurntKermit.

## Side menu

On 800-wide screens (`SIDE_MENU` in `etx_lv_theme.h`, currently only the TX16S MK3) settings groups list their pages in a card on the left (`PageGroupSideMenu`). Other radios have the same one-line header, with the title as a tile that opens the list of pages by name, and arrows to step through them (`PageGroup::hasPageList()`). Statistics and the monitors keep icon tiles on every radio.

- Pages inside a group must size themselves from `EdgeTxStyles::PAGE_W`, never `LCD_W`. Use `LAYOUT_MENU_SCALED` when a column has to be narrower beside the menu.
- The list shows whole rows only. The arrow pages down and disappears at the end.
- Page up and page down keys still step through the pages.

## Model page

On every radio the Manage Models page looks like a phone's app drawer: tiles across the full width, picture on top and name below, whole rows only, with the same down arrow as other lists.

- The number of tiles follows from the screen size (`tileLayout()`), so new screen sizes need no extra work.
- Labels and sorting are in a panel opened from a button: in the header on landscape screens, at the bottom on portrait ones. The button shows the active filter and is highlighted while models are filtered.
- Everything the old side list did is still there: combining labels, and long press to rename, delete or move a label. Page keys step through "all models" and each label.
- The four stock layouts remain: large tiles, small tiles, columns of names, and a list.

## Settings pages

Settings are rows on rounded cards (`SetupCard`, `SetupLine`, `SetupButtonGroup`): name on the left, value or control on the right, an inset divider between rows, an arrow on rows that open a page. The whole row can be tapped. `ScrollHint` hides rows that would be cut in half and shows the down arrow until the end of the page.

The FOCUS ring goes around the whole row (`RowRing`), also in dialogs. Rows with several fields, such as Date, keep the ring on the field so you can see which one is selected.

`ScrollHint` also shows an up arrow over the top while there is more above. Tapping an arrow continues exactly where the visible part ended (`pageMove()`).

OneTX's own settings (`onetx_settings.h`) are saved in `RADIO/onetx.yml`, never in EdgeTX's `radio.yml`.

The selected row must never be under an arrow: `ScrollHint::revealFocused()` scrolls it into view. A page that overrides `checkEvents()` has to call the base class, or its rings and arrow stop updating.

Disabled controls fade into the card (`PRIMARY2`, 60%). Text being edited is always at full strength.

The filter buttons beside source and switch lists get flatter when there are too many rows for the screen (`MenuToolbar::fitButtons()`).

## Main screen

- Built-in widgets are PRIMARY2 cards (`Widget::isCard()`), inset by PAD_SMALL inside their zone. Zone sizes are unchanged. Lua widgets get the whole zone and no card, because they draw their own background. Controls that scripts create keep stock sizes (`LUA_ELEMENT_HEIGHT`), so compare with stock before changing shared controls.
- Timer: name, time, start value and mode, and a bar for the time left (or used, with "show elapsed"). Smaller cards drop the bar first, then the start value.
- Value: small name, the largest number that fits, and minimum and maximum for telemetry sensors when there's room.
- Gauge: number and bar. Outputs: one rounded bar per channel, as many channels as stock where they fit.
- Trims are thick tracks with grip lines on the thumb, sliders thin tracks with a smaller thumb. On 800-wide screens they are as long as the cards beside them.
- The flight mode name is off by default on new screens (Flight mode in the screen's options). When on, named modes show on a small card between the bottom trims, as in stock.

## Pop-ups

Menus, dialogs and the EdgeTX-button menu are rounded cards over the dimmed page (`etx_popup_card()`, `etx_popup_title()`), with a rounded FOCUS highlight. Single-column lists (`TableField`) look the same everywhere. Menus end on a whole line.

## Full-screen warnings

`FullScreenDialog`: a card with icon, title and details, and buttons along the bottom edge. Warnings keep the whole screen edge in WARNING so they can't be missed; questions and progress use the page background. Portrait screens stack everything in the middle, 320-wide landscape ones put the details under the icon.

The pre-start checklist is a card of rows. The next item to check has the focus ring, later ones are dimmed, and a tap anywhere on the row checks it.
