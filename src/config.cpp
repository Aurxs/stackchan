#include "config.h"

namespace {
#ifndef STACKCHAN_DEFAULT_LLM_BASE_URL
#define STACKCHAN_DEFAULT_LLM_BASE_URL ""
#endif

#ifndef STACKCHAN_DEFAULT_LLM_API_KEY
#define STACKCHAN_DEFAULT_LLM_API_KEY ""
#endif

#ifndef STACKCHAN_DEFAULT_LLM_CHAT_PATH
#define STACKCHAN_DEFAULT_LLM_CHAT_PATH "/v1/chat/completions"
#endif

#ifndef STACKCHAN_DEFAULT_LLM_MODEL
#define STACKCHAN_DEFAULT_LLM_MODEL ""
#endif

#ifndef STACKCHAN_DEFAULT_LLM_SYSTEM_PROMPT
#define STACKCHAN_DEFAULT_LLM_SYSTEM_PROMPT ""
#endif

#ifndef STACKCHAN_DEFAULT_LLM_THINKING_TYPE
#define STACKCHAN_DEFAULT_LLM_THINKING_TYPE ""
#endif

#ifndef STACKCHAN_DEFAULT_LLM_TEMPERATURE
#define STACKCHAN_DEFAULT_LLM_TEMPERATURE 0.7f
#endif

#ifndef STACKCHAN_DEFAULT_LLM_MAX_TOKENS
#define STACKCHAN_DEFAULT_LLM_MAX_TOKENS 256
#endif

#ifndef STACKCHAN_DEFAULT_LLM_TLS_VERIFY
#define STACKCHAN_DEFAULT_LLM_TLS_VERIFY 0
#endif
}  // namespace

bool DeviceConfig::begin()
{
    Preferences preferences;
    const bool ok = preferences.begin(kNamespace, false);
    preferences.end();

#ifdef STACKCHAN_FORCE_DEFAULT_LLM
    const bool forceDefaultLlm = true;
#else
    const bool forceDefaultLlm = false;
#endif

    const String defaultLlmBaseUrl = STACKCHAN_DEFAULT_LLM_BASE_URL;
    if (ok && !defaultLlmBaseUrl.isEmpty()) {
        LlmConfig current;
        getLlmConfig(current);
        if (forceDefaultLlm || current.baseUrl.isEmpty()) {
            LlmConfig defaults;
            defaults.baseUrl      = defaultLlmBaseUrl;
            defaults.chatPath     = STACKCHAN_DEFAULT_LLM_CHAT_PATH;
            defaults.apiKey       = STACKCHAN_DEFAULT_LLM_API_KEY;
            defaults.model        = STACKCHAN_DEFAULT_LLM_MODEL;
            defaults.systemPrompt = STACKCHAN_DEFAULT_LLM_SYSTEM_PROMPT;
            defaults.thinkingType = STACKCHAN_DEFAULT_LLM_THINKING_TYPE;
            defaults.temperature  = STACKCHAN_DEFAULT_LLM_TEMPERATURE;
            defaults.maxTokens    = STACKCHAN_DEFAULT_LLM_MAX_TOKENS;
            defaults.tlsVerify    = STACKCHAN_DEFAULT_LLM_TLS_VERIFY != 0;
            saveLlmConfig(defaults);
        }
    }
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

bool DeviceConfig::getLlmConfig(LlmConfig& config) const
{
    Preferences preferences;
    if (!preferences.begin(kNamespace, true)) {
        return false;
    }

    config.baseUrl      = preferences.getString(kLlmBaseUrl, "");
    config.chatPath     = preferences.getString(kLlmChatPath, "/v1/chat/completions");
    config.apiKey       = preferences.getString(kLlmApiKey, "");
    config.model        = preferences.getString(kLlmModel, "gpt-4o-mini");
    config.systemPrompt = preferences.getString(kLlmSystem, "You are StackChan, a concise and friendly desktop robot.");
    config.thinkingType = preferences.getString(kLlmThinking, "");
    config.temperature  = preferences.getFloat(kLlmTemperature, 0.7f);
    config.maxTokens    = preferences.getInt(kLlmMaxTokens, 256);
    config.tlsVerify    = preferences.getBool(kLlmTlsVerify, false);
    preferences.end();

    config.baseUrl.trim();
    while (config.baseUrl.endsWith("/")) {
        config.baseUrl.remove(config.baseUrl.length() - 1);
    }
    config.apiKey.trim();
    config.chatPath.trim();
    if (config.chatPath.isEmpty()) {
        config.chatPath = "/v1/chat/completions";
    }
    if (!config.chatPath.startsWith("/")) {
        config.chatPath = "/" + config.chatPath;
    }
    config.model.trim();
    config.systemPrompt.trim();
    config.thinkingType.trim();
    config.thinkingType.toLowerCase();
    if (config.temperature < 0.0f || config.temperature > 2.0f) {
        config.temperature = 0.7f;
    }
    if (config.maxTokens < 32 || config.maxTokens > 1024) {
        config.maxTokens = 256;
    }
    return true;
}

bool DeviceConfig::saveLlmConfig(const LlmConfig& config)
{
    LlmConfig normalized = config;
    normalized.baseUrl.trim();
    while (normalized.baseUrl.endsWith("/")) {
        normalized.baseUrl.remove(normalized.baseUrl.length() - 1);
    }
    normalized.apiKey.trim();
    normalized.chatPath.trim();
    if (normalized.chatPath.isEmpty()) {
        normalized.chatPath = "/v1/chat/completions";
    }
    if (!normalized.chatPath.startsWith("/")) {
        normalized.chatPath = "/" + normalized.chatPath;
    }
    normalized.model.trim();
    normalized.systemPrompt.trim();
    normalized.thinkingType.trim();
    normalized.thinkingType.toLowerCase();

    if (!normalized.baseUrl.isEmpty() &&
        !(normalized.baseUrl.startsWith("https://") || normalized.baseUrl.startsWith("http://"))) {
        return false;
    }
    if (!normalized.baseUrl.isEmpty() && normalized.baseUrl.length() > 160) {
        return false;
    }
    if (normalized.chatPath.length() > 96 || normalized.chatPath.indexOf("://") >= 0) {
        return false;
    }
    if (!normalized.apiKey.isEmpty() && normalized.apiKey.length() > 256) {
        return false;
    }
    if (normalized.model.isEmpty() || normalized.model.length() > 80) {
        return false;
    }
    if (normalized.systemPrompt.length() > 1024) {
        return false;
    }
    if (!(normalized.thinkingType.isEmpty() || normalized.thinkingType == "enabled" ||
          normalized.thinkingType == "disabled")) {
        return false;
    }
    if (normalized.temperature < 0.0f || normalized.temperature > 2.0f) {
        return false;
    }
    if (normalized.maxTokens < 32 || normalized.maxTokens > 1024) {
        return false;
    }

    Preferences preferences;
    if (!preferences.begin(kNamespace, false)) {
        return false;
    }

    preferences.putString(kLlmBaseUrl, normalized.baseUrl);
    preferences.putString(kLlmChatPath, normalized.chatPath);
    preferences.putString(kLlmApiKey, normalized.apiKey);
    preferences.putString(kLlmModel, normalized.model);
    preferences.putString(kLlmSystem, normalized.systemPrompt);
    preferences.putString(kLlmThinking, normalized.thinkingType);
    preferences.putFloat(kLlmTemperature, normalized.temperature);
    preferences.putInt(kLlmMaxTokens, normalized.maxTokens);
    preferences.putBool(kLlmTlsVerify, normalized.tlsVerify);
    preferences.end();
    return true;
}
