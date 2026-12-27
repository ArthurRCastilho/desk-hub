// Pomodoro timer
#pragma once
#include <Arduino.h>

void pomodoroBegin();
bool pomodoroTick(uint32_t now);    // call on every loop(), whatever screen is open; true when the time is up
void pomodoroDismissAlert();        // stops the blinking
bool pomodoroStatus(char *text, size_t size);   // one-line summary; false if there is no timer in progress

// App callbacks (see APPS in menu.cpp)
void pomodoroIcon(int x, int y, int color);
void pomodoroDraw();
void pomodoroButton(int event);
void pomodoroJoystick(int step);
