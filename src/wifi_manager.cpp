#include "wifi_manager.h"

namespace {
IPAddress kApIp(192, 168, 4, 1);
IPAddress kNetmask(255, 255, 255, 0);

#ifndef STACKCHAN_DEFAULT_WIFI_SSID
#define STACKCHAN_DEFAULT_WIFI_SSID ""
#endif

#ifndef STACKCHAN_DEFAULT_WIFI_PASSWORD
#define STACKCHAN_DEFAULT_WIFI_PASSWORD ""
#endif
}  // namespace

void StackChanWifiManager::begin(DeviceConfig& config)
{
    config_ = &config;
    WiFi.persistent(false);
    WiFi.setAutoReconnect(true);
    connectStoredWifi();
}

void StackChanWifiManager::loop()
{
    if (mode_ == WifiRunMode::ApSetup) {
        dnsServer_.processNextRequest();
        return;
    }

    if (mode_ == WifiRunMode::Connecting) {
        if (WiFi.status() == WL_CONNECTED) {
            mode_ = WifiRunMode::StaConnected;
            Serial.printf("[wifi] connected ssid=%s ip=%s rssi=%d\n", WiFi.SSID().c_str(),
                          WiFi.localIP().toString().c_str(), WiFi.RSSI());
        } else if (millis() - connectStartMs_ > kConnectTimeoutMs) {
            Serial.printf("[wifi] connection timeout for ssid=%s, entering setup AP\n", requestedSsid_.c_str());
            startApMode();
        }
    } else if (mode_ == WifiRunMode::StaConnected && WiFi.status() != WL_CONNECTED) {
        Serial.println("[wifi] disconnected, reconnecting");
        mode_           = WifiRunMode::Connecting;
        connectStartMs_ = millis();
        WiFi.reconnect();
    }
}

bool StackChanWifiManager::saveAndReconnect(const String& ssid, const String& password, String& error)
{
    if (!config_) {
        error = "config_not_ready";
        return false;
    }
    if (!config_->saveWifiCredentials(ssid, password)) {
        error = "invalid_wifi_credentials";
        return false;
    }

    connectToWifi(ssid, password);
    return true;
}

WifiSnapshot StackChanWifiManager::snapshot() const
{
    WifiSnapshot result;
    result.mode      = mode_;
    result.connected = WiFi.status() == WL_CONNECTED;
    result.ssid      = result.connected ? WiFi.SSID() : requestedSsid_;
    result.ip        = result.connected ? WiFi.localIP().toString() : "";
    result.rssi      = result.connected ? WiFi.RSSI() : 0;
    result.apSsid    = apSsid_;
    result.apIp      = mode_ == WifiRunMode::ApSetup ? WiFi.softAPIP().toString() : "";
    return result;
}

String StackChanWifiManager::modeName() const
{
    switch (mode_) {
    case WifiRunMode::Idle:
        return "idle";
    case WifiRunMode::Connecting:
        return "connecting";
    case WifiRunMode::StaConnected:
        return "sta";
    case WifiRunMode::ApSetup:
        return "ap_setup";
    }
    return "idle";
}

bool StackChanWifiManager::isConnected() const
{
    return WiFi.status() == WL_CONNECTED;
}

bool StackChanWifiManager::isApMode() const
{
    return mode_ == WifiRunMode::ApSetup;
}

void StackChanWifiManager::connectStoredWifi()
{
    if (!config_) {
        return;
    }

    const String defaultSsid = STACKCHAN_DEFAULT_WIFI_SSID;
#ifdef STACKCHAN_FORCE_DEFAULT_WIFI
    if (!defaultSsid.isEmpty()) {
        const String defaultPassword = STACKCHAN_DEFAULT_WIFI_PASSWORD;
        Serial.printf("[wifi] forcing default ssid=%s\n", defaultSsid.c_str());
        config_->saveWifiCredentials(defaultSsid, defaultPassword);
        connectToWifi(defaultSsid, defaultPassword);
        return;
    }
#endif

    String ssid;
    String password;
    if (!config_->getWifiCredentials(ssid, password)) {
        if (!defaultSsid.isEmpty()) {
            const String defaultPassword = STACKCHAN_DEFAULT_WIFI_PASSWORD;
            Serial.printf("[wifi] no stored credentials, seeding default ssid=%s\n", defaultSsid.c_str());
            config_->saveWifiCredentials(defaultSsid, defaultPassword);
            connectToWifi(defaultSsid, defaultPassword);
            return;
        }

        Serial.println("[wifi] no stored credentials, entering setup AP");
        startApMode();
        return;
    }

    connectToWifi(ssid, password);
}

void StackChanWifiManager::connectToWifi(const String& ssid, const String& password)
{
    stopDns();
    WiFi.softAPdisconnect(true);
    WiFi.disconnect(true, true);
    delay(100);
    WiFi.mode(WIFI_STA);
    requestedSsid_  = ssid;
    mode_           = WifiRunMode::Connecting;
    connectStartMs_ = millis();
    Serial.printf("[wifi] connecting to ssid=%s\n", ssid.c_str());
    WiFi.begin(ssid.c_str(), password.c_str());
}

void StackChanWifiManager::startApMode()
{
    WiFi.disconnect(false, false);
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAPConfig(kApIp, kApIp, kNetmask);
    apSsid_ = buildApSsid();
    WiFi.softAP(apSsid_.c_str());
    dnsServer_.start(kDnsPort, "*", kApIp);
    mode_ = WifiRunMode::ApSetup;
    Serial.printf("[wifi] setup AP started ssid=%s ip=%s\n", apSsid_.c_str(), WiFi.softAPIP().toString().c_str());
}

void StackChanWifiManager::stopDns()
{
    dnsServer_.stop();
}

String StackChanWifiManager::buildApSsid()
{
    uint64_t mac = ESP.getEfuseMac();
    char suffix[5];
    snprintf(suffix, sizeof(suffix), "%04X", static_cast<uint16_t>(mac & 0xFFFF));
    return String("stackchan-setup-") + suffix;
}
