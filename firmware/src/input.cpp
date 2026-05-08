#include "input.h"
#include "chat.h"
#include "network.h"
#include "wifi_ui.h"
#include "menu.h"
#include "avatar.h"
#include "display.h"
#include <M5Cardputer.h>

String input = "";
int cmd_idx = 0;
const char* COMMANDS[] = {"/new", "/reconnect", "/wifi", "/status", "/help", "/skills"};
const int CMD_CNT = 6;

extern bool need_redraw;
extern bool last_fn_state;
extern unsigned long last_fn_time;

void beep(int freq, int dur);

void handleKeys() {
    auto& kb = M5Cardputer.Keyboard;
    auto s = kb.keysState();
    
    if (mode == CHAT) {
        if (s.fn) {
            if (s.enter) {
                mode = MENU;
                menu_idx = 0;
                menu_drawn = false;
            } else {
                for (auto c : s.word) {
                    if (c == 'q' || c == 'Q') {
                        quiet = !quiet;
                        addMsg("Sys", quiet ? "Quiet mode" : "Sound on");
                        need_redraw = true;
                    } else if (c == 'n' || c == 'N') {
                        msg_cnt = 0;
                        panel_idx = 0;
                        need_redraw = true;
                        if (auth) sendNewSession();
                        else addMsg("Sys", "Not connected");
                    } else if (c == 'r' || c == 'R') {
                        reconnect();
                        need_redraw = true;
                    } else if (c == 'w' || c == 'W') {
                        scanWiFi();
                        mode = WIFI_SCAN;
                    } else if (c == 's' || c == 'S') {
                        addMsg("Sys", WiFi.status() == WL_CONNECTED ? "WiFi: OK" : "WiFi: OFF");
                        addMsg("Sys", auth ? "Auth: OK" : "Auth: ...");
                        need_redraw = true;
                    } else if (c == 'h' || c == 'H') {
                        addMsg("Sys", "Fn+N new R reconnect");
                        addMsg("Sys", "W wifi S status A avatar");
                        need_redraw = true;
                    } else if (c == 'a' || c == 'A') {
                        mode = AVATAR;
                        avatar_screen_drawn = false;
                        need_redraw = true;
                    }
                }
            }
        } else {
            if (s.enter && input.length() > 0) {
                if (input.startsWith("/clear") || input.startsWith("/new")) {
                    msg_cnt = 0;
                    panel_idx = 0;
                    need_redraw = true;
                    if (auth) {
                        sendNewSession();
                    } else {
                        addMsg("Sys", "Not connected");
                    }
                } else if (input.startsWith("/reconnect")) {
                    reconnect();
                    need_redraw = true;
                } else if (input.startsWith("/wifi")) {
                    scanWiFi();
                    mode = WIFI_SCAN;
                } else if (input.startsWith("/status")) {
                    addMsg("Sys", WiFi.status() == WL_CONNECTED ? "WiFi: OK" : "WiFi: OFF");
                    addMsg("Sys", auth ? "Auth: OK" : "Auth: ...");
                    need_redraw = true;
                } else if (input.startsWith("/help")) {
                    addMsg("Sys", "/new /reconnect /wifi");
                    addMsg("Sys", "/status /skills /help");
                    need_redraw = true;
                } else if (input.startsWith("/skills")) {
                    if (auth) {
                        sendSkillsRequest();
                        addMsg("Sys", "Loading skills...");
                    } else {
                        addMsg("Sys", "Not connected");
                    }
                    need_redraw = true;
                } else if (auth) {
                    addMsg("You", input.c_str());
                    sendChat(input.c_str());
                    need_redraw = true;
                } else {
                    addMsg("Sys", "Not connected");
                    need_redraw = true;
                }
                input = "";
                beep(600, 30);
            } else if (s.del && input.length() > 0) {
                input.remove(input.length() - 1);
                if (!input.startsWith("/")) cmd_idx = 0;
            } else if (s.tab && input.startsWith("/")) {
                cmd_idx = (cmd_idx + 1) % CMD_CNT;
                input = COMMANDS[cmd_idx];
            } else if (s.word.size() > 0) {
                for (auto c : s.word) {
                    if (input.length() < 100) input += c;
                }
                if (input.startsWith("/")) {
                    for (int i = 0; i < CMD_CNT; i++) {
                        if (String(COMMANDS[i]).startsWith(input)) {
                            cmd_idx = i;
                            break;
                        }
                    }
                }
            }
        }
    } else if (mode == MENU) {
        bool has_nav = false;
        for (auto c : s.word) {
            if (c == ';' || c == '.') has_nav = true;
        }
        
        if (!has_nav) {
            if (s.enter) {
                switch (menu_idx) {
                    case 0: mode = CHAT; need_redraw = true; break;
                    case 1: mode = AVATAR; avatar_screen_drawn = false; need_redraw = true; break;
                    case 2: scanWiFi(); mode = WIFI_SCAN; need_redraw = true; break;
                    case 3: reconnect(); mode = CHAT; need_redraw = true; break;
                    case 4: msg_cnt = 0; panel_idx = 0; need_redraw = true; if (auth) sendNewSession(); break;
                    case 5: addMsg("Sys", WiFi.status() == WL_CONNECTED ? "WiFi: OK" : "WiFi: OFF");
                            addMsg("Sys", auth ? "Auth: OK" : "Auth: ..."); mode = CHAT; need_redraw = true; break;
                }
            } else if (s.fn && !last_fn_state && millis() - last_fn_time > 300) {
                mode = CHAT;
                need_redraw = true;
                last_fn_time = millis();
            }
        }
    } else if (mode == WIFI_SCAN) {
        bool has_nav = false;
        for (auto c : s.word) {
            if (c == ';' || c == '.') has_nav = true;
        }
        
        if (!has_nav) {
            if (s.enter && wifi_cnt > 0) {
                wifi_ssid_conn = wifi_ssids[wifi_idx];
                wifi_pwd = "";
                mode = WIFI_PWD;
                need_redraw = true;
            } else if (s.fn && !last_fn_state && millis() - last_fn_time > 300) {
                mode = MENU;
                need_redraw = true;
                last_fn_time = millis();
            }
        }
    } else if (mode == WIFI_PWD) {
        if (s.enter) {
            connectWiFi(wifi_ssid_conn.c_str(), wifi_pwd.c_str());
            mode = CHAT;
            need_redraw = true;
        } else if (s.del && wifi_pwd.length() > 0) {
            wifi_pwd.remove(wifi_pwd.length() - 1);
            need_redraw = true;
        } else if (s.word.size() > 0) {
            for (auto c : s.word) {
                if (wifi_pwd.length() < 63) wifi_pwd += c;
            }
            need_redraw = true;
        } else if (s.fn && !last_fn_state && millis() - last_fn_time > 300) {
            mode = WIFI_SCAN;
            need_redraw = true;
            last_fn_time = millis();
        }
    } else if (mode == AVATAR) {
        if (s.fn && !last_fn_state && millis() - last_fn_time > 300) {
            mode = CHAT;
            need_redraw = true;
            last_fn_time = millis();
        } else if (s.word.size() > 0) {
            for (auto c : s.word) {
                if (c == 'a' || c == 'A') {
                    mode = CHAT;
                    need_redraw = true;
                } else if (c == ';') {
                    current_mood = (OwlMood)((current_mood + MOOD_COUNT - 1) % MOOD_COUNT);
                    avatar_screen_drawn = false;
                } else if (c == '.') {
                    current_mood = (OwlMood)((current_mood + 1) % MOOD_COUNT);
                    avatar_screen_drawn = false;
                }
            }
        }
    }
    last_fn_state = s.fn;
}
