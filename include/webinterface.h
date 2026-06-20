#ifndef WEBINTERFACE_H
#define WEBINTERFACE_H

#include <Arduino.h>
#include <WebServer.h>
#include <functional>
#include <vector>

#include "deauther.h"
#include "configuration.h"

class WebInterface {
public:
    WebInterface(Deauther* deauther, WiFiManager* wifi);
    ~WebInterface();

    bool begin(int port = 80);
    void handleClient();
    void stop();

private:
    static void handleRoot();
    static void handleDeauth();
    static void handleDeauthAll();
    static void handleRescan();
    static void handleStop();
    static void handleConfig();
    static void handleConfigSave();
    static void handleApiStatus();
    static void handleApiNetworks();
    static void handleNotFound();

    static String buildMainPage();
    static String buildDeauthPage(int wifi_num, uint16_t reason, bool success);
    static String buildConfigPage();
    static String buildErrorPage(const String& title, const String& msg);

    static Deauther* _deauther;
    static WiFiManager* _wifi;
    static WebServer* _server;
    static int _num_networks;
};

#endif
