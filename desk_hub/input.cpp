#include "input.h"
#include "config.h"

static bool isDown = false, menuSent = false;
static uint32_t downSince = 0;
static int center = 512;    // joystick center, measured at power-on

void inputBegin() {
  pinMode(BUTTON_PIN, INPUT_PULLUP);
}

void calibrateJoystick() {
  center = analogRead(A0);
  if (center < 300 || center > 724) center = 512;
}

bool buttonDown() { return isDown; }

uint32_t buttonHeldMs() { return isDown ? millis() - downSince : 0; }

int readButton() {
  bool now = digitalRead(BUTTON_PIN) == LOW;
  int event = BUTTON_NONE;
  uint32_t t = millis();
  if (now && !isDown) { downSince = t; menuSent = false; }
  if (now && !menuSent && t - downSince >= 2500) { menuSent = true; event = BUTTON_MENU; }
  if (!now && isDown && !menuSent) {
    if (t - downSince >= 1000)    event = BUTTON_HOLD;
    else if (t - downSince >= 30) event = BUTTON_CLICK;
  }
  isDown = now;
  return event;
}

// Repeats while tilted and speeds up after a while
int readJoystick() {
  static uint32_t nextStepAt = 0;
  static int repeats = 0;
  static uint32_t readAt = 0;
  static int reading = center;
  if (millis() - readAt >= 40) { readAt = millis(); reading = analogRead(A0); }  // reading nonstop disturbs the Wi-Fi
  int d = reading - center;
  if (abs(d) < 200) { nextStepAt = 0; repeats = 0; return 0; }
  uint32_t t = millis();
  if (nextStepAt != 0 && (int32_t)(t - nextStepAt) < 0) return 0;
  nextStepAt = t + (nextStepAt == 0 ? 400 : repeats < 10 ? 130 : 50);
  repeats++;
  int step = d > 0 ? 1 : -1;
  return INVERT_JOYSTICK ? -step : step;
}
