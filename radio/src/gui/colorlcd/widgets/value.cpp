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

#include "edgetx.h"
#include "widget.h"

#define ETX_STATE_TIMER_ELAPSED LV_STATE_USER_1
#define ETX_STATE_TELEM_STALE LV_STATE_USER_2
#define ETX_STATE_L_FONT LV_STATE_USER_3
#define ETX_STATE_XL_FONT LV_STATE_USER_4

class ValueWidget : public Widget
{
 public:
  ValueWidget(const WidgetFactory* factory, Window* parent, const rect_t& rect,
              int screenNum, int zoneNum) :
      Widget(factory, parent, rect, screenNum, zoneNum)
  {
    delayLoad();
  }

  void delayedInit() override
  {
    lv_style_init(&labelStyle);
    lv_style_set_width(&labelStyle, lv_pct(100));
    lv_style_set_height(&labelStyle, lv_pct(100));

    lv_style_init(&valueStyle);
    lv_style_set_width(&valueStyle, lv_pct(100));
    lv_style_set_height(&valueStyle, lv_pct(100));

    labelShadow = etx_label_create(lvobj);
    lv_obj_add_style(labelShadow, &labelStyle, LV_PART_MAIN);
    lv_obj_set_style_text_color(labelShadow, lv_color_black(), LV_PART_MAIN);
    lv_label_set_text(labelShadow, "");

    label = etx_label_create(lvobj);
    lv_obj_add_style(label, &labelStyle, LV_PART_MAIN);
    etx_txt_color(label, COLOR_THEME_WARNING_INDEX, ETX_STATE_TIMER_ELAPSED);
    etx_txt_color(label, COLOR_THEME_DISABLED_INDEX, ETX_STATE_TELEM_STALE);
    lv_label_set_text(label, "");

    valueShadow = etx_label_create(lvobj);
    lv_obj_add_style(valueShadow, &valueStyle, LV_PART_MAIN);
    lv_obj_set_style_text_color(valueShadow, lv_color_black(), LV_PART_MAIN);
    etx_font(valueShadow, FONT_L_INDEX, ETX_STATE_L_FONT);
    etx_font(valueShadow, FONT_XL_INDEX, ETX_STATE_XL_FONT);
    lv_label_set_text(valueShadow, "");

    value = etx_label_create(lvobj);
    lv_obj_add_style(value, &valueStyle, LV_PART_MAIN);
    etx_txt_color(value, COLOR_THEME_WARNING_INDEX, ETX_STATE_TIMER_ELAPSED);
    etx_txt_color(value, COLOR_THEME_DISABLED_INDEX, ETX_STATE_TELEM_STALE);
    etx_font(value, FONT_L_INDEX, ETX_STATE_L_FONT);
    etx_font(value, FONT_XL_INDEX, ETX_STATE_XL_FONT);
    lv_label_set_text(value, "");

    range = etx_label_create(lvobj, FONT_XS_INDEX);
    lv_obj_add_flag(range, LV_OBJ_FLAG_HIDDEN);
    etx_txt_color(range, COLOR_THEME_PRIMARY1_INDEX);
    lv_obj_set_style_text_opa(range, LV_OPA_70, LV_PART_MAIN);
    lv_label_set_text(range, "");

    if (parent->isTopBar()) {
      // Small label over a bold value, smaller again if it doesn't fit
      etx_font(label, FONT_XS_INDEX);
      lv_obj_set_style_text_opa(label, LV_OPA_90, LV_PART_MAIN);
      etx_font(labelShadow, FONT_XS_INDEX);
      for (auto obj : {value, valueShadow}) {
        etx_font(obj, FONT_BOLD_INDEX);
        etx_font(obj, FONT_XS_INDEX, ETX_STATE_L_FONT);
      }
      lv_obj_set_style_pad_hor(lvobj, PAD_TINY, LV_PART_MAIN);
    }

    update();
    checkEvents();
  }

  // On a card: small label, large value, and the lowest and highest value of a
  // telemetry sensor if there is room.
  void layoutCard(LcdFlags valAlign)
  {
    coord_t pad = cardPadding();
    coord_t nameH = getFontHeight(FONT(XS));
    coord_t w = width() - pad * 2;

    auto field = (mixsrc_t)getPersistentData()->options[0].value.unsignedValue;
    hasRange = field >= MIXSRC_FIRST_TELEM &&
               height() - pad * 2 - nameH * 2 >= (coord_t)getFontHeight(FONT(XL));

    cardTop = pad + nameH;
    cardSpace = height() - pad * 2 - nameH * (hasRange ? 2 : 1);
    cardWidth = w;

    for (auto obj : {label, labelShadow}) {
      etx_font(obj, FONT_XS_INDEX);
      lv_obj_set_size(obj, w, nameH);
      lv_obj_set_pos(obj, pad + (obj == labelShadow), pad + (obj == labelShadow));
    }
    for (auto obj : {value, valueShadow}) lv_obj_set_width(obj, w);

    lv_obj_set_pos(range, pad, height() - pad - nameH);
    lv_obj_set_size(range, w, nameH);
    lv_obj_set_style_text_align(range,
                                (valAlign == ALIGN_RIGHT)    ? LV_TEXT_ALIGN_RIGHT
                                : (valAlign == ALIGN_CENTER) ? LV_TEXT_ALIGN_CENTER
                                                             : LV_TEXT_ALIGN_LEFT,
                                LV_PART_MAIN);
    if (hasRange)
      lv_obj_clear_flag(range, LV_OBJ_FLAG_HIDDEN);
    else
      lv_obj_add_flag(range, LV_OBJ_FLAG_HIDDEN);
  }

  void setCardValueText(std::string& text)
  {
    FontIndex font = FONT_XS_INDEX;
    for (auto f : {FONT_LXL_INDEX, FONT_XL_INDEX, FONT_BOLD_INDEX}) {
      LcdFlags flags = LcdFlags(f) << 8;
      if (getFontHeight(flags) <= cardSpace && getTextWidth(text.c_str(), 0, flags) <= cardWidth) {
        font = f;
        break;
      }
    }
    coord_t h = getFontHeight(LcdFlags(font) << 8);
    for (auto obj : {value, valueShadow}) {
      coord_t shift = obj == valueShadow ? 1 : 0;
      if (font != cardFont) etx_font(obj, font);
      lv_obj_set_height(obj, h);
      lv_obj_set_pos(obj, cardPadding() + shift, cardTop + (cardSpace - h) / 2 + shift);
      lv_label_set_text(obj, text.c_str());
    }
    cardFont = font;

    if (hasRange) {
      std::string getSensorCustomValue(uint8_t sensor, int32_t value, LcdFlags flags);
      mixsrc_t field = getPersistentData()->options[0].value.unsignedValue;
      uint8_t sensor = (field - MIXSRC_FIRST_TELEM) / 3;
      mixsrc_t first = MIXSRC_FIRST_TELEM + sensor * 3;
      std::string s;
      if (telemetryItems[sensor].isAvailable())
        s = std::string(STR_MIN) + " " + getSensorCustomValue(sensor, getValue(first + 1), 0) + "   " +
            STR_MAX + " " + getSensorCustomValue(sensor, getValue(first + 2), 0);
      lv_label_set_text(range, s.c_str());
    }
  }

  void setTopBarValueText(std::string& text)
  {
    bool small = getTextWidth(text.c_str(), 0, FONT(BOLD)) > width() - PAD_TINY * 2;
    coord_t y = valueY + (small ? PAD_TINY : 0);
    for (auto obj : {value, valueShadow}) {
      if (small)
        lv_obj_add_state(obj, ETX_STATE_L_FONT);
      else
        lv_obj_clear_state(obj, ETX_STATE_L_FONT);
      lv_label_set_text(obj, text.c_str());
    }
    lv_obj_set_pos(value, 0, y);
    lv_obj_set_pos(valueShadow, 1, y + 1);
  }

  void checkEvents() override
  {
    if (!loaded) return;

    Widget::checkEvents();

    bool changed = false;

    auto widgetData = getPersistentData();

    // get source from options[0]
    mixsrc_t field = widgetData->options[0].value.unsignedValue;

    // if value changed
    auto newValue = getValue(field);
    if (lastValue != newValue) {
      lastValue = newValue;
      changed = true;
    } else {
      // if telemetry value, and telemetry offline or old data
      if (field >= MIXSRC_FIRST_TELEM) {
        TelemetryItem& telemetryItem =
            telemetryItems[(field - MIXSRC_FIRST_TELEM) / 3];
        bool telemState = !telemetryItem.isAvailable() || telemetryItem.isOld();
        if (lastTelemState != telemState) {
          lastTelemState = telemState;
          changed = true;
        }
      }
    }

    if (changed) {
      // Set color to option value
      lv_obj_clear_state(label,
                         ETX_STATE_TIMER_ELAPSED | ETX_STATE_TELEM_STALE);
      lv_obj_clear_state(value,
                         ETX_STATE_TIMER_ELAPSED | ETX_STATE_TELEM_STALE);

      // Check for disabled or warning color states
      if (field >= MIXSRC_FIRST_TIMER && field <= MIXSRC_LAST_TIMER) {
        TimerState& timerState = timersStates[field - MIXSRC_FIRST_TIMER];
        if (timerState.val < 0) {
          // Set warning color
          lv_obj_add_state(label, ETX_STATE_TIMER_ELAPSED);
          lv_obj_add_state(value, ETX_STATE_TIMER_ELAPSED);
        }
      } else if (field >= MIXSRC_FIRST_TELEM) {
        TelemetryItem& telemetryItem =
            telemetryItems[(field - MIXSRC_FIRST_TELEM) / 3];
        if (!telemetryItem.isAvailable() || telemetryItem.isOld()) {
          // Set disabled color
          lv_obj_add_state(label, ETX_STATE_TELEM_STALE);
          lv_obj_add_state(value, ETX_STATE_TELEM_STALE);
        }
      }

      std::string valueTxt;

      // Set value text
      if (field == MIXSRC_TX_VOLTAGE) {
        valueTxt =
            getSourceCustomValueString(field, getValue(field), valueFlags);
        valueTxt += STR_V;
      } else if (field == MIXSRC_TX_TIME) {
        int32_t tme = getValue(MIXSRC_TX_TIME);
        TimerOptions timerOptions;
        timerOptions.options = SHOW_TIME;
        valueTxt = getTimerString(tme, timerOptions);
      } else if (field >= MIXSRC_FIRST_TIMER && field <= MIXSRC_LAST_TIMER) {
        TimerState& timerState = timersStates[field - MIXSRC_FIRST_TIMER];
        TimerOptions timerOptions;
        timerOptions.options = SHOW_TIMER;
        valueTxt = getTimerString(abs(timerState.val), timerOptions);
      } else if (field >= MIXSRC_FIRST_TELEM) {
        std::string getSensorCustomValue(uint8_t sensor, int32_t value,
                                         LcdFlags flags);
        valueTxt = getSensorCustomValue((field - MIXSRC_FIRST_TELEM) / 3,
                                        getValue(field), valueFlags);
#if defined(LUA_INPUTS)
      }
      else if (field >= MIXSRC_FIRST_LUA && field <= MIXSRC_LAST_LUA) {
        valueTxt =
            getSourceCustomValueString(field, calcRESXto1000(getValue(field)), valueFlags | PREC1);
#endif
      } else {
        valueTxt =
            getSourceCustomValueString(field, getValue(field), valueFlags);
      }

      if (parent->isTopBar())
        setTopBarValueText(valueTxt);
      else
        setCardValueText(valueTxt);
    }
  }

  static const WidgetOption options[];

 protected:
  int32_t lastValue = -10000;
  bool lastTelemState = false;
  lv_style_t labelStyle;
  lv_style_t valueStyle;
  lv_obj_t* label;
  lv_obj_t* labelShadow;
  lv_obj_t* value;
  lv_obj_t* valueShadow;
  lv_obj_t* range;
  bool hasRange = false;
  coord_t cardTop = 0;
  coord_t cardSpace = 0;
  coord_t cardWidth = 0;
  FontIndex cardFont = FONTS_COUNT;
  LcdFlags valueFlags = 0;
  lv_coord_t valueX = 0;
  lv_coord_t valueY = VAL_Y1;

  static LAYOUT_VAL_SCALED(VAL_Y1, 14)

  void update() override
  {
    if (!loaded) return;

    auto widgetData = getPersistentData();

    // get source from options[0]
    mixsrc_t field = widgetData->options[0].value.unsignedValue;

    // get color from options[1]
    // The label uses the theme's accent unless the user picked a color
    LcdFlags color = widgetData->options[1].value.unsignedValue;
    if (isCard() && textColor(color) != color)
      etx_txt_color(label, COLOR_THEME_SECONDARY1_INDEX);
    else
      etx_txt_color_from_flags(label, textColor(color));
    etx_txt_color_from_flags(value, textColor(widgetData->options[1].value.unsignedValue));

    // get label alignment from options[3]
    LcdFlags lblAlign = widgetData->options[3].value.unsignedValue;

    // get value alignment from options[4]
    LcdFlags valAlign = widgetData->options[4].value.unsignedValue;

    lv_coord_t labelX = 0;
    lv_coord_t labelY = 0;
    valueX = 0;
    valueY = VAL_Y1;

    if (parent->isTopBar()) {
      labelY = PAD_TINY;
      valueY = height() - EdgeTxStyles::STD_FONT_HEIGHT;
      // Tiles are centered unless aligned right
      if (lblAlign == ALIGN_LEFT) lblAlign = ALIGN_CENTER;
      if (valAlign == ALIGN_LEFT) valAlign = ALIGN_CENTER;
    }

    // Set text alignment
    lv_style_set_text_align(&labelStyle,
                            (lblAlign == ALIGN_RIGHT)    ? LV_TEXT_ALIGN_RIGHT
                            : (lblAlign == ALIGN_CENTER) ? LV_TEXT_ALIGN_CENTER
                                                         : LV_TEXT_ALIGN_LEFT);
    lv_style_set_text_align(&valueStyle,
                            (valAlign == ALIGN_RIGHT)    ? LV_TEXT_ALIGN_RIGHT
                            : (valAlign == ALIGN_CENTER) ? LV_TEXT_ALIGN_CENTER
                                                         : LV_TEXT_ALIGN_LEFT);

    // Set label text
    char* labelTxt = getSourceString(field);
    lv_label_set_text(label, labelTxt);
    lv_label_set_text(labelShadow, labelTxt);

    // Set label and value positions.
    if (isCard()) {
      layoutCard(valAlign);
      lastValue = -10000;  // place the value again
    } else {
      lv_obj_set_pos(labelShadow, labelX + 1, labelY + 1);
      lv_obj_set_pos(label, labelX, labelY);
      lv_obj_set_pos(valueShadow, valueX + 1, valueY + 1);
      lv_obj_set_pos(value, valueX, valueY);
    }

    // Show / hide shadow
    if (widgetData->options[2].value.boolValue) {
      lv_obj_clear_flag(labelShadow, LV_OBJ_FLAG_HIDDEN);
      lv_obj_clear_flag(valueShadow, LV_OBJ_FLAG_HIDDEN);
    } else {
      lv_obj_add_flag(labelShadow, LV_OBJ_FLAG_HIDDEN);
      lv_obj_add_flag(valueShadow, LV_OBJ_FLAG_HIDDEN);
    }
  }
};

const WidgetOption ValueWidget::options[] = {
    {STR_SOURCE, WidgetOption::Source, MIXSRC_FIRST_STICK},
    {STR_COLOR, WidgetOption::Color, COLOR2FLAGS(COLOR_THEME_PRIMARY2_INDEX)},
    {STR_SHADOW, WidgetOption::Bool, false},
    {STR_ALIGN_LABEL, WidgetOption::Align, ALIGN_LEFT},
    {STR_ALIGN_VALUE, WidgetOption::Align, ALIGN_LEFT},
    {nullptr, WidgetOption::Bool}};

BaseWidgetFactory<ValueWidget> ValueWidget("Value", ValueWidget::options,
                                           STR_WIDGET_VALUE);
