/**
 * @file chat.h
 * @brief Chat message storage and display
 */

#pragma once

#include <Arduino.h>
#include "display.h"

#define MAX_MSG 50
#define MAX_MSG_LEN 280

// Message structure
struct Msg {
    char who[12];
    char txt[MAX_MSG_LEN];
};

// Message storage
extern Msg msgs[MAX_MSG];
extern int msg_cnt;
extern int panel_idx;
extern int ai_scroll_offset;

// AI streaming buffer
extern String ai_buf;
extern bool ai_active;
extern bool waiting_for_response;
extern unsigned long response_timeout_start;
extern const unsigned long RESPONSE_TIMEOUT;

// Chat functions
void addMsg(const char* who, const char* txt);
int getPairCount();
int getPairIndices(int pair_num, int* ai_idx);

// Text rendering
int countTextLines(const char* txt, int maxCh);
int drawWrappedText(const char* txt, int y, int maxLines, uint16_t color, int padding, int maxCh, int xOffset = 0, int skipLines = 0);

// Display
void drawChat();

// Need redraw flag (shared with other modules)
extern bool need_redraw;
