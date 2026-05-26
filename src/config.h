#pragma once

#include <Arduino.h>
#include <Preferences.h>

constexpr const char* kFirmwareVersion = "0.1.0";
constexpr const char* kFirmwareName    = "stackchan-lan";

struct LlmConfig {
    String baseUrl;
    String chatPath;
    String apiKey;
    String model;
    String systemPrompt;
    String thinkingType;
    float temperature = 0.7f;
    int maxTokens = 256;
    bool tlsVerify = false;
};

class DeviceConfig {
public:
    bool begin();
    bool hasWifiCredentials() const;
    bool getWifiCredentials(String& ssid, String& password) const;
    bool saveWifiCredentials(const String& ssid, const String& password);
    bool clearWifiCredentials();
    bool getLlmConfig(LlmConfig& config) const;
    bool saveLlmConfig(const LlmConfig& config);

private:
    static constexpr const char* kNamespace = "stackchan";
    static constexpr const char* kWifiSsid  = "wifi_ssid";
    static constexpr const char* kWifiPass  = "wifi_pass";
    static constexpr const char* kLlmBaseUrl = "llm_base";
    static constexpr const char* kLlmChatPath = "llm_path";
    static constexpr const char* kLlmApiKey = "llm_key";
    static constexpr const char* kLlmModel = "llm_model";
    static constexpr const char* kLlmSystem = "llm_system";
    static constexpr const char* kLlmThinking = "llm_thinking";
    static constexpr const char* kLlmTemperature = "llm_temp";
    static constexpr const char* kLlmMaxTokens = "llm_max";
    static constexpr const char* kLlmTlsVerify = "llm_tls";
};
