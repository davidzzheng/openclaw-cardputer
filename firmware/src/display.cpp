#include "display.h"
#include <M5Cardputer.h>

bool quiet = false;

int getBatteryPercent() {
    int mv = M5Cardputer.Power.getBatteryVoltage();
    if (mv > 4200) return 100;
    if (mv > 4000) return 80 + (mv - 4000) * 10 / 200;
    if (mv > 3700) return 50 + (mv - 3700) * 30 / 300;
    if (mv > 3400) return 20 + (mv - 3400) * 30 / 300;
    if (mv > 3000) return (mv - 3000) * 20 / 400;
    return 0;
}

void beep(int freq, int dur) {
    if (!quiet) M5Cardputer.Speaker.tone(freq, dur);
}
