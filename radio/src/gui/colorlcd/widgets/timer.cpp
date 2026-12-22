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

#include "bitmaps.h"
#include "edgetx.h"
#include "widget.h"

#define ETX_STATE_BG_WARNING LV_STATE_USER_1
#define ETX_TXT_WARNING LV_STATE_USER_2
#define ETX_VALUE_SMALL_FONT LV_STATE_USER_1

// Name above the time. Larger cards add the start value and mode, and a bar
// showing the time left (or used, if the timer is set to show elapsed time).
class TimerWidget : public Widget
{
 public:
  TimerWidget(const WidgetFactory* factory, Window* parent, const rect_t& rect,
              int screenNum, int zoneNum) :
      Widget(factory, parent, rect, screenNum, zoneNum)
  {
    delayLoad();
  }

  void delayedInit() override
  {
    etx_solid_bg(lvobj, COLOR_THEME_WARNING_INDEX,
                 LV_PART_MAIN | ETX_STATE_BG_WARNING);

    nameLabel = etx_label_create(lvobj, FONT_XS_INDEX);
    lv_label_set_long_mode(nameLabel, LV_LABEL_LONG_DOT);
    lv_label_set_text(nameLabel, "");

    valLabel = etx_label_create(lvobj, FONT_BOLD_INDEX);
    lv_label_set_text(valLabel, "");

    infoLabel = etx_label_create(lvobj, FONT_XS_INDEX);
    lv_label_set_long_mode(infoLabel, LV_LABEL_LONG_DOT);
    lv_label_set_text(infoLabel, "");
    etx_txt_color(infoLabel, COLOR_THEME_PRIMARY1_INDEX);
    lv_obj_set_style_text_opa(infoLabel, LV_OPA_70, LV_PART_MAIN);

    track = lv_obj_create(lvobj);
    lv_obj_clear_flag(track, LV_OBJ_FLAG_CLICKABLE);
    etx_solid_bg(track, COLOR_THEME_SECONDARY2_INDEX);
    etx_obj_add_style(track, styles->circle, LV_PART_MAIN);

    bar = lv_obj_create(track);
    lv_obj_clear_flag(bar, LV_OBJ_FLAG_CLICKABLE);
    etx_solid_bg(bar, COLOR_THEME_SECONDARY1_INDEX);
    etx_obj_add_style(bar, styles->circle, LV_PART_MAIN);

    if (parent->isTopBar()) {
      etx_font(valLabel, FONT_XS_INDEX, ETX_VALUE_SMALL_FONT);
      etx_obj_add_style(nameLabel, styles->text_align_center, LV_PART_MAIN);
      etx_obj_add_style(valLabel, styles->text_align_center, LV_PART_MAIN);
      etx_txt_color(nameLabel, COLOR_THEME_QM_FG_INDEX);
      etx_txt_color(valLabel, COLOR_THEME_QM_FG_INDEX);
      lv_obj_set_style_text_opa(nameLabel, LV_OPA_90, LV_PART_MAIN);
    } else {
      etx_txt_color(nameLabel, COLOR_THEME_SECONDARY1_INDEX);
      etx_txt_color(valLabel, COLOR_THEME_PRIMARY1_INDEX);
      for (auto obj : {nameLabel, valLabel, infoLabel})
        etx_txt_color(obj, COLOR_THEME_PRIMARY2_INDEX, ETX_TXT_WARNING);
    }

    update();
    checkEvents();
  }

  void checkEvents() override
  {
    if (!loaded) return;

    Widget::checkEvents();

    uint32_t index = getPersistentData()->options[0].value.unsignedValue;
    TimerData& timerData = g_model.timers[index];
    TimerState& timerState = timersStates[index];

    if (lastStartValue != timerData.start || lastMode != timerData.mode) {
      lastMode = timerData.mode;
      setInfo(timerData);
      lastValue = timerState.val + 1;  // force update
    }

    if (lastValue != timerState.val || lastStartValue != timerData.start ||
        lastElapsed != timerData.showElapsed) {
      lastValue = timerState.val;
      lastStartValue = timerData.start;
      lastElapsed = timerData.showElapsed;

      int val = lastValue;
      if (lastStartValue && timerData.showElapsed &&
          (int)lastStartValue != lastValue)
        val = (int)lastStartValue - lastValue;

      setValue(val);

      if (hasBar) {
        coord_t w = 0;
        if (lastStartValue && lastValue > 0) {
          int part = limit<int>(0, timerData.showElapsed ? (int)lastStartValue - lastValue : lastValue, lastStartValue);
          w = (int64_t)barWidth * part / lastStartValue;
        }
        lv_obj_set_width(bar, w);
      }
    }

    // Set colors if timer has elapsed.
    bool warning = (lastValue < 0) && BLINK_ON_PHASE;
    if (warning != lastWarning) {
      lastWarning = warning;
      for (auto obj : {nameLabel, valLabel, infoLabel}) {
        if (warning)
          lv_obj_add_state(obj, ETX_TXT_WARNING);
        else
          lv_obj_clear_state(obj, ETX_TXT_WARNING);
      }
      if (warning)
        lv_obj_add_state(lvobj, ETX_STATE_BG_WARNING);
      else
        lv_obj_clear_state(lvobj, ETX_STATE_BG_WARNING);
    }
  }

  static const WidgetOption options[];

 protected:
  tmrval_t lastValue = 0;
  uint32_t lastStartValue = -1;
  int8_t lastWarning = -1;
  int8_t lastElapsed = -1;
  int8_t lastMode = -1;
  bool hasInfo = false;
  bool hasBar = false;
  coord_t barWidth = 0;
  coord_t valueTop = 0;
  coord_t valueSpace = 0;
  FontIndex valueFont = FONT_BOLD_INDEX;
  lv_obj_t* nameLabel = nullptr;
  lv_obj_t* valLabel = nullptr;
  lv_obj_t* infoLabel = nullptr;
  lv_obj_t* track = nullptr;
  lv_obj_t* bar = nullptr;

  static LAYOUT_VAL_SCALED(BAR_H, 7)

  void setInfo(TimerData& timerData)
  {
    std::string s = STR_TIMER_MODES[timerData.mode];
    if (timerData.start) {
      TimerOptions options;
      options.options = timerData.start >= 3600 ? SHOW_TIME : SHOW_TIMER;
      s = std::string(getTimerString(timerData.start, options)) + "  " + s;
    }
    lv_label_set_text(infoLabel, s.c_str());
    if (hasBar && timerData.start)
      lv_obj_clear_flag(track, LV_OBJ_FLAG_HIDDEN);
    else
      lv_obj_add_flag(track, LV_OBJ_FLAG_HIDDEN);
  }

  void setValue(int val)
  {
    TimerOptions timerOptions;
    timerOptions.options = (abs(val) >= 3600) ? SHOW_TIME : SHOW_TIMER;
    char str[LEN_TIMER_STRING];
    getTimerString(str, val, timerOptions);
    lv_label_set_text(valLabel, str);

    if (parent->isTopBar()) {
      if (getTextWidth(str, 0, FONT(BOLD)) > width())
        lv_obj_add_state(valLabel, ETX_VALUE_SMALL_FONT);
      else
        lv_obj_clear_state(valLabel, ETX_VALUE_SMALL_FONT);
      return;
    }

    // Largest font that fits
    FontIndex font = FONT_BOLD_INDEX;
    for (auto f : {FONT_XXL_INDEX, FONT_LXL_INDEX, FONT_XL_INDEX}) {
      LcdFlags flags = LcdFlags(f) << 8;
      if (getFontHeight(flags) <= valueSpace && getTextWidth(str, 0, flags) <= barWidth) {
        font = f;
        break;
      }
    }
    if (font != valueFont) {
      valueFont = font;
      etx_font(valLabel, font);
    }
    // Keep the value and the line under it together, centered in the space
    coord_t valueH = getFontHeight(LcdFlags(font) << 8);
    coord_t y = valueTop + (valueSpace - valueH) / 2;
    lv_obj_set_y(valLabel, y);
    lv_obj_set_y(infoLabel, y + valueH);
  }

  void update() override
  {
    if (!loaded) return;

    uint32_t index = getPersistentData()->options[0].value.unsignedValue;
    TimerData& timerData = g_model.timers[index];

    // Force value and color refresh
    lastStartValue = -1;
    lastWarning = -1;

    // Name, or "TMRn"
    char s[16];
    if (ZLEN(timerData.name) > 0)
      strAppend(s, timerData.name, LEN_TIMER_NAME);
    else
      formatNumberAsString(s, 16, index + 1, 1, 0, "TMR");
    lv_label_set_text(nameLabel, s);

    coord_t nameH = getFontHeight(FONT(XS));

    if (parent->isTopBar()) {
      lv_obj_set_pos(nameLabel, 0, PAD_TINY);
      lv_obj_set_size(nameLabel, lv_pct(100), nameH);
      lv_obj_set_pos(valLabel, 0, height() - EdgeTxStyles::STD_FONT_HEIGHT);
      lv_obj_set_width(valLabel, lv_pct(100));
      lv_obj_add_flag(infoLabel, LV_OBJ_FLAG_HIDDEN);
      return;
    }

    coord_t pad = cardPadding();
    barWidth = width() - pad * 2;
    coord_t valueMin = getFontHeight(FONT(XL));
    coord_t space = height() - pad * 2 - nameH;
    hasInfo = space >= valueMin + nameH;
    hasBar = space >= valueMin + nameH + BAR_H + PAD_LARGE;

    lv_obj_set_pos(nameLabel, pad, pad);
    lv_obj_set_size(nameLabel, barWidth, nameH);
    lv_obj_set_x(valLabel, pad);

    coord_t bottom = height() - pad;
    lv_obj_set_pos(track, pad, bottom - BAR_H);
    lv_obj_set_size(track, barWidth, BAR_H);
    lv_obj_set_size(bar, 0, BAR_H);
    if (hasBar) bottom -= BAR_H + PAD_LARGE;

    lv_obj_set_x(infoLabel, pad);
    lv_obj_set_size(infoLabel, barWidth, nameH);
    if (hasInfo) {
      bottom -= nameH;
      lv_obj_clear_flag(infoLabel, LV_OBJ_FLAG_HIDDEN);
    } else {
      lv_obj_add_flag(infoLabel, LV_OBJ_FLAG_HIDDEN);
    }

    valueTop = pad + nameH;
    valueSpace = bottom - valueTop;
    setInfo(timerData);
  }
};

const WidgetOption TimerWidget::options[] = {
    {STR_TIMER_SOURCE, WidgetOption::Timer, 0},
    {nullptr, WidgetOption::Bool}};

BaseWidgetFactory<TimerWidget> timerWidget("Timer", TimerWidget::options,
                                           STR_WIDGET_TIMER);
