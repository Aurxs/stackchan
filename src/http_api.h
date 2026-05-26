#pragma once

#include "config.h"
#include "display_status.h"
#include "face_renderer.h"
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
               LlmController& llmController);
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

    void registerRoutes();
    void handleStatus();
    void handleFace();
    void handleMotor();
    void handleMotion();
    void handleTtsStatus();
    void handleTts();
    void handleTtsStop();
    void handleLlmConfig();
    void handleSaveLlmConfig();
    void handleChatStatus();
    void handleChat();
    void handleChatStop();
    void handleWifi();
    void handleRoot();
    void handleOptions();
    void handleNotFound();

    bool parseJsonBody(JsonDocument& doc, String& error);
    void sendJson(JsonDocument& doc, int status = 200);
    void sendError(int status, const String& code, const String& message);
};
