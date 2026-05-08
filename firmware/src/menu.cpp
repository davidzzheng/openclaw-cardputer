#include "menu.h"
#include "display.h"
#include <M5Cardputer.h>

Mode mode = CHAT;
int menu_idx = 0;
bool menu_drawn = false;

const char* MENU_ITEMS[] = {"Resume Chat", "Avatar Mode", "WiFi Scan", "Reconnect", "Clear History", "WiFi Status"};
const int MENU_CNT = 6;

void drawMenu() {
    static int last_menu_idx = -1;
    
    if (!menu_drawn || menu_idx != last_menu_idx) {
        auto& d = M5Cardputer.Display;
        d.fillScreen(0x0000);
        
        d.fillRect(0, 0, SCR_W, 14, 0x1082);
        d.setTextColor(0xFFFF);
        d.setTextSize(1);
        d.setCursor(3, 3);
        d.print("MENU [Fn=Back]");
        
        int y = 22;
        for (int i = 0; i < MENU_CNT; i++) {
            if (i == menu_idx) {
                d.setTextColor(0x0000);
                d.fillRect(0, y - 2, SCR_W, 14, 0x07E0);
            } else {
                d.setTextColor(0xFFFF);
            }
            d.setCursor(6, y);
            d.print(MENU_ITEMS[i]);
            y += 16;
        }
        
        d.setTextColor(0x632C);
        d.setCursor(4, 115);
        d.print("Fn+;/. nav | Enter=go");
        
        last_menu_idx = menu_idx;
        menu_drawn = true;
    }
}
