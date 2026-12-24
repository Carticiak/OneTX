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

#pragma once

// Settings that only OneTX has. They are kept in their own file on the SD card,
// so the radio settings stay the same as in EdgeTX.
struct OneTxSettings {
  int largeMenuText = 0;

  // Power button light: StatusLedColor, and 1 to 10
  int ledError = 0;
  int ledReady = 0;
  int ledEmit = 0;
  int ledBrightness = 10;

  void save() const;
};

OneTxSettings& onetxSettings();
