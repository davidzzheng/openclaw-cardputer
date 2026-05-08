#ifndef DEVICE_IDENTITY_H
#define DEVICE_IDENTITY_H

#include <Arduino.h>
#include <LittleFS.h>

class Identity {
public:
    bool begin();
    bool hasIdentity();
    void generateIdentity();
    bool loadIdentity();
    bool saveIdentity();
    
    const char* getDeviceId() const { return device_id_; }
    const uint8_t* getPublicKey() const { return public_key_; }
    const uint8_t* getPrivateKey() const { return private_key_; }
    
    String signPayload(const String& payload);
    String getPublicKeyBase64Url();
    
private:
    static const size_t KEY_SIZE = 32;
    static const size_t SIGNATURE_SIZE = 64;
    
    char device_id_[65];
    uint8_t public_key_[KEY_SIZE];
    uint8_t private_key_[KEY_SIZE];
    bool initialized_ = false;
    
    void computeDeviceId();
    String base64UrlEncode(const uint8_t* data, size_t len);
    void sha256(const uint8_t* data, size_t len, uint8_t* hash);
};

extern Identity g_identity;

#endif
