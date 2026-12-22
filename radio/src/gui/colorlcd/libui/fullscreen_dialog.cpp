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

#include "fullscreen_dialog.h"

#include "LvglWrapper.h"
#include "mainwindow.h"
#include "edgetx.h"
#include "etx_lv_theme.h"
#include "os/sleep.h"
#include "view_main.h"
#include "hal/watchdog_driver.h"

FullScreenDialog::FullScreenDialog(
    uint8_t type, std::string title, std::string message, std::string action,
    const std::function<void(void)>& confirmHandler) :
    Window(MainWindow::instance(), {0, 0, LCD_W, LCD_H}),
    type(type),
    title(std::move(title)),
    message(std::move(message)),
    action(std::move(action)),
    confirmHandler(confirmHandler)
{
  setWindowFlag(OPAQUE);
  etx_solid_bg(lvobj, (type == WARNING_TYPE_ALERT) ? COLOR_THEME_WARNING_INDEX : COLOR_THEME_SECONDARY3_INDEX);

  // In case alert raised while splash screen is showing.
  cancelSplash();

  pushLayer();

  bringToTop();

  build();
}

void FullScreenDialog::build()
{
  card = new Window(this, {CARD_GAP, CARD_GAP, CARD_W, CARD_H});
  card->setWindowFlag(NO_FOCUS);
  etx_popup_card(card->getLvObj(), COLOR_THEME_PRIMARY2_INDEX);

  auto iconId = (type == WARNING_TYPE_INFO) ? ICON_BUSY : ICON_ERROR;
  auto accent = (type == WARNING_TYPE_INFO) ? COLOR_THEME_SECONDARY1_INDEX : COLOR_THEME_WARNING_INDEX;
  auto mask = getBuiltinIcon(iconId);
  coord_t textH = BTN_Y - CARD_PAD * 2;
#if PORTRAIT
  // Everything centered, with the text under the icon
  coord_t iconX = (CARD_W - mask->width) / 2;
  coord_t iconY = CARD_PAD + textH / 5;
#elif NARROW_LAYOUT
  // Text goes the full width, under the icon and title
  coord_t iconX = CARD_PAD;
  coord_t iconY = CARD_PAD;
#else
  coord_t iconX = CARD_PAD;
  coord_t iconY = CARD_PAD + (textH - mask->height) / 2;
#endif
  new StaticIcon(card, iconX, iconY, iconId, accent);

  // Column with the kind of message, its title and the details
  auto column = [=](coord_t x, coord_t y, coord_t h) {
    auto box = new Window(card, {x, y, CARD_W - CARD_PAD - x, h});
    box->setWindowFlag(NO_FOCUS);
    box->padAll(PAD_ZERO);
    box->setFlexLayout(LV_FLEX_FLOW_COLUMN, PAD_SMALL, box->width(), h);
    lv_obj_set_flex_align(box->getLvObj(), LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    return box;
  };
#if PORTRAIT
  coord_t textY = iconY + mask->height + CARD_PAD;
  auto head = column(CARD_PAD, textY, BTN_Y - CARD_PAD - textY);
  lv_obj_set_flex_align(head->getLvObj(), LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
  lv_obj_set_style_text_align(head->getLvObj(), LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
  auto body = head;
#elif NARROW_LAYOUT
  coord_t textX = CARD_PAD * 2 + mask->width;
  auto head = column(textX, CARD_PAD, mask->height);
  auto body = column(CARD_PAD, CARD_PAD + mask->height + PAD_MEDIUM, textH - mask->height - PAD_MEDIUM);
  lv_obj_set_flex_align(body->getLvObj(), LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
#else
  coord_t textX = CARD_PAD * 2 + mask->width;
  auto head = column(textX, CARD_PAD, textH);
  auto body = head;
#endif

  if (type == WARNING_TYPE_ALERT && title != STR_WARNING)
    new StaticText(head, {0, 0, LV_PCT(100), LV_SIZE_CONTENT}, STR_WARNING,
                   COLOR_THEME_WARNING_INDEX, FONT(BOLD));
  if (!title.empty())
    new StaticText(head, {0, 0, LV_PCT(100), LV_SIZE_CONTENT}, title,
                   accent, FONT(XL));

  messageLabel = new StaticText(body, {0, 0, LV_PCT(100), LV_SIZE_CONTENT}, "",
                                COLOR_THEME_PRIMARY1_INDEX, FONT(BOLD));
  lv_label_set_long_mode(messageLabel->getLvObj(), LV_LABEL_LONG_WRAP);
  setMessage(message.c_str());

  if (!action.empty()) {
    addButton(CARD_PAD, CONTENT_W, action.c_str(), [=]() { closeDialog(); });
  } else if (type == WARNING_TYPE_CONFIRM) {
    coord_t w = (CONTENT_W - PAD_LARGE) / 2;
    addButton(CARD_PAD, w, STR_CANCEL, [=]() { deleteLater(); });
    addButton(CARD_W - CARD_PAD - w, w, STR_OK, [=]() { closeDialog(); });
  }
}

void FullScreenDialog::addButton(coord_t x, coord_t w, const char* text,
                                 std::function<void()> action)
{
  auto btn = new TextButton(card, {x, BTN_Y, w, BTN_H}, text, [=]() {
    action();
    return 0;
  });
  etx_bg_color(btn->getLvObj(), COLOR_THEME_SECONDARY3_INDEX);
  etx_txt_color(btn->getLvObj(), COLOR_THEME_PRIMARY1_INDEX);
}

void FullScreenDialog::closeDialog()
{
  if (confirmHandler) confirmHandler();
  deleteLater();
}

bool FullScreenDialog::onLongPress()
{
  closeDialog();
  lv_indev_wait_release(lv_indev_get_act());
  return false;
}

void FullScreenDialog::onEvent(event_t event)
{
  // Buttons other than RTN or ENTER
  if (type == WARNING_TYPE_ALERT) {
    closeDialog();
    killEvents(event);
  }
}

void FullScreenDialog::onCancel() { deleteLater(); }

void FullScreenDialog::checkEvents()
{
  Window::checkEvents();
  if (closeCondition && closeCondition()) {
    deleteLater();
  }
}

void FullScreenDialog::deleteLater(bool detach, bool trash)
{
  if (running) {
    running = false;
  } else {
    Window::deleteLater(detach, trash);
  }
}

void FullScreenDialog::setMessage(const char* text)
{
  if (!messageLabel) return;
  messageLabel->setText(text);
  messageLabel->show(text[0] != 0);
}

static void run_ui_manually()
{
  checkBacklight();
  WDG_RESET();

  sleep_ms(10);
  LvglWrapper::runNested();
  MainWindow::instance()->run(false);
}

void FullScreenDialog::runForever(bool checkPwr)
{
  running = true;

  // reset input devices to avoid
  // RELEASED/CLICKED to be called in a loop
  lv_indev_reset(nullptr, nullptr);

  while (running) {
    resetBacklightTimeout();

    if (checkPwr) {
      auto check = pwrCheck();
      if (check == e_power_off) {
        boardOff();
#if defined(SIMU)
        return;
#endif
      } else if (check == e_power_press) {
        WDG_RESET();
        sleep_ms(1);
        continue;
      }
    }

    run_ui_manually();
  }

  deleteLater();
}

void raiseAlert(const char* title, const char* msg, const char* action,
                uint8_t sound)
{
  TRACE("raiseAlert('%s')", msg);
  AUDIO_ERROR_MESSAGE(sound);
  LED_ERROR_BEGIN();
  auto dialog = new FullScreenDialog(WARNING_TYPE_ALERT, title ? title : "",
                                     msg ? msg : "", action ? action : "");
  dialog->runForever();
  LED_ERROR_END();
}

// POPUP_CONFIRMATION
bool confirmationDialog(const char* title, const char* msg, bool checkPwr,
                        const std::function<bool(void)>& closeCondition)
{
  bool confirmed = false;
  auto dialog = new FullScreenDialog(WARNING_TYPE_CONFIRM, title ? title : "",
                                     msg ? msg : "", "",
                                     [&confirmed]() { confirmed = true; });
  if (closeCondition) {
    dialog->setCloseCondition([&confirmed, &closeCondition]() {
      if (closeCondition()) {
        confirmed = true;
        return true;
      } else {
        return false;
      }
    });
  }

  dialog->runForever(checkPwr);

  return confirmed;
}
