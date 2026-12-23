/*
 * Copyright (C) OneTX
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

#include "onetx_settings.h"

#include <string.h>

#include "edgetx.h"
#include "hal/abnormal_reboot.h"

static const char SETTINGS_FILE[] = RADIO_PATH "/onetx.yml";
static const char LARGE_MENU_TEXT[] = "largeMenuText: ";

OneTxSettings& onetxSettings()
{
  static OneTxSettings settings;
  static bool loaded = false;

  if (!loaded && !UNEXPECTED_SHUTDOWN()) {
    loaded = true;
    FIL file;
    if (f_open(&file, SETTINGS_FILE, FA_READ) == FR_OK) {
      char text[128];
      UINT len = 0;
      if (f_read(&file, text, sizeof(text) - 1, &len) == FR_OK) {
        text[len] = 0;
        auto value = strstr(text, LARGE_MENU_TEXT);
        if (value) settings.largeMenuText = value[sizeof(LARGE_MENU_TEXT) - 1] == '1';
      }
      f_close(&file);
    }
  }

  return settings;
}

void OneTxSettings::save() const
{
  FIL file;
  if (f_open(&file, SETTINGS_FILE, FA_CREATE_ALWAYS | FA_WRITE) == FR_OK) {
    f_printf(&file, "%s%d\n", LARGE_MENU_TEXT, largeMenuText ? 1 : 0);
    f_close(&file);
  }
}
