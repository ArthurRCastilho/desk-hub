#include "pomodoro.h"
#include "config.h"
#include "display.h"
#include "input.h"

enum { FOCUS, SHORT_BREAK, LONG_BREAK };
static const char *PHASE_NAMES[] = { "FOCO", "PAUSA", "PAUSA LONGA" };
static int duration[] = { 25 * 60, 5 * 60, 15 * 60 };   // in seconds

static int phase = FOCUS;
static int focusesDone = 0;
static bool running = false;
static bool started = false;            // has it left the full time yet?
static bool alerting = false;           // time is up: the screen blinks until the joystick is touched
static uint32_t remainingMs = 25UL * 60000UL;
static uint32_t lastTickMs = 0;
static bool editingSeconds = false;     // holding the button toggles minutes/seconds

static void preparePhase(int newPhase) {
  phase = newPhase;
  remainingMs = duration[phase] * 1000UL;
  running = false;
  started = false;
  editingSeconds = false;
}

static int nextPhase() {
  if (phase != FOCUS) return FOCUS;
  return (focusesDone > 0 && focusesDone % FOCUSES_UNTIL_LONG_BREAK == 0) ? LONG_BREAK : SHORT_BREAK;
}

void pomodoroBegin() { preparePhase(FOCUS); }

bool pomodoroTick(uint32_t now) {
  if (running) {
    uint32_t elapsed = now - lastTickMs;
    remainingMs = elapsed >= remainingMs ? 0 : remainingMs - elapsed;
  }
  lastTickMs = now;
  if (!running || remainingMs != 0) return false;
  if (phase == FOCUS) focusesDone++;
  preparePhase(nextPhase());
  alerting = true;
  return true;
}

void pomodoroDismissAlert() { alerting = false; }

bool pomodoroStatus(char *text, size_t size) {
  if (!started) return false;
  uint32_t s = (remainingMs + 999) / 1000;
  snprintf(text, size, "%s %02u:%02u%s", PHASE_NAMES[phase], (unsigned)(s / 60), (unsigned)(s % 60),
           running ? "" : " pausado");
  return true;
}

void pomodoroDraw() {
  char timeText[12], mm[6];
  uint32_t s = (remainingMs + 999) / 1000;
  snprintf(mm, sizeof(mm), "%02u", (unsigned)(s / 60) % 100);
  snprintf(timeText, sizeof(timeText), "%s:%02u", mm, (unsigned)(s % 60));

  // Top bar: phase and focuses done in this cycle
  lcd.drawBox(0, 0, 128, 12);
  lcd.setDrawColor(0);
  lcd.setFont(u8g2_font_6x12_tf);
  lcd.drawUTF8(3, 10, PHASE_NAMES[phase]);
  int filled = focusesDone % FOCUSES_UNTIL_LONG_BREAK;
  if (phase != FOCUS && focusesDone > 0 && filled == 0) filled = FOCUSES_UNTIL_LONG_BREAK;
  for (int i = 0; i < FOCUSES_UNTIL_LONG_BREAK; i++) {
    int x = 125 - (FOCUSES_UNTIL_LONG_BREAK - i) * 9;
    if (i < filled) lcd.drawBox(x, 3, 7, 7);
    else            lcd.drawFrame(x, 3, 7, 7);
  }
  lcd.setDrawColor(1);

  // Time
  lcd.setFont(u8g2_font_logisoso28_tn);
  int width = lcd.getUTF8Width(timeText);
  int x0 = (128 - width) / 2;
  lcd.drawUTF8(x0, 44, timeText);

  if (!started) {
    // Underline below what the joystick is adjusting
    int w = lcd.getUTF8Width(mm);
    lcd.drawBox(editingSeconds ? x0 + width - w : x0, 47, w, 2);
    lcd.setFont(u8g2_font_5x8_tf);
    drawCentered(61, editingSeconds ? "clique:inicia segure:min" : "clique:inicia segure:seg");
  } else {
    // Icon: arrow when running, two bars when paused
    if (running) {
      for (int i = 0; i < 6; i++) lcd.drawBox(5 + i, 24 + i, 1, 11 - 2 * i);
    } else {
      lcd.drawBox(4, 24, 3, 11);
      lcd.drawBox(9, 24, 3, 11);
    }
    uint32_t total = duration[phase] * 1000UL;
    lcd.drawFrame(0, 53, 128, 10);
    lcd.drawBox(2, 55, (uint32_t)((uint64_t)(total - remainingMs) * 124 / total), 6);
  }

  // Button held: shows what happens on release
  if (buttonHeldMs() >= 1000) {
    lcd.setDrawColor(0);
    lcd.drawBox(0, 51, 128, 13);
    lcd.setDrawColor(1);
    lcd.setFont(u8g2_font_5x8_tf);
    drawCentered(61, started ? "solte:ajuste segure:menu"
                   : editingSeconds ? "solte:min segure:menu" : "solte:seg segure:menu");
  }

  if (alerting && (millis() / 400) % 2 == 0) {     // inverts the whole screen
    lcd.setDrawColor(2);
    lcd.drawBox(0, 0, 128, 64);
    lcd.setDrawColor(1);
  }
}

// Changes minutes (0 to 99) or seconds (0 to 59, wrapping around), never letting the total reach zero
static void adjust(int step) {
  int m = duration[phase] / 60, s = duration[phase] % 60;
  if (editingSeconds) {
    s = (s + step + 60) % 60;
    if (m == 0 && s == 0) s = step > 0 ? 1 : 59;
  } else {
    m = constrain(m + step, s > 0 ? 0 : 1, 99);
  }
  duration[phase] = m * 60 + s;
  remainingMs = duration[phase] * 1000UL;
}

void pomodoroButton(int event) {
  if (event == BUTTON_CLICK) { running = !running; started = true; }
  if (event == BUTTON_HOLD) {
    if (started) preparePhase(phase);                 // back to the adjust screen
    else         editingSeconds = !editingSeconds;    // toggles minutes/seconds
  }
}

void pomodoroJoystick(int step) {
  if (!started) adjust(step);
}

void pomodoroIcon(int x, int y, int color) {
  lcd.setDrawColor(color);
  lcd.drawDisc(x, y + 2, 11);
  lcd.drawBox(x - 1, y - 13, 3, 5);
  lcd.drawBox(x - 5, y - 11, 11, 2);
  lcd.setDrawColor(!color);
  lcd.drawBox(x - 1, y - 5, 2, 8);     // clock hands
  lcd.drawBox(x - 1, y + 2, 7, 2);
}
