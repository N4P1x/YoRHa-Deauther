#include <Arduino.h>
#include <ArduinoJson.h>
#include <SPIFFS.h>
#include "configuration.h"

Configuration* Configuration::_inst = nullptr;

Configuration::Configuration() : _valid(false) {
    _ap_ssid = AP_SSID;
    _ap_password = AP_PASS;
    _server.port = 80;
    _server.auth_enabled = false;
    _advanced.max_networks = MAX_NETWORKS;
    _advanced.min_channel = 1;
    _advanced.max_channel = CHANNEL_MAX;
    _advanced.default_channel = 1;
    _advanced.deauth_frames = NUM_FRAMES_PER_DEAUTH;
    _advanced.led_blink_times = DEAUTH_BLINK_TIMES;
    _advanced.led_blink_ms = DEAUTH_BLINK_DURATION;
    _inst = this;
}

Configuration::~Configuration() {
    if (_inst == this) _inst = nullptr;
}

Configuration& Configuration::instance() {
    static Configuration cfg;
    return cfg;
}

bool Configuration::load() {
    if (!SPIFFS.begin(true)) {
        Logger::instance().warn("SPIFFS mount failed, using defaults");
        _valid = true;
        return true;
    }

    if (!SPIFFS.exists("/config.json")) {
        Logger::instance().info("No config file found, using defaults");
        _valid = true;
        return true;
    }

    File f = SPIFFS.open("/config.json", "r");
    if (!f) {
        Logger::instance().warn("Failed to open config file");
        _valid = true;
        return true;
    }

    String json = f.readString();
    f.close();
    return loadFromJson(json);
}

bool Configuration::save() {
    if (!SPIFFS.begin(true)) return false;

    File f = SPIFFS.open("/config.json", "w");
    if (!f) return false;

    String json = saveToJson();
    f.print(json);
    f.close();
    return true;
}

bool Configuration::loadFromJson(const String& json) {
    StaticJsonDocument<1024> doc;
    DeserializationError err = deserializeJson(doc, json);
    if (err) {
        Logger::instance().error("Config parse error: %s", err.c_str());
        _valid = false;
        return false;
    }

    _ap_ssid = doc["ap_ssid"] | AP_SSID;
    _ap_password = doc["ap_password"] | AP_PASS;
    _server.port = doc["server"]["port"] | 80;
    _server.auth_enabled = doc["server"]["auth_enabled"] | false;
    _server.username = doc["server"]["username"] | "";
    _server.password = doc["server"]["password"] | "";

    JsonArray profiles = doc["profiles"].as<JsonArray>();
    _profiles.clear();
    for (JsonObject p : profiles) {
        AttackProfile profile;
        profile.name = p["name"] | "";
        profile.target_network = p["target"] | -1;
        profile.reason_code = p["reason"] | 1;
        profile.attack_type = p["type"] | 0;
        profile.enabled = p["enabled"] | true;
        _profiles.push_back(profile);
    }

    _valid = true;
    Logger::instance().info("Configuration loaded");
    return true;
}

String Configuration::saveToJson() {
    StaticJsonDocument<1024> doc;

    doc["ap_ssid"] = _ap_ssid;
    doc["ap_password"] = _ap_password;
    doc["server"]["port"] = _server.port;
    doc["server"]["auth_enabled"] = _server.auth_enabled;
    doc["server"]["username"] = _server.username;
    doc["server"]["password"] = _server.password;

    JsonArray profiles = doc.createNestedArray("profiles");
    for (auto& p : _profiles) {
        JsonObject obj = profiles.createNestedObject();
        obj["name"] = p.name;
        obj["target"] = p.target_network;
        obj["reason"] = p.reason_code;
        obj["type"] = p.attack_type;
        obj["enabled"] = p.enabled;
    }

    String out;
    serializeJson(doc, out);
    return out;
}

void Configuration::addProfile(const AttackProfile& p) {
    for (auto& existing : _profiles) {
        if (existing.name == p.name) {
            existing = p;
            return;
        }
    }
    _profiles.push_back(p);
}

bool Configuration::removeProfile(const String& name) {
    for (auto it = _profiles.begin(); it != _profiles.end(); ++it) {
        if (it->name == name) {
            _profiles.erase(it);
            return true;
        }
    }
    return false;
}

AttackProfile* Configuration::getProfile(const String& name) {
    for (auto& p : _profiles) {
        if (p.name == name) return &p;
    }
    return nullptr;
}

AttackProfile* Configuration::getProfileAt(int idx) {
    if (idx >= 0 && idx < (int)_profiles.size()) return &_profiles[idx];
    return nullptr;
}
