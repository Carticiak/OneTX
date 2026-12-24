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

#include <math.h>

#include <algorithm>

#include "etx_lv_theme.h"

static bool isTable(lv_obj_t* obj) { return lv_obj_has_class(obj, &lv_table_class); }

static bool isCard(lv_obj_t* obj)
{
  return lv_obj_get_style_radius(obj, LV_PART_MAIN) > 0 &&
         lv_obj_get_style_bg_opa(obj, LV_PART_MAIN) >= LV_OPA_COVER;
}

static bool hasField(lv_obj_t* obj)
{
  if (lv_obj_has_flag(obj, LV_OBJ_FLAG_HIDDEN)) return false;
  if (lv_obj_get_group(obj)) return true;
  uint32_t count = lv_obj_get_child_cnt(obj);
  for (uint32_t i = 0; i < count; i += 1)
    if (hasField(lv_obj_get_child(obj, i))) return true;
  return false;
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
      lv_obj_add_event_cb(obj, onDraw, LV_EVENT_DRAW_MAIN_END, this);
      lv_obj_add_event_cb(obj, onDraw, LV_EVENT_REFR_EXT_DRAW_SIZE, this);
      lv_obj_refresh_ext_draw_size(obj);
    }

    auto arrow = etx_label_create(obj);
    etx_txt_color(arrow, COLOR_THEME_PRIMARY1_INDEX);
    lv_label_set_text(arrow, strip == upStrip ? LV_SYMBOL_UP : LV_SYMBOL_DOWN);
    lv_obj_align(arrow, strip == upStrip ? LV_ALIGN_TOP_MID : LV_ALIGN_BOTTOM_MID, 0, 0);
    strip->hide();
  }

  // The jump to either end of the page is not wanted here
  body->setNoForcedScroll(true);
  lv_obj_add_event_cb(body->getLvObj(), onScroll, LV_EVENT_SCROLL, this);
  lv_obj_add_event_cb(body->getLvObj(), onScroll, LV_EVENT_SCROLL_END, this);
}

void ScrollHint::remove()
{
  body->setNoForcedScroll(false);
  if (extraPad) body->padBottom(basePad);
  upStrip->deleteLater();
  deleteLater();
}

void ScrollHint::pageBuilt(coord_t inset)
{
  topInset = inset;
  basePad = -1;
  extraPad = 0;
  length = -1;
  position = scrollY();
}

coord_t ScrollHint::maxScroll() const
{
  auto obj = body->getLvObj();
  return max<coord_t>(lv_obj_get_scroll_y(obj) + lv_obj_get_scroll_bottom(obj), 0);
}

//-----------------------------------------------------------------------------
// Rows

// Text that fills a page
void ScrollHint::addLines(lv_obj_t* label, coord_t top)
{
  coord_t lineH = lv_font_get_line_height(lv_obj_get_style_text_font(label, LV_PART_MAIN)) +
                  lv_obj_get_style_text_line_space(label, LV_PART_MAIN);
  coord_t end = top + lv_obj_get_height(label);
  if (lineH <= 0) return;
  for (coord_t y = top + lv_obj_get_style_pad_top(label, LV_PART_MAIN); y + lineH <= end; y += lineH)
    rows.push_back({y, (coord_t)(y + lineH), false, y});
}

// offset: from the screen to the page
void ScrollHint::addRows(lv_obj_t* obj, coord_t offset)
{
  constexpr coord_t MAX_ROW_H = EdgeTxStyles::UI_ELEMENT_HEIGHT * 2;

  if (isTable(obj)) {
    auto table = (lv_table_t*)obj;
    lv_area_t a;
    lv_obj_get_coords(obj, &a);
    coord_t y = a.y1 + offset - lv_obj_get_scroll_y(obj) +
                lv_obj_get_style_border_width(obj, LV_PART_MAIN) +
                lv_obj_get_style_pad_top(obj, LV_PART_MAIN);
    for (uint16_t i = 0; i < table->row_cnt; i += 1) {
      rows.push_back({y, (coord_t)(y + table->row_h[i]), true, y});
      y += table->row_h[i];
    }
    return;
  }

  uint32_t count = lv_obj_get_child_cnt(obj);
  for (uint32_t i = 0; i < count; i += 1) {
    auto child = lv_obj_get_child(obj, i);
    if (lv_obj_has_flag(child, LV_OBJ_FLAG_HIDDEN) || lv_obj_has_flag(child, LV_OBJ_FLAG_FLOATING)) continue;
    lv_area_t a;
    lv_obj_get_coords(child, &a);
    coord_t top = a.y1 + offset, h = lv_area_get_height(&a);
    if (h <= 0) continue;
    // Header that stays at the top
    if (topInset && obj == body->getLvObj() && top == scrollY() && h == topInset) continue;

    // Larger objects are cards or containers, unless they are one big button
    bool whole = h <= MAX_ROW_H || lv_obj_has_flag(child, WHOLE_ROW) ||
                 (lv_obj_get_group(child) && h <= height() - topInset - STRIP_H * 2);
    if (whole) {
      // A card with a single row: that row must stop where the others do
      coord_t pad = 0;
      if (isCard(child) && !lv_obj_get_group(child) && lv_obj_get_child_cnt(child) &&
          !lv_obj_has_class(lv_obj_get_child(child, 0), &lv_label_class))
        pad = lv_obj_get_style_pad_top(child, LV_PART_MAIN);
      rows.push_back({(coord_t)(top + pad), (coord_t)(top + h), hasField(child), top});
    } else if (lv_obj_has_class(child, &lv_label_class)) {
      addLines(child, top);
    } else {
      size_t first = rows.size();
      addRows(child, offset);
      if (rows.size() > first && isCard(child)) {
        auto byTop = [](const Row& a, const Row& b) { return a.top < b.top; };
        std::sort(rows.begin() + first, rows.end(), byTop);
        rows[first].edge = top;
        rows.back().bottom = max<coord_t>(rows.back().bottom, top + h);
      }
    }
  }
}

void ScrollHint::collect()
{
  auto obj = body->getLvObj();
  lv_area_t a;
  lv_obj_get_coords(obj, &a);

  rows.clear();
  addRows(obj, scrollY() - a.y1);
  std::sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) { return a.top < b.top; });

  // Things next to each other are one row
  size_t n = 0;
  for (size_t i = 1; i < rows.size(); i += 1) {
    auto& row = rows[n];
    auto next = rows[i];
    coord_t overlap = min(row.bottom, next.bottom) - next.top;
    if (overlap > min(row.bottom - row.top, next.bottom - next.top) / 4) {
      row.bottom = max(row.bottom, next.bottom);
      row.focusable |= next.focusable;
      row.edge = min(row.edge, next.edge);
    } else {
      next.top = max(next.top, row.bottom);
      n += 1;
      rows[n] = next;
    }
  }
  if (!rows.empty()) rows.resize(n + 1);

  // A title stays with the row below it
  for (int i = (int)rows.size() - 2; i >= 0; i -= 1) {
    if (!rows[i].focusable && rows[i + 1].focusable &&
        rows[i].bottom - rows[i].top < EdgeTxStyles::UI_ELEMENT_HEIGHT * 3 / 4) {
      rows[i + 1].top = rows[i].top;
      rows[i + 1].edge = min(rows[i].edge, rows[i].top);
      rows.erase(rows.begin() + i);
    }
  }

  length = maxScroll();
  age = 0;
}

// Scroll position that has the row right below the up arrow
coord_t ScrollHint::stop(int row) const
{
  return row > 0 ? max<coord_t>(rows[row].top - firstLine(), 0) : 0;
}

int ScrollHint::nearest(coord_t y) const
{
  int best = 0;
  for (int i = 1; i < (int)rows.size(); i += 1)
    if (abs(stop(i) - y) < abs(stop(best) - y)) best = i;
  return best;
}

// Room below the last row, so that the end of the page is a stop as well
void ScrollHint::updatePadding()
{
  auto obj = body->getLvObj();
  if (basePad < 0) basePad = lv_obj_get_style_pad_bottom(obj, LV_PART_MAIN);

  // Without any padding below
  coord_t end = lv_obj_get_scroll_y(obj) + lv_obj_get_scroll_bottom(obj) - basePad - extraPad;
  coord_t extra = 0;
  if (end + basePad > 0 && !rows.empty()) {
    extra = max<coord_t>(STRIP_H - basePad, 0);
    for (int i = 0; i < (int)rows.size(); i += 1) {
      if (stop(i) >= end) {
        extra = stop(i) - end - basePad;
        break;
      }
    }
  }
  if (extra != extraPad) {
    extraPad = extra;
    moving = true;
    body->padBottom(basePad + extraPad);
    lv_obj_update_layout(obj);
    moving = false;
    length = maxScroll();
  }
}

//-----------------------------------------------------------------------------
// Moving

bool ScrollHint::selectionMoved() const
{
  auto obj = body->getLvObj();
  return lv_group_get_focused(lv_group_get_default()) != lastFocused ||
         (isTable(obj) && ((lv_table_t*)obj)->row_act != lastRow);
}

int ScrollHint::focusedRow() const
{
  auto obj = body->getLvObj();
  auto focused = lv_group_get_focused(lv_group_get_default());
  if (isTable(obj)) {
    auto table = (lv_table_t*)obj;
    return table->row_act < table->row_cnt ? table->row_act : -1;
  }
  for (auto o = focused; o; o = lv_obj_get_parent(o)) {
    if (o != obj || focused == obj) continue;
    lv_area_t a, f;
    lv_obj_get_coords(obj, &a);
    lv_obj_get_coords(focused, &f);
    coord_t y = (f.y1 + f.y2) / 2 - a.y1 + scrollY();
    for (int i = 0; i < (int)rows.size(); i += 1)
      if (y >= rows[i].top && y < rows[i].bottom) return i;
  }
  return -1;
}

// First row to show, so that the given one is in view. Moves as little as possible.
int ScrollHint::bringIntoView(int first, int row) const
{
  if (row <= first) {
    first = row;
    // Titles above it can't be selected
    while (first > 0 && !rows[first - 1].focusable &&
           rows[row].bottom <= lastLine(stop(first - 1))) first -= 1;
    return first;
  }
  // The same for text at the end of the page
  int last = row;
  while (last + 1 < (int)rows.size() && !rows[last + 1].focusable) last += 1;
  if (last + 1 < (int)rows.size() || rows[last].bottom - rows[row].top > height() / 2) last = row;
  while (first < row && rows[last].bottom > lastLine(stop(first))) first += 1;
  return first;
}

void ScrollHint::moveTo(coord_t y)
{
  y = max<coord_t>(min(y, maxScroll()), 0);
  position = y;
  if (y != scrollY()) {
    moving = true;
    lv_obj_scroll_to_y(body->getLvObj(), y, LV_ANIM_OFF);
    moving = false;
  }
}

// After the page or the selection has changed, or was scrolled by something else
void ScrollHint::settle()
{
  auto obj = body->getLvObj();
  bool newFocus = selectionMoved();
  lastFocused = lv_group_get_focused(lv_group_get_default());
  lastRow = isTable(obj) ? ((lv_table_t*)obj)->row_act : 0;
  collect();
  updatePadding();
  if (rows.empty() || maxScroll() == 0) {
    position = scrollY();
    return;
  }

  // LVGL scrolls to a new selection in its own way: start from where it was
  // The same if it scrolled away from the selection while measuring the page
  if (!newFocus) {
    int row = focusedRow();
    auto visible = [=](coord_t y) {
      return row >= 0 && rows[row].bottom <= lastLine(y) && (y == 0 || rows[row].top >= y + firstLine());
    };
    if (dropped || !visible(position) || visible(scrollY())) position = scrollY();
  }
  dropped = false;
  int row = newFocus ? focusedRow() : -1;
  int first = nearest(position);

  // Inside something that doesn't fit on the screen
  if (row < 0 && first < (int)rows.size() && abs(stop(first) - position) > EdgeTxStyles::UI_ELEMENT_HEIGHT * 2) {
    moveTo(position);
    return;
  }

  if (row >= 0) first = bringIntoView(first, row);
  moveTo(stop(first));
}

void ScrollHint::pageDown()
{
  collect();
  coord_t y = scrollY();
  for (int i = 0; i < (int)rows.size(); i += 1) {
    if (rows[i].bottom <= lastLine(y)) continue;
    if (stop(i) > y) {
      moveTo(stop(i));
      update();
      return;
    }
    break;
  }
  moveTo(y + max<coord_t>(height() - topInset - STRIP_H * 2, STRIP_H));
  update();
}

void ScrollHint::pageUp()
{
  collect();
  coord_t y = scrollY();
  int row = (int)rows.size() - 1;
  while (row >= 0 && rows[row].top >= y + firstLine()) row -= 1;
  if (row >= 0 && rows[row].bottom - rows[row].top <= height() - topInset - STRIP_H * 2) {
    int first = row;
    while (first > 0 && rows[row].bottom <= stop(first - 1) + height() - STRIP_H) first -= 1;
    moveTo(stop(first));
  } else {
    moveTo(y - max<coord_t>(height() - topInset - STRIP_H * 2, STRIP_H));
  }
  update();
}

void ScrollHint::onScroll(lv_event_t* e)
{
  auto self = (ScrollHint*)lv_event_get_user_data(e);
  auto obj = self->body->getLvObj();
  if (self->deleted() || self->moving || lv_event_get_target(e) != obj) return;

  if (lv_event_get_code(e) == LV_EVENT_SCROLL && lv_obj_is_scrolling(obj)) {
    self->dragged = true;
  } else if (self->dragged) {
    if (lv_event_get_code(e) != LV_EVENT_SCROLL_END) return;
    self->dragged = false;
    self->dropped = true;
    self->settle();
  } else if (self->selectionMoved()) {
    self->settle();
  } else {
    // LVGL also scrolls to the top and back to measure a page. If the page is
    // really somewhere else afterwards, checkEvents() sees it.
    return;
  }
  self->update();
}

void ScrollHint::checkEvents()
{
  if (!deleted() && !body->deleted()) {
    if (!dragged) {
      age += 1;
      bool refresh = length != maxScroll() || age > 20;
      if (refresh) {
        collect();
        updatePadding();
      }
      if (selectionMoved() || position != scrollY()) settle();
    }
    update();
  }
  ButtonBase::checkEvents();
}

//-----------------------------------------------------------------------------
// Arrows

void ScrollHint::update()
{
  if (deleted() || body->deleted()) return;

  coord_t y = scrollY();
  bool below = y < maxScroll(), above = y > 0 && !upStrip->deleted();

  // Cover any row that would be cut in half, unless it fills the page
  auto cut = [=](coord_t line, bool edges) -> const Row* {
    for (auto& row : rows)
      if ((edges ? min(row.top, row.edge) : row.top) < line && row.bottom > line && row.bottom - row.top < height() / 2) return &row;
    return nullptr;
  };

  if (below) {
    coord_t line = y + height() - STRIP_H;
    auto row = cut(line, true);
    if (row) line = row->edge;
    place(this, line - y, y + height() - line);
  }
  show(below);

  if (above) {
    coord_t line = y + firstLine();
    auto row = cut(line, false);
    if (row) line = row->bottom;
    place(upStrip, topInset, line - y - topInset);
  }
  upStrip->show(above);
}

// y is from the top of the body
void ScrollHint::place(Window* strip, coord_t y, coord_t h)
{
  auto obj = body->getLvObj();
  if (floating) {
    lv_area_t a, p;
    lv_obj_get_coords(obj, &a);
    auto parentObj = lv_obj_get_parent(strip->getLvObj());
    lv_obj_get_coords(parentObj, &p);
    strip->setRect({(coord_t)(a.x1 - p.x1 - lv_obj_get_style_pad_left(parentObj, LV_PART_MAIN)),
                    (coord_t)(a.y1 + y - p.y1 - lv_obj_get_style_pad_top(parentObj, LV_PART_MAIN)),
                    lv_area_get_width(&a), h});
  } else {
    coord_t top = body->top() + y;
    if (top != strip->top()) strip->setTop(top);
    if (h != strip->height()) strip->setHeight(h);
  }
}

// Card that goes on across the line above y
static lv_obj_t* findCard(lv_obj_t* obj, coord_t y, lv_area_t* a)
{
  uint32_t count = lv_obj_get_child_cnt(obj);
  for (uint32_t i = 0; i < count; i += 1) {
    auto child = lv_obj_get_child(obj, i);
    if (lv_obj_has_flag(child, LV_OBJ_FLAG_HIDDEN)) continue;
    lv_obj_get_coords(child, a);
    if (a->y1 >= y || a->y2 < y) continue;
    if (isCard(child)) return child;
    if (auto card = findCard(child, y, a)) return card;
  }
  return nullptr;
}

static lv_obj_t* findDivider(lv_obj_t* obj, coord_t y, lv_area_t* a)
{
  uint32_t count = lv_obj_get_child_cnt(obj);
  for (uint32_t i = 0; i < count; i += 1) {
    auto child = lv_obj_get_child(obj, i);
    if (lv_obj_has_flag(child, LV_OBJ_FLAG_HIDDEN)) continue;
    lv_obj_get_coords(child, a);
    if (a->y1 > y + 2 || a->y2 < y) continue;
    if (lv_area_get_height(a) <= 2) return child;
    if (auto line = findDivider(child, y, a)) return line;
  }
  return nullptr;
}

static bool holdsFocus(lv_obj_t* obj)
{
  for (auto o = lv_group_get_focused(lv_group_get_default()); o; o = lv_obj_get_parent(o))
    if (o == obj) return true;
  return false;
}

// Give a card that goes on under the arrow round corners there, as if it ended
void ScrollHint::onDraw(lv_event_t* e)
{
  if (lv_event_get_code(e) == LV_EVENT_REFR_EXT_DRAW_SIZE) {
    lv_event_set_ext_draw_size(e, EdgeTxStyles::CORNER_RADIUS + 1);
    return;
  }

  auto self = (ScrollHint*)lv_event_get_user_data(e);
  if (self->deleted() || self->body->deleted()) return;
  auto strip = lv_event_get_target(e);
  bool up = strip != self->getLvObj();

  lv_area_t s, card;
  lv_obj_get_coords(strip, &s);
  coord_t y = up ? s.y2 + 1 : s.y1;
  auto obj = findCard(self->body->getLvObj(), y, &card);
  if (!obj) return;
  coord_t radius = min<coord_t>(lv_obj_get_style_radius(obj, LV_PART_MAIN), EdgeTxStyles::CORNER_RADIUS);

  lv_draw_rect_dsc_t dsc;
  lv_draw_rect_dsc_init(&dsc);
  dsc.bg_color = lv_obj_get_style_bg_color(strip, LV_PART_MAIN);

  auto fill = [&](coord_t x1, coord_t x2, coord_t line, lv_opa_t opa) {
    lv_area_t a = {x1, line, x2, line};
    dsc.bg_opa = opa;
    if (x1 <= x2) lv_draw_rect(lv_event_get_draw_ctx(e), &dsc, &a);
  };

  // The first row has a divider at the top, unless the focus ring is there
  lv_area_t line;
  auto divider = up ? findDivider(obj, y, &line) : nullptr;
  if (divider && !holdsFocus(lv_obj_get_parent(divider))) {
    dsc.bg_color = lv_obj_get_style_bg_color(obj, LV_PART_MAIN);
    for (coord_t i = line.y1; i <= line.y2; i += 1) fill(line.x1, line.x2, i, LV_OPA_COVER);
    dsc.bg_color = lv_obj_get_style_bg_color(strip, LV_PART_MAIN);
  }

  for (coord_t i = 0; i < radius; i += 1) {
    coord_t line = up ? y + i : y - 1 - i;
    float dy = radius - i - 0.5f;
    float inset = radius - sqrtf(radius * radius - dy * dy);
    coord_t whole = inset;
    lv_opa_t edge = (inset - whole) * LV_OPA_COVER;
    fill(card.x1, card.x1 + whole - 1, line, LV_OPA_COVER);
    fill(card.x2 - whole + 1, card.x2, line, LV_OPA_COVER);
    fill(card.x1 + whole, card.x1 + whole, line, edge);
    fill(card.x2 - whole, card.x2 - whole, line, edge);
  }
}
