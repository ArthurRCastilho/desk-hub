// Desk Hub: desk gadget with a menu, football scores and a Pomodoro timer
// Hardware: Wemos D1 R1 + 12864 LCD (ST7920) + joystick. See README.md for wiring and setup.
// Board in the Arduino IDE: "LOLIN(WeMos) D1 R1"
// Libraries: "U8g2" (olikraus) and "ArduinoJson" (Benoit Blanchon), version 7
#include "display.h"
#include "input.h"
#include "matches.h"
#include "menu.h"
#include "pomodoro.h"

void setup() {
  inputBegin();
  matchesBegin();
  displayBegin();
  calibrateJoystick();      // do not touch the joystick while powering on
  pomodoroBegin();
  drawScreen();
}

void loop() {
  static uint32_t lastDraw = 0;
  uint32_t now = millis();

  // The Pomodoro keeps counting even with another screen open
  if (pomodoroTick(now)) openPomodoro();   // time is up: opens the Pomodoro, blinking

  int button = readButton();
  int step = readJoystick();
  bool touched = button != BUTTON_NONE || step != 0;
  if (touched) pomodoroDismissAlert();
  handleInput(button, step);

  if (touched || now - lastDraw >= 200) { lastDraw = now; drawScreen(); }
  if (!buttonDown()) updateOpenApp();
  delay(5);
}
