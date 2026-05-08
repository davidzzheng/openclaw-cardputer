#pragma once

#include <Arduino.h>

// Display constants
constexpr int SCR_W = 240;
constexpr int SCR_H = 135;
constexpr int CHR_W = 6;
constexpr int CHR_H = 9;
constexpr int LINE_H = 10;
constexpr int CHARS_LN = 40;
constexpr int HEADER_H = 12;
constexpr int INPUT_H = 22;
constexpr int PANEL_H = (SCR_H - HEADER_H - INPUT_H - 2);
constexpr int OWL_W = 95;

// Colors (RGB565)
constexpr uint16_t COLOR_BG = 0x0000;
constexpr uint16_t COLOR_HEADER = 0x2104;
constexpr uint16_t COLOR_USER = 0x07FF;
constexpr uint16_t COLOR_AI = 0xFFE0;
constexpr uint16_t COLOR_OK = 0x07E0;
constexpr uint16_t COLOR_WARN = 0xFFE0;
constexpr uint16_t COLOR_ERROR = 0xF800;
constexpr uint16_t COLOR_WHITE = 0xFFFF;
constexpr uint16_t COLOR_GRAY = 0x632C;

// Global state
extern bool quiet;

// Utilities
int getBatteryPercent();
void beep(int freq, int dur);
