/*
 * Copyright (C) OneTX
 *
 * License GPLv2: http://www.gnu.org/licenses/gpl-2.0.html
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#pragma once

#include "button.h"

// Strip with a down arrow over the bottom of a scrolling page, shown while
// there is more below, and one with an up arrow over the top while there is
// more above. They cover any row that would be cut in half, and a tap moves
// one page.
class ScrollHint : public ButtonBase
{
 public:
  // floating: over a body that is placed and sized by a layout
  ScrollHint(Window* parent, Window* body, bool floating = false,
             LcdColorIndex bgColor = COLOR_THEME_SECONDARY3_INDEX);

#if defined(DEBUG_WINDOWS)
  std::string getName() const override { return "ScrollHint"; }
#endif

  void checkEvents() override;

  // Take both arrows off a page that doesn't want them
  void remove();

  // Call after filling the page again
  void pageBuilt(coord_t topInset = 0);

  static LAYOUT_VAL_SCALED(STRIP_H, 20)

  // For a tall row that must not be cut
  static constexpr lv_obj_flag_t WHOLE_ROW = LV_OBJ_FLAG_USER_1;

 protected:
  Window* body;
  ButtonBase* upStrip = nullptr;
  coord_t topInset = 0;
  bool snapping = false;
  bool checked_pad = false;
  bool floating;
  lv_obj_t* lastFocused = nullptr;
  uint16_t lastRow = 0;

  void update();
  void pageDown();
  void pageUp();
  void pageMove(bool up);
  void place(Window* strip, coord_t y, coord_t h);
  coord_t topLine() const;
  void snap();
  bool focusedRow(lv_area_t* a);
  void revealFocused();
  coord_t bodyHeight() const { return lv_obj_get_height(body->getLvObj()); }
  static void onScroll(lv_event_t* e);
};
