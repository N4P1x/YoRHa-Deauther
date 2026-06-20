#ifndef CONFIGURATION_H
#define CONFIGURATION_H

#include <Arduino.h>
#include <ArduinoJson.h>
#include <FS.h>
#include <SPIFFS.h>
#include <vector>

#include "deauther.h"

struct AttackProfile {
    String name;
    int target_network = -1;
    uint16_t reason_code = 1;
    int attack_type = 0;
    int channels_per_cycle = 5;
    int delay_between_scans = 100;
    bool enabled = true;
};

struct ServerConfig {
    int port = 80;
    String username;
    String password;
    bool auth_enabled = false;
    int max_connections = 4;
};

struct AdvancedConfig {
    int max_networks = 10;
    int min_channel = 1;
    int max_channel = 13;
    int default_channel = 1;
    int scan_timeout_ms = 5000;
    int deauth_frames = 16;
    int led_blink_times = 2;
    int led_blink_ms = 20;
};

class Configuration {
public:
    Configuration();
    ~Configuration();

    bool load();
    bool save();
    bool loadFromJson(const String& json);
    String saveToJson();

    void setApSsid(const String& ssid) { _ap_ssid = ssid; }
    String getApSsid() { return _ap_ssid; }
    void setApPassword(const String& pass) { _ap_password = pass; }
    String getApPassword() { return _ap_password; }

    void setServerConfig(const ServerConfig& c) { _server = c; }
    ServerConfig getServerConfig() { return _server; }
    void setAdvancedConfig(const AdvancedConfig& c) { _advanced = c; }
    AdvancedConfig getAdvancedConfig() { return _advanced; }

    void addProfile(const AttackProfile& p);
    bool removeProfile(const String& name);
    AttackProfile* getProfile(const String& name);
    int getProfileCount() { return _profiles.size(); }
    AttackProfile* getProfileAt(int idx);
    std::vector<AttackProfile>& getProfiles() { return _profiles; }

    bool isValid() { return _valid; }
    static Configuration& instance();

private:
    String _ap_ssid;
    String _ap_password;
    ServerConfig _server;
    AdvancedConfig _advanced;
    std::vector<AttackProfile> _profiles;
    bool _valid;
    static Configuration* _inst;
};

#endif
