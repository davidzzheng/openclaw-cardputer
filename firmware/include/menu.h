#pragma once

#include <Arduino.h>

enum Mode { CHAT, MENU, WIFI_SCAN, WIFI_PWD, AVATAR };

extern Mode mode;
extern int menu_idx;
extern bool menu_drawn;

extern const char* MENU_ITEMS[];
extern const int MENU_CNT;

void drawMenu();
