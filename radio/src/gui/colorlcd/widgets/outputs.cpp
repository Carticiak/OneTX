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
#include <cstdint>

constexpr int16_t OUTPUT_INVALID_VALUE = INT16_MIN;

class ChannelValue : public Window
{
 public:
  ChannelValue(Widget* parent, uint8_t col, uint8_t row, coord_t colWidth, coord_t rowHeight,
               uint8_t channel, LcdFlags txtColor, LcdFlags barColor) :
      Window(parent,
             {parent->cardPadding() + col * (colWidth + PAD_LARGE), PAD_SMALL + row * rowHeight, colWidth, (coord_t)min<int>(BAR_HEIGHT, rowHeight - 1)}),
      channel(channel), txtColor(txtColor), barColor(barColor)
  {
    setWindowFlag(NO_FOCUS);

    lv_obj_clear_flag(lvobj, LV_OBJ_FLAG_CLICKABLE);

    delayLoad();
  }

  void delayedInit() override
  {
    etx_solid_bg(lvobj, COLOR_THEME_SECONDARY2_INDEX);
    lv_obj_set_style_radius(lvobj, PAD_SMALL, LV_PART_MAIN);

    padAll(PAD_ZERO);

    lv_style_init(&style);
    lv_style_set_width(&style, lv_pct(100));
    lv_style_set_height(&style, lv_pct(100));

    bar = lv_obj_create(lvobj);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_clear_flag(bar, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_radius(bar, PAD_SMALL, LV_PART_MAIN);
    lv_obj_set_size(bar, 0, height());
    etx_bg_color_from_flags(bar, barColor);

    valueLabel = etx_label_create(lvobj, FONT_XS_INDEX);
    etx_obj_add_style(valueLabel, styles->text_align_right, LV_PART_MAIN);
    etx_txt_color_from_flags(valueLabel, txtColor);
    lv_obj_add_style(valueLabel, &style, LV_PART_MAIN);
    lv_obj_set_style_pad_right(valueLabel, PAD_SMALL, LV_PART_MAIN);
    lv_label_set_text(valueLabel, "");

    chanLabel = etx_label_create(lvobj, FONT_XS_INDEX);
    etx_obj_add_style(chanLabel, styles->text_align_left, LV_PART_MAIN);
    etx_txt_color_from_flags(chanLabel, txtColor);
    lv_label_set_text(chanLabel, "");
    lv_obj_set_x(chanLabel, PAD_SMALL);

    chanHasName = g_model.limitData[channel].name[0] != 0;
    setChannel();

    divPoints[0] = {(lv_coord_t)(width() / 2 - 1), 0};
    divPoints[1] = {(lv_coord_t)(width() / 2 - 1), height()};

    auto divLine = lv_line_create(lvobj);
    lv_line_set_points(divLine, divPoints, 2);
    etx_obj_add_style(divLine, styles->div_line, LV_PART_MAIN);

    checkEvents();
  }

  void setChannel()
  {
    char s[16];
    if (chanHasName) {
      formatNumberAsString(s, 16, channel + 1, LEADING0, 2, "", " ");
      strAppend(s + 3, g_model.limitData[channel].name, LEN_CHANNEL_NAME);
    } else {
      getSourceString(s, MIXSRC_FIRST_CH + channel);
    }
    lv_label_set_text(chanLabel, s);
  }

  void checkEvents() override
  {
    if (!loaded) return;

    int16_t value = channelOutputs[channel];

    if (value != lastValue || lastExtendedLimits != g_model.extendedLimits) {
      lastValue = value;
      lastExtendedLimits = g_model.extendedLimits;

      std::string s;
      if (g_eeGeneral.ppmunit == PPM_US)
        s = formatNumberAsString(PPM_CH_CENTER(channel) + value / 2, 0, 0, "", STR_US);
      else if (g_eeGeneral.ppmunit == PPM_PERCENT_PREC1)
        s = formatNumberAsString(calcRESXto1000(value), PREC1, 0, "", "%");
      else
        s = formatNumberAsString(calcRESXto100(value), 0, 0, "", "%");

      if (s != lastText) {
        lastText = s;
        lv_label_set_text(valueLabel, s.c_str());
      }

      const int lim = (g_model.extendedLimits ? (1024 * LIMIT_EXT_PERCENT / 100) : 1024);
      uint16_t w = width();
      int16_t scaledValue = divRoundClosest(w * limit<int16_t>(-lim, value, lim), lim * 2);

      if (scaledValue != lastScaledValue) {
        lastScaledValue = scaledValue;

        uint16_t fillW = abs(scaledValue);
        uint16_t x = value > 0 ? w / 2 : w / 2 - fillW + 1;

        lv_obj_set_pos(bar, x, 0);
        lv_obj_set_size(bar, fillW, height());
        if (fillW)
          lv_obj_clear_flag(bar, LV_OBJ_FLAG_HIDDEN);
        else
          lv_obj_add_flag(bar, LV_OBJ_FLAG_HIDDEN);
      }
    }

    bool hasName = g_model.limitData[channel].name[0] != 0;
    if (hasName != chanHasName) {
      chanHasName = hasName;
      setChannel();
    }

    Window::checkEvents();
  }

  static LAYOUT_VAL_SCALED(BAR_HEIGHT, 16)

 protected:
  uint8_t channel;
  LcdFlags txtColor;
  LcdFlags barColor;
  int16_t lastValue = OUTPUT_INVALID_VALUE;
  int16_t lastScaledValue = OUTPUT_INVALID_VALUE;
  std::string lastText;
  bool lastExtendedLimits = false;
  bool chanHasName = false;
  lv_style_t style;
  lv_obj_t* valueLabel = nullptr;
  lv_obj_t* chanLabel = nullptr;
  lv_point_t divPoints[2];
  lv_obj_t* bar = nullptr;
};

class OutputsWidget : public Widget
{
 public:
  OutputsWidget(const WidgetFactory* factory, Window* parent, const rect_t& rect,
                int screenNum, int zoneNum) :
      Widget(factory, parent, rect, screenNum, zoneNum)
  {
    padAll(PAD_ZERO);

    lv_style_init(&style);
    lv_obj_add_style(lvobj, &style, LV_PART_MAIN);

    update();
  }

  void update() override
  {
    auto widgetData = getPersistentData();

    // Card color, or the background color from options[2] if options[1] is set
    if (widgetData->options[1].value.boolValue)
      etx_bg_color_from_flags(lvobj, widgetData->options[2].value.unsignedValue);
    else
      etx_bg_color(lvobj, COLOR_THEME_PRIMARY2_INDEX);

    if (height() <= SHOW_MIN_H || width() <= SHOW_MIN_W)
      return;

    bool changed = false;

    // Colors
    LcdFlags f = widgetData->options[3].value.unsignedValue;
    if (f != txtColor) { txtColor = f; changed = true; }
    f = widgetData->options[4].value.unsignedValue;
    if (f != barColor) { barColor = f; changed = true; }

    // Setup channels
    uint8_t chan = widgetData->options[0].value.unsignedValue;
    if (chan != firstChan) { firstChan= chan; changed = true; }

    // Get size
    if (width() != lastWidth) { lastWidth = width(); changed = true; }
    if (height() != lastHeight) { lastHeight = height(); changed = true; }
    // As many channels as the whole zone holds, squeezed slightly to fit the card
    coord_t pad = cardPadding() * 2;
    coord_t space = lastHeight - PAD_SMALL * 2 + 1;
    uint8_t n = (lastHeight + PAD_SMALL * 2) / ChannelValue::BAR_HEIGHT;
    while (n > 1 && space / n < ChannelValue::BAR_HEIGHT * 7 / 8) n -= 1;
    if (n != rows) { rows = n; changed = true; }
    n = (lastWidth > COLS_MIN_W) ? 2 : 1;
    if (n != cols) { cols = n; changed = true; }

    if (changed) {
      clear();
      coord_t colWidth = (lastWidth - pad - (cols - 1) * PAD_LARGE) / cols;
      coord_t rowHeight = min<int>(space / rows, ChannelValue::BAR_HEIGHT + PAD_TINY);
      uint8_t chan = firstChan;
      for (uint8_t c = 0; c < cols && chan <= MAX_OUTPUT_CHANNELS; c += 1) {
        for (uint8_t r = 0; r < rows && chan <= MAX_OUTPUT_CHANNELS;
             r += 1, chan += 1) {
          new ChannelValue(this, c, r, colWidth, rowHeight, chan - 1, txtColor, barColor);
        }
      }
    }
  }

  static const WidgetOption options[];

 protected:
  coord_t lastWidth = -1;
  coord_t lastHeight = -1;
  uint8_t firstChan = 255;
  uint8_t cols = 0;
  uint8_t rows = 0;
  LcdFlags txtColor = 0;
  LcdFlags barColor = 0;
  lv_style_t style;

  static LAYOUT_VAL_SCALED(SHOW_MIN_W, 100)
  static LAYOUT_VAL_SCALED(SHOW_MIN_H, 20)
  static LAYOUT_VAL_SCALED(COLS_MIN_W, 300)
};

const WidgetOption OutputsWidget::options[] = {
    {STR_FIRST_CHANNEL, WidgetOption::Integer, {1}, {1}, {32}},
    {STR_FILL_BACKGROUND, WidgetOption::Bool, false},
    {STR_BG_COLOR, WidgetOption::Color, COLOR2FLAGS(COLOR_THEME_SECONDARY3_INDEX)},
    {STR_TEXT_COLOR, WidgetOption::Color, COLOR2FLAGS(COLOR_THEME_PRIMARY1_INDEX)},
    {STR_COLOR, WidgetOption::Color, COLOR2FLAGS(COLOR_THEME_SECONDARY1_INDEX)},
    {nullptr, WidgetOption::Bool}};

BaseWidgetFactory<OutputsWidget> outputsWidget("Outputs",
                                               OutputsWidget::options,
                                               STR_WIDGET_OUTPUTS);
