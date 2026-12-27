// LCD and drawing helpers shared by the apps
#pragma once
#include <U8g2lib.h>

extern U8G2_ST7920_128X64_F_SW_SPI lcd;

void displayBegin();
void drawCentered(int y, const char *text);

// Inverted bar at the top; shows "current/total" on the right when total > 0 (current starts at 0)
void drawTitleBar(const char *title, int current, int total);
