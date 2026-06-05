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

#ifndef STACKCHAN_DEFAULT_TTS_PROVIDER
#define STACKCHAN_DEFAULT_TTS_PROVIDER ""
#endif

#ifndef STACKCHAN_DEFAULT_TTS_FALLBACK_ENABLED
#define STACKCHAN_DEFAULT_TTS_FALLBACK_ENABLED 1
#endif

#ifndef STACKCHAN_DEFAULT_TTS_TENCENT_APP_ID
#define STACKCHAN_DEFAULT_TTS_TENCENT_APP_ID ""
#endif

#ifndef STACKCHAN_DEFAULT_TTS_TENCENT_SECRET_ID
#define STACKCHAN_DEFAULT_TTS_TENCENT_SECRET_ID ""
#endif

#ifndef STACKCHAN_DEFAULT_TTS_TENCENT_SECRET_KEY
#define STACKCHAN_DEFAULT_TTS_TENCENT_SECRET_KEY ""
#endif

#ifndef STACKCHAN_DEFAULT_TTS_TENCENT_VOICE_TYPE
#define STACKCHAN_DEFAULT_TTS_TENCENT_VOICE_TYPE "101026"
#endif

#ifndef STACKCHAN_DEFAULT_TTS_TENCENT_SPEED
#define STACKCHAN_DEFAULT_TTS_TENCENT_SPEED 0.0f
#endif

#ifndef STACKCHAN_DEFAULT_TTS_TENCENT_VOLUME
#define STACKCHAN_DEFAULT_TTS_TENCENT_VOLUME 0.0f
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

#ifdef STACKCHAN_FORCE_DEFAULT_TTS
    const bool forceDefaultTts = true;
#else
    const bool forceDefaultTts = false;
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

    const String defaultTtsProvider = STACKCHAN_DEFAULT_TTS_PROVIDER;
    if (ok && !defaultTtsProvider.isEmpty()) {
        TtsConfig current;
        getTtsConfig(current);
        if (forceDefaultTts || current.provider.isEmpty()) {
            TtsConfig defaults;
            defaults.provider = defaultTtsProvider;
            defaults.fallbackEnabled = STACKCHAN_DEFAULT_TTS_FALLBACK_ENABLED != 0;
            defaults.tencentAppId = STACKCHAN_DEFAULT_TTS_TENCENT_APP_ID;
            defaults.tencentSecretId = STACKCHAN_DEFAULT_TTS_TENCENT_SECRET_ID;
            defaults.tencentSecretKey = STACKCHAN_DEFAULT_TTS_TENCENT_SECRET_KEY;
            defaults.tencentVoiceType = STACKCHAN_DEFAULT_TTS_TENCENT_VOICE_TYPE;
            defaults.tencentSampleRate = 16000;
            defaults.tencentCodec = "pcm";
            defaults.tencentSpeed = STACKCHAN_DEFAULT_TTS_TENCENT_SPEED;
            defaults.tencentVolume = STACKCHAN_DEFAULT_TTS_TENCENT_VOLUME;
            saveTtsConfig(defaults);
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

bool DeviceConfig::getTtsConfig(TtsConfig& config) const
{
    Preferences preferences;
    if (!preferences.begin(kNamespace, true)) {
        return false;
    }

    config.provider = preferences.getString(kTtsProvider, "");
    config.fallbackEnabled = preferences.getBool(kTtsFallback, true);
    config.tencentAppId = preferences.getString(kTtsTencentAppId, "");
    config.tencentSecretId = preferences.getString(kTtsTencentSecretId, "");
    config.tencentSecretKey = preferences.getString(kTtsTencentSecretKey, "");
    config.tencentVoiceType = preferences.getString(kTtsTencentVoiceType, "101026");
    config.tencentSampleRate = preferences.getInt(kTtsTencentSampleRate, 16000);
    config.tencentCodec = preferences.getString(kTtsTencentCodec, "pcm");
    config.tencentSpeed = preferences.getFloat(kTtsTencentSpeed, 0.0f);
    config.tencentVolume = preferences.getFloat(kTtsTencentVolume, 0.0f);
    preferences.end();

    config.provider.trim();
    config.provider.toLowerCase();
    if (config.provider != "edge" && config.provider != "tencent") {
        config.provider = "";
    }
    config.tencentAppId.trim();
    config.tencentSecretId.trim();
    config.tencentSecretKey.trim();
    config.tencentVoiceType.trim();
    if (config.tencentVoiceType.isEmpty()) {
        config.tencentVoiceType = "101026";
    }
    config.tencentSampleRate = 16000;
    config.tencentCodec = "pcm";
    if (config.tencentSpeed < -2.0f || config.tencentSpeed > 6.0f) {
        config.tencentSpeed = 0.0f;
    }
    if (config.tencentVolume < -10.0f || config.tencentVolume > 10.0f) {
        config.tencentVolume = 0.0f;
    }
    return true;
}

bool DeviceConfig::saveTtsConfig(const TtsConfig& config)
{
    TtsConfig normalized = config;
    normalized.provider.trim();
    normalized.provider.toLowerCase();
    normalized.tencentAppId.trim();
    normalized.tencentSecretId.trim();
    normalized.tencentSecretKey.trim();
    normalized.tencentVoiceType.trim();
    normalized.tencentCodec = "pcm";
    normalized.tencentSampleRate = 16000;

    if (!(normalized.provider.isEmpty() || normalized.provider == "edge" || normalized.provider == "tencent")) {
        return false;
    }
    if (normalized.tencentAppId.length() > 32) {
        return false;
    }
    for (size_t i = 0; i < normalized.tencentAppId.length(); ++i) {
        if (!isDigit(normalized.tencentAppId[i])) {
            return false;
        }
    }
    if (normalized.tencentSecretId.length() > 128 || normalized.tencentSecretKey.length() > 128) {
        return false;
    }
    if (normalized.tencentVoiceType.isEmpty()) {
        normalized.tencentVoiceType = "101026";
    }
    if (normalized.tencentVoiceType.length() > 24) {
        return false;
    }
    for (size_t i = 0; i < normalized.tencentVoiceType.length(); ++i) {
        if (!isDigit(normalized.tencentVoiceType[i])) {
            return false;
        }
    }
    if (normalized.tencentSpeed < -2.0f || normalized.tencentSpeed > 6.0f) {
        return false;
    }
    if (normalized.tencentVolume < -10.0f || normalized.tencentVolume > 10.0f) {
        return false;
    }

    Preferences preferences;
    if (!preferences.begin(kNamespace, false)) {
        return false;
    }

    preferences.putString(kTtsProvider, normalized.provider);
    preferences.putBool(kTtsFallback, normalized.fallbackEnabled);
    preferences.putString(kTtsTencentAppId, normalized.tencentAppId);
    preferences.putString(kTtsTencentSecretId, normalized.tencentSecretId);
    preferences.putString(kTtsTencentSecretKey, normalized.tencentSecretKey);
    preferences.putString(kTtsTencentVoiceType, normalized.tencentVoiceType);
    preferences.putInt(kTtsTencentSampleRate, normalized.tencentSampleRate);
    preferences.putString(kTtsTencentCodec, normalized.tencentCodec);
    preferences.putFloat(kTtsTencentSpeed, normalized.tencentSpeed);
    preferences.putFloat(kTtsTencentVolume, normalized.tencentVolume);
    preferences.end();
    return true;
}
