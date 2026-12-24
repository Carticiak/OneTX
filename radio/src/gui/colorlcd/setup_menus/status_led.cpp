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

#include "hal/status_led.h"

#if defined(STATUS_LED_COLORS)

#include "edgetx.h"
#include "onetx_settings.h"

static uint8_t ledPhase = STATUS_LED_PHASE_BOOT;
static uint8_t ledColor = STATUS_LED_COLOR_DEFAULT;

bool statusLedColorAvailable(int color)
{
  switch (color) {
    case STATUS_LED_COLOR_RED:
      return true;
#if defined(LED_GREEN_GPIO)
    case STATUS_LED_COLOR_GREEN:
      return true;
#endif
#if defined(LED_BLUE_GPIO)
    case STATUS_LED_COLOR_BLUE:
      return true;
#endif
    default:
      return false;
  }
}

uint8_t statusLedPhaseColor(uint8_t phase)
{
  const auto& settings = onetxSettings();
  int color = phase == STATUS_LED_PHASE_ERROR  ? settings.ledError
              : phase == STATUS_LED_PHASE_EMIT ? settings.ledEmit
                                               : settings.ledReady;
  if (statusLedColorAvailable(color)) return color;

  // As in EdgeTX 2.12
  if (phase == STATUS_LED_PHASE_ERROR) return STATUS_LED_COLOR_RED;
#if defined(LED_GREEN_GPIO) && !(defined(POWER_LED_BLUE) && defined(LED_BLUE_GPIO))
  return STATUS_LED_COLOR_GREEN;
#else
  return STATUS_LED_COLOR_BLUE;
#endif
}

static bool isTransmitting()
{
  for (uint8_t i = 0; i < NUM_MODULES; i += 1)
    if (moduleState[i].protocol != PROTOCOL_CHANNELS_NONE) return true;
  return false;
}

void checkStatusLed()
{
  // The start up color stays on until the radio is ready
  if (ledPhase == STATUS_LED_PHASE_BOOT) return;

  uint8_t phase = ledPhase;
  if (phase != STATUS_LED_PHASE_ERROR)
    phase = isTransmitting() ? STATUS_LED_PHASE_EMIT : STATUS_LED_PHASE_READY;

  uint8_t color = statusLedPhaseColor(phase);
  if (color != ledColor) {
    ledColor = color;
    switch (color) {
      case STATUS_LED_COLOR_RED:
        ledRed();
        break;
#if defined(LED_GREEN_GPIO)
      case STATUS_LED_COLOR_GREEN:
        ledGreen();
        break;
#endif
      default:
        ledBlue();
        break;
    }
  }

#if defined(STATUS_LED_PWM_TIMER)
  ledSetBrightness(onetxSettings().ledBrightness);
#endif
}

void statusLedSetPhase(uint8_t phase)
{
  // Don't wait for the main loop: it is blocked while an error is shown
  ledPhase = phase;
  checkStatusLed();
}

#endif
