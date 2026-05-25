#pragma once

#include "face_renderer.h"
#include "wifi_manager.h"

#include <Arduino.h>

class DisplayStatus {
public:
    void begin(FaceRenderer& faceRenderer, StackChanWifiManager& wifiManager);
    void loop();

    void showBoot();
    void showConnecting(const String& ssid);
    void showApSetup();
    void showTemporaryIp(uint32_t durationMs = 5000);
    void showFace();
    void showMessage(const String& title, const String& body, uint32_t durationMs = 2500);

private:
    enum class ScreenMode {
        Boot,
        Connecting,
        ApSetup,
        Face,
        TemporaryIp,
        TemporaryMessage,
    };

    FaceRenderer* faceRenderer_             = nullptr;
    StackChanWifiManager* wifiManager_      = nullptr;
    ScreenMode mode_                        = ScreenMode::Boot;
    ScreenMode returnMode_                  = ScreenMode::Face;
    uint32_t temporaryUntilMs_              = 0;
    String temporaryTitle_;
    String temporaryBody_;

    void drawTitleBody(const String& title, const String& body, uint16_t accent);
    void drawIpPage();
};
