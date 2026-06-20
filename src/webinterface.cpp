#include <Arduino.h>
#include <WebServer.h>
#include "webinterface.h"
#include "deauther.h"
#include "configuration.h"

Deauther* WebInterface::_deauther = nullptr;
WiFiManager* WebInterface::_wifi = nullptr;
WebServer* WebInterface::_server = nullptr;
int WebInterface::_num_networks = 0;

WebInterface::WebInterface(Deauther* deauther, WiFiManager* wifi) {
    _deauther = deauther;
    _wifi = wifi;
}

WebInterface::~WebInterface() { stop(); }

bool WebInterface::begin(int port) {
    if (_server) delete _server;
    _server = new WebServer(port);

    _server->on("/", handleRoot);
    _server->on("/deauth", HTTP_POST, handleDeauth);
    _server->on("/deauth_all", HTTP_POST, handleDeauthAll);
    _server->on("/rescan", handleRescan);
    _server->on("/stop", HTTP_POST, handleStop);
    _server->on("/config", handleConfig);
    _server->on("/api/config/save", HTTP_POST, handleConfigSave);
    _server->on("/api/status", handleApiStatus);
    _server->on("/api/networks", handleApiNetworks);
    _server->onNotFound(handleNotFound);

    _server->begin();
    Logger::instance().info("Web interface started on port %d", port);
    return true;
}

void WebInterface::handleClient() { if (_server) _server->handleClient(); }
void WebInterface::stop() { if (_server) { _server->stop(); delete _server; _server = nullptr; } }

static String esc(String s) {
    s.replace("&", "&amp;");
    s.replace("<", "&lt;");
    s.replace(">", "&gt;");
    s.replace("\"", "&quot;");
    return s;
}

static String head() {
    return F("<!DOCTYPE html><html lang=\"en\"><head>"
    "<meta charset=\"UTF-8\"><meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
    "<title>YoRHa Deauther</title><style>"
    "*{box-sizing:border-box;margin:0;padding:0}"
    "body{font-family:'Segoe UI','Helvetica Neue',Arial,sans-serif;background:#080808;color:#d4d4d4;padding:20px;max-width:960px;margin:0 auto;font-size:13px;line-height:1.7;font-weight:300;letter-spacing:.5px;background-image:radial-gradient(rgba(255,255,255,.03) 1px,transparent 0);background-size:24px 24px}"
    "h1{font-size:1.1rem;font-weight:300;letter-spacing:4px;text-transform:uppercase;border:1px solid rgba(212,212,212,.3);padding:10px 16px;display:inline-block;position:relative}"
    "h1::before{content:'';position:absolute;top:-2px;left:-2px;width:8px;height:8px;border-top:1px solid #d4d4d4;border-left:1px solid #d4d4d4}"
    "h1::after{content:'';position:absolute;bottom:-2px;right:-2px;width:8px;height:8px;border-bottom:1px solid #d4d4d4;border-right:1px solid #d4d4d4}"
    "h2{font-size:.9rem;font-weight:300;letter-spacing:3px;text-transform:uppercase;margin:14px 0 10px;color:#a0a0a0;border:0}"
    ".card{position:relative;border:1px solid rgba(212,212,212,.2);padding:14px;margin-bottom:12px;background:rgba(255,255,255,.02)}"
    ".card::before{content:'';position:absolute;top:-1px;right:-1px;width:6px;height:6px;border-top:1px solid rgba(212,212,212,.4);border-right:1px solid rgba(212,212,212,.4)}"
    ".card::after{content:'';position:absolute;bottom:-1px;left:-1px;width:6px;height:6px;border-bottom:1px solid rgba(212,212,212,.4);border-left:1px solid rgba(212,212,212,.4)}"
    ".stats{display:flex;gap:8px;flex-wrap:wrap}"
    ".stat{flex:1;min-width:80px;border:1px solid rgba(212,212,212,.15);padding:12px 8px;text-align:center;background:rgba(255,255,255,.01);position:relative}"
    ".stat v{font-size:1.4rem;font-weight:400;color:#e8e8e8;letter-spacing:2px}"
    ".stat l{display:block;font-size:.6rem;letter-spacing:2px;margin-top:6px;opacity:.4;text-transform:uppercase}"
    "table{width:100%;border-collapse:collapse;font-size:.8rem}"
    "th,td{padding:6px 8px;text-align:left;border:1px solid rgba(212,212,212,.12);font-weight:300}"
    "th{letter-spacing:2px;font-size:.65rem;color:#888;text-transform:uppercase;background:rgba(255,255,255,.03)}"
    "tr:hover td{background:rgba(255,255,255,.04)}"
    ".btn{display:inline-block;padding:6px 16px;text-decoration:none;font-size:.75rem;letter-spacing:2px;text-transform:uppercase;border:1px solid rgba(212,212,212,.3);background:transparent;color:#d4d4d4;cursor:pointer;font-family:inherit;margin:3px;transition:all .3s;position:relative}"
    ".btn:hover{background:rgba(212,212,212,.08);border-color:#d4d4d4}"
    ".btn-sel{border-color:rgba(212,212,212,.6);background:rgba(212,212,212,.06)}"
    ".btn-sel:hover{background:rgba(212,212,212,.15)}"
    ".row{display:flex;gap:6px;flex-wrap:wrap;margin:8px 0}"
    "form{display:inline-flex;gap:6px;flex-wrap:wrap;align-items:center}"
    "input,select{padding:5px 8px;border:1px solid rgba(212,212,212,.2);background:rgba(255,255,255,.02);color:#d4d4d4;font-size:.75rem;font-family:inherit;letter-spacing:1px;outline:none;transition:border-color .3s}"
    "input:focus,select:focus{border-color:rgba(212,212,212,.5);background:rgba(255,255,255,.04)}"
    "option{background:#080808;color:#d4d4d4}"
    ".status{display:inline-block;padding:4px 12px;font-size:.65rem;letter-spacing:2px;text-transform:uppercase;position:relative}"
    ".s-on{color:#b0b0b0;border:1px solid rgba(212,212,212,.4)}"
    ".s-on::before{content:'> ';color:#888}"
    ".s-off{color:#555;border:1px solid rgba(212,212,212,.1)}"
    ".s-off::before{content:'> ';color:#444}"
    ".note{font-size:.6rem;letter-spacing:1px;margin-top:6px;opacity:.35;padding-top:6px;border-top:1px solid rgba(212,212,212,.08)}"
    ".mono{font-family:'Courier New',monospace;letter-spacing:0;font-size:.7rem}"
    "@keyframes fade{0%{opacity:0}100%{opacity:1}}"
    ".card,.stat{animation:fade .6s ease}"
    "::-webkit-scrollbar{width:4px;height:4px}"
    "::-webkit-scrollbar-track{background:#080808}"
    "::-webkit-scrollbar-thumb{background:rgba(212,212,212,.2)}"
    "::-webkit-scrollbar-thumb:hover{background:rgba(212,212,212,.4)}"
    "</style></head><body>");
}

static String foot() {
    return F("</body></html>");
}

void WebInterface::handleRoot() { _server->send(200, "text/html", buildMainPage()); }

void WebInterface::handleDeauth() {
    String net = _server->arg("net_num");
    String reason = _server->arg("reason");
    int wifi_num = net.toInt();
    uint16_t reason_code = (uint16_t)reason.toInt();
    bool ok = (wifi_num >= 0 && wifi_num < _num_networks);
    if (ok && _deauther) ok = _deauther->startSingleAttack(wifi_num, reason_code);
    _server->send(200, "text/html", buildDeauthPage(wifi_num, reason_code, ok));
}

void WebInterface::handleDeauthAll() {
    String reason = _server->arg("reason");
    uint16_t reason_code = (uint16_t)reason.toInt();

    if (!_deauther) {
        _server->send(200, "text/html", head() +
            "<div class='card'><h2 style='opacity:.5'>ERROR</h2><p>Deauther unavailable</p>"
            "<a href='/' class='btn'>BACK</a></div>" + foot());
        return;
    }

    String html = head() +
        "<div class='card'><h2>ATTACK STARTED</h2>"
        "<p>Deauth all networks &mdash; reason " + String(reason_code) + "</p>"
        "<p class='note'>WiFi AP will shut down. Reset ESP32 to stop.</p>"
        "<a href='/' class='btn'>BACK</a></div>" + foot();
    _server->send(200, "text/html", html);
    _server->stop();
    _deauther->startAllAttack(reason_code);
}

void WebInterface::handleRescan() {
    if (_wifi) _num_networks = _wifi->scanNetworks();
    _server->sendHeader("Location", "/");
    _server->send(303);
}

void WebInterface::handleStop() {
    if (_deauther) _deauther->stopAttack();
    _server->sendHeader("Location", "/");
    _server->send(303);
}

void WebInterface::handleConfig() { _server->send(200, "text/html", buildConfigPage()); }

void WebInterface::handleConfigSave() {
    Configuration& cfg = Configuration::instance();
    String ssid = _server->arg("ssid");
    String pass = _server->arg("pass");

    if (ssid.length() > 0) cfg.setApSsid(ssid);
    cfg.setApPassword(pass);

    if (!cfg.save()) {
        _server->send(200, "text/plain", "SPIFFS write failed");
        return;
    }

    // Restart AP with new credentials immediately
    if (_wifi) _wifi->beginAP(cfg.getApSsid(), cfg.getApPassword());

    _server->send(200, "text/plain", "ok");
    Logger::instance().info("Config saved — AP restarted as '%s'", cfg.getApSsid().c_str());
}

void WebInterface::handleApiStatus() {
    String json = "{\"attacking\":" + String(_deauther ? _deauther->isAttacking() : false) +
                  ",\"eliminated\":" + String(_deauther ? _deauther->getEliminatedStations() : 0) +
                  ",\"networks\":" + String(_num_networks) + "}";
    _server->send(200, "application/json", json);
}

void WebInterface::handleApiNetworks() {
    String json = "[";
    for (int i = 0; i < _num_networks; i++) {
        if (i > 0) json += ",";
        json += "{\"id\":" + String(i) +
                ",\"ssid\":\"" + esc(_wifi->getSSID(i)) + "\"" +
                ",\"bssid\":\"" + _wifi->getBSSIDstr(i) + "\"" +
                ",\"channel\":" + String(_wifi->getChannel(i)) +
                ",\"rssi\":" + String(_wifi->getRSSI(i)) + "}";
    }
    json += "]";
    _server->send(200, "application/json", json);
}

void WebInterface::handleNotFound() {
    _server->send(404, "text/html",
        head() + "<div class='card'><h2>404 NOT FOUND</h2><p>The requested resource does not exist.</p>"
        "<a href='/' class='btn'>HOME</a></div>" + foot());
}

String WebInterface::buildMainPage() {
    String html = head();

    html += "<div style='display:flex;justify-content:space-between;align-items:center;margin-bottom:10px'>";
    html += "<h1>YoRHa DEAUTHER</h1>";
    html += "<span class='status s-off' id='status'>INACTIVE</span></div>";

    html += "<div class='card'><div class='stats'>";
    html += "<div class='stat'><v id='eliminated'>0</v><l>ELIMINATED</l></div>";
    html += "<div class='stat'><v id='attacks'>0</v><l>ATTACKS</l></div>";
    html += "<div class='stat'><v id='networks-count'>0</v><l>NETWORKS</l></div>";
    html += "</div></div>";

    html += "<div class='card'><div class='row'>";
    html += "<a href='/' class='btn' onclick=\"fetch('/rescan').then(()=>location.reload());return false\">SCAN</a>";
    html += "<a href='/config' class='btn'>SETTINGS</a>";
    html += "</div>";

    html += "<form method='post' action='/deauth'>";
    html += "<select name='net_num' id='net-select' required><option value=''>NETWORK...</option></select>";
    html += "<select name='reason' required><option value=''>REASON...</option>";
    html += "<option value='1'>UNSPECIFIED</option><option value='2'>AUTH INVALID</option>";
    html += "<option value='3'>LEAVING</option><option value='4'>INACTIVITY</option>";
    html += "<option value='5'>CAPACITY</option><option value='6'>CLASS 2</option>";
    html += "<option value='7'>CLASS 3</option><option value='8'>LEAVING BSS</option></select>";
    html += "<input type='submit' class='btn btn-sel' value='DEAUTH'>";
    html += "</form>";

    html += "<form method='post' action='/deauth_all'>";
    html += "<select name='reason'><option value='1'>UNSPECIFIED</option><option value='2'>AUTH INVALID</option>";
    html += "<option value='3'>LEAVING</option><option value='4'>INACTIVITY</option></select>";
    html += "<input type='submit' class='btn' value='DEAUTH ALL'>";
    html += "</form>";

    html += "<form method='post' action='/stop'><input type='submit' class='btn' value='STOP'></form>";
    html += "</div>";

    html += "<div class='card'><h2>NETWORKS</h2><div style='overflow-x:auto'><table>";
    html += "<tr><th>#</th><th>SSID</th><th>BSSID</th><th>CH</th><th>RSSI</th><th>ENC</th></tr>";

    for (int i = 0; i < _num_networks; i++) {
        html += "<tr><td>" + String(i) + "</td>";
        String ssid = _wifi->getSSID(i);
        if (ssid.length() == 0) ssid = "[HIDDEN]";
        html += "<td>" + esc(ssid) + "</td>";
        html += "<td class='mono' style='font-size:.75rem'>" + _wifi->getBSSIDstr(i) + "</td>";
        html += "<td>" + String(_wifi->getChannel(i)) + "</td>";
        html += "<td>" + String(_wifi->getRSSI(i)) + "</td>";
        html += "<td>" + _wifi->getEncryptionTypeStr(i) + "</td></tr>";
    }
    if (_num_networks == 0) {
        html += "<tr><td colspan='6' style='text-align:center;opacity:.5'>NO NETWORKS &mdash; PRESS SCAN</td></tr>";
    }
    html += "</table></div></div>";

    html += "<div class='note'>AUTO-REFRESH EVERY 3S &middot; v2.0</div>";
    html += "<script>"
    "function refresh(){"
    "fetch('/api/status').then(function(r){return r.json()}).then(function(d){"
    "document.getElementById('eliminated').textContent=d.eliminated;"
    "document.getElementById('networks-count').textContent=d.networks;"
    "var s=document.getElementById('status');"
    "s.textContent=d.attacking?'ACTIVE':'INACTIVE';"
    "s.className='status '+(d.attacking?'s-on':'s-off');"
    "}).catch(function(){});"
    "}"
    "setInterval(refresh,3000);refresh();"
    "fetch('/api/networks').then(function(r){return r.json()}).then(function(nets){"
    "var sel=document.getElementById('net-select');"
    "sel.innerHTML='<option value=\"\">NETWORK...</option>';"
    "nets.forEach(function(n){"
    "var o=document.createElement('option');"
    "o.value=n.id;"
    "o.textContent=n.id+': '+(n.ssid||'[HIDDEN]')+' ch'+n.channel;"
    "sel.appendChild(o);"
    "});"
    "}).catch(function(){});"
    "</script>";
    html += foot();
    return html;
}

String WebInterface::buildDeauthPage(int wifi_num, uint16_t reason, bool success) {
    String html = head();
    html += "<div class='card' style='text-align:center;padding:40px 20px'>";
    if (success) {
        html += "<h2>ATTACK LAUNCHED</h2>";
        html += "<p style='margin:12px 0'>TARGET: NETWORK " + String(wifi_num) + "</p>";
        html += "<p>REASON: " + String(reason) + "</p>";
    } else {
        html += "<h2 style='opacity:.5'>INVALID TARGET</h2>";
        html += "<p style='margin:12px 0'>Network " + String(wifi_num) + " out of range</p>";
    }
    html += "<a href='/' class='btn' style='margin-top:16px'>BACK</a>";
    html += "</div>" + foot();
    return html;
}

String WebInterface::buildConfigPage() {
    Configuration& cfg = Configuration::instance();
    String html = head();
    html += "<h1>YoRHa DEAUTHER</h1><h2 style='font-size:.9rem;font-weight:300;letter-spacing:3px;text-transform:uppercase;color:#a0a0a0;margin-bottom:10px'>CONFIGURATION</h2>";
    html += "<form method='post' action='/config/save'><div class='card'>";
    html += "<label>AP SSID</label><input name='ssid' value='" + esc(cfg.getApSsid()) + "'>";
    html += "<label>AP PASSWORD</label><input name='pass' type='password' value='" + esc(cfg.getApPassword()) + "'>";
    html += "<label>MAX NETWORKS</label><input name='max_net' type='number' value='10'>";
    html += "<label>MIN CHANNEL</label><input name='min_ch' type='number' value='1'>";
    html += "<label>MAX CHANNEL</label><input name='max_ch' type='number' value='13'>";
    html += "</div><div class='card' style='text-align:center'>";
    html += "<input type='submit' class='btn btn-sel' value='SAVE'>";
    html += "<a href='/' class='btn'>BACK</a>";
    html += "</div></form>";
    html += "<script>"
    "document.querySelector('form').addEventListener('submit',function(e){"
    "e.preventDefault();var d=new FormData(this);"
    "fetch('/api/config/save',{method:'POST',body:d}).then(function(r){return r.text()}).then(function(t){"
    "if(t=='ok'){window.location='/';}else alert('ERROR: '+t);"
    "}).catch(function(){alert('FAILED');});"
    "});"
    "</script>";
    html += foot();
    return html;
}

String WebInterface::buildErrorPage(const String& title, const String& msg) {
    return head() + "<div class='card'><h2>" + title + "</h2><p>" + msg + "</p><a href='/' class='btn'>BACK</a></div>" + foot();
}
