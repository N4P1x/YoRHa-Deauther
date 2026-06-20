#ifndef DEAUTHER_H
#define DEAUTHER_H

#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <functional>
#include "../definitions.h"

enum AttackType {
    ATTACK_SINGLE = 0,
    ATTACK_ALL = 1,
    ATTACK_CHANNEL_HOP = 2
};

enum DeauthReason {
    DEAUTH_RESERVED = 0,
    DEAUTH_UNSPECIFIED = 1,
    DEAUTH_PREV_AUTH_INVALID = 2,
    DEAUTH_LEAVING = 3,
    DEAUTH_INACTIVITY = 4,
    DEAUTH_CAPACITY = 5,
    DEAUTH_CLASS2_NONAUTH = 6,
    DEAUTH_CLASS3_NONASSOC = 7,
    DEAUTH_LEAVING_BSS = 8,
    DEAUTH_NOT_AUTHENTICATED = 9,
    DEAUTH_POWER_UNACCEPTABLE = 10,
    DEAUTH_CHANNELS_UNACCEPTABLE = 11,
    DEAUTH_BSS_TRANSITION = 12,
    DEAUTH_INVALID_ELEMENT = 13,
    DEAUTH_MIC_FAILURE = 14,
    DEAUTH_4WAY_TIMEOUT = 15,
    DEAUTH_GROUP_KEY_TIMEOUT = 16,
    DEAUTH_ELEMENT_MISMATCH = 17,
    DEAUTH_INVALID_GROUP_CIPHER = 18,
    DEAUTH_INVALID_PAIRWISE_CIPHER = 19,
    DEAUTH_INVALID_AKMP = 20,
    DEAUTH_UNSUPPORTED_RSNE = 21,
    DEAUTH_INVALID_RSNE = 22,
    DEAUTH_8021X_FAILED = 23,
    DEAUTH_CIPHER_REJECTED = 24
};

struct NetworkInfo {
    int index;
    String ssid;
    String bssid;
    int channel;
    int rssi;
    String encryption;
    bool valid;
};

struct AttackStats {
    int eliminated_stations = 0;
    int attacks_launched = 0;
    int channels_scanned = 0;
    unsigned long attack_start_ms = 0;
    unsigned long last_attack_ms = 0;
};

typedef struct {
    uint16_t frame_ctrl;
    uint16_t duration;
    uint8_t dest[6];
    uint8_t src[6];
    uint8_t bssid[6];
    uint16_t sequence_ctrl;
    uint8_t addr4[6];
} mac_hdr_t;

typedef struct {
    mac_hdr_t hdr;
    uint8_t payload[0];
} wifi_pkt_t;

typedef struct {
    uint8_t frame_control[2];
    uint8_t duration[2];
    uint8_t station[6];
    uint8_t sender[6];
    uint8_t access_point[6];
    uint8_t fragment_sequence[2];
    uint16_t reason;
} deauth_frame_adv_t;

class WiFiManager {
public:
    WiFiManager();
    ~WiFiManager();

    bool beginAP(const String& ssid, const String& password, int channel = 1);
    bool beginSTA();
    int scanNetworks();
    void disconnect();
    void setChannel(int channel);
    bool enablePromiscuous(void (*callback)(void*, wifi_promiscuous_pkt_type_t));
    void disablePromiscuous();

    int getNetworkCount();
    IPAddress getAPIP();
    String getSSID(int index);
    String getBSSIDstr(int index);
    void getBSSID(int index, uint8_t* bssid);
    int getChannel(int index);
    int getRSSI(int index);
    String getEncryptionTypeStr(int index);

    bool isConnected() { return _connected; }

private:
    bool _connected;
    int _networks;
};

class Deauther {
public:
    Deauther();
    ~Deauther();

    bool startSingleAttack(int network_idx, uint16_t reason);
    bool startAllAttack(uint16_t reason);
    bool stopAttack();
    bool isAttacking() { return _attacking; }
    int getAttackType() { return _attack_type; }
    int getEliminatedStations() { return _eliminated; }
    void resetEliminated() { _eliminated = 0; }

    void loopTask();
    static void promiscuousCallback(void* buf, wifi_promiscuous_pkt_type_t type);

    // ------ HIGH-POWER UTILITIES ------
    static void maxPowerOn();
    static void maxPowerOff();

private:
    bool _attacking;
    int _attack_type;
    int _eliminated;
    deauth_frame_adv_t _frame;
    uint16_t _seq_num;

    // Internal: build + fire a deauth frame (no inline delay)
    static void fireDeauth(const uint8_t* ap, const uint8_t* station,
                           uint16_t reason, uint16_t seq,
                           wifi_interface_t iface);
    // Fire on BOTH interfaces
    static void fireBoth(const uint8_t* ap, const uint8_t* station,
                         uint16_t reason, uint16_t seq);
    // Burst with varied seq numbers and optional reason rotation
    static void burstBoth(const uint8_t* ap, const uint8_t* station,
                          uint16_t reason, int count,
                          uint16_t* seq_io);
    // Broadcast deauth to all clients of an AP
    void broadcastDeauth(const uint8_t* ap, uint16_t reason);
    // Bidirectional: spoof AP→client AND client→AP
    void biDeauth(const uint8_t* ap, const uint8_t* station, uint16_t reason);
};

class Logger {
public:
    enum LogLevel {
        LOG_DEBUG = 0,
        LOG_INFO = 1,
        LOG_WARN = 2,
        LOG_ERROR = 3,
        LOG_CRIT = 4
    };

    static Logger& instance();

    void setLevel(LogLevel level) { _level = level; }
    LogLevel getLevel() { return _level; }

    void debug(const char* fmt, ...);
    void info(const char* fmt, ...);
    void warn(const char* fmt, ...);
    void error(const char* fmt, ...);
    void crit(const char* fmt, ...);

    void setPrefix(const char* prefix) { _prefix = prefix; }
    void enableTimestamps(bool en) { _timestamps = en; }

private:
    Logger() : _level(LOG_INFO), _prefix(""), _timestamps(true) {}
    LogLevel _level;
    const char* _prefix;
    bool _timestamps;
    void vlog(LogLevel level, const char* fmt, va_list args);
};

#endif
