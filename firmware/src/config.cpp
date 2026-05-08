#include "config.h"
#include <SD.h>
#include <SPI.h>

#define SD_SPI_SCK_PIN  40
#define SD_SPI_MISO_PIN 39
#define SD_SPI_MOSI_PIN 14
#define SD_SPI_CS_PIN   12

Config g_config;

Config::Config() : initialized_(false), use_sd_(false) {
    setDefaults();
}

Config::~Config() {
    if (initialized_) {
        if (!use_sd_) {
            LittleFS.end();
        }
    }
}

void Config::setDefaults() {
    memset(wifi.ssid, 0, sizeof(wifi.ssid));
    memset(wifi.password, 0, sizeof(wifi.password));
    
    strcpy(gateway.host, "");
    gateway.port = 443;
    strcpy(gateway.path, "/");
    gateway.use_ssl = true;
    memset(gateway.token, 0, sizeof(gateway.token));
    
    strcpy(device.id, "cardputer-001");
    strcpy(device.name, "Cardputer");
}

bool Config::begin() {
    if (initialized_) return true;
    
    Serial.println("[CONFIG] Checking for SD card...");
    
    SPI.begin(40, 39, 14, 12);
    
    bool sd_available = false;
    bool sd_has_config = false;
    
    if (SD.begin(12, SPI, 25000000)) {
        uint8_t cardType = SD.cardType();
        if (cardType != CARD_NONE) {
            Serial.printf("[CONFIG] SD card detected (type: %d)\n", cardType);
            sd_available = true;
            sd_has_config = SD.exists("/openclaw.conf");
            
            if (sd_has_config) {
                Serial.println("[CONFIG] Found openclaw.conf on SD card");
                use_sd_ = true;
                initialized_ = true;
                return true;
            }
        }
    } else {
        Serial.println("[CONFIG] No SD card found");
    }
    
    Serial.println("[CONFIG] Mounting LittleFS...");
    
    bool littlefs_has_config = false;
    if (LittleFS.begin(false)) {
        Serial.println("[CONFIG] LittleFS mounted");
        littlefs_has_config = LittleFS.exists("/openclaw.conf");
    } else {
        Serial.println("[CONFIG] LittleFS not found, formatting...");
        LittleFS.format();
        if (LittleFS.begin(false)) {
            Serial.println("[CONFIG] LittleFS formatted and mounted");
        }
    }
    
    if (sd_available && !sd_has_config && littlefs_has_config) {
        Serial.println("[CONFIG] Copying config from LittleFS to SD card...");
        if (copyConfigToSD()) {
            Serial.println("[CONFIG] Config copied to SD card!");
            use_sd_ = true;
        } else {
            Serial.println("[CONFIG] Failed to copy config to SD");
        }
    }
    
    initialized_ = true;
    return true;
}

bool Config::copyConfigToSD() {
    File src = LittleFS.open("/openclaw.conf", "r");
    if (!src) {
        Serial.println("[CONFIG] Cannot open LittleFS config");
        return false;
    }
    
    File dst = SD.open("/openclaw.conf", FILE_WRITE);
    if (!dst) {
        Serial.println("[CONFIG] Cannot create SD config file");
        src.close();
        return false;
    }
    
    while (src.available()) {
        dst.write(src.read());
    }
    
    src.close();
    dst.close();
    return true;
}

bool Config::load() {
    if (!initialized_ && !begin()) return false;
    
    const char* config_path = "/openclaw.conf";
    
    if (use_sd_) {
        if (!SD.exists(config_path)) {
            Serial.println("[CONFIG] No config on SD, checking LittleFS...");
            use_sd_ = false;
            if (!LittleFS.begin(false)) {
                Serial.println("[CONFIG] Using defaults");
                setDefaults();
                return true;
            }
            if (!LittleFS.exists(config_path)) {
                Serial.println("[CONFIG] No config anywhere, using defaults");
                setDefaults();
                return true;
            }
        }
    } else {
        if (!LittleFS.exists(config_path)) {
            Serial.println("[CONFIG] No config file, using defaults");
            setDefaults();
            return true;
        }
    }
    
    Serial.println("[CONFIG] Config file exists, opening...");
    
    File file;
    if (use_sd_) {
        file = SD.open(config_path, FILE_READ);
    } else {
        file = LittleFS.open(config_path, "r");
    }
    
    if (!file) {
        Serial.println("[CONFIG] Failed to open config file!");
        strncpy(last_error_, "Failed to open config file", sizeof(last_error_) - 1);
        return false;
    }
    
    int lineNum = 0;
    while (file.available()) {
        String line = file.readStringUntil('\n');
        line.trim();
        lineNum++;
        if (line.length() == 0 || line.startsWith("#")) continue;
        
        int eqPos = line.indexOf('=');
        if (eqPos < 0) continue;
        
        String key = line.substring(0, eqPos);
        String value = line.substring(eqPos + 1);
        key.trim();
        value.trim();
        
        if (key.startsWith("[")) continue;
        
        parseLine(line);
    }
    
    file.close();
    
    Serial.printf("[CONFIG] Loaded gateway: %s\n", gateway.host);
    return true;
}

bool Config::parseLine(const String& line) {
    int eqPos = line.indexOf('=');
    if (eqPos < 0) return false;
    
    String key = line.substring(0, eqPos);
    String value = line.substring(eqPos + 1);
    key.trim();
    value.trim();
    
    if (key == "wifi.ssid") {
        strncpy(wifi.ssid, value.c_str(), sizeof(wifi.ssid) - 1);
    } else if (key == "wifi.password") {
        strncpy(wifi.password, value.c_str(), sizeof(wifi.password) - 1);
    } else if (key == "gateway.host") {
        strncpy(gateway.host, value.c_str(), sizeof(gateway.host) - 1);
    } else if (key == "gateway.port") {
        gateway.port = (uint16_t)value.toInt();
    } else if (key == "gateway.path") {
        strncpy(gateway.path, value.c_str(), sizeof(gateway.path) - 1);
    } else if (key == "gateway.ssl") {
        gateway.use_ssl = (value == "true" || value == "1");
    } else if (key == "gateway.token") {
        strncpy(gateway.token, value.c_str(), sizeof(gateway.token) - 1);
    } else if (key == "device.id") {
        strncpy(device.id, value.c_str(), sizeof(device.id) - 1);
    } else if (key == "device.name") {
        strncpy(device.name, value.c_str(), sizeof(device.name) - 1);
    }
    
    return true;
}

String Config::escapeValue(const String& value) {
    String result = value;
    result.replace("\\", "\\\\");
    result.replace("\n", "\\n");
    result.replace("\r", "\\r");
    return result;
}

bool Config::save() {
    if (!initialized_ && !begin()) return false;
    
    File file;
    if (use_sd_) {
        file = SD.open("/openclaw.conf", FILE_WRITE);
    } else {
        file = LittleFS.open("/openclaw.conf", "w");
    }
    if (!file) {
        strncpy(last_error_, "Failed to create config file", sizeof(last_error_) - 1);
        return false;
    }
    
    file.println("# OpenClaw Configuration");
    file.println("# Generated by firmware");
    file.println("");
    
    file.println("[wifi]");
    file.print("wifi.ssid=");
    file.println(escapeValue(wifi.ssid));
    file.print("wifi.password=");
    file.println(escapeValue(wifi.password));
    file.println("");
    
    file.println("[gateway]");
    file.print("gateway.host=");
    file.println(escapeValue(gateway.host));
    file.print("gateway.port=");
    file.println(gateway.port);
    file.print("gateway.path=");
    file.println(escapeValue(gateway.path));
    file.print("gateway.ssl=");
    file.println(gateway.use_ssl ? "true" : "false");
    file.print("gateway.token=");
    file.println(escapeValue(gateway.token));
    file.println("");
    
    file.println("[device]");
    file.print("device.id=");
    file.println(escapeValue(device.id));
    file.print("device.name=");
    file.println(escapeValue(device.name));
    file.println("");
    
    file.close();
    return true;
}
