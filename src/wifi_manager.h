#pragma once

#include "config.h"

#include <Arduino.h>
#include <DNSServer.h>
#include <WiFi.h>

enum class WifiRunMode {
    Idle,
    Connecting,
    StaConnected,
    ApSetup,
};

struct WifiSnapshot {
    WifiRunMode mode = WifiRunMode::Idle;
    bool connected   = false;
    String ssid;
    String ip;
    int32_t rssi = 0;
    String apSsid;
    String apIp;
};

class StackChanWifiManager {
public:
    void begin(DeviceConfig& config);
    void loop();

    bool saveAndReconnect(const String& ssid, const String& password, String& error);
    WifiSnapshot snapshot() const;
    String modeName() const;
    bool isConnected() const;
    bool isApMode() const;

private:
    static constexpr uint32_t kConnectTimeoutMs = 15000;
    static constexpr byte kDnsPort = 53;

    DeviceConfig* config_ = nullptr;
    DNSServer dnsServer_;
    WifiRunMode mode_       = WifiRunMode::Idle;
    uint32_t connectStartMs_ = 0;
    String requestedSsid_;
    String apSsid_;

    void connectStoredWifi();
    void connectToWifi(const String& ssid, const String& password);
    void startApMode();
    void stopDns();
    static String buildApSsid();
};
