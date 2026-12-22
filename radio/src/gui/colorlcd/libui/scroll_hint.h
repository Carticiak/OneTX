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
// there is more below. It covers any row that would be cut in half, and a tap
// moves on one page.
class ScrollHint : public ButtonBase
{
 public:
  ScrollHint(Window* parent, Window* body);

#if defined(DEBUG_WINDOWS)
  std::string getName() const override { return "ScrollHint"; }
#endif

  void checkEvents() override;

  // Call after filling the page again
  void pageBuilt(coord_t topInset = 0);

  static LAYOUT_VAL_SCALED(STRIP_H, 20)

 protected:
  Window* body;
  coord_t topInset = 0;
  bool snapping = false;
  bool checked_pad = false;

  void update();
  void pageDown();
  void snap();
  static void onScroll(lv_event_t* e);
};
