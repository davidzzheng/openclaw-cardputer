#include <Arduino.h>
#include <M5Cardputer.h>
#include <M5GFX.h>
#include <WiFi.h>
#include <time.h>
#include <lwip/dns.h>

#include "display.h"
#include "chat.h"
#include "network.h"
#include "wifi_ui.h"
#include "avatar.h"
#include "input.h"
#include "menu.h"
#include "config.h"
#include "identity.h"

unsigned long last_nav_time = 0;
unsigned long last_fn_time = 0;
bool last_fn_state = false;

unsigned long last_wifi_check = 0;
unsigned long last_activity = 0;
bool screen_dim = false;
bool avatar_sleeping = false;

bool has_imu = false;
float last_accel_x = 0, last_accel_y = 0, last_accel_z = 0;
unsigned long last_imu_check = 0;

void setup() {
    Serial.begin(115200);
    delay(300);
    
    auto cfg = M5.config();
    M5Cardputer.begin(cfg, true);
    M5Cardputer.Display.setRotation(1);
    M5Cardputer.Speaker.setVolume(64);
    
    addMsg("Sys", "Loading...");
    
    g_config.begin();
    g_config.load();
    g_identity.begin();
    
    has_imu = M5.Imu.update();
    if (has_imu) {
        addMsg("Sys", "IMU detected");
    }
    
    if (strlen(g_config.wifi.ssid) > 0) {
        addMsg("Sys", "WiFi...");
        WiFi.persistent(false);
        WiFi.mode(WIFI_STA);
        WiFi.setAutoReconnect(true);
        WiFi.begin(g_config.wifi.ssid, g_config.wifi.password);
        int t = 0;
        while (WiFi.status() != WL_CONNECTED && t < 40) { delay(500); t++; }
        
        if (WiFi.status() == WL_CONNECTED) {
            addMsg("Sys", "Connected");
            
            ip_addr_t dns1 = IPADDR4_INIT(ipaddr_addr("8.8.8.8"));
            ip_addr_t dns2 = IPADDR4_INIT(ipaddr_addr("8.8.4.4"));
            dns_setserver(0, &dns1);
            dns_setserver(1, &dns2);
            
            configTime(0, 0, "pool.ntp.org", "time.nist.gov");
            addMsg("Sys", "Syncing time...");
            int sync_tries = 0;
            while (time(nullptr) < 100000 && sync_tries < 20) {
                delay(500);
                sync_tries++;
            }
            if (time(nullptr) >= 100000) {
                addMsg("Sys", "Time synced");
            } else {
                addMsg("Sys", "Time sync failed");
            }
            if (strlen(g_config.gateway.host) == 0) {
                addMsg("Sys", "No gateway!");
                addMsg("Sys", "Add openclaw.conf");
                addMsg("Sys", "to microSD card");
            } else {
                ws.beginSSL(g_config.gateway.host, g_config.gateway.port, g_config.gateway.path, "");
                ws.onEvent(onWs);
                ws.enableHeartbeat(15000, 3000, 2);
            }
        } else {
            addMsg("Sys", "WiFi failed - Fn for menu");
        }
    } else {
        addMsg("Sys", "No config!");
        addMsg("Sys", "Add openclaw.conf");
        addMsg("Sys", "to microSD card");
    }
    
    beep(1000, 80);
}

void loop() {
    M5Cardputer.update();
    
    bool any_key = M5Cardputer.Keyboard.isPressed();
    if (any_key) {
        last_activity = millis();
        if (screen_dim) {
            screen_dim = false;
            M5Cardputer.Display.setBrightness(255);
            avatar_sleeping = false;
            idle_screen_drawn = false;
            need_redraw = true;
        }
    }
    
    if (has_imu && screen_dim && millis() - last_imu_check > 50) {
        last_imu_check = millis();
        if (M5.Imu.update()) {
            auto imuData = M5.Imu.getImuData();
            float dx = abs(imuData.accel.x - last_accel_x);
            float dy = abs(imuData.accel.y - last_accel_y);
            float dz = abs(imuData.accel.z - last_accel_z);
            last_accel_x = imuData.accel.x;
            last_accel_y = imuData.accel.y;
            last_accel_z = imuData.accel.z;
            
            if (dx > 0.15 || dy > 0.15 || dz > 0.15) {
                last_activity = millis();
                screen_dim = false;
                M5Cardputer.Display.setBrightness(255);
                avatar_sleeping = false;
                idle_screen_drawn = false;
                need_redraw = true;
            }
        }
    }
    
    if (!screen_dim && millis() - last_activity > 120000 && mode == CHAT) {
        screen_dim = true;
        M5Cardputer.Display.setBrightness(50);
        avatar_sleeping = true;
        if (has_imu && M5.Imu.update()) {
            auto imuData = M5.Imu.getImuData();
            last_accel_x = imuData.accel.x;
            last_accel_y = imuData.accel.y;
            last_accel_z = imuData.accel.z;
        }
    }
    
    if (waiting_for_response && millis() - response_timeout_start > RESPONSE_TIMEOUT) {
        waiting_for_response = false;
        chat_owl_mood = SAD;
        chat_owl_drawn = false;
        addMsg("Sys", "Response timeout - Fn+2 retry");
        need_redraw = true;
    }
    
    if (mode == CHAT) {
        ws.loop();
        
        if (millis() - last_wifi_check > 30000) {
            last_wifi_check = millis();
            if (strlen(g_config.wifi.ssid) > 0 && WiFi.status() != WL_CONNECTED) {
                WiFi.disconnect(true, true);
                delay(100);
                WiFi.begin(g_config.wifi.ssid, g_config.wifi.password);
            }
        }
        
        if (WiFi.status() == WL_CONNECTED && !ws.isConnected() && !ws_connecting && 
            strlen(g_config.gateway.host) > 0 && millis() - last_ws_connect > 10000) {
            last_ws_connect = millis();
            ws_connecting = true;
            ws.beginSSL(g_config.gateway.host, g_config.gateway.port, g_config.gateway.path, "");
            ws.onEvent(onWs);
            ws.enableHeartbeat(15000, 3000, 2);
        }
    }
    
    if (M5Cardputer.Keyboard.isChange() && M5Cardputer.Keyboard.isPressed()) {
        handleKeys();
    }
    
    if (mode == CHAT && M5Cardputer.Keyboard.keysState().fn) {
        auto s = M5Cardputer.Keyboard.keysState();
        if (millis() - last_nav_time > 200) {
            for (auto c : s.word) {
                int pairs = getPairCount();
                
                if (c == ',' && panel_idx > 0) { 
                    panel_idx--; 
                    need_redraw = true; 
                    last_nav_time = millis();
                }
                else if (c == '/' && panel_idx < pairs - 1) { 
                    panel_idx++; 
                    need_redraw = true; 
                    last_nav_time = millis();
                }
                
                int ai_idx = -1;
                getPairIndices(panel_idx, &ai_idx);
                if (ai_idx >= 0) {
                    int maxCh = (SCR_W - OWL_W) / CHR_W - 2;
                    int totalLines = countTextLines(msgs[ai_idx].txt, maxCh);
                    int ai_lines = 6;
                    int maxScroll = max(0, totalLines - ai_lines);
                    
                    if (c == '.' && ai_scroll_offset < maxScroll) {
                        ai_scroll_offset++;
                        need_redraw = true;
                        last_nav_time = millis();
                    }
                    else if (c == ';' && ai_scroll_offset > 0) {
                        ai_scroll_offset--;
                        need_redraw = true;
                        last_nav_time = millis();
                    }
                }
            }
        }
    }
    
    if (mode == MENU) {
        auto s = M5Cardputer.Keyboard.keysState();
        if (millis() - last_nav_time > 150) {
            for (auto c : s.word) {
                if (c == ';' && menu_idx > 0) { 
                    menu_idx--; 
                    menu_drawn = false; 
                    last_nav_time = millis();
                }
                else if (c == '.' && menu_idx < MENU_CNT - 1) { 
                    menu_idx++; 
                    menu_drawn = false; 
                    last_nav_time = millis();
                }
            }
        }
    }
    
    if (mode == WIFI_SCAN) {
        auto s = M5Cardputer.Keyboard.keysState();
        if (millis() - last_nav_time > 150) {
            for (auto c : s.word) {
                if (c == ';' && wifi_idx > 0) { 
                    wifi_idx--; 
                    need_redraw = true;
                    last_nav_time = millis();
                }
                else if (c == '.' && wifi_idx < wifi_cnt - 1) { 
                    wifi_idx++; 
                    need_redraw = true;
                    last_nav_time = millis();
                }
            }
        }
    }
    
    if (mode == AVATAR) {
        drawAvatarScreen();
    } else if (mode == CHAT) {
        if (screen_dim && avatar_sleeping) {
            drawIdleAvatar();
        } else {
            drawChat();
        }
    } else if (mode == MENU) {
        drawMenu();
    } else if (mode == WIFI_SCAN) {
        if (need_redraw) {
            drawWiFiScan();
            need_redraw = false;
        }
    } else if (mode == WIFI_PWD) {
        if (need_redraw) {
            drawWiFiPwd();
            need_redraw = false;
        }
    }
    
    delay(10);
}
