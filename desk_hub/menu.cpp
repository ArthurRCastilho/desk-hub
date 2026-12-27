#include "menu.h"
#include "display.h"
#include "input.h"
#include "matches.h"
#include "pomodoro.h"

struct App {
  const char *name;                          // shown on the screen
  void (*icon)(int x, int y, int color);     // (x, y) is the center; color 1 = lit, 0 = unlit
  void (*draw)();
  void (*button)(int event);                 // BUTTON_CLICK or BUTTON_HOLD
  void (*joystick)(int step);                // -1 or +1
  void (*update)();                          // runs nonstop while the screen is open; may be nullptr
};

// Left to right order. New app = new line here (and its #include above).
static const App APPS[] = {
  { "Jogos",    matchesIcon,  matchesDraw,  matchesButton,  matchesJoystick,  matchesUpdate },
  { "Pomodoro", pomodoroIcon, pomodoroDraw, pomodoroButton, pomodoroJoystick, nullptr },
};
static const int NUM_APPS = sizeof(APPS) / sizeof(APPS[0]);

static const int MENU = -1;
static int screen = MENU;     // MENU or a position in APPS[]
static int selected = 0;      // app highlighted in the menu

// Two apps at a time; with more than two, the list scrolls and arrows show up
static void drawMenu() {
  int first = selected - selected % 2;
  for (int i = first; i < first + 2 && i < NUM_APPS; i++) {
    int x = 2 + (i - first) * 63;
    bool isSelected = i == selected;
    lcd.setDrawColor(1);
    if (isSelected) lcd.drawRBox(x, 1, 61, 50, 4);
    else            lcd.drawRFrame(x, 1, 61, 50, 4);
    APPS[i].icon(x + 30, 19, isSelected ? 0 : 1);
    lcd.setDrawColor(isSelected ? 0 : 1);
    lcd.setFont(u8g2_font_6x12_tf);
    lcd.drawUTF8(x + (61 - lcd.getUTF8Width(APPS[i].name)) / 2, 46, APPS[i].name);
  }
  lcd.setDrawColor(1);
  lcd.setFont(u8g2_font_5x8_tf);
  char status[28];
  bool active = pomodoroStatus(status, sizeof(status));   // a Pomodoro in progress shows up in the footer
  drawCentered(61, active ? status : "clique para abrir");
  if (first > 0)            lcd.drawUTF8(0, 61, "<");
  if (first + 2 < NUM_APPS) lcd.drawUTF8(123, 61, ">");
}

void drawScreen() {
  lcd.clearBuffer();
  lcd.setDrawColor(1);
  if (screen == MENU) drawMenu();
  else                APPS[screen].draw();
  lcd.sendBuffer();
}

void openPomodoro() {
  for (int i = 0; i < NUM_APPS; i++)
    if (APPS[i].draw == pomodoroDraw) screen = selected = i;
}

void handleInput(int button, int step) {
  if (button == BUTTON_MENU) {
    screen = MENU;
  } else if (screen == MENU) {
    if (step != 0) selected = constrain(selected + step, 0, NUM_APPS - 1);
    if (button == BUTTON_CLICK) screen = selected;
  } else {
    if (step != 0) APPS[screen].joystick(step);
    if (button != BUTTON_NONE) APPS[screen].button(button);
  }
}

void updateOpenApp() {
  if (screen != MENU && APPS[screen].update) APPS[screen].update();
}
