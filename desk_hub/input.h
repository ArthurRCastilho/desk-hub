// Joystick and its push button
#pragma once
#include <Arduino.h>

enum ButtonEvent {
  BUTTON_NONE  = 0,
  BUTTON_CLICK = 1,
  BUTTON_HOLD  = 2,   // held for 1 s and released
  BUTTON_MENU  = 3    // held for 2.5 s: back to the menu
};

void inputBegin();
void calibrateJoystick();   // measures the center: the joystick must be at rest

int readButton();           // returns a ButtonEvent
int readJoystick();         // -1, 0 or +1; repeats while tilted
bool buttonDown();
uint32_t buttonHeldMs();    // 0 when the button is up
