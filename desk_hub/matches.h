// Football scores: Wi-Fi, ESPN requests, scores and goals
#pragma once

void matchesBegin();    // keeps the Wi-Fi off until the app is opened

// App callbacks (see APPS in menu.cpp)
void matchesIcon(int x, int y, int color);
void matchesDraw();
void matchesButton(int event);
void matchesJoystick(int step);
void matchesUpdate();
