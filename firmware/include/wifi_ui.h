#pragma once

#include <Arduino.h>

#define MAX_WIFI_SCAN 15

extern String wifi_ssids[MAX_WIFI_SCAN];
extern int wifi_rssis[MAX_WIFI_SCAN];
extern int wifi_cnt;
extern int wifi_idx;
extern String wifi_pwd;
extern String wifi_ssid_conn;

void scanWiFi();
void connectWiFi(const char* ssid, const char* pwd);
void drawWiFiScan();
void drawWiFiPwd();
