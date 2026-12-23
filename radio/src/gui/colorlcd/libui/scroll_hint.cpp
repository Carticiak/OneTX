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

static bool hasFocusAbove(lv_obj_t* obj, lv_coord_t y)
{
  auto focused = lv_group_get_focused(lv_group_get_default());
  for (auto o = focused; o; o = lv_obj_get_parent(o)) {
    if (o != obj) continue;
    lv_area_t f;
    lv_obj_get_coords(focused, &f);
    return f.y2 < y;
  }
  return false;
}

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
    // Don't leave just the top edge or the title of a card showing, unless its
    // first row is the selected one
    if (wholeCards && a.y1 > y - EdgeTxStyles::UI_ELEMENT_HEIGHT * 3 / 2 &&
        !hasFocusAbove(child, y)) return child;
    auto row = findCutRow(child, y, wholeCards);
    if (row) return row;
  }
  return nullptr;
}

// Top of everything that crosses the given line. Rows without a tile of their
// own have a label and controls that start at different heights.
static coord_t cutTop(lv_obj_t* obj, lv_coord_t y, bool wholeCards)
{
  while (auto row = findCutRow(obj, y, wholeCards)) {
    lv_area_t r;
    lv_obj_get_coords(row, &r);
    y = r.y1;
  }
  return y;
}

ScrollHint::ScrollHint(Window* parent, Window* body, bool floating) :
    ButtonBase(parent, {body->left(), body->top() + body->height() - STRIP_H, body->width(), STRIP_H},
               [=]() -> uint8_t {
                 pageDown();
                 return 0;
               },
               window_create),
    body(body), floating(floating)
{
  if (floating) lv_obj_add_flag(lvobj, LV_OBJ_FLAG_FLOATING);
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
  if (!body->deleted()) revealFocused();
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
    coord_t h = a.y2 - cutTop(obj, a.y2 - STRIP_H + 1, true) + 1;
    if (floating) {
      lv_area_t p;
      auto parentObj = lv_obj_get_parent(lvobj);
      lv_obj_get_coords(parentObj, &p);
      setRect({(coord_t)(a.x1 - p.x1 - lv_obj_get_style_pad_left(parentObj, LV_PART_MAIN)),
               (coord_t)(a.y2 + 1 - h - p.y1 - lv_obj_get_style_pad_top(parentObj, LV_PART_MAIN)),
               lv_area_get_width(&a), h});
    } else if (h != height()) {
      setTop(body->top() + body->height() - h);
      setHeight(h);
    }
  }
  show(more);
}

void ScrollHint::pageDown()
{
  // The covered row comes next
  lv_obj_scroll_by_bounded(body->getLvObj(), 0, -(bodyHeight() - height() - topInset), LV_ANIM_OFF);
  snap();
  update();
}

// Area of the row that holds the selected field, if that is on this page
bool ScrollHint::focusedRow(lv_area_t* a)
{
  auto obj = body->getLvObj();
  lv_obj_t* row = nullptr;
  bool rowDone = false;
  for (auto o = lv_group_get_focused(lv_group_get_default()); o; o = lv_obj_get_parent(o)) {
    if (o == obj) {
      if (row) lv_obj_get_coords(row, a);
      return row != nullptr;
    }
    if (row && lv_obj_get_height(o) > EdgeTxStyles::UI_ELEMENT_HEIGHT * 2) rowDone = true;
    if (!rowDone) row = o;
  }
  return false;
}

// LVGL scrolls until the field itself is in view, but the arrow covers the
// whole row if the edge of it is below the line
void ScrollHint::revealFocused()
{
  auto focused = lv_group_get_focused(lv_group_get_default());
  if (focused == lastFocused) return;
  lastFocused = focused;

  auto obj = body->getLvObj();
  lv_area_t a, f;
  if (lv_obj_get_scroll_bottom(obj) <= STRIP_H || !focusedRow(&f)) return;
  lv_obj_get_coords(obj, &a);
  coord_t below = f.y2 - (a.y2 - STRIP_H);
  if (below <= 0 || lv_area_get_height(&f) > bodyHeight() - STRIP_H - topInset) return;
  lv_obj_scroll_by_bounded(obj, 0, -below, LV_ANIM_OFF);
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

  // Moving down must not push the selected field under the arrow
  bool moveDown = up <= down;
  lv_area_t f;
  if (focusedRow(&f)) {
    if (f.y1 < a.y2 && f.y2 + up > a.y2 - STRIP_H) moveDown = false;
    if (f.y2 > a.y1 && f.y1 - down < a.y1 + topInset) moveDown = true;
  }

  // A nudge near the end must not trigger the jump to the end
  snapping = true;
  bool noJump = body->isNoForcedScroll();
  body->setNoForcedScroll(true);
  lv_obj_scroll_by_bounded(obj, 0, moveDown ? up : -down, LV_ANIM_OFF);
  body->setNoForcedScroll(noJump);
  snapping = false;
}

void ScrollHint::onScroll(lv_event_t* e)
{
  auto self = (ScrollHint*)lv_event_get_user_data(e);
  if (self->deleted() || lv_event_get_target(e) != self->body->getLvObj()) return;
  if (lv_event_get_code(e) == LV_EVENT_SCROLL_END) self->snap();
  self->update();
}
