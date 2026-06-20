#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include "deauther.h"

WiFiManager::WiFiManager() : _connected(false), _networks(0) {}

WiFiManager::~WiFiManager() {
    disconnect();
}

bool WiFiManager::beginAP(const String& ssid, const String& password, int channel) {
    Logger& log = Logger::instance();

    WiFi.mode(WIFI_MODE_AP);
    if (WiFi.softAP(ssid.c_str(), password.c_str(), channel)) {
        _connected = true;
        log.info("AP started - SSID: %s, IP: %s", ssid.c_str(), WiFi.softAPIP().toString().c_str());
        return true;
    }
    log.error("Failed to start AP");
    return false;
}

bool WiFiManager::beginSTA() {
    Logger::instance().info("Switching to STA mode");
    WiFi.mode(WIFI_MODE_STA);
    _connected = true;
    return true;
}

int WiFiManager::scanNetworks() {
    Logger::instance().info("Scanning networks...");
    _networks = WiFi.scanNetworks();
    Logger::instance().info("Found %d networks", _networks);
    return _networks;
}

void WiFiManager::disconnect() {
    if (_connected) {
        Logger::instance().info("Disconnecting WiFi");
        esp_wifi_set_promiscuous(false);
        WiFi.disconnect();
        _connected = false;
    }
}

void WiFiManager::setChannel(int channel) {
    if (channel < 1) channel = 1;
    if (channel > 14) channel = 14;
    esp_wifi_set_channel(channel, WIFI_SECOND_CHAN_NONE);
}

bool WiFiManager::enablePromiscuous(void (*callback)(void*, wifi_promiscuous_pkt_type_t)) {
    Logger::instance().info("Enabling promiscuous mode");
    if (esp_wifi_set_promiscuous(true) != ESP_OK) {
        Logger::instance().error("Failed to enable promiscuous mode");
        return false;
    }
    wifi_promiscuous_filter_t filter = {
        .filter_mask = WIFI_PROMIS_FILTER_MASK_MGMT | WIFI_PROMIS_FILTER_MASK_DATA
    };
    esp_wifi_set_promiscuous_filter(&filter);
    esp_wifi_set_promiscuous_rx_cb(callback);
    return true;
}

void WiFiManager::disablePromiscuous() {
    esp_wifi_set_promiscuous(false);
    Logger::instance().info("Promiscuous mode disabled");
}

int WiFiManager::getNetworkCount() { return _networks; }

String WiFiManager::getSSID(int index) {
    if (index >= 0 && index < _networks) return WiFi.SSID(index);
    return "";
}

String WiFiManager::getBSSIDstr(int index) {
    if (index >= 0 && index < _networks) return WiFi.BSSIDstr(index);
    return "";
}

void WiFiManager::getBSSID(int index, uint8_t* bssid) {
    if (index >= 0 && index < _networks) {
        memcpy(bssid, WiFi.BSSID(index), 6);
    } else {
        memset(bssid, 0, 6);
    }
}

int WiFiManager::getChannel(int index) {
    if (index >= 0 && index < _networks) return WiFi.channel(index);
    return -1;
}

int WiFiManager::getRSSI(int index) {
    if (index >= 0 && index < _networks) return WiFi.RSSI(index);
    return -100;
}

String WiFiManager::getEncryptionTypeStr(int index) {
    if (index < 0 || index >= _networks) return "UNKNOWN";
    switch (WiFi.encryptionType(index)) {
        case WIFI_AUTH_OPEN: return "Open";
        case WIFI_AUTH_WEP: return "WEP";
        case WIFI_AUTH_WPA_PSK: return "WPA";
        case WIFI_AUTH_WPA2_PSK: return "WPA2";
        case WIFI_AUTH_WPA_WPA2_PSK: return "WPA/WPA2";
        case WIFI_AUTH_WPA2_ENTERPRISE: return "WPA2-Enterprise";
        default: return "UNKNOWN";
    }
}

IPAddress WiFiManager::getAPIP() {
    return WiFi.softAPIP();
}
