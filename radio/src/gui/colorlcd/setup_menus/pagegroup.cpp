/*
 * Copyright (C) EdgeTX
 *
 * Based on code named
 *   opentx - https://github.com/opentx/opentx
 *   th9x - http://code.google.com/p/th9x
 *   er9x - http://code.google.com/p/er9x
 *   gruvin9x - http://code.google.com/p/gruvin9x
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

#include "pagegroup.h"

#include "onetx_settings.h"
#include "theme_manager.h"
#include "etx_lv_theme.h"
#include "view_main.h"
#include "topbar.h"
#include "model_select.h"
#include "os/time.h"
#include "view_channels.h"
#include "screen_setup.h"
#include "keyboard_base.h"
#include "scroll_hint.h"
#include "menu.h"

#if defined(DEBUG)
static uint32_t dsms, dems, end_ms, start_ms;
static bool timepg = false;

static void on_draw_begin(lv_event_t* e)
{
  if (timepg) {
    dsms = time_get_ms();
  }
}
static void on_draw_end(lv_event_t* e)
{
  timepg = false;
  dems = time_get_ms();
  TRACE("tab time: build %ld layout %ld draw %ld total %ld",
        end_ms - start_ms, dsms - end_ms, dems - dsms, dems - start_ms);
}
#endif

//-----------------------------------------------------------------------------

#if VERSION_MAJOR == 2
class PageGroupIconButton : public ButtonBase
{
 public:
  PageGroupIconButton(Window* parent, const rect_t& rect, PageGroupItem* page, int idx) :
      ButtonBase(parent, rect, nullptr, window_create), pageTab(page), index(idx)
  {
    etx_header_tile(lvobj);
    icon = new StaticIcon(this, 0, 0, pageTab->getIcon(), COLOR_THEME_QM_FG_INDEX);
    icon->shrink(80);  // leave some room around it
    icon->center(width(), height());
    show(isVisible());
  }

#if defined(DEBUG_WINDOWS)
  std::string getName() const override
  {
    return "PageGroupIconButton(" + std::to_string(index) + ")";
  }
#endif

  bool isVisible() const { return pageTab->isVisible(); }

 protected:
  PageGroupItem* pageTab;
  int index;
  StaticIcon* icon = nullptr;

  void checkEvents() override
  {
    show(isVisible());
    // The selected tab sits on the focus color
    icon->setColor(checked() ? COLOR_THEME_QM_BG_INDEX : COLOR_THEME_QM_FG_INDEX);
    ButtonBase::checkEvents();
  }
};
#endif

#if SIDE_MENU
//-----------------------------------------------------------------------------

class SideMenuItem : public ButtonBase
{
 public:
  SideMenuItem(Window* parent, const rect_t& rect, PageGroupItem* page) :
      ButtonBase(parent, rect, nullptr, window_create), page(page)
  {
    etx_obj_add_style(lvobj, styles->rounded, LV_PART_MAIN);
    etx_solid_bg(lvobj, COLOR_THEME_FOCUS_INDEX, LV_STATE_CHECKED);

    auto label = etx_label_create(lvobj, FONT_XS_INDEX);
    lv_label_set_long_mode(label, LV_LABEL_LONG_DOT);
    lv_label_set_text(label, replaceAll(page->getTitle(), "\n", " ").c_str());
    // Set on the label too: checked is not passed on to children
    etx_txt_color(label, COLOR_THEME_PRIMARY1_INDEX);
    etx_txt_color(label, COLOR_THEME_PRIMARY2_INDEX, LV_STATE_CHECKED);
    text = label;

    line = lv_obj_create(lvobj);
    etx_solid_bg(line, COLOR_THEME_SECONDARY2_INDEX);
    setTextSize(false);
  }

  // Large: the size used on the pages. It needs most of the width.
  void setTextSize(bool large)
  {
    coord_t pad = large ? PAD_SMALL : PAD_LARGE;
    etx_font(text, large ? FONT_STD_INDEX : FONT_XS_INDEX);
    lv_obj_set_size(text, width() - pad - (large ? 0 : pad), large ? (coord_t)EdgeTxStyles::STD_FONT_HEIGHT : LINE_H);
    lv_obj_align(text, LV_ALIGN_LEFT_MID, pad, 0);
    lv_obj_set_pos(line, pad, height() - 1);
    lv_obj_set_size(line, width() - pad * 2, 1);
  }

#if defined(DEBUG_WINDOWS)
  std::string getName() const override { return "SideMenuItem"; }
#endif

  bool isEnabled() const { return page->isVisible(); }

  void select(bool selected)
  {
    check(selected);
    if (selected)
      lv_obj_add_state(text, LV_STATE_CHECKED);
    else
      lv_obj_clear_state(text, LV_STATE_CHECKED);
  }

  void showLine(bool visible)
  {
    if (visible)
      lv_obj_clear_flag(line, LV_OBJ_FLAG_HIDDEN);
    else
      lv_obj_add_flag(line, LV_OBJ_FLAG_HIDDEN);
  }

  static LAYOUT_VAL_SCALED(LINE_H, 16)

 protected:
  PageGroupItem* page;
  lv_obj_t* text = nullptr;
  lv_obj_t* line = nullptr;
};

// Card on the left listing the pages of a group. Only whole rows are shown;
// an arrow at the bottom means there are more below.
class PageGroupSideMenu : public Window
{
 public:
  PageGroupSideMenu(Window* parent, PageGroupBase* menu) :
      Window(parent, {EdgeTxStyles::SIDE_MENU_X, MENU_Y, EdgeTxStyles::SIDE_MENU_W, MENU_H}),
      menu(menu)
  {
    setWindowFlag(NO_FOCUS);
    padAll(PAD_ZERO);
    etx_solid_bg(lvobj, COLOR_THEME_PRIMARY2_INDEX);
    etx_obj_add_style(lvobj, styles->rounded, LV_PART_MAIN);
    lv_obj_clear_flag(lvobj, LV_OBJ_FLAG_SCROLLABLE);

    list = new Window(this, {PAD_SMALL, PAD_SMALL, EdgeTxStyles::SIDE_MENU_W - PAD_SMALL * 2, ROWS * ROW_H});
    list->setWindowFlag(NO_FOCUS);
    list->padAll(PAD_ZERO);
    lv_obj_set_scrollbar_mode(list->getLvObj(), LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_scroll_dir(list->getLvObj(), LV_DIR_VER);
    lv_obj_clear_flag(list->getLvObj(), LV_OBJ_FLAG_SCROLL_MOMENTUM);
    lv_obj_add_event_cb(list->getLvObj(), onScrollEnd, LV_EVENT_SCROLL_END, this);

    more = new ButtonBase(
        this, {0, PAD_SMALL + ROWS * ROW_H, EdgeTxStyles::SIDE_MENU_W, MENU_H - PAD_SMALL - ROWS * ROW_H},
        [=]() -> uint8_t {
          scrollToRow(firstRow() + ROWS);
          return 0;
        },
        window_create);
    less = new ButtonBase(
        this, {0, 0, EdgeTxStyles::SIDE_MENU_W, PAD_SMALL},
        [=]() -> uint8_t {
          scrollToRow(firstRow() - ROWS);
          return 0;
        },
        window_create);
    for (auto strip : {more, less}) {
      auto arrow = etx_label_create(strip->getLvObj());
      etx_txt_color(arrow, COLOR_THEME_PRIMARY1_INDEX);
      lv_label_set_text(arrow, strip == more ? LV_SYMBOL_DOWN : LV_SYMBOL_UP);
      lv_obj_center(arrow);
      strip->hide();
    }
  }

#if defined(DEBUG_WINDOWS)
  std::string getName() const override { return "PageGroupSideMenu"; }
#endif

  void addPage(PageGroupItem* page)
  {
    int idx = items.size();
    updateTextSize();
    auto item = new SideMenuItem(list, {0, 0, list->width(), ROW_H}, page);
    item->setTextSize(largeText);
    item->setPressHandler([=]() -> uint8_t {
      menu->setCurrentTab(idx);
      return idx == current;
    });
    items.emplace_back(item);
    updateLayout();
  }

  // Large text gets some extra width from the margin, so that the page itself
  // stays as it is
  void updateTextSize()
  {
    bool large = onetxSettings().largeMenuText;
    if (large == largeText) return;
    largeText = large;

    coord_t extra = large ? EdgeTxStyles::SIDE_MENU_X - PAD_SMALL : 0;
    coord_t w = EdgeTxStyles::SIDE_MENU_W + extra;
    setRect({(coord_t)(EdgeTxStyles::SIDE_MENU_X - extra), MENU_Y, w, MENU_H});
    less->setWidth(w);
    more->setWidth(w);
    list->setWidth(w - PAD_SMALL * 2);
    for (auto item : items) {
      item->setWidth(w - PAD_SMALL * 2);
      item->setTextSize(large);
    }
  }

  void setCurrent(int idx)
  {
    updateTextSize();
    current = idx;
    for (int i = 0; i < (int)items.size(); i += 1) items[i]->select(i == idx);
    updateLayout();

    int row = 0;
    for (int i = 0; i < idx; i += 1)
      if (items[i]->isEnabled()) row += 1;
    if (row < firstRow())
      scrollToRow(row);
    else if (row >= firstRow() + ROWS)
      scrollToRow(row - ROWS + 1);
  }

  void checkEvents() override
  {
    updateTextSize();
    updateLayout();
    Window::checkEvents();
  }

  static constexpr coord_t MENU_Y = EdgeTxStyles::MENU_HEADER_HEIGHT + PAD_LARGE;
  static constexpr coord_t MENU_H = LCD_H - MENU_Y - PAD_LARGE;
  static constexpr coord_t ROW_H = EdgeTxStyles::UI_ELEMENT_HEIGHT;
  static LAYOUT_VAL_SCALED(ARROW_H, 18)
  static constexpr int ROWS = (MENU_H - PAD_SMALL - ARROW_H) / ROW_H;

 protected:
  PageGroupBase* menu;
  Window* list = nullptr;
  ButtonBase* more = nullptr;
  ButtonBase* less = nullptr;
  std::vector<SideMenuItem*> items;
  int current = -1;
  int rows = 0;
  bool largeText = false;

  int firstRow() const
  {
    return (lv_obj_get_scroll_y(list->getLvObj()) + ROW_H / 2) / ROW_H;
  }

  void scrollToRow(int row)
  {
    row = max(0, min(row, rows - ROWS));
    lv_obj_scroll_to_y(list->getLvObj(), row * ROW_H, LV_ANIM_OFF);
    updateArrows();
  }

  static void onScrollEnd(lv_event_t* e)
  {
    // Settle on whole rows after dragging
    auto self = (PageGroupSideMenu*)lv_event_get_user_data(e);
    if (lv_obj_get_scroll_y(self->list->getLvObj()) % ROW_H)
      self->scrollToRow(self->firstRow());
  }

  void updateLayout()
  {
    int row = 0;
    SideMenuItem* last = nullptr;
    for (int i = 0; i < (int)items.size(); i += 1) {
      auto item = items[i];
      item->show(item->isEnabled());
      if (!item->isEnabled()) continue;
      if (item->top() != row * ROW_H) item->setTop(row * ROW_H);
      // No divider touching the selected item
      if (last) last->showLine(!last->checked() && !item->checked());
      last = item;
      row += 1;
    }
    if (last) last->showLine(false);
    rows = row;
    updateArrows();
  }

  // The list always shows the same number of whole rows. The space that is left
  // goes to the arrow, or to both arrows if there is more in both directions.
  void updateArrows()
  {
    bool up = firstRow() > 0, down = firstRow() + ROWS < rows;
    constexpr coord_t listH = ROWS * ROW_H, space = MENU_H - listH;
    coord_t y = !up ? (coord_t)PAD_SMALL : down ? space / 2 : space - PAD_SMALL;
    if (y != list->top()) {
      list->setTop(y);
      less->setHeight(y);
      more->setTop(y + listH);
      more->setHeight(space - y);
    }
    less->show(up);
    more->show(down);
  }
};
#endif

//-----------------------------------------------------------------------------

PageGroupHeaderBase::PageGroupHeaderBase(Window* parent, coord_t height, EdgeTxIcon icon, const char* parentTitle, PageGroupBase* menu, bool usePageList) :
    Window(parent, {0, 0, LCD_W, height}), menu(menu)
{
    etx_header_bar(lvobj, height);

#if VERSION_MAJOR == 2
    new HeaderBackTile(this);
#else
    hdrIcon = new HeaderIcon(this, icon);

    new HeaderBackIcon(this);

    parentLabel = etx_label_create(lvobj);
    etx_txt_color(parentLabel, COLOR_THEME_QM_FG_INDEX);
    lv_obj_set_pos(parentLabel, PageHeader::PAGE_TITLE_LEFT, PageHeader::PAGE_TITLE_TOP);
    lv_obj_set_size(parentLabel, LCD_W - PageHeader::PAGE_TITLE_LEFT - PageGroup::PAGE_GROUP_BACK_BTN_W * 2 - PAD_LARGE * 2, EdgeTxStyles::STD_FONT_HEIGHT);
    lv_label_set_text(parentLabel, parentTitle);
#endif

    titleLabel = etx_label_create(lvobj);
    etx_txt_color(titleLabel, COLOR_THEME_QM_FG_INDEX);

#if VERSION_MAJOR == 2
    etx_font(titleLabel, FONT_BOLD_INDEX);
    lv_obj_set_style_pad_left(titleLabel, PAD_LARGE, LV_PART_MAIN);
    lv_obj_set_style_pad_top(titleLabel, 1, LV_PART_MAIN);
    lv_obj_set_pos(titleLabel, 0, PageGroup::PAGE_GROUP_TOP_BAR_H);
    lv_obj_set_size(titleLabel, LCD_W, PageGroup::PAGE_GROUP_ALT_TITLE_H);
#else
    lv_obj_set_pos(titleLabel, PageHeader::PAGE_TITLE_LEFT, PageHeader::PAGE_TITLE_TOP + EdgeTxStyles::STD_FONT_HEIGHT);
    lv_obj_set_size(titleLabel, LCD_W - PageHeader::PAGE_TITLE_LEFT - PageGroup::PAGE_GROUP_BACK_BTN_W * 2 - PAD_LARGE * 2, EdgeTxStyles::STD_FONT_HEIGHT);
#endif

    setTitle("");

#if VERSION_MAJOR == 2
    pageList = usePageList;
    if (pageList) {
      Window* box = this;
      coord_t x = PageHeader::PAGE_TITLE_LEFT, y = 0, w = LCD_W - x;
#if !SIDE_MENU
      // The title opens the list of pages, and arrows step through them
      constexpr coord_t STEP = EdgeTxStyles::HEADER_TILE + EdgeTxStyles::HEADER_GAP;
      y = EdgeTxStyles::HEADER_GAP;
      w = LCD_W - EdgeTxStyles::HEADER_TILES_LEFT - STEP * 2 - EdgeTxStyles::HEADER_GAP;
      box = new ButtonBase(this, {EdgeTxStyles::HEADER_TILES_LEFT, y, w, EdgeTxStyles::HEADER_TILE},
                           [=]() -> uint8_t { openPageList(parentTitle); return 0; }, window_create);
      etx_header_tile(box->getLvObj());
      auto arrow = etx_label_create(box->getLvObj());
      etx_txt_color(arrow, COLOR_THEME_QM_FG_INDEX);
      lv_label_set_text(arrow, LV_SYMBOL_DOWN);
      lv_obj_align(arrow, LV_ALIGN_RIGHT_MID, -PAD_LARGE, 0);
      x = PAD_LARGE;
      w -= PAD_LARGE * 3 + EdgeTxStyles::STD_FONT_HEIGHT;

      for (int dir = -1; dir <= 1; dir += 2) {
        auto btn = new ButtonBase(this, {(coord_t)(LCD_W - STEP * (dir < 0 ? 2 : 1)), EdgeTxStyles::HEADER_GAP,
                                         EdgeTxStyles::HEADER_TILE, EdgeTxStyles::HEADER_TILE},
                                  [=]() -> uint8_t { chgTab(dir); return 0; }, window_create);
        etx_header_tile(btn->getLvObj());
        auto label = etx_label_create(btn->getLvObj());
        etx_txt_color(label, COLOR_THEME_QM_FG_INDEX);
        lv_label_set_text(label, dir < 0 ? LV_SYMBOL_LEFT : LV_SYMBOL_RIGHT);
        lv_obj_center(label);
      }
#endif

      parentLabel = etx_label_create(box->getLvObj(), FONT_XS_INDEX);
      etx_txt_color(parentLabel, COLOR_THEME_QM_FG_INDEX);
      lv_obj_set_pos(parentLabel, x, PageHeader::PAGE_TITLE_TOP - y);
      lv_label_set_text(parentLabel, parentTitle);

      lv_obj_set_parent(titleLabel, box->getLvObj());
      lv_obj_set_style_pad_all(titleLabel, 0, LV_PART_MAIN);
      lv_label_set_long_mode(titleLabel, LV_LABEL_LONG_DOT);
      lv_obj_set_pos(titleLabel, x, PageHeader::PAGE_TITLE2_TOP - y);
      lv_obj_set_size(titleLabel, w, EdgeTxStyles::STD_FONT_HEIGHT);

#if SIDE_MENU
      sideMenu = new PageGroupSideMenu(parent, menu);
#endif
      return;
    }
#endif

#if VERSION_MAJOR == 2
    carousel = new Window(this, 
                          {EdgeTxStyles::HEADER_TILES_LEFT, EdgeTxStyles::HEADER_GAP,
                           LCD_W - EdgeTxStyles::HEADER_TILES_LEFT, EdgeTxStyles::HEADER_TILE});
    carousel->padAll(PAD_ZERO);
    carousel->setWindowFlag(NO_FOCUS);
#endif
}

#if VERSION_MAJOR == 2
void PageGroupHeaderBase::openPageList(const char* title)
{
  auto list = new Menu();
  list->setTitle(title);
  int row = 0, current = 0;
  for (uint8_t i = 0; i < pages.size(); i += 1) {
    if (!pages[i]->isVisible()) continue;
    if (i == currentIndex) current = row;
    list->addLine(replaceAll(pages[i]->getTitle(), "\n", " "), [=]() { menu->setCurrentTab(i); });
    row += 1;
  }
  list->select(current);
}

coord_t PageGroupHeaderBase::getX(uint8_t idx)
{
  coord_t x = 0;
  for (uint8_t i = 0; i < idx; i += 1)
    if (buttons[i]->isVisible())
      x += TAB_WIDTH + EdgeTxStyles::HEADER_GAP;
  return x;
}
#endif

void PageGroupHeaderBase::setCurrentIndex(uint8_t index)
{
  if (index < pages.size()) {
#if VERSION_MAJOR == 2
#if SIDE_MENU
    if (sideMenu) sideMenu->setCurrent(index);
#endif
    if (index < buttons.size()) {
      if (currentIndex < buttons.size()) buttons[currentIndex]->check(false);
      currentIndex = index;
      buttons[currentIndex]->check(true);
      coord_t x = getX(currentIndex);
      coord_t sx = lv_obj_get_scroll_x(carousel->getLvObj());
      if (x + TAB_WIDTH - sx > carousel->width()) {
        lv_obj_scroll_to(carousel->getLvObj(), x + TAB_WIDTH - carousel->width(), 0, LV_ANIM_OFF);
      } else if (x < sx) {
        lv_obj_scroll_to(carousel->getLvObj(), x, 0, LV_ANIM_OFF);
      }
    }
#endif
    currentIndex = index;
  }
}

void PageGroupHeaderBase::setTitle(const char* title)
{
  if (titleLabel) {
#if VERSION_MAJOR == 2
    std::string s = replaceAll(title, "\n", " ");
    lv_label_set_text(titleLabel, s.c_str());
#else
    lv_label_set_text(titleLabel, title);
#endif
  }
}

void PageGroupHeaderBase::setIcon(EdgeTxIcon newIcon)
{
  if (hdrIcon) hdrIcon->setIcon(newIcon);
}

void PageGroupHeaderBase::addTab(PageGroupItem* page)
{
  pages.emplace_back(page);

#if VERSION_MAJOR == 2
#if SIDE_MENU
  if (sideMenu) sideMenu->addPage(page);
#endif
  if (pageList) return;

  uint8_t idx = buttons.size();
  auto btn = new PageGroupIconButton(
      carousel, {getX(idx), 0, TAB_WIDTH, EdgeTxStyles::HEADER_TILE}, page, idx);
  btn->setPressHandler([=]() {
    menu->setCurrentTab(idx);
    return true;
  });
  btn->show(btn->isVisible());
  buttons.emplace_back(btn);
#endif
}

bool PageGroupHeaderBase::hasSubMenu(QMPage qmPage)
{
  for (uint8_t i = 0; i < pages.size(); i += 1) {
    if (pages[i]->pageId() == qmPage)
      return true;
  }
  return false;
}

void PageGroupHeaderBase::deleteLater(bool detach, bool trash)
{
  if (deleted()) return;

  for (uint8_t i = 0; i < pages.size(); i += 1)
    delete pages[i];
  pages.clear();

  Window::deleteLater(detach, trash);
}

#if VERSION_MAJOR == 2
void PageGroupHeaderBase::checkEvents()
{
  for (uint8_t i = 0; i < buttons.size(); i += 1) {
    buttons[i]->setPos(getX(i), 0);
  }

  Window::checkEvents();
}
#endif

//-----------------------------------------------------------------------------

class PageGroupHeader : public PageGroupHeaderBase
{
 public:
  PageGroupHeader(PageGroup* menu, EdgeTxIcon icon, const char* parentTitle) :
      PageGroupHeaderBase(menu,
                          PageGroup::hasPageList(icon) ? (coord_t)PageGroup::PAGE_GROUP_TOP_BAR_H
                                                       : PageGroup::PAGE_GROUP_TOP_BAR_H + PageGroup::PAGE_GROUP_ALT_TITLE_H,
                          icon, parentTitle, menu, PageGroup::hasPageList(icon))
  {
  }

#if defined(DEBUG_WINDOWS)
  std::string getName() const override { return "PageGroupHeader"; }
#endif

  void chgTab(int dir) override
  {
    int idx = currentIndex;
    do {
      idx += dir;
      if (idx < 0) idx = pages.size() - 1;
      if (idx >= (int)pages.size()) idx = 0;
    } while (!pages[idx]->isVisible());
    menu->setCurrentTab(idx);
  }

  void updateLayout()
  {
    for (uint8_t i = 0; i < pages.size(); i += 1) {
      pages[i]->update(i);
    }
  }

 protected:
  void checkEvents() override
  {
    updateLayout();
    PageGroupHeaderBase::checkEvents();
  }
};

//-----------------------------------------------------------------------------

PageGroupBase::PageGroupBase(const rect_t& bodyRect, EdgeTxIcon icon) :
    NavWindow(MainWindow::instance(), {0, 0, LCD_W, LCD_H}), icon(icon)
{
  etx_solid_bg(lvobj);

  pushLayer(true);

  body = new Window(this, bodyRect);
  body->setWindowFlag(NO_FOCUS);
  lv_obj_set_style_max_height(body->getLvObj(), bodyRect.h, LV_PART_MAIN);
  // Pages with a flex layout set their width to 100% of the screen
  lv_obj_set_style_max_width(body->getLvObj(), bodyRect.w, LV_PART_MAIN);
  etx_scrollbar(body->getLvObj());

  scrollHint = new ScrollHint(this, body);

#if defined(DEBUG)
  lv_obj_add_event_cb(lvobj, on_draw_begin, LV_EVENT_COVER_CHECK, nullptr);
  lv_obj_add_event_cb(lvobj, on_draw_end, LV_EVENT_DRAW_POST_END, nullptr);
#endif
}

void PageGroupBase::checkEvents()
{
  if (deleted()) return;

  NavWindow::checkEvents();
  if (currentTab) {
    currentTab->checkEvents();
  }
}

void PageGroupBase::onClicked() { Keyboard::hide(false); }

void PageGroupBase::onCancel()
{
  if (quickMenu) quickMenu->closeMenu();
  quickMenu = nullptr;
  deleteLater();
}

uint8_t PageGroupBase::tabCount() const
{
  return header->tabCount();
}

void PageGroupBase::addTab(PageGroupItem* page)
{
  header->addTab(page);
  if (!currentTab) {
    setCurrentTab(0);
  }
}

void PageGroupBase::setCurrentTab(unsigned index)
{
  if (deleted()) return;

  header->setCurrentIndex(index);

  PageGroupItem* tab = header->pageTab(index);

  if (tab != currentTab && !deleted()) {
    header->setTitle(tab->getTitle().c_str());
#if VERSION_MAJOR > 2
    header->setIcon(tab->getIcon());
#endif

    QuickMenu::setCurrentPage(tab->pageId(), icon);

    lv_obj_enable_style_refresh(false);

    body->clear();
    if (currentTab)
      currentTab->cleanup();
    currentTab = tab;

#if defined(DEBUG)
    start_ms = time_get_ms();
    timepg = true;
#endif

    static lv_style_prop_t remStyles[] = {
        LV_STYLE_FLEX_FLOW,  LV_STYLE_LAYOUT,    LV_STYLE_PAD_ROW,
        LV_STYLE_PAD_COLUMN, LV_STYLE_PAD_LEFT,  LV_STYLE_PAD_RIGHT,
        LV_STYLE_PAD_TOP,    LV_STYLE_PAD_BOTTOM};
    for (uint8_t i = 0; i < DIM(remStyles); i += 1)
      lv_obj_remove_local_style_prop(body->getLvObj(), remStyles[i],
                                     LV_PART_MAIN);

    body->padAll(tab->getPadding());

    coord_t bodyH = lv_obj_get_style_max_height(body->getLvObj(), LV_PART_MAIN);
    tab->build(body);
    // Automatic layouts size it to the content, which makes LVGL scroll to the
    // top and back whenever it measures the page
    lv_obj_set_height(body->getLvObj(), bodyH);
    scrollHint->pageBuilt(tab->topInset());

    lv_obj_enable_style_refresh(true);
    lv_obj_refresh_style(body->getLvObj(), LV_PART_ANY, LV_STYLE_PROP_ANY);

#if defined(DEBUG)
    end_ms = time_get_ms();
#endif
  }
}

#if defined(HARDWARE_KEYS)
void PageGroupBase::doKeyShortcut(event_t event)
{
  QMPage pg = g_eeGeneral.getKeyShortcut(event);
  if (pg == QM_OPEN_QUICK_MENU) {
    if (!quickMenu) openMenu();
  } else if (!QuickMenu::isMissingScreen(pg)) {
    if (QuickMenu::subMenuIcon(pg) == icon) {
      setCurrentTab(QuickMenu::pageIndex(pg));
    } else {
      onCancel();
      QuickMenu::openPage(pg);
    }
  }
}
void PageGroupBase::onPressSYS() { doKeyShortcut(EVT_KEY_BREAK(KEY_SYS)); }
void PageGroupBase::onLongPressSYS() { doKeyShortcut(EVT_KEY_LONG(KEY_SYS)); }
void PageGroupBase::onPressMDL() { doKeyShortcut(EVT_KEY_BREAK(KEY_MODEL)); }
void PageGroupBase::onLongPressMDL() { doKeyShortcut(EVT_KEY_LONG(KEY_MODEL)); }
void PageGroupBase::onPressTELE() { doKeyShortcut(EVT_KEY_BREAK(KEY_TELE)); }
void PageGroupBase::onLongPressTELE() { doKeyShortcut(EVT_KEY_LONG(KEY_TELE)); }

void PageGroupBase::onPressPGUP() { header->prevTab(); }
void PageGroupBase::onPressPGDN() { header->nextTab(); }
void PageGroupBase::onLongPressPGUP() { header->prevTab(); }
void PageGroupBase::onLongPressPGDN() { header->nextTab(); }
void PageGroupBase::onLongPressRTN() { onCancel(); }
#endif

bool PageGroupBase::hasSubMenu(QMPage qmPage)
{
  return header->hasSubMenu(qmPage);
}

coord_t PageGroupBase::getScrollY()
{
  return lv_obj_get_scroll_y(body->getLvObj());
}

void PageGroupBase::setScrollY(coord_t y)
{
  lv_obj_scroll_to_y(body->getLvObj(), y, LV_ANIM_OFF);
}

//-----------------------------------------------------------------------------

rect_t PageGroup::bodyRect(EdgeTxIcon icon)
{
  if (hasPageList(icon))
    return {EdgeTxStyles::PAGE_X, PAGE_GROUP_BODY_Y, EdgeTxStyles::PAGE_W, LCD_H - PAGE_GROUP_BODY_Y};

  constexpr coord_t y = PAGE_GROUP_TOP_BAR_H + PAGE_GROUP_ALT_TITLE_H;
  return {0, y, LCD_W, LCD_H - y};
}

PageGroup::PageGroup(EdgeTxIcon icon, const char* title, PageDef* pages) :
    PageGroupBase(bodyRect(icon), icon)
{
  header = new PageGroupHeader(this, icon, title);

  for (int i = 0; pages[i].icon < EDGETX_ICONS_COUNT; i += 1) {
    if (pages[i].create)
      addTab(pages[i].create(pages[i]));
  }

#if defined(HARDWARE_TOUCH)
#if VERSION_MAJOR == 2
  addCustomButton(0, 0, [=]() { onCancel(); });
#else
  addCustomButton(0, 0, [=]() { openMenu(); });
  addCustomButton(LCD_W - EdgeTxStyles::MENU_HEADER_HEIGHT, 0, [=]() { onCancel(); });
#endif
#endif

  setCloseHandler([]{
    storageCheck(true);
    ViewMain::instance()->updateTopbarVisibility();
  });
}

void PageGroup::openMenu()
{
  quickMenu = QuickMenu::openQuickMenu([=]() { quickMenu = nullptr; },
    [=](bool close) {
      if (close)
        onCancel();
    }, this, currentTab->pageId());
}

//-----------------------------------------------------------------------------

class TabsGroupHeader : public PageGroupHeaderBase
{
 public:
  TabsGroupHeader(TabsGroup* menu, EdgeTxIcon icon, const char* parentTitle) :
      PageGroupHeaderBase(menu, TabsGroup::TABS_GROUP_BODY_Y, icon, parentTitle, menu)
  {
#if PORTRAIT && VERSION_MAJOR > 2
    lv_obj_set_pos(parentLabel, PageGroup::PAGE_GROUP_TOP_BAR_H + PAD_LARGE, PAD_MEDIUM * 2);
    lv_obj_set_size(parentLabel, LCD_W - PageGroup::PAGE_GROUP_TOP_BAR_H * 2 - PAD_LARGE * 2, PageGroup::PAGE_GROUP_TOP_BAR_H - PAD_MEDIUM * 2);

    auto sep = lv_obj_create(lvobj);
    etx_solid_bg(sep, COLOR_THEME_SECONDARY2_INDEX);
    lv_obj_set_pos(sep, 0, EdgeTxStyles::MENU_HEADER_HEIGHT);
    lv_obj_set_size(sep, LCD_W, TabsGroup::TABS_GROUP_TOP_BAR_H - EdgeTxStyles::MENU_HEADER_HEIGHT);

    lv_obj_set_style_pad_left(titleLabel, PAD_MEDIUM, LV_PART_MAIN);
    lv_obj_set_style_pad_top(titleLabel, 1, LV_PART_MAIN);
    lv_obj_set_pos(titleLabel, 0, TabsGroup::TABS_GROUP_TOP_BAR_H);
    lv_obj_set_size(titleLabel, LCD_W, TabsGroup::TABS_GROUP_ALT_TITLE_H);
#endif

#if VERSION_MAJOR > 2
    prevBtn = new IconButton(this, ICON_BTN_PREV, LCD_W - PageGroup::PAGE_GROUP_BACK_BTN_W * 3, PAD_MEDIUM, [=]() {
      prevTab();
      return 0;
    });

    nextBtn = new IconButton(this, ICON_BTN_NEXT, LCD_W - PageGroup::PAGE_GROUP_BACK_BTN_W * 2, PAD_MEDIUM, [=]() {
      nextTab();
      return 0;
    });
#endif
  }

#if defined(DEBUG_WINDOWS)
  std::string getName() const override { return "TabsGroupHeader"; }
#endif

  void chgTab(int dir) override
  {
    int idx = currentIndex;
    idx += dir;
    if (idx < 0) idx = pages.size() - 1;
    else if (idx >= (int)pages.size()) idx = 0;
    menu->setCurrentTab(idx);
  }

  void hidePageButtons()
  {
    if (prevBtn) prevBtn->hide();
    if (nextBtn) nextBtn->hide();
  }

 protected:
  IconButton* nextBtn = nullptr;
  IconButton* prevBtn = nullptr;
};

//-----------------------------------------------------------------------------

TabsGroup::TabsGroup(EdgeTxIcon icon, const char* parentLabel) :
    PageGroupBase({0, TABS_GROUP_BODY_Y, LCD_W, LCD_H - TABS_GROUP_BODY_Y}, icon)
{
  header = new TabsGroupHeader(this, icon, parentLabel);

#if defined(HARDWARE_TOUCH)
#if VERSION_MAJOR == 2
  addCustomButton(0, 0, [=]() { onCancel(); });
#else
  addCustomButton(0, 0, [=]() { openMenu(); });
  addCustomButton(LCD_W - EdgeTxStyles::MENU_HEADER_HEIGHT, 0, [=]() { onCancel(); });
#endif
#endif
}

void TabsGroup::openMenu()
{
  PageGroup* p = (PageGroup*)Layer::getPageGroup();
  QMPage qmPage = QM_NONE;
  if (p)
    qmPage = p->getCurrentTab()->pageId();
  quickMenu = QuickMenu::openQuickMenu([=]() { quickMenu = nullptr; },
    [=](bool close) {
      onCancel();
      if (p) {
        while (!Layer::back()->isPageGroup()) {
          Layer::back()->deleteLater();
        }
        if (close)
          Layer::back()->onCancel();
      }
    }, p, qmPage);
}

void TabsGroup::hidePageButtons()
{
  ((TabsGroupHeader*)header)->hidePageButtons();
}
