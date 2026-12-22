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

class GaugeWidget : public Widget
{
 public:
  GaugeWidget(const WidgetFactory* factory, Window* parent, const rect_t& rect,
              int screenNum, int zoneNum) :
      Widget(factory, parent, rect, screenNum, zoneNum)
  {
    delayLoad();
  }

  void delayedInit() override
  {
    if (isCard()) lv_obj_set_style_pad_all(lvobj, cardPadding(), LV_PART_MAIN);
    // Gauge label
    sourceText = new StaticText(this, {0, 0, LV_SIZE_CONTENT, 16}, "", 
                                COLOR_THEME_PRIMARY2_INDEX, FONT(XS));

    valueText = new DynamicNumber<int16_t>(
        this, {0, 0, lv_pct(100), GUAGE_H}, [=]() { return getGuageValue(); },
        COLOR_THEME_PRIMARY2_INDEX, FONT(XS) | CENTERED, "", "%");
    etx_obj_add_style(valueText->getLvObj(), styles->text_align_right,
                      LV_STATE_USER_1);

    box = lv_obj_create(lvobj);
    lv_obj_set_pos(box, 0, GUAGE_H + PAD_SMALL);
    lv_obj_set_size(box, lv_pct(100), BAR_H);
    etx_obj_add_style(box, styles->circle, LV_PART_MAIN);
    lv_obj_clear_flag(box, LV_OBJ_FLAG_CLICKABLE);
    etx_solid_bg(box, COLOR_THEME_SECONDARY2_INDEX);

    bar = lv_obj_create(box);
    lv_obj_set_pos(bar, 0, 0);
    etx_obj_add_style(bar, styles->circle, LV_PART_MAIN);
    lv_obj_clear_flag(bar, LV_OBJ_FLAG_CLICKABLE);
    etx_obj_add_style(bar, styles->bg_opacity_cover, LV_PART_MAIN);

    update();
  }

  int16_t getGuageValue()
  {
    auto widgetData = getPersistentData();

    mixsrc_t index = widgetData->options[0].value.unsignedValue;
    int32_t min = widgetData->options[1].value.signedValue;
    int32_t max = widgetData->options[2].value.signedValue;

    int32_t value = getValue(index);

    if (min > max) {
      SWAP(min, max);
      value = value - min - max;
    }

    value = limit(min, value, max);

    return divRoundClosest(100 * (value - min), (max - min));
  }

  void update() override
  {
    if (!loaded) return;

    auto widgetData = getPersistentData();

    mixsrc_t index = widgetData->options[0].value.unsignedValue;
    sourceText->setText(getSourceString(index));

    if (width() < ALIGN_MAX_W)
      lv_obj_add_state(valueText->getLvObj(), LV_STATE_USER_1);
    else
      lv_obj_clear_state(valueText->getLvObj(), LV_STATE_USER_1);

    lastValue = -10000;  // size the bar again

    // Tall cards: large value with the bar along the bottom
    coord_t space = height() - cardPadding() * 2;
    coord_t valueH = getFontHeight(FONT(XL));
    bool tall = isCard() && space >= GUAGE_H + valueH + BAR_H + PAD_LARGE * 2;
    auto valueObj = valueText->getLvObj();
    if (tall != lastTall) {
      lastTall = tall;
      etx_font(valueObj, tall ? FONT_XL_INDEX : FONT_XS_INDEX);
      lv_obj_set_style_text_align(valueObj, tall ? LV_TEXT_ALIGN_LEFT : LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    }
    if (tall) {
      coord_t barY = space - BAR_H;
      lv_obj_set_pos(valueObj, 0, GUAGE_H + (barY - GUAGE_H - valueH) / 2);
      lv_obj_set_height(valueObj, valueH);
      lv_obj_set_y(box, barY);
    } else {
      lv_obj_set_pos(valueObj, 0, 0);
      lv_obj_set_height(valueObj, GUAGE_H);
      lv_obj_set_y(box, GUAGE_H + PAD_SMALL);
    }

    etx_bg_color_from_flags(bar, widgetData->options[3].value.unsignedValue);
    etx_txt_color(sourceText->getLvObj(), isCard() ? COLOR_THEME_SECONDARY1_INDEX : defaultTextColor());
    etx_txt_color(valueText->getLvObj(), defaultTextColor());
  }

  static const WidgetOption options[];

 protected:
  int16_t lastValue = -10000;
  StaticText* sourceText = nullptr;
  DynamicNumber<int16_t>* valueText = nullptr;
  lv_obj_t* box = nullptr;
  lv_obj_t* bar = nullptr;
  int8_t lastTall = -1;

  void checkEvents() override
  {
    if (!loaded) return;

    Widget::checkEvents();

    auto newValue = getGuageValue();
    if (lastValue != newValue) {
      lastValue = newValue;

      coord_t space = width() - (isCard() ? cardPadding() * 2 : 0);
      lv_obj_set_size(bar, (space * lastValue) / 100, BAR_H);
    }
  }

  static LAYOUT_VAL_SCALED(GUAGE_H, 16)
  static LAYOUT_VAL_SCALED(BAR_H, 10)
  static LAYOUT_VAL_SCALED(ALIGN_MAX_W, 90)
};

const WidgetOption GaugeWidget::options[] = {
    {STR_SOURCE, WidgetOption::Source, 1},
    {STR_MIN, WidgetOption::Integer, WIDGET_OPTION_VALUE_SIGNED(-RESX),
     WIDGET_OPTION_VALUE_SIGNED(-RESX), WIDGET_OPTION_VALUE_SIGNED(RESX)},
    {STR_MAX, WidgetOption::Integer, WIDGET_OPTION_VALUE_SIGNED(RESX),
     WIDGET_OPTION_VALUE_SIGNED(-RESX), WIDGET_OPTION_VALUE_SIGNED(RESX)},
    {STR_COLOR, WidgetOption::Color, COLOR2FLAGS(COLOR_THEME_WARNING_INDEX)},
    {nullptr, WidgetOption::Bool}};

BaseWidgetFactory<GaugeWidget> gaugeWidget("Gauge", GaugeWidget::options,
                                           STR_WIDGET_GAUGE);
