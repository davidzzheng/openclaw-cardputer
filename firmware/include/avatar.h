#pragma once

#include <Arduino.h>
#include <M5GFX.h>

enum OwlMood { 
    NEUTRAL, HAPPY, SAD, THINKING, SURPRISED, SLEEPY, 
    CURIOUS, CONFUSED, EXCITED, LOVE, WINK, ANGRY, MOOD_COUNT 
};

extern const char* MOOD_NAMES[];
extern OwlMood current_mood;
extern int chat_owl_mood;

extern bool chat_owl_drawn;
extern bool avatar_screen_drawn;
extern bool idle_screen_drawn;

int detectMoodFromText(const char* text);
void removeMoodMarker(String& text);
void playMoodSound(OwlMood mood);
void playMoodSound(int mood);

void drawMiniAvatar(int x, int y, int size);
void drawChatOwl();
void drawAvatarScreen();
void drawIdleAvatar();
void drawSimpleOwlToCanvas(M5Canvas* canvas, int cx, int cy, int size, bool blink, OwlMood mood, bool talking, bool sleeping, bool waiting = false);
void initChatOwlSprite();
void initOwlSprite();
