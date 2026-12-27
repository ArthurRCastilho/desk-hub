// Home menu, list of apps and navigation between screens
#pragma once

void drawScreen();                        // redraws whatever screen is open
void openPomodoro();
void handleInput(int button, int step);   // sends the button and joystick to the open screen
void updateOpenApp();                     // background work of the open app, if it has any
