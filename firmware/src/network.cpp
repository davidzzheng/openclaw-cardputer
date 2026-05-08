#include "network.h"
#include "chat.h"
#include "config.h"
#include "identity.h"
#include <M5Cardputer.h>
#include <ArduinoJson.h>
#include <time.h>
#include <lwip/dns.h>

WebSocketsClient ws;
bool auth = false;
bool hello = false;
bool pairing = false;
bool ws_connecting = false;
bool expect_disconnect = false;
bool waiting_reset = false;
unsigned long last_ws_connect = 0;

String available_skills = "";
bool skills_loaded = false;

extern void playMoodSound(int mood);
extern int detectMoodFromText(const char* text);
extern void removeMoodMarker(String& text);
extern int chat_owl_mood;
extern bool chat_owl_drawn;
extern bool quiet;
extern bool need_redraw;

void onWs(WStype_t type, uint8_t* data, size_t len) {
    if (type == WStype_DISCONNECTED) {
        auth = false;
        hello = false;
        ws_connecting = false;
        if (!expect_disconnect) {
            addMsg("Sys", "Disconnected");
        }
        Serial.println("[WS] Disconnected");
    } else if (type == WStype_CONNECTED) {
        ws_connecting = false;
        Serial.println("[WS] Connected");
    } else if (type == WStype_TEXT) {
        Serial.printf("[WS] RX: %.*s\n", (int)len, data);
        JsonDocument doc;
        if (deserializeJson(doc, (char*)data)) return;
        
        const char* t = doc["type"];
        if (String(t) == "event") {
            const char* e = doc["event"];
            if (String(e) == "connect.challenge") {
                sendConnect(doc["payload"]["nonce"]);
            } else if (String(e) == "agent") {
                const char* s = doc["payload"]["stream"];
                if (s && String(s) == "assistant") {
                    const char* d = doc["payload"]["data"]["delta"];
                    if (d) {
                        if (!ai_active) { 
                            ai_buf = ""; 
                            ai_active = true;
                            waiting_for_response = false;
                            chat_owl_mood = 0;
                            chat_owl_drawn = false;
                        }
                        ai_buf += d;
                        if (ai_buf.length() > 200) ai_buf = ai_buf.substring(ai_buf.length() - 200);
                        need_redraw = true;
                    }
                } else if (s && String(s) == "lifecycle") {
                    const char* phase = doc["payload"]["data"]["phase"];
                    if (phase && String(phase) == "end") {
                        waiting_for_response = false;
                        if (ai_active && ai_buf.length() > 0) {
                            chat_owl_mood = detectMoodFromText(ai_buf.c_str());
                            removeMoodMarker(ai_buf);
                            addMsg("AI", ai_buf.c_str());
                            ai_buf = "";
                            ai_active = false;
                            chat_owl_drawn = false;
                            playMoodSound(chat_owl_mood);
                        } else if (!ai_active) {
                            chat_owl_mood = 1;
                            chat_owl_drawn = false;
                            addMsg("Sys", "Empty response");
                            need_redraw = true;
                        }
                    }
                }
            }
        } else if (String(t) == "res") {
            const char* payloadType = doc["payload"]["type"];
            bool isHello = payloadType && String(payloadType) == "hello-ok";
            bool isSkills = payloadType && String(payloadType) == "skills-list";
            
            if (isSkills && doc["ok"] == true) {
                available_skills = "";
                if (doc["payload"]["skills"].is<JsonArray>()) {
                    JsonArray skills = doc["payload"]["skills"].as<JsonArray>();
                    for (JsonObject skill : skills) {
                        if (available_skills.length() > 0) available_skills += " ";
                        const char* name = skill["name"];
                        if (name) available_skills += String(name);
                    }
                }
                skills_loaded = true;
                if (available_skills.length() > 0) {
                    addMsg("Skills", available_skills.c_str());
                } else {
                    addMsg("Sys", "No skills available");
                }
                need_redraw = true;
            } else if (doc["ok"] == true && !hello && isHello) {
                hello = true;
                auth = true;
                if (expect_disconnect) {
                    expect_disconnect = false;
                    waiting_reset = false;
                    msg_cnt = 0;
                    panel_idx = 0;
                    addMsg("Sys", "New session");
                } else {
                    addMsg("Sys", "Ready!");
                }
                beep(1200, 100);
            } else if (waiting_reset && doc["ok"] == true) {
                waiting_reset = false;
                expect_disconnect = false;
                msg_cnt = 0;
                panel_idx = 0;
                addMsg("Sys", "New session");
            } else if (doc["ok"] == false) {
                waiting_reset = false;
                const char* code = doc["error"]["code"];
                if (code && String(code) == "NOT_PAIRED" && !pairing) {
                    pairing = true;
                    addMsg("Sys", "Pairing needed");
                }
            }
        }
    }
}

void sendConnect(const char* nonce) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    int64_t ts = (int64_t)tv.tv_sec * 1000 + tv.tv_usec / 1000;
    
    String payload = "v2|" + String(g_identity.getDeviceId()) +
                     "|cli|cli|operator|operator.admin,operator.write,operator.read|" +
                     String(ts) + "|" + g_config.gateway.token + "|" + nonce;
    
    String sig = g_identity.signPayload(payload);
    
    JsonDocument doc;
    doc["type"] = "req";
    doc["id"] = String(millis());
    doc["method"] = "connect";
    
    auto p = doc["params"].to<JsonObject>();
    p["minProtocol"] = 3;
    p["maxProtocol"] = 3;
    p["client"]["id"] = "cli";
    p["client"]["version"] = "2.0.0";
    p["client"]["platform"] = "esp32";
    p["client"]["mode"] = "cli";
    p["auth"]["token"] = g_config.gateway.token;
    p["role"] = "operator";
    auto scopes = p["scopes"].to<JsonArray>();
    scopes.add("operator.admin");
    scopes.add("operator.write");
    scopes.add("operator.read");
    p["device"]["id"] = g_identity.getDeviceId();
    p["device"]["publicKey"] = g_identity.getPublicKeyBase64Url();
    p["device"]["signature"] = sig;
    p["device"]["signedAt"] = ts;
    p["device"]["nonce"] = nonce;
    
    String json;
    serializeJson(doc, json);
    ws.sendTXT(json);
}

String getTimeOfDay() {
    time_t now = time(nullptr);
    if (now < 100000) return "unknown time";
    
    struct tm* timeinfo = localtime(&now);
    int hour = timeinfo->tm_hour;
    
    if (hour >= 5 && hour < 12) return "morning";
    if (hour >= 12 && hour < 17) return "afternoon";
    if (hour >= 17 && hour < 21) return "evening";
    return "night";
}

void sendChat(const char* txt) {
    waiting_for_response = true;
    response_timeout_start = millis();
    chat_owl_mood = 2;
    chat_owl_drawn = false;
    
    String contextPrompt = "[240x135 tiny display. Maximum 20 words per response. Plain text only, no emojis. Optionally use [mood:happy/sad/think/wow/sleepy/curious/confused/excited/love/wink/angry] to set owl expression.] " + String(txt);
    
    JsonDocument doc;
    doc["type"] = "req";
    doc["id"] = String(millis());
    doc["method"] = "chat.send";
    doc["params"]["sessionKey"] = "cardputer";
    doc["params"]["message"] = contextPrompt;
    doc["params"]["idempotencyKey"] = String(millis());
    
    String json;
    serializeJson(doc, json);
    ws.sendTXT(json);
}

void sendSkillsRequest() {
    JsonDocument doc;
    doc["type"] = "req";
    doc["id"] = String(millis());
    doc["method"] = "skills.list";
    
    String json;
    serializeJson(doc, json);
    ws.sendTXT(json);
}

void sendNewSession() {
    expect_disconnect = true;
    JsonDocument doc;
    doc["type"] = "req";
    doc["id"] = String(millis());
    doc["method"] = "sessions.reset";
    doc["params"]["key"] = "cardputer";
    doc["params"]["reason"] = "new";
    
    String json;
    serializeJson(doc, json);
    Serial.printf("[WS] TX: %s\n", json.c_str());
    ws.sendTXT(json);
    waiting_reset = true;
    
    delay(100);
    if (!ws.isConnected()) {
        Serial.println("[WS] Reconnecting after sessions.reset");
        last_ws_connect = 0;
        ws_connecting = false;
    }
}

void reconnect() {
    addMsg("Sys", "Reconnecting...");
    need_redraw = true;
    
    waiting_for_response = false;
    ai_active = false;
    chat_owl_mood = 0;
    auth = false;
    ws.disconnect();
    delay(100);
    
    WiFi.persistent(false);
    WiFi.disconnect(true, true);
    delay(300);
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    delay(100);
    
    WiFi.begin(g_config.wifi.ssid, g_config.wifi.password);
    int t = 0;
    while (WiFi.status() != WL_CONNECTED && t < 40) { delay(500); t++; }
    
    if (WiFi.status() == WL_CONNECTED) {
        addMsg("Sys", "Reconnected");
        need_redraw = true;
        configTime(0, 0, "pool.ntp.org", "time.nist.gov");
        ws.beginSSL(g_config.gateway.host, g_config.gateway.port, g_config.gateway.path, "");
        ws.onEvent(onWs);
        ws.enableHeartbeat(15000, 3000, 2);
    } else {
        wl_status_t status = WiFi.status();
        const char* errMsg = "Reconnect failed";
        if (status == WL_NO_SSID_AVAIL) errMsg = "SSID not found";
        else if (status == WL_CONNECT_FAILED) errMsg = "Auth failed";
        addMsg("Err", errMsg);
        need_redraw = true;
    }
}
