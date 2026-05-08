#include "identity.h"
#include <ArduinoJson.h>
#include <SHA256.h>
#include <Ed25519.h>

Identity g_identity;

bool Identity::begin() {
    if (initialized_) return true;
    
    if (!LittleFS.begin(false)) {
        Serial.println("[IDENTITY] LittleFS mount failed");
        return false;
    }
    
    if (hasIdentity()) {
        if (loadIdentity()) {
            Serial.printf("[IDENTITY] Loaded existing identity: %s\n", device_id_);
            initialized_ = true;
            return true;
        }
    }
    
    Serial.println("[IDENTITY] Generating new identity...");
    generateIdentity();
    if (saveIdentity()) {
        initialized_ = true;
        Serial.printf("[IDENTITY] Generated new identity: %s\n", device_id_);
        return true;
    }
    
    return false;
}

bool Identity::hasIdentity() {
    return LittleFS.exists("/device/identity.json");
}

void Identity::generateIdentity() {
    Ed25519::generatePrivateKey(private_key_);
    Ed25519::derivePublicKey(public_key_, private_key_);
    computeDeviceId();
}

bool Identity::loadIdentity() {
    File file = LittleFS.open("/device/identity.json", "r");
    if (!file) return false;
    
    String json = file.readString();
    file.close();
    
    JsonDocument doc;
    if (deserializeJson(doc, json)) return false;
    
    const char* priv_hex = doc["private_key"];
    const char* pub_hex = doc["public_key"];
    
    if (!priv_hex || !pub_hex) return false;
    
    for (int i = 0; i < 32; i++) {
        char hex[3] = {priv_hex[i*2], priv_hex[i*2+1], 0};
        private_key_[i] = strtol(hex, nullptr, 16);
    }
    
    for (int i = 0; i < 32; i++) {
        char hex[3] = {pub_hex[i*2], pub_hex[i*2+1], 0};
        public_key_[i] = strtol(hex, nullptr, 16);
    }
    
    computeDeviceId();
    return true;
}

bool Identity::saveIdentity() {
    LittleFS.mkdir("/device");
    
    File file = LittleFS.open("/device/identity.json", "w");
    if (!file) {
        Serial.println("[IDENTITY] Failed to open file for writing");
        return false;
    }
    
    char priv_hex[65];
    char pub_hex[65];
    for (int i = 0; i < 32; i++) {
        sprintf(priv_hex + i*2, "%02x", private_key_[i]);
        sprintf(pub_hex + i*2, "%02x", public_key_[i]);
    }
    priv_hex[64] = 0;
    pub_hex[64] = 0;
    
    JsonDocument doc;
    doc["private_key"] = priv_hex;
    doc["public_key"] = pub_hex;
    doc["device_id"] = device_id_;
    doc["created_at"] = millis();
    
    serializeJson(doc, file);
    file.close();
    
    Serial.println("[IDENTITY] Identity saved to flash");
    return true;
}

void Identity::computeDeviceId() {
    uint8_t hash[32];
    sha256(public_key_, 32, hash);
    
    for (int i = 0; i < 32; i++) {
        sprintf(device_id_ + i*2, "%02x", hash[i]);
    }
    device_id_[64] = 0;
}

String Identity::signPayload(const String& payload) {
    uint8_t signature[64];
    Ed25519::sign(signature, private_key_, public_key_, 
                  (const uint8_t*)payload.c_str(), payload.length());
    
    return base64UrlEncode(signature, 64);
}

String Identity::getPublicKeyBase64Url() {
    return base64UrlEncode(public_key_, 32);
}

String Identity::base64UrlEncode(const uint8_t* data, size_t len) {
    static const char* chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    
    String result = "";
    size_t i = 0;
    
    while (i < len) {
        uint32_t n = ((uint32_t)data[i]) << 16;
        if (i + 1 < len) n |= ((uint32_t)data[i+1]) << 8;
        if (i + 2 < len) n |= data[i+2];
        
        result += chars[(n >> 18) & 63];
        result += chars[(n >> 12) & 63];
        
        if (i + 1 < len) {
            result += chars[(n >> 6) & 63];
        }
        
        if (i + 2 < len) {
            result += chars[n & 63];
        }
        
        i += 3;
    }
    
    return result;
}

void Identity::sha256(const uint8_t* data, size_t len, uint8_t* hash) {
    SHA256 sha256;
    sha256.reset();
    sha256.update(data, len);
    sha256.finalize(hash, 32);
}
