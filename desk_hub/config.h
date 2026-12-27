// Pins and settings
#pragma once
#include <Arduino.h>

// GPIO numbers (the name printed on the Wemos D1 R1 is in the comment).
// The D0-D15 names map to different GPIOs on the D1 R2/mini, so always use GPIO numbers.
const uint8_t LCD_CLK    = 14;  // D13/SCK  -> E  (SCLK)
const uint8_t LCD_DAT    = 13;  // D11/MOSI -> RW (SID)
const uint8_t LCD_CS     = 5;   // D3       -> RS (CS). Never GPIO15: it is read at power-on and can block the boot
const uint8_t BUTTON_PIN = 12;  // D6       -> joystick SW
// A0 -> joystick VRy (the joystick is mounted with its pins facing down)

const int  TIMEZONE_HOURS           = -3;     // Brasilia
const int  FOCUSES_UNTIL_LONG_BREAK = 4;
const bool INVERT_JOYSTICK          = false;  // true if increase/decrease come out swapped
