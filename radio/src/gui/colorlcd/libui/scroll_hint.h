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

#include <vector>

#include "button.h"

// Strip with a down arrow over the bottom of a scrolling page, shown while
// there is more below, and one with an up arrow over the top while there is
// more above. A tap moves one page.
//
// The page only stops where a row starts right below the up arrow, so rows are
// always at the same height and never cut in half. The space that is left over
// is always at the bottom.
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
  // Position on the page, bottom not included
  struct Row {
    coord_t top;
    coord_t bottom;
    bool focusable;
    coord_t edge;  // top of the card, if it is the first row on it
  };

  Window* body;
  ButtonBase* upStrip = nullptr;
  std::vector<Row> rows;
  bool floating;
  bool moving = false;    // scrolled from here
  bool dragged = false;   // scrolled by a finger
  bool dropped = false;   // the finger has just let go
  coord_t topInset = 0;
  coord_t position = 0;   // where the page is meant to be
  coord_t length = -1;    // of the page, when the rows were collected
  coord_t basePad = -1;   // bottom padding of the page itself
  coord_t extraPad = 0;
  uint8_t age = 0;
  lv_obj_t* lastFocused = nullptr;
  uint16_t lastRow = 0;

  void collect();
  void addRows(lv_obj_t* obj, coord_t offset);
  void addLines(lv_obj_t* label, coord_t top);
  void updatePadding();
  void settle();
  void moveTo(coord_t y);
  void update();
  void pageDown();
  void pageUp();
  void place(Window* strip, coord_t y, coord_t h);

  coord_t height() const { return lv_obj_get_height(body->getLvObj()); }
  coord_t scrollY() const { return lv_obj_get_scroll_y(body->getLvObj()); }
  coord_t maxScroll() const;
  coord_t firstLine() const { return topInset + STRIP_H; }
  coord_t lastLine(coord_t y) const { return y + height() - (y < maxScroll() ? STRIP_H : 0); }
  coord_t stop(int row) const;
  int nearest(coord_t y) const;
  bool selectionMoved() const;
  int focusedRow() const;
  int bringIntoView(int first, int row) const;
  static void onScroll(lv_event_t* e);
  static void onDraw(lv_event_t* e);
};
