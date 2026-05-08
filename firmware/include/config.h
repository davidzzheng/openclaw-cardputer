/**
 * @file config.h
 * @brief Simple .conf file config manager using SD card or LittleFS
 */

#pragma once

#include <Arduino.h>
#include <SD.h>
#include <LittleFS.h>

struct WiFiConfig {
    char ssid[64];
    char password[64];
};

struct GatewayConfig {
    char host[128];
    uint16_t port;
    char path[128];
    bool use_ssl;
    char token[128];
};

struct DeviceConfig {
    char id[32];
    char name[32];
};

class Config {
public:
    Config();
    ~Config();

    bool begin();
    bool load();
    bool save();
    
    WiFiConfig wifi;
    GatewayConfig gateway;
    DeviceConfig device;
    
    const char* getLast_error() const { return last_error_; }
    bool useSD() const { return use_sd_; }

private:
    bool initialized_;
    bool use_sd_;
    char last_error_[64];
    
    void setDefaults();
    bool parseLine(const String& line);
    String escapeValue(const String& value);
    bool copyConfigToSD();
};

extern Config g_config;
