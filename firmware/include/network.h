#pragma once

#include <Arduino.h>
#include <WebSocketsClient.h>

// Connection state
extern WebSocketsClient ws;
extern bool auth;
extern bool hello;
extern bool pairing;
extern bool ws_connecting;
extern bool expect_disconnect;
extern bool waiting_reset;
extern unsigned long last_ws_connect;

// Skills
extern String available_skills;
extern bool skills_loaded;

// WebSocket event handler
void onWs(WStype_t type, uint8_t* data, size_t len);

// Connection functions
void sendConnect(const char* nonce);
void sendChat(const char* txt);
void sendSkillsRequest();
void sendNewSession();
void reconnect();

// Utility
String getTimeOfDay();
