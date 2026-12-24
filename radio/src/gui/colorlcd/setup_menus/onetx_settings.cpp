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

#include <stdlib.h>
#include <string.h>

#include "edgetx.h"
#include "hal/abnormal_reboot.h"

static const char SETTINGS_FILE[] = RADIO_PATH "/onetx.yml";

struct SettingDef {
  const char* name;
  int OneTxSettings::*value;
  int min, max;
};

static const SettingDef settingDefs[] = {
  {"largeMenuText", &OneTxSettings::largeMenuText, 0, 1},
  {"ledError", &OneTxSettings::ledError, 0, 3},
  {"ledReady", &OneTxSettings::ledReady, 0, 3},
  {"ledEmit", &OneTxSettings::ledEmit, 0, 3},
  {"ledBrightness", &OneTxSettings::ledBrightness, 1, 10},
};

OneTxSettings& onetxSettings()
{
  static OneTxSettings settings;
  static bool loaded = false;

  if (!loaded && !UNEXPECTED_SHUTDOWN() && sdMounted()) {
    loaded = true;
    FIL file;
    if (f_open(&file, SETTINGS_FILE, FA_READ) == FR_OK) {
      char text[256];
      UINT len = 0;
      if (f_read(&file, text, sizeof(text) - 1, &len) == FR_OK) {
        text[len] = 0;
        for (const auto& def : settingDefs) {
          auto line = strstr(text, def.name);
          if (!line || !(line = strchr(line, ':'))) continue;
          int value = atoi(line + 1);
          if (value >= def.min && value <= def.max) settings.*def.value = value;
        }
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
    for (const auto& def : settingDefs)
      f_printf(&file, "%s: %d\n", def.name, this->*def.value);
    f_close(&file);
  }
}
