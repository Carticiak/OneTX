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

// Models are shown like the app drawer of a phone: tiles across the full width,
// with labels and sorting in a panel opened from a button.
class ModelLabelsWindow : public Page
{
 public:
  ModelLabelsWindow();

  static constexpr coord_t DRAWER_GAP = PAD_MEDIUM;
  static constexpr coord_t DRAWER_PAD = PAD_OUTLINE + 1;  // just the focus outline
  static constexpr coord_t MDLS_X = PAD_MEDIUM;
  static constexpr coord_t MDLS_Y = PAD_MEDIUM;
  static constexpr coord_t MDLS_W = LCD_W - PAD_MEDIUM * 2;

  // Strip below the tiles: the arrow, and on portrait screens the buttons too
  static LAYOUT_ORIENTATION(FOOTER_H, LAYOUT_SCALE(18), EdgeTxStyles::UI_ELEMENT_HEIGHT + PAD_MEDIUM * 2)
  static LAYOUT_VAL_SCALED(ARROW_W, 60)

  // Space available for tiles
  static constexpr coord_t DRAWER_W = MDLS_W - DRAWER_PAD * 2;
  static constexpr coord_t DRAWER_H = LCD_H - EdgeTxStyles::MENU_HEADER_HEIGHT - MDLS_Y - DRAWER_PAD * 2 - FOOTER_H;
  static constexpr coord_t MDLS_H = DRAWER_H + DRAWER_PAD * 2;

  // Buttons: header tiles on landscape screens, in the footer on portrait
  static LAYOUT_ORIENTATION(BTN_H, EdgeTxStyles::HEADER_TILE, EdgeTxStyles::UI_ELEMENT_HEIGHT)
  static LAYOUT_ORIENTATION(BTN_GAP, EdgeTxStyles::HEADER_GAP, PAD_MEDIUM)
  static LAYOUT_ORIENTATION(BTN_MARGIN, EdgeTxStyles::HEADER_GAP, PAD_MEDIUM + PAD_OUTLINE + 1)
  static LAYOUT_ORIENTATION(BTN_Y, EdgeTxStyles::HEADER_GAP, MDLS_Y + DRAWER_H + DRAWER_PAD * 2 + PAD_MEDIUM)
  static LAYOUT_VAL_SCALED(NEW_BTN_W, 60)
  static LAYOUT_SIZE_SCALED(FILTER_BTN_W, 110, 80)
  static constexpr coord_t NEW_BTN_X = LCD_W - BTN_MARGIN - NEW_BTN_W;
  static constexpr coord_t LAYOUT_BTN_X = NEW_BTN_X - BTN_GAP - BTN_H;
  static LAYOUT_ORIENTATION(FILTER_BTN_X, LAYOUT_BTN_X - BTN_GAP - FILTER_BTN_W, BTN_MARGIN)

  static LAYOUT_VAL_SCALED(PANEL_W, 220)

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
  void buildButtons(Window *window);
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
