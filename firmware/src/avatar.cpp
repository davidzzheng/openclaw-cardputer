#include "avatar.h"
#include "display.h"
#include "chat.h"
#include <M5Cardputer.h>

const char* MOOD_NAMES[] = {"Neutral", "Happy", "Sad", "Think", "Wow", "Sleepy"};
OwlMood current_mood = NEUTRAL;
int chat_owl_mood = NEUTRAL;

M5Canvas* owl_sprite = nullptr;
M5Canvas* chat_owl_sprite = nullptr;
bool chat_owl_drawn = false;

extern bool quiet;
extern bool need_redraw;
extern bool auth;

static int chat_owl_blink_timer = 0;
static bool chat_owl_blinking = false;
static bool chat_owl_last_blink = false;
static bool chat_owl_beak_open = false;
static int chat_owl_talk_timer = 0;

static int owl_blink_timer = 0;
static bool owl_blinking = false;
static bool last_owl_blink = false;
static bool owl_beak_open = false;
static int owl_talk_timer = 0;

bool avatar_screen_drawn = false;
bool idle_screen_drawn = false;
static bool last_idle_blink = false;
static int idle_blink_timer = 0;

int detectMoodFromText(const char* text) {
    String t = String(text);
    t.toLowerCase();
    
    if (t.indexOf("[mood:") >= 0) {
        if (t.indexOf("[mood:happy") >= 0 || t.indexOf("[mood:joy") >= 0) return HAPPY;
        if (t.indexOf("[mood:sad") >= 0) return SAD;
        if (t.indexOf("[mood:think") >= 0) return THINKING;
        if (t.indexOf("[mood:wow") >= 0 || t.indexOf("[mood:surprise") >= 0) return SURPRISED;
        if (t.indexOf("[mood:sleep") >= 0 || t.indexOf("[mood:tired") >= 0) return SLEEPY;
        if (t.indexOf("[mood:curious") >= 0 || t.indexOf("[mood:interest") >= 0) return CURIOUS;
        if (t.indexOf("[mood:confus") >= 0 || t.indexOf("[mood:unsure") >= 0) return CONFUSED;
        if (t.indexOf("[mood:excit") >= 0 || t.indexOf("[mood:yay") >= 0) return EXCITED;
        if (t.indexOf("[mood:love") >= 0 || t.indexOf("[mood:heart") >= 0 || t.indexOf("[mood:adore") >= 0) return LOVE;
        if (t.indexOf("[mood:wink") >= 0 || t.indexOf("[mood:playful") >= 0) return WINK;
        if (t.indexOf("[mood:angry") >= 0 || t.indexOf("[mood:madv") >= 0 || t.indexOf("[mood:frustrat") >= 0) return ANGRY;
        return NEUTRAL;
    }
    
    if (t.indexOf("great") >= 0 || t.indexOf("awesome") >= 0 || t.indexOf("excellent") >= 0 ||
        t.indexOf("wonderful") >= 0 || t.indexOf("happy") >= 0 || t.indexOf("glad") >= 0 ||
        t.indexOf("perfect") >= 0 || t.indexOf("success") >= 0 || t.indexOf("yes!") >= 0) {
        return HAPPY;
    }
    if (t.indexOf("sorry") >= 0 || t.indexOf("unfortunately") >= 0 || t.indexOf("sad") >= 0 ||
        t.indexOf("regret") >= 0 || t.indexOf("problem") >= 0 || t.indexOf("error") >= 0 ||
        t.indexOf("failed") >= 0 || t.indexOf("unable") >= 0) {
        return SAD;
    }
    if (t.indexOf("hmm") >= 0 || t.indexOf("let me think") >= 0 || t.indexOf("considering") >= 0 ||
        t.indexOf("analyzing") >= 0 || t.indexOf("processing") >= 0) {
        return THINKING;
    }
    if (t.indexOf("wow") >= 0 || t.indexOf("amazing") >= 0 || t.indexOf("incredible") >= 0 ||
        t.indexOf("surprising") >= 0 || t.indexOf("unexpected") >= 0 || t.indexOf("!") >= 0) {
        return SURPRISED;
    }
    if (t.indexOf("interesting") >= 0 || t.indexOf("curious") >= 0 || t.indexOf("tell me more") >= 0) {
        return CURIOUS;
    }
    if (t.indexOf("confused") >= 0 || t.indexOf("not sure") >= 0 || t.indexOf("unclear") >= 0) {
        return CONFUSED;
    }
    if (t.indexOf("excited") >= 0 || t.indexOf("can't wait") >= 0 || t.indexOf("yay") >= 0) {
        return EXCITED;
    }
    
    return NEUTRAL;
}

void removeMoodMarker(String& text) {
    int start;
    while ((start = text.indexOf("[mood:")) >= 0) {
        int end = text.indexOf("]", start);
        if (end >= 0) {
            text.remove(start, end - start + 1);
            while (start < (int)text.length() && text[start] == ' ') {
                text.remove(start, 1);
            }
        } else {
            break;
        }
    }
}

void playMoodSound(OwlMood mood) {
    if (quiet) return;
    
    switch (mood) {
        case HAPPY:
            M5Cardputer.Speaker.tone(1200, 50);
            delay(60);
            M5Cardputer.Speaker.tone(1400, 50);
            delay(60);
            M5Cardputer.Speaker.tone(1600, 80);
            break;
        case SAD:
            M5Cardputer.Speaker.tone(600, 100);
            delay(80);
            M5Cardputer.Speaker.tone(500, 150);
            break;
        case EXCITED:
            M5Cardputer.Speaker.tone(1000, 40);
            delay(40);
            M5Cardputer.Speaker.tone(1200, 40);
            delay(40);
            M5Cardputer.Speaker.tone(1400, 40);
            delay(40);
            M5Cardputer.Speaker.tone(1600, 60);
            break;
        case CURIOUS:
            M5Cardputer.Speaker.tone(800, 80);
            delay(100);
            M5Cardputer.Speaker.tone(1000, 60);
            break;
        case CONFUSED:
            M5Cardputer.Speaker.tone(600, 60);
            delay(80);
            M5Cardputer.Speaker.tone(800, 60);
            delay(80);
            M5Cardputer.Speaker.tone(500, 100);
            break;
        case LOVE:
            M5Cardputer.Speaker.tone(800, 50);
            delay(50);
            M5Cardputer.Speaker.tone(1000, 50);
            delay(50);
            M5Cardputer.Speaker.tone(800, 80);
            break;
        case WINK:
            M5Cardputer.Speaker.tone(1000, 30);
            delay(40);
            M5Cardputer.Speaker.tone(1300, 50);
            break;
        case ANGRY:
            M5Cardputer.Speaker.tone(400, 80);
            delay(60);
            M5Cardputer.Speaker.tone(300, 100);
            break;
        case SURPRISED:
            M5Cardputer.Speaker.tone(400, 30);
            delay(30);
            M5Cardputer.Speaker.tone(800, 30);
            delay(30);
            M5Cardputer.Speaker.tone(1200, 60);
            break;
        case SLEEPY:
            M5Cardputer.Speaker.tone(600, 150);
            delay(100);
            M5Cardputer.Speaker.tone(400, 200);
            break;
        case THINKING:
            M5Cardputer.Speaker.tone(700, 50);
            delay(70);
            M5Cardputer.Speaker.tone(600, 80);
            break;
        default:
            M5Cardputer.Speaker.tone(800, 50);
    }
}

void playMoodSound(int mood) {
    playMoodSound(static_cast<OwlMood>(mood));
}

void initChatOwlSprite() {
    if (chat_owl_sprite == nullptr) {
        chat_owl_sprite = new M5Canvas(&M5Cardputer.Display);
        chat_owl_sprite->createSprite(OWL_W, SCR_H - HEADER_H - INPUT_H);
    }
}

void initOwlSprite() {
    if (owl_sprite == nullptr) {
        owl_sprite = new M5Canvas(&M5Cardputer.Display);
        owl_sprite->createSprite(100, 100);
    }
}

void drawSimpleOwlToCanvas(M5Canvas* canvas, int cx, int cy, int size, bool blink, OwlMood mood, bool talking, bool sleeping, bool waiting) {
    uint16_t BLUE = 0x248D;
    uint16_t DARK_BLUE = 0x182F;
    uint16_t LIGHT_BLUE = 0x7C5F;
    uint16_t ORANGE = 0xFD02;
    uint16_t BLACK = 0x0000;
    uint16_t WHITE = 0xFFFF;
    
    int halfW = size / 2;
    int halfH = size / 2;
    
    canvas->fillRoundRect(cx - halfW, cy - halfH + 10, size, size * 2 / 3, size / 4, BLUE);
    canvas->fillRoundRect(cx - halfW * 3/4, cy - halfH - 5, size * 3 / 4, size / 3, size / 8, DARK_BLUE);
    canvas->fillTriangle(cx - halfW + 3, cy - halfH - 12, cx - halfW / 2, cy - halfH + 5, cx - halfW / 2 - 6, cy - halfH + 3, DARK_BLUE);
    canvas->fillTriangle(cx + halfW - 3, cy - halfH - 12, cx + halfW / 2, cy - halfH + 5, cx + halfW / 2 + 6, cy - halfH + 3, DARK_BLUE);
    
    int eyeY = cy - halfH / 2;
    int eyeR = size / 12;
    int leftEyeX = cx - size / 5;
    int rightEyeX = cx + size / 5;
    
    if (sleeping || blink) {
        canvas->fillRect(leftEyeX - eyeR, eyeY - 1, eyeR * 2, 3, LIGHT_BLUE);
        canvas->fillRect(rightEyeX - eyeR, eyeY - 1, eyeR * 2, 3, LIGHT_BLUE);
        canvas->drawLine(leftEyeX - eyeR + 1, eyeY, leftEyeX + eyeR - 1, eyeY, BLACK);
        canvas->drawLine(rightEyeX - eyeR + 1, eyeY, rightEyeX + eyeR - 1, eyeY, BLACK);
    } else {
        canvas->fillCircle(leftEyeX, eyeY, eyeR + 1, WHITE);
        canvas->fillCircle(rightEyeX, eyeY, eyeR + 1, WHITE);
        
        switch (mood) {
            case HAPPY:
                canvas->fillArc(leftEyeX, eyeY + 1, eyeR, eyeR - 2, 200, 340, BLACK);
                canvas->fillArc(rightEyeX, eyeY + 1, eyeR, eyeR - 2, 200, 340, BLACK);
                break;
            case SAD:
                canvas->fillCircle(leftEyeX, eyeY + 1, eyeR - 1, BLACK);
                canvas->fillCircle(rightEyeX, eyeY + 1, eyeR - 1, BLACK);
                break;
            case SLEEPY:
                canvas->fillCircle(leftEyeX, eyeY + 1, eyeR - 1, BLACK);
                canvas->fillCircle(rightEyeX, eyeY + 1, eyeR - 1, BLACK);
                canvas->fillRect(leftEyeX - eyeR - 1, eyeY - eyeR - 1, eyeR * 2 + 2, 3, LIGHT_BLUE);
                canvas->fillRect(rightEyeX - eyeR - 1, eyeY - eyeR - 1, eyeR * 2 + 2, 3, LIGHT_BLUE);
                break;
            case THINKING:
                canvas->fillCircle(leftEyeX + 1, eyeY + 1, eyeR - 1, BLACK);
                canvas->fillCircle(rightEyeX + 1, eyeY + 1, eyeR - 1, BLACK);
                break;
            case SURPRISED:
                canvas->fillCircle(leftEyeX, eyeY - 1, eyeR, BLACK);
                canvas->fillCircle(rightEyeX, eyeY - 1, eyeR, BLACK);
                break;
            case CURIOUS:
                canvas->fillCircle(leftEyeX, eyeY - 1, eyeR - 1, BLACK);
                canvas->fillCircle(rightEyeX, eyeY - 1, eyeR - 1, BLACK);
                canvas->fillRect(leftEyeX - eyeR, eyeY + 2, eyeR * 2, 2, 0xF7BE);
                canvas->fillRect(rightEyeX - eyeR, eyeY + 2, eyeR * 2, 2, 0xF7BE);
                break;
            case CONFUSED:
                canvas->fillCircle(leftEyeX, eyeY + 1, eyeR - 1, BLACK);
                canvas->fillCircle(rightEyeX, eyeY - 1, eyeR - 1, BLACK);
                break;
            case EXCITED:
                canvas->fillCircle(leftEyeX, eyeY, eyeR, BLACK);
                canvas->fillCircle(rightEyeX, eyeY, eyeR, BLACK);
                canvas->fillCircle(leftEyeX - 1, eyeY - 1, 2, WHITE);
                canvas->fillCircle(rightEyeX - 1, eyeY - 1, 2, WHITE);
                break;
            case LOVE:
                canvas->fillCircle(leftEyeX - 2, eyeY, 2, 0xF800);
                canvas->fillCircle(leftEyeX + 2, eyeY, 2, 0xF800);
                canvas->fillTriangle(leftEyeX - 4, eyeY + 1, leftEyeX + 4, eyeY + 1, leftEyeX, eyeY + 4, 0xF800);
                canvas->fillCircle(rightEyeX - 2, eyeY, 2, 0xF800);
                canvas->fillCircle(rightEyeX + 2, eyeY, 2, 0xF800);
                canvas->fillTriangle(rightEyeX - 4, eyeY + 1, rightEyeX + 4, eyeY + 1, rightEyeX, eyeY + 4, 0xF800);
                break;
            case WINK:
                canvas->fillCircle(leftEyeX, eyeY, eyeR - 1, BLACK);
                canvas->fillArc(rightEyeX, eyeY, eyeR + 1, eyeR - 2, 0, 180, BLACK);
                break;
            case ANGRY:
                canvas->fillCircle(leftEyeX, eyeY + 1, eyeR - 1, BLACK);
                canvas->fillCircle(rightEyeX, eyeY + 1, eyeR - 1, BLACK);
                canvas->fillRect(leftEyeX - eyeR - 1, eyeY - eyeR - 2, eyeR * 2, 2, 0xF800);
                canvas->fillRect(rightEyeX - eyeR - 1, eyeY - eyeR - 2, eyeR * 2, 2, 0xF800);
                break;
            default:
                canvas->fillCircle(leftEyeX, eyeY, eyeR - 1, BLACK);
                canvas->fillCircle(rightEyeX, eyeY, eyeR - 1, BLACK);
        }
        
        if (mood != LOVE && mood != EXCITED) {
            canvas->fillCircle(leftEyeX - 1, eyeY - 1, 1, WHITE);
            canvas->fillCircle(rightEyeX - 1, eyeY - 1, 1, WHITE);
        }
    }
    
    int beakY = eyeY + eyeR + 4;
    if (talking) {
        canvas->fillTriangle(cx - 4, beakY, cx + 4, beakY, cx, beakY + 6, ORANGE);
        canvas->fillTriangle(cx - 3, beakY + 6, cx + 3, beakY + 6, cx, beakY + 10, ORANGE);
    } else {
        canvas->fillTriangle(cx - 3, beakY, cx + 3, beakY, cx, beakY + 6, ORANGE);
    }
    
    if (waiting && !talking) {
        int bookX = cx - 10;
        int bookY = beakY + 3;
        canvas->fillRect(bookX, bookY, 20, 10, 0x8200);
        canvas->fillRect(bookX + 1, bookY + 1, 8, 8, WHITE);
        canvas->fillRect(bookX + 11, bookY + 1, 8, 8, WHITE);
        canvas->drawLine(bookX + 3, bookY + 3, bookX + 6, bookY + 3, BLACK);
        canvas->drawLine(bookX + 3, bookY + 5, bookX + 5, bookY + 5, BLACK);
        canvas->drawLine(bookX + 13, bookY + 3, bookX + 16, bookY + 3, BLACK);
        canvas->drawLine(bookX + 13, bookY + 5, bookX + 15, bookY + 5, BLACK);
    }
    
    canvas->fillRoundRect(cx - halfW / 2, cy + halfH / 4, halfW, halfH / 3, 4, LIGHT_BLUE);
}

void drawMiniAvatar(int x, int y, int size) {
    auto& d = M5Cardputer.Display;
    int cx = x + size/2;
    int cy = y + size/2;
    int r = size/2 - 2;
    
    d.fillCircle(cx, cy, r, 0xDEF7);
    d.fillCircle(cx - 2, cy - 1, 1, 0x0000);
    d.fillCircle(cx + 2, cy - 1, 1, 0x0000);
    d.fillCircle(cx - 2, cy - 2, 1, 0xFFFF);
    d.fillCircle(cx + 2, cy - 2, 1, 0xFFFF);
    
    static int lastBlink = 0;
    static bool blinking = false;
    int now = millis() / 100;
    if (now != lastBlink) {
        lastBlink = now;
        if (random(30) == 0) blinking = true;
        if (blinking && random(5) == 0) blinking = false;
    }
    
    if (blinking) {
        d.fillRect(cx - 3, cy - 1, 6, 2, 0xDEF7);
        d.drawLine(cx - 2, cy, cx + 2, cy, 0x0000);
    }
}

void drawChatOwl() {
    initChatOwlSprite();
    
    bool needs_redraw = !chat_owl_drawn;
    
    chat_owl_blink_timer++;
    if (chat_owl_blink_timer > 150) {
        chat_owl_blinking = true;
        if (chat_owl_blink_timer > 158) {
            chat_owl_blinking = false;
            chat_owl_blink_timer = 0;
        }
    }
    
    if (chat_owl_blinking != chat_owl_last_blink) {
        chat_owl_last_blink = chat_owl_blinking;
        needs_redraw = true;
    }
    
    if (ai_active) {
        chat_owl_talk_timer++;
        if (chat_owl_talk_timer > 8) {
            chat_owl_beak_open = !chat_owl_beak_open;
            chat_owl_talk_timer = 0;
            needs_redraw = true;
        }
    } else {
        if (chat_owl_beak_open) {
            chat_owl_beak_open = false;
            needs_redraw = true;
        }
    }
    
    if (needs_redraw) {
        int spriteH = SCR_H - HEADER_H - INPUT_H;
        chat_owl_sprite->fillSprite(0x0000);
        OwlMood mood = static_cast<OwlMood>(chat_owl_mood);
        drawSimpleOwlToCanvas(chat_owl_sprite, OWL_W / 2, spriteH / 2 + 18, 75, chat_owl_blinking, mood, chat_owl_beak_open, false, waiting_for_response);
        chat_owl_sprite->pushSprite(SCR_W - OWL_W, HEADER_H);
        
        M5Cardputer.Display.drawFastHLine(SCR_W - OWL_W, SCR_H - INPUT_H, OWL_W, 0x4210);
        
        chat_owl_drawn = true;
    }
}

void drawAvatarScreen() {
    auto& d = M5Cardputer.Display;
    
    if (!avatar_screen_drawn) {
        d.fillScreen(0x0000);
        d.fillRect(0, 0, SCR_W, HEADER_H, 0x1082);
        d.setTextSize(1);
        d.setTextColor(0xFFFF);
        d.setCursor(3, 2);
        d.print("AVATAR [Fn=Back]");
        
        initOwlSprite();
        
        owl_sprite->fillSprite(0x0000);
        drawSimpleOwlToCanvas(owl_sprite, 50, 50, 90, false, current_mood, ai_active && owl_beak_open, false);
        owl_sprite->pushSprite(70, 25);
        
        d.setTextColor(0x632C);
        d.setCursor(4, SCR_H - 10);
        d.print("Fn+;. ");
        d.print(MOOD_NAMES[current_mood]);
        
        avatar_screen_drawn = true;
        last_owl_blink = false;
    }
    
    int batt = getBatteryPercent();
    d.setTextColor(batt > 50 ? 0x07E0 : (batt > 20 ? 0xFFE0 : 0xF800));
    d.setCursor(SCR_W - 28, 2);
    d.print("   ");
    d.setCursor(SCR_W - 28, 2);
    d.print(batt);
    
    bool needs_redraw = false;
    
    owl_blink_timer++;
    if (owl_blink_timer > 150) {
        owl_blinking = true;
        if (owl_blink_timer > 158) {
            owl_blinking = false;
            owl_blink_timer = 0;
        }
    }
    
    if (owl_blinking != last_owl_blink) {
        last_owl_blink = owl_blinking;
        needs_redraw = true;
    }
    
    if (ai_active) {
        owl_talk_timer++;
        if (owl_talk_timer > 8) {
            owl_beak_open = !owl_beak_open;
            owl_talk_timer = 0;
            needs_redraw = true;
        }
    } else {
        if (owl_beak_open) {
            owl_beak_open = false;
            needs_redraw = true;
        }
    }
    
    if (needs_redraw) {
        owl_sprite->fillSprite(0x0000);
        drawSimpleOwlToCanvas(owl_sprite, 50, 50, 90, owl_blinking, current_mood, owl_beak_open, false);
        owl_sprite->pushSprite(70, 25);
    }
}

void drawIdleAvatar() {
    if (!idle_screen_drawn) {
        M5Cardputer.Display.fillScreen(0x0000);
        initOwlSprite();
        
        owl_sprite->fillSprite(0x0000);
        drawSimpleOwlToCanvas(owl_sprite, 50, 68, 90, false, SLEEPY, false, true);
        owl_sprite->pushSprite(70, 25);
        
        idle_screen_drawn = true;
        last_idle_blink = false;
        idle_blink_timer = 0;
    }
    
    idle_blink_timer++;
    bool sleeping_blink = idle_blink_timer > 300 && idle_blink_timer < 320;
    
    if (sleeping_blink != last_idle_blink) {
        last_idle_blink = sleeping_blink;
        owl_sprite->fillSprite(0x0000);
        drawSimpleOwlToCanvas(owl_sprite, 50, 68, 90, sleeping_blink, SLEEPY, false, true);
        owl_sprite->pushSprite(70, 25);
    }
}
