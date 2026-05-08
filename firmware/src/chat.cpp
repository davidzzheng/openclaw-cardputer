/**
 * @file chat.cpp
 * @brief Chat message storage and display implementation
 */

#include "chat.h"
#include <M5Cardputer.h>

// Message storage
Msg msgs[MAX_MSG];
int msg_cnt = 0;
int panel_idx = 0;
int ai_scroll_offset = 0;

// AI streaming buffer
String ai_buf = "";
bool ai_active = false;
bool waiting_for_response = false;
unsigned long response_timeout_start = 0;
const unsigned long RESPONSE_TIMEOUT = 30000;

// Shared redraw flag
bool need_redraw = true;

// Display state for optimization
static int last_panel = -2;
static String last_input = "";
static bool last_auth = false;
static bool last_pairing = false;
static bool last_ai_active = false;

void addMsg(const char* who, const char* txt) {
    if (msg_cnt >= MAX_MSG) {
        for (int i = 0; i < MAX_MSG - 1; i++) {
            msgs[i] = msgs[i+1];
        }
        msg_cnt = MAX_MSG - 1;
    }
    strncpy(msgs[msg_cnt].who, who, 11);
    msgs[msg_cnt].who[11] = 0;
    strncpy(msgs[msg_cnt].txt, txt, MAX_MSG_LEN - 1);
    msgs[msg_cnt].txt[MAX_MSG_LEN - 1] = 0;
    msg_cnt++;
    
    // Auto-navigate to newest pair
    int pairs = getPairCount();
    if (pairs > 0) panel_idx = pairs - 1;
}

int getPairCount() {
    int pairs = 0;
    for (int i = 0; i < msg_cnt; i++) {
        if (strcmp(msgs[i].who, "You") == 0) {
            pairs++;
        }
    }
    return pairs;
}

int getPairIndices(int pair_num, int* ai_idx) {
    *ai_idx = -1;
    int pair_count = 0;
    for (int i = 0; i < msg_cnt; i++) {
        if (strcmp(msgs[i].who, "You") == 0) {
            if (pair_count == pair_num) {
                // Found user message, look for AI response
                for (int j = i + 1; j < msg_cnt && j < i + 3; j++) {
                    if (strcmp(msgs[j].who, "AI") == 0) {
                        *ai_idx = j;
                        break;
                    }
                }
                return i;
            }
            pair_count++;
        }
    }
    return -1;
}

int countTextLines(const char* txt, int maxCh) {
    int len = strlen(txt);
    int i = 0;
    int line = 0;
    int x = 0;
    
    while (i < len) {
        while (i < len && txt[i] == ' ') i++;
        if (i >= len) break;
        
        if (txt[i] == '\n') {
            line++;
            x = 0;
            i++;
            continue;
        }
        
        int wordStart = i;
        int wordChars = 0;
        while (i < len && txt[i] != ' ' && txt[i] != '\n') {
            uint8_t c = txt[i];
            if (c < 0x80) { i++; wordChars++; }
            else if ((c & 0xE0) == 0xC0) { i += 2; wordChars++; }
            else if ((c & 0xF0) == 0xE0) { i += 3; wordChars++; }
            else if ((c & 0xF8) == 0xF0) { i += 4; wordChars++; }
            else { i++; }
        }
        
        if (x > 0 && x + wordChars + 1 > maxCh) {
            line++;
            x = 0;
        }
        
        x += wordChars;
        if (i < len && txt[i] == ' ' && x < maxCh) x++;
        i = wordStart + (i - wordStart);
    }
    
    return line + 1;
}

int drawWrappedText(const char* txt, int y, int maxLines, uint16_t color, int padding, int maxCh, int xOffset, int skipLines) {
    auto& d = M5Cardputer.Display;
    d.setTextColor(color);
    
    int line = 0;
    int drawnLines = 0;
    int len = strlen(txt);
    int i = 0;
    int x = 0;
    String lineBuf = "";
    
    while (i < len && drawnLines < maxLines) {
        while (i < len && txt[i] == ' ') i++;
        if (i >= len) break;
        
        if (txt[i] == '\n') {
            if (line >= skipLines && lineBuf.length() > 0) {
                d.setCursor(xOffset + padding, y + drawnLines * LINE_H);
                d.print(lineBuf);
                drawnLines++;
            }
            line++;
            lineBuf = "";
            x = 0;
            i++;
            if (drawnLines >= maxLines) break;
            continue;
        }
        
        int wordStart = i;
        int wordChars = 0;
        while (i < len && txt[i] != ' ' && txt[i] != '\n') {
            uint8_t c = txt[i];
            if (c < 0x80) { i++; wordChars++; }
            else if ((c & 0xE0) == 0xC0) { i += 2; wordChars++; }
            else if ((c & 0xF0) == 0xE0) { i += 3; wordChars++; }
            else if ((c & 0xF8) == 0xF0) { i += 4; wordChars++; }
            else { i++; }
        }
        
        if (x > 0 && x + wordChars + 1 > maxCh) {
            if (line >= skipLines) {
                d.setCursor(xOffset + padding, y + drawnLines * LINE_H);
                d.print(lineBuf);
                drawnLines++;
            }
            line++;
            lineBuf = "";
            x = 0;
            if (drawnLines >= maxLines) break;
        }
        
        if (lineBuf.length() > 0 && x < maxCh) {
            lineBuf += ' ';
            x++;
        }
        
        i = wordStart;
        while (i < len && txt[i] != ' ' && txt[i] != '\n') {
            uint8_t c = txt[i];
            if (c >= 32 && c < 127) {
                lineBuf += (char)c;
                x++;
                i++;
            } else if ((c & 0x80) == 0x80) {
                int clen = (c & 0xE0) == 0xC0 ? 2 : (c & 0xF0) == 0xE0 ? 3 : 4;
                for (int j = 0; j < clen && i + j < len; j++) {
                    lineBuf += txt[i + j];
                }
                x++;
                i += clen;
            } else {
                i++;
            }
        }
        
        if (i < len && txt[i] == ' ' && x < maxCh) x++;
    }
    
    if (lineBuf.length() > 0 && drawnLines < maxLines && line >= skipLines) {
        d.setCursor(xOffset + padding, y + drawnLines * LINE_H);
        d.print(lineBuf);
        drawnLines++;
    }
    
    return line + 1;
}

// External declarations for functions used in drawChat
extern void drawChatOwl();
extern void removeMoodMarker(String& text);
extern String input;  // From input module
extern bool auth;     // From network module
extern bool pairing;  // From network module

void drawChat() {
    auto& d = M5Cardputer.Display;
    
    bool panel_changed = (panel_idx != last_panel);
    bool input_changed = (input != last_input);
    bool auth_changed = (auth != last_auth);
    bool pairing_changed = (pairing != last_pairing);
    
    bool ai_changed = (ai_active != last_ai_active);
    last_ai_active = ai_active;
    
    if (panel_changed) {
        ai_scroll_offset = 0;
    }
    
    if (!panel_changed && !input_changed && !auth_changed && !pairing_changed && !need_redraw && !ai_active) {
        drawChatOwl();
        return;
    }
    
    last_panel = panel_idx;
    last_input = input;
    last_auth = auth;
    last_pairing = pairing;
    need_redraw = false;
    
    // chat_owl_drawn is managed by avatar module
    extern bool chat_owl_drawn;
    chat_owl_drawn = false;
    
    d.startWrite();
    d.fillScreen(0x0000);
    
    d.fillRect(0, 0, SCR_W, HEADER_H, 0x2104);
    d.setTextSize(1);
    
    d.setTextColor(auth ? 0x07E0 : (pairing ? 0xFFE0 : 0xF800));
    d.setCursor(2, 2);
    d.print(auth ? "OK" : (pairing ? "PAIR" : "..."));
    
    int pairs = getPairCount();
    d.setTextColor(0xFFFF);
    d.setCursor(22, 2);
    if (pairs > 0) d.printf("%d/%d", panel_idx + 1, pairs);
    
    int batt = getBatteryPercent();
    d.setTextColor(batt > 50 ? 0x07E0 : (batt > 20 ? 0xFFE0 : 0xF800));
    extern bool quiet;
    if (quiet) {
        d.setCursor(SCR_W - 32, 2);
        d.print(batt);
        d.setTextColor(0x632C);
        d.setCursor(SCR_W - 42, 2);
        d.print("Q");
    } else {
        d.setCursor(SCR_W - 22, 2);
        d.print(batt);
    }
    
    int chat_w = SCR_W - OWL_W;
    int maxCh = (chat_w / CHR_W) - 2;
    int maxInputCh = (SCR_W / CHR_W) - 3;
    
    int ai_idx = -1;
    int user_idx = getPairIndices(panel_idx, &ai_idx);
    int content_y = HEADER_H + 1;
    int user_lines = 3;
    int ai_lines = 6;
    int user_h = user_lines * LINE_H + 2;
    int padding = 3;
    
    if (user_idx >= 0) {
        d.drawFastVLine(0, content_y, user_h, 0x07FF);
        d.setTextColor(0x07FF);
        drawWrappedText(msgs[user_idx].txt, content_y, user_lines, 0x07FF, padding, maxCh, 0);
        content_y += user_h;
        
        if (ai_idx >= 0) {
            d.drawFastVLine(0, content_y, PANEL_H - user_h, 0xFFE0);
            d.setTextColor(0xFFE0);
            int totalLines = countTextLines(msgs[ai_idx].txt, maxCh);
            drawWrappedText(msgs[ai_idx].txt, content_y, ai_lines, 0xFFE0, padding, maxCh, 0, ai_scroll_offset);
            
            int remaining = totalLines - ai_lines - ai_scroll_offset;
            if (remaining > 0 || ai_scroll_offset > 0) {
                d.setCursor(padding, content_y + ai_lines * LINE_H);
                d.setTextColor(0x07E0);
                if (ai_scroll_offset > 0) {
                    d.print("^ ");
                }
                if (remaining > 0) {
                    d.printf("+%d", remaining);
                }
            }
        } else if (ai_active && ai_buf.length() > 0) {
            d.drawFastVLine(0, content_y, PANEL_H - user_h, 0xFFE0);
            d.setTextColor(0xFFE0);
            String displayBuf = ai_buf;
            removeMoodMarker(displayBuf);
            drawWrappedText(displayBuf.c_str(), content_y, ai_lines, 0xFFE0, padding, maxCh, 0, ai_scroll_offset);
        }
    } else {
        d.setTextColor(0x632C);
        for (int i = 0; i < msg_cnt && i < 8; i++) {
            if (strcmp(msgs[i].who, "You") != 0 && strcmp(msgs[i].who, "AI") != 0) {
                d.setCursor(3, content_y);
                content_y += drawWrappedText(msgs[i].txt, content_y, 1, 0x632C, 3, maxCh, 0) * LINE_H;
            }
        }
        if (msg_cnt == 0) {
            d.setCursor(50, 40);
            d.print("Type to start");
            d.setCursor(20, 70);
            d.print("Fn+,/ Fn+/ panels");
            d.setCursor(20, 82);
            d.print("Fn+;/. scroll");
        }
    }
    
    int input_y = SCR_H - INPUT_H;
    d.drawFastHLine(0, input_y, SCR_W, 0x4210);
    
    d.setTextColor(0x07E0);
    d.setCursor(2, input_y + 2);
    d.print(">");
    
    d.setTextColor(0xFFFF);
    int show = 0;
    if (input.length() > (unsigned int)maxInputCh) show = input.length() - maxInputCh;
    d.setCursor(10, input_y + 2);
    for (unsigned int i = show; i < input.length(); i++) d.print(input[i]);
    
    int cx = 10 + (input.length() - show) * CHR_W;
    d.fillRect(cx, input_y + 11, CHR_W, 2, 0x07E0);
    
    // Command autocomplete hint
    extern const char** COMMANDS;
    extern int CMD_CNT;
    extern int cmd_idx;
    
    if (input.startsWith("/") && input.length() < 8) {
        d.setTextColor(0x632C);
        d.setCursor(2, input_y + 12);
        d.print("Tab:");
        d.setTextColor(0xAAAA);
        d.print(COMMANDS[cmd_idx]);
    } else if (pairs > 1) {
        d.setTextColor(0x632C);
        d.setCursor(2, input_y + 12);
        d.print("Fn+;/. pairs");
    }
    
    d.endWrite();
    
    drawChatOwl();
}
