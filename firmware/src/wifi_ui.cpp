#include "wifi_ui.h"
#include "chat.h"
#include "network.h"
#include "config.h"
#include <M5Cardputer.h>
#include <WiFi.h>
#include <time.h>

#ifndef MAX_WIFI_SCAN
#define MAX_WIFI_SCAN 15
#endif

String wifi_ssids[MAX_WIFI_SCAN];
int wifi_rssis[MAX_WIFI_SCAN];
int wifi_cnt = 0;
int wifi_idx = 0;
String wifi_pwd = "";
String wifi_ssid_conn = "";

extern bool need_redraw;

void scanWiFi() {
    auto& d = M5Cardputer.Display;
    d.fillScreen(0x0000);
    d.setTextColor(0xFFFF);
    d.setTextSize(1);
    d.setCursor(80, 60);
    d.print("Scanning...");
    d.display();
    
    // Clear previous results
    for (int i = 0; i < MAX_WIFI_SCAN; i++) {
        wifi_ssids[i] = "";
        wifi_rssis[i] = 0;
    }
    wifi_cnt = 0;
    wifi_idx = 0;
    
    // Clean WiFi state before scan
    WiFi.persistent(false);
    WiFi.scanDelete();
    WiFi.disconnect(true, true);
    delay(100);
    WiFi.mode(WIFI_OFF);
    delay(300);
    WiFi.mode(WIFI_STA);
    delay(300);
    
    int n = WiFi.scanNetworks(false, true, false, 300, 0);
    
    // Retry once if scan fails
    if (n < 0) {
        delay(500);
        n = WiFi.scanNetworks();
    }
    
    if (n <= 0) {
        wifi_cnt = 0;
        d.setCursor(60, 70);
        d.print(n == 0 ? "No networks" : "Scan error");
        delay(1500);
        WiFi.scanDelete();
        need_redraw = true;
        return;
    }
    
    wifi_cnt = n > MAX_WIFI_SCAN ? MAX_WIFI_SCAN : n;
    for (int i = 0; i < wifi_cnt; i++) {
        wifi_ssids[i] = WiFi.SSID(i);
        wifi_rssis[i] = WiFi.RSSI(i);
    }
    for (int i = 0; i < wifi_cnt - 1; i++) {
        for (int j = i + 1; j < wifi_cnt; j++) {
            if (wifi_rssis[j] > wifi_rssis[i]) {
                String ts = wifi_ssids[i];
                int tr = wifi_rssis[i];
                wifi_ssids[i] = wifi_ssids[j];
                wifi_rssis[i] = wifi_rssis[j];
                wifi_ssids[j] = ts;
                wifi_rssis[j] = tr;
            }
        }
    }
    wifi_idx = 0;
    WiFi.scanDelete();
    need_redraw = true;
}

void connectWiFi(const char* ssid, const char* pwd) {
    auto& d = M5Cardputer.Display;
    d.fillScreen(0x0000);
    d.setTextColor(0xFFFF);
    d.setTextSize(1);
    d.setCursor(70, 60);
    d.print("Connecting...");
    d.display();
    
    auth = false;
    ws.disconnect();
    delay(100);
    
    WiFi.persistent(false);
    WiFi.disconnect(true, true);
    delay(300);
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    delay(100);
    
    // Retry up to 3 times
    bool connected = false;
    for (int attempt = 0; attempt < 3 && !connected; attempt++) {
        if (attempt > 0) {
            d.setCursor(70, 60);
            d.print("Connecting (");
            d.print(attempt + 1);
            d.print("/3)...");
            d.display();
            WiFi.disconnect(true, true);
            delay(300);
        }
        
        WiFi.begin(ssid, pwd);
        int t = 0;
        while (WiFi.status() != WL_CONNECTED && t < 40) {
            delay(500);
            d.print(".");
            d.display();
            t++;
        }
        connected = (WiFi.status() == WL_CONNECTED);
    }
    
    if (WiFi.status() == WL_CONNECTED) {
        strncpy(g_config.wifi.ssid, ssid, 63);
        g_config.wifi.ssid[63] = '\0';
        strncpy(g_config.wifi.password, pwd, 63);
        g_config.wifi.password[63] = '\0';
        g_config.save();
        addMsg("Sys", "WiFi connected");
        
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
            addMsg("Err", "Time sync failed");
        }
        
        if (strlen(g_config.gateway.host) == 0) {
            addMsg("Err", "No gateway host!");
        } else {
            ws.beginSSL(g_config.gateway.host, g_config.gateway.port, g_config.gateway.path, "");
            ws.onEvent(onWs);
            ws.enableHeartbeat(15000, 3000, 2);
        }
    } else {
        WiFi.disconnect(true, true);
        wl_status_t status = WiFi.status();
        const char* errMsg = "WiFi failed";
        if (status == WL_NO_SSID_AVAIL) errMsg = "SSID not found";
        else if (status == WL_CONNECT_FAILED) errMsg = "Auth failed";
        else if (status == WL_IDLE_STATUS) errMsg = "Timeout";
        addMsg("Err", errMsg);
        addMsg("Err", "Check password");
    }
}

void drawWiFiScan() {
    static int last_wifi_idx = -1;
    static int last_wifi_cnt = -1;
    
    if (need_redraw || wifi_idx != last_wifi_idx || wifi_cnt != last_wifi_cnt) {
        auto& d = M5Cardputer.Display;
        d.fillScreen(0x0000);
        
        d.fillRect(0, 0, SCR_W, 14, 0x1082);
        d.setTextColor(0xFFFF);
        d.setCursor(3, 3);
        d.print("WIFI [Fn=Back]");
        
        if (wifi_cnt == 0) {
            d.setTextColor(0xFFFF);
            d.setCursor(80, 60);
            d.print("No networks");
            d.setCursor(60, 120);
            d.print("Fn=Back");
        } else {
            int y = 18;
            for (int i = 0; i < wifi_cnt && i < 8; i++) {
                if (i == wifi_idx) {
                    d.setTextColor(0x0000);
                    d.fillRect(0, y - 1, SCR_W, 12, 0x07E0);
                } else {
                    d.setTextColor(0xFFFF);
                }
                d.setCursor(2, y);
                d.printf("%ddB %.28s", wifi_rssis[i], wifi_ssids[i].c_str());
                y += 12;
            }
            
            d.setTextColor(0x632C);
            d.setCursor(4, 120);
            d.printf("%d/%d | Enter=connect", wifi_idx + 1, wifi_cnt);
        }
        
        last_wifi_idx = wifi_idx;
        last_wifi_cnt = wifi_cnt;
    }
}

void drawWiFiPwd() {
    auto& d = M5Cardputer.Display;
    d.fillScreen(0x0000);
    
    d.fillRect(0, 0, SCR_W, 14, 0x1082);
    d.setTextColor(0xFFFF);
    d.setCursor(3, 3);
    d.print("WIFI PASSWORD");
    
    d.setCursor(4, 30);
    d.printf("SSID: %.28s", wifi_ssid_conn.c_str());
    
    d.setCursor(4, 50);
    d.print("Password:");
    
    d.setTextColor(0x07E0);
    d.setCursor(4, 65);
    int show = 0;
    if (wifi_pwd.length() > 32) show = wifi_pwd.length() - 32;
    d.print(wifi_pwd.substring(show));
    
    int cx = 4 + (wifi_pwd.length() - show) * CHR_W;
    if (cx < 232) d.fillRect(cx, 65, CHR_W, CHR_H, 0x07E0);
    
    d.setTextColor(0x632C);
    d.setCursor(4, 95);
    d.print("Enter=connect | Fn=cancel");
}
