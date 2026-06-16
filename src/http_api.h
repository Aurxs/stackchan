#pragma once

#include "config.h"
#include "display_status.h"
#include "face_renderer.h"
#include "led_strip_controller.h"
#include "llm_controller.h"
#include "motion_controller.h"
#include "tts_controller.h"
#include "wifi_manager.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <WebServer.h>

class HttpApi {
public:
    void begin(DeviceConfig& config, StackChanWifiManager& wifiManager, MotionController& motionController,
               FaceRenderer& faceRenderer, DisplayStatus& displayStatus, TtsController& ttsController,
               LlmController& llmController, LedStripController& ledStripController);
    void loop();

private:
    WebServer server_{80};
    DeviceConfig* config_                    = nullptr;
    StackChanWifiManager* wifiManager_       = nullptr;
    MotionController* motionController_      = nullptr;
    FaceRenderer* faceRenderer_              = nullptr;
    DisplayStatus* displayStatus_            = nullptr;
    TtsController* ttsController_             = nullptr;
    LlmController* llmController_             = nullptr;
    LedStripController* ledStripController_   = nullptr;

    void registerRoutes();
    void handleStatus();
    void handleFace();
    void handleMotor();
    void handleMotion();
    void handleTtsConfig();
    void handleSaveTtsConfig();
    void handleTtsStatus();
    void handleTts();
    void handleTtsStop();
    void handleTtsMute();
    void handleLlmConfig();
    void handleSaveLlmConfig();
    void handleChatStatus();
    void handleChat();
    void handleChatStop();
    void handleLedStatus();
    void handleLeds(bool requirePreset = false);
    void handleWifi();
    void handleRoot();
    void handleOptions();
    void handleNotFound();

    bool parseJsonBody(JsonDocument& doc, String& error);
    bool parseRgbColor(JsonDocument& body, bool allowRainbow, uint8_t& red, uint8_t& green, uint8_t& blue,
                       bool& colorRainbow, const char*& colorName, String& error);
    void writeLedStatus(JsonDocument& doc);
    void sendJson(JsonDocument& doc, int status = 200);
    void sendError(int status, const String& code, const String& message);
};
