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
    if (lv_area_get_height(&a) <= MAX_ROW_H || lv_obj_has_flag(child, ScrollHint::WHOLE_ROW)) return child;
    // Don't leave just the top edge or the title of a card showing, unless its
    // first row is the selected one
    if (wholeCards && a.y1 > y - EdgeTxStyles::UI_ELEMENT_HEIGHT * 3 / 2 &&
        !hasFocusAbove(child, y)) return child;
    auto row = findCutRow(child, y, wholeCards);
    if (row) return row;
  }
  return nullptr;
}

static bool isTable(lv_obj_t* obj) { return lv_obj_has_class(obj, &lv_table_class); }

// Area of a row of a table, on the screen
static void tableRowArea(lv_obj_t* obj, uint16_t row, lv_area_t* r)
{
  auto table = (lv_table_t*)obj;
  lv_obj_get_coords(obj, r);
  coord_t y = r->y1 + lv_obj_get_style_border_width(obj, LV_PART_MAIN) +
              lv_obj_get_style_pad_top(obj, LV_PART_MAIN) - lv_obj_get_scroll_y(obj);
  for (uint16_t i = 0; i < row; i += 1) y += table->row_h[i];
  r->y1 = y;
  r->y2 = y + table->row_h[row] - 1;
}

// Text that fills a page: find the line of text
static bool findCutLine(lv_obj_t* obj, lv_coord_t y, lv_area_t* r)
{
  uint32_t count = lv_obj_get_child_cnt(obj);
  for (uint32_t i = 0; i < count; i += 1) {
    auto child = lv_obj_get_child(obj, i);
    if (lv_obj_has_flag(child, LV_OBJ_FLAG_HIDDEN)) continue;
    lv_obj_get_coords(child, r);
    if (r->y1 >= y || r->y2 < y) continue;
    if (!lv_obj_has_class(child, &lv_label_class)) return findCutLine(child, y, r);
    coord_t lineH = lv_font_get_line_height(lv_obj_get_style_text_font(child, LV_PART_MAIN)) +
                    lv_obj_get_style_text_line_space(child, LV_PART_MAIN);
    coord_t top = r->y1 + lv_obj_get_style_pad_top(child, LV_PART_MAIN);
    if (lineH <= 0 || y <= top) return false;
    r->y1 = top + (y - top) / lineH * lineH;
    r->y2 = r->y1 + lineH - 1;
    return r->y1 < y;
  }
  return false;
}

// Area of the row that crosses the given line
static bool findCutArea(lv_obj_t* obj, lv_coord_t y, bool wholeCards, lv_area_t* r)
{
  if (isTable(obj)) {
    uint16_t rows = ((lv_table_t*)obj)->row_cnt;
    for (uint16_t i = 0; i < rows; i += 1) {
      tableRowArea(obj, i, r);
      if (r->y1 < y && r->y2 >= y) return true;
    }
    return false;
  }
  if (auto row = findCutRow(obj, y, wholeCards)) {
    lv_obj_get_coords(row, r);
    return true;
  }
  return findCutLine(obj, y, r);
}

// Top of everything that crosses the given line. Rows without a tile of their
// own have a label and controls that start at different heights.
static coord_t cutTop(lv_obj_t* obj, lv_coord_t y, bool wholeCards)
{
  lv_area_t r;
  while (findCutArea(obj, y, wholeCards, &r)) y = r.y1;
  return y;
}

// The same for the upper edge: bottom of everything that crosses the line
static coord_t cutBottom(lv_obj_t* obj, lv_coord_t y)
{
  lv_area_t r;
  while (findCutArea(obj, y, false, &r)) y = r.y2 + 1;
  return y;
}

ScrollHint::ScrollHint(Window* parent, Window* body, bool floating, LcdColorIndex bgColor) :
    ButtonBase(parent, {body->left(), body->top() + body->height() - STRIP_H, body->width(), STRIP_H},
               [=]() -> uint8_t {
                 pageDown();
                 return 0;
               },
               window_create),
    body(body), floating(floating)
{
  upStrip = new ButtonBase(parent, {body->left(), body->top(), body->width(), STRIP_H},
                           [=]() -> uint8_t {
                             pageUp();
                             return 0;
                           },
                           window_create);

  for (auto strip : {(ButtonBase*)this, upStrip}) {
    auto obj = strip->getLvObj();
    if (floating) lv_obj_add_flag(obj, LV_OBJ_FLAG_FLOATING);
    strip->setWindowFlag(NO_FOCUS);
    if (isTable(body->getLvObj())) {
      // On the card of the list
      etx_solid_bg(obj, COLOR_THEME_PRIMARY2_INDEX);
      etx_obj_add_style(obj, styles->rounded, LV_PART_MAIN);
    } else {
      etx_solid_bg(obj, bgColor);
    }

    auto arrow = etx_label_create(obj);
    etx_txt_color(arrow, COLOR_THEME_PRIMARY1_INDEX);
    lv_label_set_text(arrow, strip == upStrip ? LV_SYMBOL_UP : LV_SYMBOL_DOWN);
    lv_obj_align(arrow, strip == upStrip ? LV_ALIGN_TOP_MID : LV_ALIGN_BOTTOM_MID, 0, 0);
    strip->hide();
  }

  lv_obj_add_event_cb(body->getLvObj(), onScroll, LV_EVENT_SCROLL, this);
  lv_obj_add_event_cb(body->getLvObj(), onScroll, LV_EVENT_SCROLL_END, this);
}

void ScrollHint::remove()
{
  upStrip->deleteLater();
  deleteLater();
}

void ScrollHint::pageBuilt(coord_t inset)
{
  topInset = inset;
  checked_pad = false;
}

void ScrollHint::checkEvents()
{
  // The length of a list can change
  if ((!checked_pad || floating) && !body->deleted()) {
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
    coord_t y = cutTop(obj, a.y2 - STRIP_H + 1, true);
    place(this, y, a.y2 - y + 1);
  }
  show(more);

  bool above = lv_obj_get_scroll_y(obj) > 0 && !upStrip->deleted();
  if (above) {
    lv_area_t a;
    lv_obj_get_coords(obj, &a);
    coord_t y = a.y1 + topInset;
    place(upStrip, y, cutBottom(obj, topLine()) - y);
  }
  upStrip->show(above);
}

// First line that is clear of the up arrow
coord_t ScrollHint::topLine() const
{
  lv_area_t a;
  lv_obj_get_coords(body->getLvObj(), &a);
  return a.y1 + topInset + STRIP_H;
}

// y is on the screen
void ScrollHint::place(Window* strip, coord_t y, coord_t h)
{
  auto obj = body->getLvObj();
  lv_area_t a;
  lv_obj_get_coords(obj, &a);
    if (floating) {
      lv_area_t p;
      auto parentObj = lv_obj_get_parent(strip->getLvObj());
      lv_obj_get_coords(parentObj, &p);
      strip->setRect({(coord_t)(a.x1 - p.x1 - lv_obj_get_style_pad_left(parentObj, LV_PART_MAIN)),
               (coord_t)(y - p.y1 - lv_obj_get_style_pad_top(parentObj, LV_PART_MAIN)),
               lv_area_get_width(&a), h});
    } else {
      coord_t top = body->top() + y - a.y1;
      if (top != strip->top()) strip->setTop(top);
      if (h != strip->height()) strip->setHeight(h);
    }
}

void ScrollHint::pageDown() { pageMove(false); }

void ScrollHint::pageUp() { pageMove(true); }

// Move one page. The row that was covered by the arrow comes next, and nothing
// in between may be skipped: what the arrows cover depends on the rows.
void ScrollHint::pageMove(bool up)
{
  auto obj = body->getLvObj();
  // Edges of the visible part, as a position on the page
  auto edge = [=](bool top) -> coord_t {
    lv_area_t a, s;
    lv_obj_get_coords(obj, &a);
    coord_t y = top ? a.y1 + topInset : a.y2 + 1;
    auto strip = top ? upStrip : this;
    if (strip->isVisible()) {
      lv_obj_get_coords(strip->getLvObj(), &s);
      y = top ? s.y2 + 1 : s.y1;
    }
    return y + lv_obj_get_scroll_y(obj);
  };
  auto scroll = [=](coord_t dy) {
    lv_obj_scroll_by_bounded(obj, 0, dy, LV_ANIM_OFF);
    update();
    lv_obj_update_layout(lv_obj_get_parent(obj));
  };

  coord_t last = edge(up);
  coord_t start = lv_obj_get_scroll_y(obj);
  coord_t page = max<coord_t>(bodyHeight() - topInset - STRIP_H * 2, STRIP_H * 2);
  scroll(up ? page : -page);
  snap();

  for (int i = 0; i < 4; i += 1) {
    coord_t gap = up ? last - edge(false) : edge(true) - last;
    if (gap <= 0) break;
    snapping = true;
    scroll(up ? -gap : gap);
    snapping = false;
  }

  // Always get somewhere
  if (lv_obj_get_scroll_y(obj) == start) scroll(up ? page / 2 : -page / 2);
  update();
}

// Area of the row that holds the selected field, if that is on this page
bool ScrollHint::focusedRow(lv_area_t* a)
{
  auto obj = body->getLvObj();
  if (isTable(obj)) {
    auto table = (lv_table_t*)obj;
    if (table->row_act >= table->row_cnt) return false;
    tableRowArea(obj, table->row_act, a);
    return true;
  }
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
  auto obj = body->getLvObj();
  uint16_t row = isTable(obj) ? ((lv_table_t*)obj)->row_act : 0;
  if (focused == lastFocused && row == lastRow) return;
  lastFocused = focused;
  lastRow = row;

  lv_area_t a, f;
  if (!focusedRow(&f)) return;
  if (lv_area_get_height(&f) > bodyHeight() - STRIP_H * 2 - topInset) return;
  lv_obj_get_coords(obj, &a);
  coord_t below = f.y2 - (a.y2 - STRIP_H);
  coord_t above = topLine() - f.y1;
  if (below > 0 && lv_obj_get_scroll_bottom(obj) > STRIP_H)
    lv_obj_scroll_by_bounded(obj, 0, -below, LV_ANIM_OFF);
  else if (above > 0 && lv_obj_get_scroll_y(obj) > 0)
    lv_obj_scroll_by_bounded(obj, 0, above, LV_ANIM_OFF);
}

// Line up the top of the page with a row
void ScrollHint::snap()
{
  if (snapping) return;
  auto obj = body->getLvObj();
  if (lv_obj_get_scroll_y(obj) <= 0 || lv_obj_get_scroll_bottom(obj) <= 0) return;

  lv_area_t a;
  lv_obj_get_coords(obj, &a);
  auto y = topLine() + PAD_TINY;
  lv_area_t r;
  if (!findCutArea(obj, y, false, &r)) return;
  coord_t up = y - r.y1, down = r.y2 + 1 - y;

  // Moving down must not push the selected field under the arrow
  bool moveDown = up <= down;
  lv_area_t f;
  if (focusedRow(&f)) {
    if (f.y1 < a.y2 && f.y2 + up > a.y2 - STRIP_H) moveDown = false;
    if (f.y2 > a.y1 && f.y1 - down < topLine()) moveDown = true;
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
