#pragma once

#include <Arduino.h>
#include <Preferences.h>

constexpr const char* kFirmwareVersion = "0.1.0";
constexpr const char* kFirmwareName    = "stackchan-lan";

class DeviceConfig {
public:
    bool begin();
    bool hasWifiCredentials() const;
    bool getWifiCredentials(String& ssid, String& password) const;
    bool saveWifiCredentials(const String& ssid, const String& password);
    bool clearWifiCredentials();

private:
    static constexpr const char* kNamespace = "stackchan";
    static constexpr const char* kWifiSsid  = "wifi_ssid";
    static constexpr const char* kWifiPass  = "wifi_pass";
};
