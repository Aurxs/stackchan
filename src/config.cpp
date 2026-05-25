#include "config.h"

bool DeviceConfig::begin()
{
    Preferences preferences;
    const bool ok = preferences.begin(kNamespace, false);
    preferences.end();
    return ok;
}

bool DeviceConfig::hasWifiCredentials() const
{
    String ssid;
    String password;
    return getWifiCredentials(ssid, password);
}

bool DeviceConfig::getWifiCredentials(String& ssid, String& password) const
{
    Preferences preferences;
    if (!preferences.begin(kNamespace, true)) {
        return false;
    }

    ssid     = preferences.getString(kWifiSsid, "");
    password = preferences.getString(kWifiPass, "");
    preferences.end();

    ssid.trim();
    return ssid.length() > 0;
}

bool DeviceConfig::saveWifiCredentials(const String& ssid, const String& password)
{
    String trimmedSsid = ssid;
    trimmedSsid.trim();
    if (trimmedSsid.isEmpty() || trimmedSsid.length() > 32 || password.length() > 64) {
        return false;
    }

    Preferences preferences;
    if (!preferences.begin(kNamespace, false)) {
        return false;
    }

    const size_t ssidWritten = preferences.putString(kWifiSsid, trimmedSsid);
    const size_t passWritten = preferences.putString(kWifiPass, password);
    preferences.end();
    return ssidWritten > 0 && (password.isEmpty() || passWritten > 0);
}

bool DeviceConfig::clearWifiCredentials()
{
    Preferences preferences;
    if (!preferences.begin(kNamespace, false)) {
        return false;
    }

    const bool ok = preferences.remove(kWifiSsid) && preferences.remove(kWifiPass);
    preferences.end();
    return ok;
}
