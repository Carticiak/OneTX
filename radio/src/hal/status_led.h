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

#include <inttypes.h>

#include "hal.h"

// Colors and brightness of the power button light, chosen on the radio. Based
// on EdgeTX 3.0 (#7806), but kept in the settings file of OneTX. Only for
// radios with a light of at least two colors that isn't part of an RGB strip.
#if defined(COLORLCD) && defined(STATUS_LEDS) && !defined(BOOT) && \
    defined(LED_RED_GPIO) && (defined(LED_GREEN_GPIO) || defined(LED_BLUE_GPIO))
  #define STATUS_LED_COLORS
#endif

#if defined(STATUS_LED_COLORS)

// Values as in EdgeTX 3.0. Default: what the radio does without a setting.
enum StatusLedColor {
  STATUS_LED_COLOR_DEFAULT,
  STATUS_LED_COLOR_RED,
  STATUS_LED_COLOR_GREEN,
  STATUS_LED_COLOR_BLUE,
};

enum StatusLedPhase {
  STATUS_LED_PHASE_BOOT,
  STATUS_LED_PHASE_ERROR,
  STATUS_LED_PHASE_READY,
  STATUS_LED_PHASE_EMIT,
};

void checkStatusLed();
void statusLedSetPhase(uint8_t phase);
uint8_t statusLedPhaseColor(uint8_t phase);
bool statusLedColorAvailable(int color);

#endif

#if defined(STATUS_LED_PWM_TIMER)
#define STATUS_LED_BRIGHT_MAX 10

// Applies to whichever status LED is lit. Never switches it off.
void ledSetBrightness(uint8_t bright);
#endif
