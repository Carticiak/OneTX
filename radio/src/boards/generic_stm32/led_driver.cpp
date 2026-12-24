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

#include "hal/gpio.h"
#include "hal/rgbleds.h"
#include "stm32_gpio.h"
#include "boards/generic_stm32/rgb_leds.h"
#include "board.h"
#include "hal/status_led.h"

#if defined(STATUS_LED_PWM_TIMER) && !defined(BOOT)
  #define STATUS_LED_PWM
  #include "stm32_hal_ll.h"
  #include "stm32_timer.h"
#endif

#define __weak __attribute__((weak))

#define GET_RED(color) (((color) & 0xFF0000) >>16)
#define GET_GREEN(color) (((color) & 0x00FF00) >> 8)
#define GET_BLUE(color) ((color) & 0x0000FF)

#if !defined(GPIO_LED_GPIO_ON)
#define GPIO_LED_GPIO_ON              gpio_set
#define GPIO_LED_GPIO_OFF             gpio_clear
#endif

#if defined(STATUS_LED_PWM)
// From EdgeTX 3.0 (#7806). The LED pins have no timer output, so dimming
// switches them from a timer interrupt that counts PWM steps. A late interrupt
// only shifts one edge. Full brightness needs no interrupt at all.

#define LED_PWM_FREQ      250  // Hz
#define LED_PWM_LEVELS    32
#define LED_PWM_MIN_LEVEL 2    // the LED never goes darker than this
#define LED_PWM_TICK_US   (1000000 / (LED_PWM_FREQ * LED_PWM_LEVELS))

static volatile gpio_t _led_pin = 0;  // lit LED, 0 = none
static uint8_t _led_bright = STATUS_LED_BRIGHT_MAX;
static volatile uint8_t _led_level = LED_PWM_LEVELS;  // ON steps per period
static uint8_t _led_tick = 0;
static bool _led_pwm_running = false;

static void _led_pwm_stop()
{
  if (!_led_pwm_running) return;
  _led_pwm_running = false;

  STATUS_LED_PWM_TIMER->CR1 &= ~TIM_CR1_CEN;
  STATUS_LED_PWM_TIMER->DIER &= ~TIM_DIER_UIE;
  NVIC_DisableIRQ(STATUS_LED_PWM_TIMER_IRQn);
}

static void _led_pwm_start()
{
  if (_led_pwm_running) return;
  _led_pwm_running = true;

  stm32_timer_enable_clock(STATUS_LED_PWM_TIMER);

  STATUS_LED_PWM_TIMER->CR1 &= ~TIM_CR1_CEN;
  STATUS_LED_PWM_TIMER->PSC = STATUS_LED_PWM_TIMER_FREQ / 1000000 - 1;
  STATUS_LED_PWM_TIMER->ARR = LED_PWM_TICK_US - 1;
  STATUS_LED_PWM_TIMER->CNT = 0;

  NVIC_SetPriority(STATUS_LED_PWM_TIMER_IRQn, 5);
  NVIC_EnableIRQ(STATUS_LED_PWM_TIMER_IRQn);

  _led_tick = 0;
  STATUS_LED_PWM_TIMER->SR &= ~TIM_SR_UIF;
  STATUS_LED_PWM_TIMER->DIER |= TIM_DIER_UIE;
  STATUS_LED_PWM_TIMER->CR1 |= TIM_CR1_CEN;
}

extern "C" void STATUS_LED_PWM_TIMER_IRQHandler(void)
{
  STATUS_LED_PWM_TIMER->SR = ~TIM_SR_UIF;

  if (!_led_pin) return;
  if (++_led_tick >= LED_PWM_LEVELS) {
    _led_tick = 0;
    GPIO_LED_GPIO_ON(_led_pin);
  } else if (_led_tick >= _led_level) {
    GPIO_LED_GPIO_OFF(_led_pin);
  }
}

static void _led_apply()
{
  if (_led_pin && _led_bright < STATUS_LED_BRIGHT_MAX) {
    GPIO_LED_GPIO_ON(_led_pin);
    _led_pwm_start();
  } else {
    _led_pwm_stop();
    if (_led_pin) GPIO_LED_GPIO_ON(_led_pin);
  }
}

void ledSetBrightness(uint8_t bright)
{
  if (bright > STATUS_LED_BRIGHT_MAX) bright = STATUS_LED_BRIGHT_MAX;
  if (bright == _led_bright) return;

  // Squared, so that the steps look even
  _led_level = LED_PWM_MIN_LEVEL +
               (uint32_t)bright * bright * (LED_PWM_LEVELS - LED_PWM_MIN_LEVEL) /
                   (STATUS_LED_BRIGHT_MAX * STATUS_LED_BRIGHT_MAX);
  _led_bright = bright;
  _led_apply();
}

static void _led_on(gpio_t pin)
{
  _led_pin = pin;
  _led_apply();
}
#else
#define _led_on(pin) GPIO_LED_GPIO_ON(pin)
#endif

#if defined(FUNCTION_SWITCHES) && !defined(FUNCTION_SWITCHES_RGB_LEDS)
static const uint32_t fsLeds[] = {FSLED_GPIO_PIN_1, FSLED_GPIO_PIN_2,
				  FSLED_GPIO_PIN_3, FSLED_GPIO_PIN_4,
				  FSLED_GPIO_PIN_5, FSLED_GPIO_PIN_6};
#endif

__weak void ledInit()
{
#if defined(LED_GREEN_GPIO)
  gpio_init(LED_GREEN_GPIO, GPIO_OUT, GPIO_PIN_SPEED_LOW);
#endif

#if defined(LED_RED_GPIO)
  gpio_init(LED_RED_GPIO, GPIO_OUT, GPIO_PIN_SPEED_LOW);
#endif

#if defined(LED_RED2_GPIO)
  gpio_init(LED_RED2_GPIO, GPIO_OUT, GPIO_PIN_SPEED_LOW);
#endif

#if defined(LED_BLUE_GPIO)
  gpio_init(LED_BLUE_GPIO, GPIO_OUT, GPIO_PIN_SPEED_LOW);
#endif

#if defined(FUNCTION_SWITCHES) && !defined(FUNCTION_SWITCHES_RGB_LEDS)
  for (size_t i = 0; i < DIM(fsLeds); i++) {
    gpio_init(fsLeds[i], GPIO_OUT, GPIO_PIN_SPEED_LOW);
  }
#endif
}

#if defined(FUNCTION_SWITCHES_RGB_LEDS)
__weak void fsLedRGB(uint8_t index, uint32_t color)
{
  rgbSetLedColor(index, GET_RED(color), GET_GREEN(color), GET_BLUE(color));
  rgbLedColorApply();
}

uint8_t getRGBColorIndex(uint32_t color)
{
  for (uint8_t i = 0; i < (sizeof(colorTable) / sizeof(colorTable[0])); i++) {
    if (color == colorTable[i])
      return(i + 1);
  }
  return 0; // Custom value set with Companion
}
#elif defined(FUNCTION_SWITCHES)
__weak void fsLedOff(uint8_t index)
{
  gpio_clear(fsLeds[index]);
}

__weak void fsLedOn(uint8_t index)
{
  gpio_set(fsLeds[index]);
}

__weak bool fsLedState(uint8_t index)
{
  return gpio_read(fsLeds[index]) ? true : false;
}
#endif

__weak void ledOff()
{
#if defined(STATUS_LED_PWM)
  _led_pwm_stop();
  _led_pin = 0;
#endif
#if defined(LED_RED_GPIO)
  GPIO_LED_GPIO_OFF(LED_RED_GPIO);
#endif
#if defined(LED_RED2_GPIO)
  GPIO_LED_GPIO_OFF(LED_RED2_GPIO);
#endif
#if defined(LED_BLUE_GPIO)
  GPIO_LED_GPIO_OFF(LED_BLUE_GPIO);
#endif
#if defined(LED_GREEN_GPIO)
  GPIO_LED_GPIO_OFF(LED_GREEN_GPIO);
#endif
}

__weak void ledRed()
{
  ledOff();
#if defined(LED_RED_GPIO)
  _led_on(LED_RED_GPIO);
#endif
#if defined(LED_RED2_GPIO)
  GPIO_LED_GPIO_ON(LED_RED2_GPIO);
#endif
}

__weak void ledGreen()
{
  ledOff();
#if defined(LED_GREEN_GPIO)
  _led_on(LED_GREEN_GPIO);
#endif
}

__weak void ledBlue()
{
  ledOff();
#if defined(LED_BLUE_GPIO)
  _led_on(LED_BLUE_GPIO);
#endif
}

#if defined(FUNCTION_SWITCHES_RGB_LEDS)
__weak uint32_t fsGetLedRGB(uint8_t index)
{
  return rgbGetLedColor(index + CFS_LED_STRIP_START);
}
#endif
