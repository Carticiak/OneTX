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

#include "dialog.h"

class StaticText;

class FullScreenDialog : public Window
{
 public:
  FullScreenDialog(uint8_t type, std::string title, std::string message = "",
                   std::string action = "",
                   const std::function<void(void)>& confirmHandler = nullptr);

#if defined(DEBUG_WINDOWS)
  std::string getName() const override
  {
    return "FullScreenDialog";
  }
#endif

  void setMessage(const char* text);

  void onEvent(event_t event) override;
  void onCancel() override;
  bool onLongPress() override;

  void deleteLater(bool detach = true, bool trash = true) override;

  void checkEvents() override;

  void setCloseCondition(std::function<bool(void)> handler)
  {
    closeCondition = std::move(handler);
  }

  void runForever(bool checkPwr = true);

  void closeDialog();

  // Card with a gap around it, and the buttons along its bottom edge
  static constexpr coord_t CARD_GAP = PAD_LARGE * 2;
  static constexpr coord_t CARD_PAD = PAD_LARGE * 2;
  static constexpr coord_t CARD_W = LCD_W - CARD_GAP * 2;
  static constexpr coord_t CARD_H = LCD_H - CARD_GAP * 2;
  static constexpr coord_t CONTENT_W = CARD_W - CARD_PAD * 2;
  static LAYOUT_VAL_SCALED(BTN_H, 40)
  static constexpr coord_t BTN_Y = CARD_H - CARD_PAD - BTN_H;

 protected:
  uint8_t type;
  std::string title;
  std::string message;
  std::string action;
  bool running = false;
  std::function<bool(void)> closeCondition;
  std::function<void(void)> confirmHandler;
  Window* card = nullptr;
  StaticText* messageLabel = nullptr;

  void build();
  void addButton(coord_t x, coord_t w, const char* text, std::function<void()> action);
};
