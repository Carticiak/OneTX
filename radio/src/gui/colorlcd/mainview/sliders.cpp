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

#include "sliders.h"

#include "bitmaps.h"
#include "hal/adc_driver.h"
#include "edgetx.h"
#include "switches.h"

SliderIcon::SliderIcon(Window* parent, coord_t size) :
    Window(parent, rect_t{0, 0, SLIDER_ICON_SIZE, SLIDER_ICON_SIZE})
{
  setWindowFlag(NO_FOCUS);

  thumb = lv_obj_create(lvobj);
  lv_obj_clear_flag(thumb, LV_OBJ_FLAG_CLICKABLE);
  etx_solid_bg(thumb, COLOR_THEME_FOCUS_INDEX);
  lv_obj_set_style_radius(thumb, PAD_SMALL, LV_PART_MAIN);
  lv_obj_set_size(thumb, size, size);
  lv_obj_set_pos(thumb, (SLIDER_ICON_SIZE - size) / 2, (SLIDER_ICON_SIZE - size) / 2);
}

lv_obj_t* SliderIcon::createTrack(Window* parent, bool isVertical, coord_t thickness)
{
  constexpr coord_t end = SLIDER_ICON_SIZE / 2;

  auto track = lv_obj_create(parent->getLvObj());
  lv_obj_clear_flag(track, LV_OBJ_FLAG_CLICKABLE);
  etx_solid_bg(track, COLOR_THEME_SECONDARY2_INDEX);
  etx_obj_add_style(track, styles->circle, LV_PART_MAIN);
  if (isVertical) {
    lv_obj_set_pos(track, (SLIDER_ICON_SIZE - thickness) / 2, end);
    lv_obj_set_size(track, thickness, parent->height() - end * 2);
  } else {
    lv_obj_set_pos(track, end, (SLIDER_ICON_SIZE - thickness) / 2);
    lv_obj_set_size(track, parent->width() - end * 2, thickness);
  }
  return track;
}

MainViewSlider::MainViewSlider(Window* parent, const rect_t& rect, uint8_t idx,
                               bool isVertical) :
    Window(parent, rect), isVertical(isVertical)
{
  potIdx = adcGetInputOffset(ADC_INPUT_FLEX) + idx;

  SliderIcon::createTrack(this, isVertical, TRACK_WIDTH);
  sliderIcon = new SliderIcon(this, THUMB_SIZE);

  setPos();
}

void MainViewSlider::setPos()
{
  coord_t x = 0, y = 0;
  if (isVertical) {
    y = divRoundClosest((height() - SliderIcon::SLIDER_ICON_SIZE) * (-value + RESX),
                        2 * RESX);
  } else {
    x = divRoundClosest((width() - SliderIcon::SLIDER_ICON_SIZE) * (value + RESX),
                        2 * RESX);
  }
  lv_obj_set_pos(sliderIcon->getLvObj(), x, y);
}

void MainViewSlider::checkEvents()
{
  Window::checkEvents();

  int16_t newValue = calibratedAnalogs[potIdx];
  if (value != newValue) {
    value = newValue;
    setPos();
  }
}

MainViewHorizontalSlider::MainViewHorizontalSlider(Window* parent,
                                                   uint8_t idx) :
    MainViewSlider(parent,
                   rect_t{0, 0, HORIZONTAL_SLIDERS_WIDTH, SliderIcon::SLIDER_ICON_SIZE},
                   idx, false)
{
}

MainViewVerticalSlider::MainViewVerticalSlider(Window* parent,
                                               const rect_t& rect,
                                               uint8_t idx) :
    MainViewSlider(parent, rect, idx, true)
{
}

MainView6POS::MainView6POS(Window* parent, uint8_t idx) :
    Window(parent, rect_t{0, 0, MULTIPOS_W, SliderIcon::SLIDER_ICON_SIZE}), idx(idx)
{
  char num[] = " ";
  coord_t x = MULTIPOS_W_SPACING / 4 + SliderIcon::SLIDER_ICON_SIZE / 4;
  for (uint8_t value = 0; value < XPOTS_MULTIPOS_COUNT; value++) {
    num[0] = value + '1';
    auto p = etx_label_create(lvobj, FONT_XS_INDEX);
    lv_label_set_text(p, num);
    lv_obj_set_size(p, MULTIPOS_SZ, MULTIPOS_SZ);
    lv_obj_set_pos(p, x, 0);
    etx_txt_color(p, COLOR_THEME_SECONDARY1_INDEX, LV_PART_MAIN);
    x += MULTIPOS_W_SPACING;
  }

  posIcon = new SliderIcon(this, SliderIcon::SLIDER_MASK_SIZE);
  posVal = etx_label_create(posIcon->getLvObj(), FONT_BOLD_INDEX);
  lv_obj_set_pos(posVal, PAD_SMALL, -PAD_TINY);
  lv_obj_set_size(posVal, MULTIPOS_SZ, MULTIPOS_SZ);
  etx_txt_color(posVal, COLOR_THEME_PRIMARY2_INDEX, LV_PART_MAIN);

  checkEvents();
}

void MainView6POS::checkEvents()
{
  Window::checkEvents();
  int16_t newValue = getXPotPosition(idx);
  if (value != newValue) {
    value = newValue;

    coord_t x = MULTIPOS_W_SPACING / 4 + MULTIPOS_W_SPACING * value - 1;
    lv_obj_set_pos(posIcon->getLvObj(), x, 0);

    char num[] = " ";
    num[0] = value + '1';
    lv_label_set_text(posVal, num);
  }
}
