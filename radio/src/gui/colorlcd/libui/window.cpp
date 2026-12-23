/*
 * Copyright (C) EdgeTX
 *
 * Based on code named
 *   libopenui - https://github.com/opentx/libopenui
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

#include "window.h"

#include "button.h"
#include "form.h"
#include "static.h"
#include "etx_lv_theme.h"
#include "layer.h"

std::list<Window *> Window::trash;
bool Window::_longPressed = false;

const lv_obj_class_t window_base_class = {
    .base_class = &lv_obj_class,
    .constructor_cb = nullptr,
    .destructor_cb = nullptr,
    .user_data = nullptr,
    .event_cb = nullptr,
    .width_def = LV_DPI_DEF,
    .height_def = LV_DPI_DEF,
    .editable = LV_OBJ_CLASS_EDITABLE_FALSE,
    .group_def = LV_OBJ_CLASS_GROUP_DEF_FALSE,
    .instance_size = sizeof(lv_obj_t)};

lv_obj_t *window_create(lv_obj_t *parent)
{
  return etx_create(&window_base_class, parent);
}

void Window::window_event_cb(lv_event_t *e)
{
  Window *window = (Window *)lv_obj_get_user_data(lv_event_get_target(e));
  if (window) 
    window->eventHandler(e);
}

void Window::eventHandler(lv_event_t *e)
{
  lv_obj_t *target = lv_event_get_target(e);
  lv_event_code_t code = lv_event_get_code(e);

  if (code == LV_EVENT_DELETE || deleted()) return;

  switch (code) {
    case LV_EVENT_SCROLL: {
      // exclude pointer based scrolling (only focus scrolling)
      if (!lv_obj_is_scrolling(target) && !noForcedScroll) {
        lv_point_t *p = (lv_point_t *)lv_event_get_param(e);
        lv_coord_t scroll_y = lv_obj_get_scroll_y(target);
        lv_coord_t scroll_bottom = lv_obj_get_scroll_bottom(target);

        // Force scroll to top or bottom when near either edge.
        // Only applies when using rotary encoder or keys.
        // Limit is 2 standard size labels with some extra padding
        constexpr lv_coord_t NEAR_LIMIT =
            (EdgeTxStyles::STD_FONT_HEIGHT + PAD_TINY * 2 + PAD_OUTLINE * 2) * 2 + PAD_MEDIUM * 2;

        TRACE("SCROLL[x=%d;y=%d;top=%d;bottom=%d,limit=%d]", p->x, p->y, scroll_y,
              scroll_bottom,NEAR_LIMIT);

        lv_coord_t scroll_by = 0;
        if (scroll_y > 0 && scroll_y <= NEAR_LIMIT && p->y > 0) {
          scroll_by = scroll_y;
        } else if (scroll_bottom > 0 && scroll_bottom <= NEAR_LIMIT && p->y < 0) {
          scroll_by = -scroll_bottom;
        }
        if (scroll_by != 0) {
          lv_obj_scroll_by(target, 0, scroll_by, LV_ANIM_OFF);
          // Don't call scrollHandler until next update
          return;
        }
      }

      lv_coord_t scroll_x = lv_obj_get_scroll_x(target);
      lv_coord_t scroll_y = lv_obj_get_scroll_y(target);
      if (scrollHandler) scrollHandler(scroll_x, scroll_y);

    } break;
    case LV_EVENT_CLICKED:
      if (!_longPressed) {
        TRACE("CLICKED[%p]", this);
        onClicked();
      }
      _longPressed = false;
      break;
    case LV_EVENT_CANCEL:
      TRACE("CANCEL[%p]", this);
      onCancel();
      break;
    case LV_EVENT_FOCUSED:
      if (focusHandler) focusHandler(true);
      for (auto w = this; w; w = w->getParent()) w->updateFocusRing();
      break;
    case LV_EVENT_DEFOCUSED:
      if (focusHandler) focusHandler(false);
      break;
    case LV_EVENT_LONG_PRESSED:
      TRACE("LONG PRESS[%p]", this);
      _longPressed = onLongPress();
      break;
    case LV_EVENT_PRESSED:
      onPressed();
      break;
    case LV_EVENT_RELEASED:
      onReleased();
      break;
    default:
      break;
  }
}

// Constructor to allow lvobj to be created separately - used by NumberEdit and
// TextEdit
Window::Window(const rect_t &rect) : rect(rect), parent(nullptr)
{
  lvobj = nullptr;
}

Window::Window(Window *parent, const rect_t &rect, LvglCreate objConstruct) :
    rect(rect), parent(parent)
{
  lv_obj_t *lv_parent = parent ? parent->lvobj : nullptr;

  if (objConstruct == nullptr) objConstruct = window_create;
  lvobj = objConstruct(lv_parent);

  lv_obj_set_user_data(lvobj, this);
  lv_obj_add_event_cb(lvobj, Window::window_event_cb, LV_EVENT_ALL, nullptr);

  if (rect.x || rect.y) lv_obj_set_pos(lvobj, rect.x, rect.y);
  if (rect.w) lv_obj_set_width(lvobj, rect.w);
  if (rect.h) lv_obj_set_height(lvobj, rect.h);

  lv_obj_clear_flag(lvobj, LV_OBJ_FLAG_SCROLL_ELASTIC);

  if (parent) {
    parent->addChild(this);
  }
}

Window::~Window()
{
  TRACE_WINDOWS("Destroy %p %s", this, getWindowDebugString().c_str());

  if (children.size() > 0) deleteChildren();

  if (lvobj != nullptr) {
    lv_obj_set_user_data(lvobj, nullptr);
    lv_obj_del(lvobj);
    lvobj = nullptr;
  }
}

void Window::delayLoader(lv_event_t* e)
{
  auto w = (Window*)lv_obj_get_user_data(lv_event_get_target(e));
  if (w && !w->loaded) {
    w->loaded = true;
    w->delayedInit();

    // This runs while the screen is being drawn, when LVGL discards redraw
    // requests, so anything moved during init would stay partly drawn.
    if (w->redrawAfterLoad())
      lv_async_call([](void* obj) {
        if (lv_obj_is_valid((lv_obj_t*)obj)) lv_obj_invalidate((lv_obj_t*)obj);
      }, w->lvobj);
  }
}

void Window::delayLoad()
{
  lv_obj_add_event_cb(lvobj, Window::delayLoader, LV_EVENT_DRAW_MAIN_BEGIN, nullptr);
}

#if defined(DEBUG_WINDOWS)
std::string Window::getName() const { return "Window"; }

std::string Window::getRectString() const
{
  char result[32];
  sprintf(result, "[%d, %d, %d, %d]", left(), top(), width(), height());
  return result;
}

std::string Window::getIndentString() const
{
  std::string result;
  auto tmp = parent;
  while (tmp) {
    result += "  ";
    tmp = tmp->getParent();
  }
  return result;
}

std::string Window::getWindowDebugString(const char *name) const
{
  return getName() + (name ? std::string(" [") + name + "] " : " ") +
         getRectString();
}
#endif

void Window::pushLayer(bool hideParent)
{
  if (!layerCreated) {
    parentHidden = hideParent;
    layerCreated = true;
    if (parentHidden) Layer::back()->hide();
    Layer::push(this);
  }
}

void Window::popLayer()
{
  if (layerCreated) {
    Layer::pop(this);
    if (parentHidden) Layer::back()->show();
    layerCreated = false;
    parentHidden = false;
  }
}

Window *Window::getFullScreenWindow()
{
  if (width() == LCD_W && height() == LCD_H) return this;
  if (parent) return parent->getFullScreenWindow();
  return nullptr;
}

void Window::setWindowFlag(WindowFlags flag)
{
  windowFlags |= flag;

  // honor the no focus flag of libopenui
  if (this->windowFlags & NO_FOCUS)
    lv_obj_clear_flag(lvobj, LV_OBJ_FLAG_CLICK_FOCUSABLE);
}

void Window::clearWindowFlag(WindowFlags flag) { windowFlags &= ~flag; }

void Window::setTextFlag(LcdFlags flag) { textFlags |= flag; }
void Window::clearTextFlag(LcdFlags flag) { textFlags &= ~flag; }

void Window::attach(Window *newParent)
{
  if (parent) detach();
  parent = newParent;
  if (newParent) {
    newParent->addChild(this);
  }
}

void Window::detach()
{
  if (parent) {
    parent->removeChild(this);
    parent = nullptr;
  }
}

void Window::deleteLater(bool detach, bool trash)
{
  if (_deleted) return;
  _deleted = true;

  TRACE_WINDOWS("Delete %p %s", this, getWindowDebugString().c_str());

  if (detach)
    this->detach();
  else
    parent = nullptr;

  deleteChildren();

  popLayer();

  if (closeHandler)
    closeHandler();

  if (trash)
    Window::trash.push_back(this);

  if (lvobj != nullptr) {
    auto obj = lvobj;
    lvobj = nullptr;
    lv_obj_del(obj);
  }
}

void Window::clear()
{
  deleteChildren();
  if (lvobj != nullptr) {
    lv_obj_clean(lvobj);
  }
  invalidate();
}

void Window::deleteChildren()
{
  // prevent LVGL refocus while mass-deleting
  // inhibit_focus = true;
  for (auto window : children) {
    window->deleteLater(false);
  }
  // inhibit_focus = false;
  children.clear();
}

bool Window::hasFocus() const
{
  return lvobj && lv_obj_has_state(lvobj, LV_STATE_FOCUSED);
}

void Window::padLeft(coord_t pad) { lv_obj_set_style_pad_left(lvobj, pad, 0); }

void Window::padRight(coord_t pad)
{
  lv_obj_set_style_pad_right(lvobj, pad, 0);
}

void Window::padTop(coord_t pad) { lv_obj_set_style_pad_top(lvobj, pad, 0); }

void Window::padBottom(coord_t pad)
{
  lv_obj_set_style_pad_bottom(lvobj, pad, 0);
}

void Window::padAll(PaddingSize pad) { etx_padding(lvobj, pad, LV_PART_MAIN); }

void Window::padRow(coord_t pad) { lv_obj_set_style_pad_row(lvobj, pad, 0); }

void Window::padColumn(coord_t pad)
{
  lv_obj_set_style_pad_column(lvobj, pad, 0);
}

void Window::bringToTop()
{
  attach(parent);  // does a detach + attach
  if (lvobj && lv_obj_get_parent(lvobj)) lv_obj_move_foreground(lvobj);
}

void Window::checkEvents()
{
  auto copy = children;
  for (auto child : copy) {
    if (!child->deleted()) {
      child->checkEvents();
    }
  }
}

void Window::onEvent(event_t event)
{
  TRACE_WINDOWS("%s received event 0x%X",
                Window::getWindowDebugString("Window").c_str(), event);
  if (parent)
    parent->onEvent(event);
}

void Window::onClicked()
{
  if (parent && !(windowFlags & OPAQUE))
    parent->onClicked();
}

void Window::onCancel()
{
  if (parent)
    parent->onCancel();
}

bool Window::onLongPress()
{
  return true;
}

void Window::addChild(Window *window)
{
  auto lv_parent = lv_obj_get_parent(window->lvobj);
  if (lv_parent && (lv_parent != lvobj)) {
    lv_obj_set_parent(window->lvobj, lvobj);
  }

  children.push_back(window);
}

void Window::removeChild(Window *window)
{
  children.remove(window);
  invalidate();
}

void Window::invalidate()
{
  if (lvobj) lv_obj_invalidate(lvobj);
}

void Window::setFlexLayout(lv_flex_flow_t flow, lv_coord_t padding,
                           coord_t width, coord_t height)
{
  lv_obj_set_flex_flow(lvobj, flow);
  if ((_LV_FLEX_COLUMN & flow) || (_LV_FLEX_WRAP & flow)) {
    lv_obj_set_style_pad_row(lvobj, padding, LV_PART_MAIN);
  }
  if (!(_LV_FLEX_COLUMN & flow) || (_LV_FLEX_WRAP & flow)) {
    lv_obj_set_style_pad_column(lvobj, padding, LV_PART_MAIN);
  }
  lv_obj_set_width(lvobj, width);
  lv_obj_set_height(lvobj, height);
}

FormLine *Window::newLine(FlexGridLayout &layout)
{
  return new FormLine(this, layout);
}

void Window::show(bool visible)
{
  if (!_deleted && lvobj) {
    if (lv_obj_has_flag(lvobj, LV_OBJ_FLAG_HIDDEN) == visible) {
      if (visible)
        lv_obj_clear_flag(lvobj, LV_OBJ_FLAG_HIDDEN);
      else
        lv_obj_add_flag(lvobj, LV_OBJ_FLAG_HIDDEN);
    }
  }
}

bool Window::isVisible()
{
  return !_deleted && lvobj && !lv_obj_has_flag(lvobj, LV_OBJ_FLAG_HIDDEN);
}

bool Window::isOnScreen()
{
  // Check window is at least partially visible
  if (!isVisible()) return false;
  lv_area_t a;
  lv_obj_get_coords(lvobj, &a);
  return a.x2 >= 0 && a.x1 < LCD_W && a.y2 >= 0 && a.y1 < LCD_H;
}

void Window::enable(bool enabled)
{
  if (!_deleted && lvobj) {
    if (lv_obj_has_state(lvobj, LV_STATE_DISABLED) == enabled) {
      if (enabled)
        lv_obj_clear_state(lvobj, LV_STATE_DISABLED);
      else
        lv_obj_add_state(lvobj, LV_STATE_DISABLED);
    }
  }
}

#if defined(HARDWARE_TOUCH)
void Window::addBackButton()
{
  new ButtonBase(
      this, {0, 0, EdgeTxStyles::MENU_HEADER_HEIGHT, EdgeTxStyles::MENU_HEADER_HEIGHT},
      [=]() -> uint8_t {
        onCancel();
        return 0;
      },
      window_create);
}

void Window::addCustomButton(coord_t x, coord_t y, std::function<void()> action)
{
  new ButtonBase(
    this, {x, y, EdgeTxStyles::MENU_HEADER_HEIGHT, EdgeTxStyles::MENU_HEADER_HEIGHT},
    [=]() -> uint8_t {
      action();
      return 0;
    },
    window_create);
}
#endif

void NavWindow::onEvent(event_t event)
{
  switch (event) {
#if defined(HARDWARE_KEYS)
    case EVT_KEY_BREAK(KEY_MODEL):
      onPressMDL();
      break;

    case EVT_KEY_LONG(KEY_MODEL):
      onLongPressMDL();
      break;

    case EVT_KEY_BREAK(KEY_SYS):
      onPressSYS();
      break;

    case EVT_KEY_LONG(KEY_SYS):
      onLongPressSYS();
      break;

    case EVT_KEY_BREAK(KEY_TELE):
      onPressTELE();
      break;

    case EVT_KEY_LONG(KEY_TELE):
      onLongPressTELE();
      break;

    case EVT_KEY_BREAK(KEY_PAGEDN):
      onPressPGDN();
      break;

    case EVT_KEY_BREAK(KEY_PAGEUP):
      onPressPGUP();
      break;

    case EVT_KEY_LONG(KEY_PAGEDN):
      onLongPressPGDN();
      break;

    case EVT_KEY_LONG(KEY_PAGEUP):
      onLongPressPGUP();
      break;

    case EVT_KEY_LONG(KEY_EXIT):
      onLongPressRTN();
      break;
#endif

    default:
      if (bubbleEvents()) Window::onEvent(event);
  }
}

NavWindow::NavWindow(Window *parent, const rect_t &rect,
                     LvglCreate objConstruct) :
    Window(parent, rect, objConstruct)
{
  setWindowFlag(OPAQUE);
}

//-----------------------------------------------------------------------------

SetupCard::SetupCard(Window* parent, const rect_t& rect) : Window(parent, rect)
{
  setWindowFlag(NO_FOCUS);
  lv_obj_clear_flag(lvobj, LV_OBJ_FLAG_SCROLLABLE);
  etx_solid_bg(lvobj, COLOR_THEME_PRIMARY2_INDEX);
  etx_obj_add_style(lvobj, styles->rounded, LV_PART_MAIN);
  lv_obj_set_style_pad_all(lvobj, PAD, LV_PART_MAIN);
  lv_obj_set_flex_flow(lvobj, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(lvobj, 0, LV_PART_MAIN);
  lv_obj_set_height(lvobj, LV_SIZE_CONTENT);
}

void SetupCard::addTitle(const char* title)
{
  auto label = etx_label_create(lvobj, FONT_XS_INDEX);
  etx_txt_color(label, COLOR_THEME_SECONDARY1_INDEX);
  lv_obj_set_style_pad_left(label, ROW_PAD, LV_PART_MAIN);
  lv_obj_set_style_pad_top(label, PAD_MEDIUM, LV_PART_MAIN);
  lv_label_set_text(label, title);
  contentH += getFontHeight(FONT(XS)) + PAD_MEDIUM;
}

bool SetupCard::addRow(coord_t height)
{
  bool divider = hasRow;
  hasRow = true;
  contentH += height;
  return divider;
}

void SetupCard::addArrow(lv_obj_t* row)
{
  auto arrow = etx_label_create(row);
  etx_txt_color(arrow, COLOR_THEME_PRIMARY1_INDEX);
  lv_obj_set_style_text_opa(arrow, LV_OPA_50, LV_PART_MAIN);
  lv_label_set_text(arrow, LV_SYMBOL_RIGHT);
}

void SetupCard::addDivider(lv_obj_t* row, coord_t width)
{
  auto line = lv_obj_create(row);
  lv_obj_add_flag(line, LV_OBJ_FLAG_IGNORE_LAYOUT);
  lv_obj_clear_flag(line, LV_OBJ_FLAG_CLICKABLE);
  etx_solid_bg(line, COLOR_THEME_SECONDARY2_INDEX);
  lv_obj_set_size(line, width - ROW_PAD * 2, 1);
  lv_obj_align(line, LV_ALIGN_TOP_LEFT, 0, 0);
}

static void set_row_layout(lv_obj_t* row)
{
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_hor(row, SetupCard::ROW_PAD, LV_PART_MAIN);
  lv_obj_set_style_pad_ver(row, 0, LV_PART_MAIN);
  lv_obj_set_style_pad_column(row, PAD_MEDIUM, LV_PART_MAIN);
}

class SetupNavRow : public TextButton
{
 public:
  SetupNavRow(SetupCard* parent, const rect_t& rect, PageButtonDef& entry) :
      TextButton(parent, rect, STR_VAL(entry.title)), entry(entry)
  {
    // The card is already behind it, and a background would cut the focus
    // outline of the row above
    etx_obj_add_style(lvobj, styles->border_color[COLOR_THEME_PRIMARY2_INDEX], LV_PART_MAIN);
    etx_obj_add_style(lvobj, styles->bg_opacity_transparent, LV_PART_MAIN);
    etx_obj_add_style(lvobj, styles->bg_opacity_cover, LV_STATE_CHECKED);
    set_row_layout(lvobj);
    lv_obj_set_style_pad_hor(lvobj, SetupCard::ROW_PAD - PAD_BORDER, LV_PART_MAIN);
    etx_txt_color(label, COLOR_THEME_PRIMARY1_INDEX);
    lv_obj_set_flex_grow(label, 1);

    etx_hide_focus_ring(lvobj, true);
    lv_obj_add_event_cb(lvobj, [](lv_event_t* e) {
      if (lv_obj_has_state(lv_event_get_target(e), LV_STATE_FOCUSED)) etx_draw_row_ring(e);
    }, LV_EVENT_DRAW_POST, nullptr);

    if (this->entry.getValue) {
      value = etx_label_create(lvobj);
      etx_txt_color(value, COLOR_THEME_PRIMARY1_INDEX);
      lv_obj_set_style_text_opa(value, LV_OPA_70, LV_PART_MAIN);
      lv_label_set_text(value, "");
    }

    SetupCard::addArrow(lvobj);
    if (parent->addRow(rect.h)) {
      divider = true;
      SetupCard::addDivider(lvobj, width());
    }

    setPressHandler([=] {
      this->entry.createPage();
      return 0;
    });
    update();
  }

  void checkEvents() override
  {
    update();
    TextButton::checkEvents();
  }

 protected:
  PageButtonDef entry;
  lv_obj_t* value = nullptr;
  std::string valueText;
  bool divider = false;

  void update()
  {
    if (value) {
      auto text = entry.getValue();
      if (text != valueText) {
        valueText = text;
        lv_label_set_text(value, text.c_str());
      }
    } else if (entry.isActive) {
      check(entry.isActive());
    }
    if (entry.enabled) show(entry.enabled());
  }
};

SetupButtonGroup::SetupButtonGroup(Window* parent, const rect_t& rect, const char* title, int cols,
                                   PaddingSize padding, PageDefs pages, coord_t btnHeight) :
    SetupCard(parent, rect)
{
  if (title) addTitle(title);
  for (auto& entry : pages)
    new SetupNavRow(this, {0, 0, rect.w - PAD * 2, SetupLine::ROW_H}, entry);

  // Position of what follows on pages without automatic layout
  this->rect.h = contentHeight();
}

//-----------------------------------------------------------------------------

// Fields in the row that can take the focus, stops at two
static int countFields(lv_obj_t* obj, lv_obj_t*& field)
{
  int count = 0;
  for (uint32_t i = 0; i < lv_obj_get_child_cnt(obj) && count < 2; i += 1) {
    lv_obj_t* child = lv_obj_get_child(obj, i);
    if (lv_obj_has_flag(child, LV_OBJ_FLAG_HIDDEN)) continue;
    if (lv_obj_get_group(child)) {
      field = child;
      count += 1;
    } else {
      count += countFields(child, field);
    }
  }
  return count;
}

void RowRing::draw(lv_event_t* e)
{
  if (((RowRing*)lv_event_get_user_data(e))->shown) etx_draw_row_ring(e);
}

void RowRing::check(lv_obj_t* row)
{
  // The focus can be on something inside the field, such as its text editor
  auto focused = lv_group_get_focused(lv_group_get_default());
  auto obj = focused;
  while (obj && obj != row) obj = lv_obj_get_parent(obj);

  bool visible = false;
  if (obj) {
    lv_obj_t* field = nullptr;
    // Something else has to be in the row, or the field shows its own ring
    visible = countFields(row, field) == 1 && lv_obj_get_child_cnt(row) > 1;
    if (visible) {
      etx_hide_focus_ring(field, true);
    } else {
      // The row may have had only this field before
      for (auto f = focused; f != row; f = lv_obj_get_parent(f))
        etx_hide_focus_ring(f, false);
    }
  }

  if (!this->row && visible) {
    this->row = row;
    lv_obj_add_event_cb(row, RowRing::draw, LV_EVENT_DRAW_POST, this);
    lv_obj_add_event_cb(row, RowRing::rowDeleted, LV_EVENT_DELETE, this);
  }
  show(visible);
}

RowRing* RowRing::active = nullptr;

void RowRing::rowDeleted(lv_event_t* e)
{
  auto ring = (RowRing*)lv_event_get_user_data(e);
  ring->row = nullptr;
  if (active == ring) active = nullptr;
}

RowRing::~RowRing()
{
  if (row) {
    lv_obj_remove_event_cb_with_user_data(row, RowRing::draw, this);
    lv_obj_remove_event_cb_with_user_data(row, RowRing::rowDeleted, this);
  }
  if (active == this) active = nullptr;
}

void RowRing::show(bool visible)
{
  if (visible == shown) return;
  if (visible) {
    // Pages under a menu or dialog are not updated, so clear the last one here
    if (active) active->show(false);
    active = this;
  } else if (active == this) {
    active = nullptr;
  }
  shown = visible;
  if (row) lv_obj_invalidate(row);
}

SetupLine::SetupLine(Window* parent, coord_t y, coord_t col2, PaddingSize padding, const char* title,
                    std::function<void(Window*, coord_t, coord_t)> createEdit, coord_t lblYOffset) :
    Window(parent, {0, y, parent->width() - padding * 2, ROW_H})
{
  padAll(PAD_ZERO);
  lv_obj_clear_flag(lvobj, LV_OBJ_FLAG_SCROLLABLE);

  if (!title) {
    // The field takes the whole row and sets the height
    if (createEdit) createEdit(this, col2, PAD_TINY);
    return;
  }

  hasTitle = true;
  set_row_layout(lvobj);

  if (getTextWidth(title) >= col2 - PAD_SMALL - PAD_TINY)
    setHeight(ROW_H + EdgeTxStyles::STD_FONT_HEIGHT - PAD_MEDIUM);

  auto label = etx_label_create(lvobj);
  etx_txt_color(label, COLOR_THEME_PRIMARY1_INDEX);
  lv_label_set_long_mode(label, LV_LABEL_LONG_WRAP);
  lv_label_set_text(label, title);
  lv_obj_set_flex_grow(label, 1);

  if (!createEdit) return;
  createEdit(this, col2, PAD_TINY);

  bool arrow = false;
  for (auto child : children)
    if (child->setRowStyle()) arrow = true;
  if (children.size() == 1) {
    field = children.front();
    if (arrow) SetupCard::addArrow(lvobj);
  }
}

void SetupLine::checkEvents()
{
  if (hasTitle) ring.check(lvobj);
  Window::checkEvents();
}

void SetupLine::onClicked()
{
  if (field && lv_obj_has_state(field->getLvObj(), LV_STATE_DISABLED)) return;
  if (field)
    field->onClicked();
  else
    Window::onClicked();
}

// Add a row to the card, or start a new card for a heading (a row without a field)
SetupLine* SetupLine::addToCard(SetupCard*& card, Window* parent, coord_t& y, coord_t col2, PaddingSize padding,
                                const char* title, std::function<void(Window*, coord_t, coord_t)> createEdit)
{
  if (!card || (!createEdit && card->contentHeight() > SetupCard::PAD * 2)) {
    if (card) y += card->contentHeight() + SetupCard::GAP;
    card = new SetupCard(parent, {0, y, parent->width() - padding * 2, 0});
    lv_obj_set_height(card->getLvObj(), LV_SIZE_CONTENT);
  }

  if (!createEdit) {
    if (title) card->addTitle(title);
    return nullptr;
  }

  auto line = new SetupLine(card, 0, col2, PAD_ZERO, title, createEdit);
  line->setWidth(card->width() - SetupCard::PAD * 2);
  if (card->addRow(line->height()) && title)
    SetupCard::addDivider(line->getLvObj(), line->width());
  return line;
}

coord_t SetupLine::showLines(Window* parent, coord_t y, coord_t col2, PaddingSize padding, SetupLineDef* setupLines, int lineCount)
{
  SetupCard* card = nullptr;

  for (int i = 0; i < lineCount; i += 1)
#if !defined(ALL_LANGS)
    addToCard(card, parent, y, col2, padding, setupLines[i].title, setupLines[i].createEdit);
#else
    addToCard(card, parent, y, col2, padding, setupLines[i].title ? setupLines[i].title() : nullptr, setupLines[i].createEdit);
#endif

  if (card) y += card->contentHeight() + SetupCard::GAP;
  return y;
}
