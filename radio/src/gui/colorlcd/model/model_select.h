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

#pragma once

#include "listbox.h"
#include "storage/modelslist.h"
#include "pagegroup.h"
#include "page.h"
#include "etx_lv_theme.h"

class ModelsPageBody;
class ModelLayoutButton;
class LabelFilterButton;
class LabelPanel;

// Wide screens show the models like the app drawer of a phone: tiles across the
// full width, with labels and sorting in a panel opened from the header.
#define MODEL_DRAWER SIDE_MENU

class ModelLabelsWindow : public Page
{
 public:
  ModelLabelsWindow();

  static LAYOUT_VAL_SCALED(NEW_BTN_W, 60)
  static constexpr coord_t LAYOUT_BTN_XO = NEW_BTN_W + PAD_LARGE * 2 + EdgeTxStyles::UI_ELEMENT_HEIGHT;
  static LAYOUT_VAL_SCALED(LAYOUT_BTN_YO, 6)
#if MODEL_DRAWER
  static constexpr coord_t MDLS_Y = PAD_MEDIUM;
#else
  static constexpr coord_t MDLS_Y = PAD_BORDER;
#endif
  static constexpr coord_t LABELS_X = PAD_BORDER;
#if !MODEL_DRAWER
  static LAYOUT_ORIENTATION(MDLS_H, LCD_H - EdgeTxStyles::MENU_HEADER_HEIGHT - PAD_SMALL * 2, LAYOUT_SCALE(219))
#endif
#if !MODEL_DRAWER
  static LAYOUT_ORIENTATION(LABELS_Y, PAD_SMALL, MDLS_Y + MDLS_H + PAD_SMALL)
#endif
  static LAYOUT_ORIENTATION(LABELS_WIDTH, LCD_W * 131 / 480, LCD_W - PAD_SMALL * 2)
  static LAYOUT_ORIENTATION(LABELS_HEIGHT, LCD_H - EdgeTxStyles::MENU_HEADER_HEIGHT - EdgeTxStyles::UI_ELEMENT_HEIGHT - PAD_SMALL * 2 - PAD_MEDIUM, LAYOUT_SCALE(166))
  static LAYOUT_ORIENTATION(SORT_BUTTON_W, LABELS_WIDTH, LAYOUT_SCALE(120))
#if MODEL_DRAWER
  static constexpr coord_t DRAWER_GAP = PAD_MEDIUM;
  static constexpr coord_t DRAWER_PAD = PAD_OUTLINE + 1;  // just the focus outline
  static LAYOUT_VAL_SCALED(DRAWER_ARROW_H, 18)
  static constexpr coord_t MDLS_X = PAD_MEDIUM;
  static constexpr coord_t MDLS_W = LCD_W - PAD_MEDIUM * 2;
  static constexpr coord_t DRAWER_W = MDLS_W - DRAWER_PAD * 2;
  // Height available for rows of tiles
  static constexpr coord_t DRAWER_H = LCD_H - EdgeTxStyles::MENU_HEADER_HEIGHT - MDLS_Y - DRAWER_PAD * 2 - DRAWER_ARROW_H;
  static constexpr coord_t MDLS_H = DRAWER_H + DRAWER_PAD * 2;
  static LAYOUT_VAL_SCALED(FILTER_BTN_W, 110)
  static LAYOUT_VAL_SCALED(PANEL_W, 220)
#else
  static LAYOUT_ORIENTATION(MDLS_X, LABELS_WIDTH + PAD_BORDER, PAD_SMALL)
  static LAYOUT_ORIENTATION(MDLS_W, LCD_W - LABELS_WIDTH - PAD_BORDER, LCD_W - PAD_MEDIUM)
#endif

 protected:
  ModelsSortBy sort = DEFAULT_MODEL_SORT;
  char tmpLabel[LABEL_LENGTH + 1] = "\0";
  ListBox *lblselector = nullptr;
  ModelsPageBody *mdlselector;
  ModelLayoutButton *mdlLayout;
  LabelFilterButton *filterButton = nullptr;
  LabelPanel *labelPanel = nullptr;
  std::string currentLabel;

  LabelsVector getLabels()
  {
    auto labels = modelslabels.getLabels();
    if (modelslabels.getUnlabeledModels().size() > 0)
      labels.emplace_back(STR_UNLABELEDMODEL);
    return labels;
  }

  void newModel();
  void newLabel();
  void buildHead(Window *window);
  void buildBody(Window *window);
  void buildLabels(Window *window, const rect_t& rect);
  void openLabelPanel();
  std::string getFilterText();
  void updateFilteredLabels(std::set<uint32_t> selected, bool setdirty = true);
  void labelRefreshRequest();
  void setTitle();

  void moveLabel(int selected, int direction);

#if defined(HARDWARE_KEYS)
 public:
  void onPressPG(bool isNext);

 protected:
#endif

#if defined(HARDWARE_KEYS)
  void onLongPressSYS() override;
  void onPressMDL() override;
  void onLongPressMDL() override {}
  void onPressTELE() override;
  void onLongPressTELE() override;
  void onPressPGUP() override;
  void onPressPGDN() override;
#endif
};
