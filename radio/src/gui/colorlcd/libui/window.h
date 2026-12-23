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

#pragma once

#include <functional>
#include <list>
#include <string>

#include "definitions.h"
#include "LvglWrapper.h"
#include "bitmapbuffer.h"
#include "libopenui_defines.h"
#include "edgetx_helpers.h"
#include "etx_lv_theme.h"

typedef uint32_t WindowFlags;

#if !defined(_GNUC_)
#undef OPAQUE
#endif

constexpr WindowFlags OPAQUE = 1u << 0u;
constexpr WindowFlags NO_FOCUS = 1u << 1u;

typedef lv_obj_t *(*LvglCreate)(lv_obj_t *);

class FlexGridLayout;
class FormLine;

class Window
{
 public:
  Window(const rect_t &rect);
  Window(Window *parent, const rect_t &rect, LvglCreate objConstruct = nullptr);

  virtual ~Window();

#if defined(DEBUG_WINDOWS)
  virtual std::string getName() const;
  std::string getRectString() const;
  std::string getIndentString() const;
  std::string getWindowDebugString(const char *name = nullptr) const;
#endif

  Window *getParent() const { return parent; }

  Window *getFullScreenWindow();

  void setWindowFlag(WindowFlags flag);
  void clearWindowFlag(WindowFlags flag);
  bool hasWindowFlag(WindowFlags flag) const { return windowFlags & flag; }

  void setTextFlag(LcdFlags flag);
  void clearTextFlag(LcdFlags flag);
  LcdFlags getTextFlags() const { return textFlags; }

  typedef std::function<void()> CloseHandler;
  void setCloseHandler(CloseHandler h) { closeHandler = std::move(h); }

  typedef std::function<void(bool)> FocusHandler;
  void setFocusHandler(FocusHandler h) { focusHandler = std::move(h); }

  typedef std::function<void(coord_t, coord_t)> ScrollHandler;
  void setScrollHandler(ScrollHandler h) { scrollHandler = std::move(h); }

  virtual void clear();
  virtual void deleteLater(bool detach = true, bool trash = true);

  bool hasFocus() const;

  void setRect(rect_t value)
  {
    rect = value;
    lv_obj_set_pos(lvobj, rect.x, rect.y);
    lv_obj_set_size(lvobj, rect.w, rect.h);
  }

  void setWidth(coord_t value)
  {
    rect.w = value;
    lv_obj_set_width(lvobj, rect.w);
  }

  void setHeight(coord_t value)
  {
    rect.h = value;
    lv_obj_set_height(lvobj, rect.h);
  }

  void setTop(coord_t y)
  {
    rect.y = y;
    lv_obj_set_pos(lvobj, rect.x, rect.y);
  }

  void setSize(coord_t w, coord_t h)
  {
    rect.w = w;
    rect.h = h;
    lv_obj_set_size(lvobj, w, h);
  }

  void setPos(coord_t x, coord_t y)
  {
    rect.x = x;
    rect.y = y;
    lv_obj_set_pos(lvobj, x, y);
  }

  coord_t left() const { return rect.x; }

  coord_t right() const { return rect.x + rect.w; }

  coord_t top() const { return rect.y; }

  coord_t bottom() const { return rect.y + rect.h; }

  coord_t width() const { return rect.w; }

  coord_t height() const { return rect.h; }

  rect_t getRect() const { return rect; }

  void padLeft(coord_t pad);
  void padRight(coord_t pad);
  void padTop(coord_t pad);
  void padBottom(coord_t pad);
  void padAll(PaddingSize pad);

  void padRow(coord_t pad);
  void padColumn(coord_t pad);

  virtual void onEvent(event_t event);
  // The focus moved to something inside this window
  virtual void updateFocusRing() {}

  virtual void onClicked();
  virtual void onCancel();
  virtual bool onLongPress();
  virtual void onPressed() {}
  virtual void onReleased() {}

  void invalidate();

  void bringToTop();

  virtual void checkEvents();

  void attach(Window *window);

  void detach();

  bool deleted() const { return _deleted; }

#if defined(HARDWARE_TOUCH)
  void addBackButton();
  void addCustomButton(coord_t x, coord_t y, std::function<void()> action);
#endif

  inline lv_obj_t *getLvObj() { return lvobj; }

  virtual bool isTopBar() { return false; }

  // Restyle a field as the plain value at the right of a settings row.
  // Returns true if the row should show an arrow after it.
  virtual bool setRowStyle() { return false; }
  virtual bool isWidgetsContainer() { return false; }
  virtual bool isNavWindow() { return false; }
  virtual bool isPageGroup() { return false; }

  virtual bool isBubblePopup() { return false; }

  void setFlexLayout(lv_flex_flow_t flow = LV_FLEX_FLOW_COLUMN,
                     lv_coord_t padding = PAD_TINY, coord_t width = LV_PCT(100),
                     coord_t height = LV_SIZE_CONTENT);
  FormLine *newLine(FlexGridLayout &layout);

  virtual void show(bool visible = true);
  void hide() { show(false); }
  bool isVisible();
  bool isOnScreen();
  virtual void enable(bool enabled = true);
  void disable() { enable(false); }

  void disableForcedScroll() { noForcedScroll = true; }
  bool isNoForcedScroll() const { return noForcedScroll; }
  void setNoForcedScroll(bool value) { noForcedScroll = value; }

  void pushLayer(bool hideParent = false);
  void popLayer();

 protected:
  static std::list<Window *> trash;

  rect_t rect;

  Window *parent = nullptr;
  lv_obj_t *lvobj = nullptr;

  std::list<Window *> children;

  WindowFlags windowFlags = 0;
  LcdFlags textFlags = 0;
  bool noForcedScroll = false;

  bool _deleted = false;
  static bool _longPressed;

  bool loaded = false;
  bool layerCreated = false;
  bool parentHidden = false;

  CloseHandler closeHandler;
  FocusHandler focusHandler;
  std::function<void(coord_t, coord_t)> scrollHandler;

  void deleteChildren();

  virtual void addChild(Window *window);
  void removeChild(Window *window);

  void eventHandler(lv_event_t *e);
  static void window_event_cb(lv_event_t *e);

  static void delayLoader(lv_event_t* e);
  void delayLoad();
  virtual void delayedInit() {}
  virtual bool redrawAfterLoad() const { return false; }
};

class NavWindow : public Window
{
 public:
  NavWindow(Window *parent, const rect_t &rect,
            LvglCreate objConstruct = nullptr);

  bool isNavWindow() override { return true; }

#if defined(HARDWARE_KEYS)
  virtual void onPressSYS() {}
  virtual void onLongPressSYS() {}
  virtual void onPressMDL() {}
  virtual void onLongPressMDL() {}
  virtual void onPressTELE() {}
  virtual void onLongPressTELE() {}
  virtual void onPressPGUP() {}
  virtual void onPressPGDN() {}
  virtual void onLongPressPGUP() {}
  virtual void onLongPressPGDN() {}
  virtual void onLongPressRTN() {}
#endif

 protected:
  virtual bool bubbleEvents() { return true; }
  void onEvent(event_t event) override;
};

struct PageButtonDef {
  STR_TYP title;
  std::function<void()> createPage;
  std::function<bool()> isActive;
  std::function<bool()> enabled;
  std::function<std::string()> getValue;  // shown at the right of the row

  PageButtonDef(
                STR_TYP title,
                std::function<void()> createPage,
                std::function<bool()> isActive = nullptr,
                std::function<bool()> enabled = nullptr,
                std::function<std::string()> getValue = nullptr) :
    title(title), createPage(std::move(createPage)), isActive(std::move(isActive)), enabled(std::move(enabled)),
    getValue(std::move(getValue))
  {}
};

// Rounded card holding a column of settings rows
class SetupCard : public Window
{
 public:
  SetupCard(Window* parent, const rect_t& rect);

#if defined(DEBUG_WINDOWS)
  std::string getName() const override { return "SetupCard"; }
#endif

  void addTitle(const char* title);

  // Called by each row: adds up the height, and returns whether the row needs
  // a divider above it.
  bool addRow(coord_t height);

  coord_t contentHeight() const { return contentH; }

  static constexpr coord_t PAD = PAD_OUTLINE + 1;  // room for a row's focus outline
  static constexpr coord_t GAP = PAD_LARGE;        // between cards
  static constexpr coord_t ROW_PAD = PAD_LARGE;

  // Add the arrow and the divider of a row
  static void addArrow(lv_obj_t* row);
  static void addDivider(lv_obj_t* row, coord_t width);

 protected:
  coord_t contentH = PAD * 2;
  bool hasRow = false;
};

// Rows that each open a page
class SetupButtonGroup : public SetupCard
{
 public:
  typedef std::list<PageButtonDef> PageDefs;

  SetupButtonGroup(Window* parent, const rect_t& rect, const char* title, int cols,
                   PaddingSize padding, PageDefs pages, coord_t btnHeight = EdgeTxStyles::UI_ELEMENT_HEIGHT);

 protected:
};

struct SetupLineDef {
  STR_TYP title;
  std::function<void(Window*, coord_t, coord_t)> createEdit;
};

// Shows the focus ring around a whole row while its only field has the focus.
// Rows with several fields keep the ring on the field, to show which one it is.
class RowRing
{
 public:
  ~RowRing();
  void check(lv_obj_t* row);

 protected:
  lv_obj_t* row = nullptr;
  bool shown = false;
  static RowRing* active;

  void show(bool visible);

  static void draw(lv_event_t* e);
  static void rowDeleted(lv_event_t* e);
};

// One settings row: label on the left, field on the right. In a SetupCard it is
// added below the previous row.
class SetupLine : public Window
{
 public:
  SetupLine(Window* parent, coord_t y, coord_t col2, PaddingSize padding, const char* title,
    std::function<void(Window*, coord_t, coord_t)> createEdit, coord_t lblYOffset = 0);

  static coord_t showLines(Window* parent, coord_t y, coord_t col2, PaddingSize padding, SetupLineDef* setupLines, int lineCount);

  static SetupLine* addToCard(SetupCard*& card, Window* parent, coord_t& y, coord_t col2, PaddingSize padding,
                              const char* title, std::function<void(Window*, coord_t, coord_t)> createEdit);

  static constexpr coord_t ROW_H = EdgeTxStyles::UI_ELEMENT_HEIGHT + PAD_TINY * 2;

  // A tap anywhere on the row opens its field
  void onClicked() override;
  void checkEvents() override;
  void updateFocusRing() override { if (hasTitle) ring.check(lvobj); }

 protected:
  RowRing ring;
  bool hasTitle = false;
  Window* field = nullptr;
};
