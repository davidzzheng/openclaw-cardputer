#pragma once

#include <Arduino.h>

extern String input;
extern int cmd_idx;
extern const char* COMMANDS[];
extern const int CMD_CNT;

void handleKeys();
