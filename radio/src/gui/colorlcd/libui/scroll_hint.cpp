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

#include "scroll_hint.h"

#include "etx_lv_theme.h"

// Find the row that crosses the given screen line. Larger objects are cards or
// containers, so look inside those.
static lv_obj_t* findCutRow(lv_obj_t* obj, lv_coord_t y, bool wholeCards)
{
  constexpr coord_t MAX_ROW_H = EdgeTxStyles::UI_ELEMENT_HEIGHT * 2;

  uint32_t count = lv_obj_get_child_cnt(obj);
  for (uint32_t i = 0; i < count; i += 1) {
    auto child = lv_obj_get_child(obj, i);
    if (lv_obj_has_flag(child, LV_OBJ_FLAG_HIDDEN)) continue;
    lv_area_t a;
    lv_obj_get_coords(child, &a);
    if (a.y1 >= y || a.y2 < y) continue;
    if (lv_area_get_height(&a) <= MAX_ROW_H) return child;
    // Don't leave just the top edge or the title of a card showing
    if (wholeCards && a.y1 > y - EdgeTxStyles::UI_ELEMENT_HEIGHT * 3 / 2) return child;
    auto row = findCutRow(child, y, wholeCards);
    if (row) return row;
  }
  return nullptr;
}

ScrollHint::ScrollHint(Window* parent, Window* body) :
    ButtonBase(parent, {body->left(), body->top() + body->height() - STRIP_H, body->width(), STRIP_H},
               [=]() -> uint8_t {
                 pageDown();
                 return 0;
               },
               window_create),
    body(body)
{
  setWindowFlag(NO_FOCUS);
  etx_solid_bg(lvobj, COLOR_THEME_SECONDARY3_INDEX);

  auto arrow = etx_label_create(lvobj);
  etx_txt_color(arrow, COLOR_THEME_PRIMARY1_INDEX);
  lv_label_set_text(arrow, LV_SYMBOL_DOWN);
  lv_obj_align(arrow, LV_ALIGN_BOTTOM_MID, 0, 0);

  lv_obj_add_event_cb(body->getLvObj(), onScroll, LV_EVENT_SCROLL, this);
  lv_obj_add_event_cb(body->getLvObj(), onScroll, LV_EVENT_SCROLL_END, this);
  hide();
}

void ScrollHint::pageBuilt(coord_t inset)
{
  topInset = inset;
  checked_pad = false;
}

void ScrollHint::checkEvents()
{
  if (!checked_pad && !body->deleted()) {
    checked_pad = true;
    // Only pages that scroll: others may fill the space exactly
    auto obj = body->getLvObj();
    if (lv_obj_get_scroll_bottom(obj) > 0 && lv_obj_get_style_pad_bottom(obj, LV_PART_MAIN) < STRIP_H)
      body->padBottom(STRIP_H);
  }
  update();
  ButtonBase::checkEvents();
}

void ScrollHint::update()
{
  if (deleted() || body->deleted()) return;

  auto obj = body->getLvObj();
  bool more = lv_obj_get_scroll_bottom(obj) > STRIP_H;
  if (more) {
    lv_area_t a;
    lv_obj_get_coords(obj, &a);
    coord_t h = STRIP_H;
    auto row = findCutRow(obj, a.y2 - STRIP_H + 1, true);
    if (row) {
      lv_area_t r;
      lv_obj_get_coords(row, &r);
      h = a.y2 - r.y1 + 1;
    }
    if (h != height()) {
      setTop(body->top() + body->height() - h);
      setHeight(h);
    }
  }
  show(more);
}

void ScrollHint::pageDown()
{
  // The covered row comes next
  lv_obj_scroll_by_bounded(body->getLvObj(), 0, -(body->height() - height() - topInset), LV_ANIM_OFF);
  snap();
  update();
}

// Line up the top of the page with a row
void ScrollHint::snap()
{
  if (snapping) return;
  auto obj = body->getLvObj();
  if (lv_obj_get_scroll_y(obj) <= 0 || lv_obj_get_scroll_bottom(obj) <= 0) return;

  lv_area_t a;
  lv_obj_get_coords(obj, &a);
  auto y = a.y1 + topInset + PAD_TINY;
  auto row = findCutRow(obj, y, false);
  if (!row) return;
  lv_area_t r;
  lv_obj_get_coords(row, &r);
  coord_t up = y - r.y1, down = r.y2 + 1 - y;

  snapping = true;
  lv_obj_scroll_by_bounded(obj, 0, up <= down ? up : -down, LV_ANIM_OFF);
  snapping = false;
}

void ScrollHint::onScroll(lv_event_t* e)
{
  auto self = (ScrollHint*)lv_event_get_user_data(e);
  if (self->deleted() || lv_event_get_target(e) != self->body->getLvObj()) return;
  if (lv_event_get_code(e) == LV_EVENT_SCROLL_END) self->snap();
  self->update();
}
