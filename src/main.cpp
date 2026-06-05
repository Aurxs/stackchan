#include "config.h"
#include "display_status.h"
#include "face_renderer.h"
#include "http_api.h"
#include "led_strip_controller.h"
#include "llm_controller.h"
#include "motion_controller.h"
#include "tts_controller.h"
#include "wifi_manager.h"

#include <Arduino.h>
#include <M5StackChan.h>
#include <Preferences.h>

DeviceConfig deviceConfig;
StackChanWifiManager wifiManager;
MotionController motionController;
FaceRenderer faceRenderer;
DisplayStatus displayStatus;
TtsController ttsController;
LlmController llmController;
LedStripController ledStripController;
HttpApi httpApi;

namespace {
WifiRunMode lastWifiMode = WifiRunMode::Idle;
bool ipShownAfterConnect = false;
constexpr int kCalibratedYawZeroPos   = 480;
constexpr int kCalibratedPitchZeroPos = 640;

void applyServoCalibration()
{
    Preferences preferences;
    if (!preferences.begin("servo", false)) {
        Serial.println("[motion] servo preferences init failed");
        return;
    }

    preferences.putInt("zero_pos_1", kCalibratedYawZeroPos);
    preferences.putInt("zero_pos_2", kCalibratedPitchZeroPos);
    Serial.printf("[motion] servo calibration yaw=%d pitch=%d\n", kCalibratedYawZeroPos, kCalibratedPitchZeroPos);
    preferences.end();
}

void updateNetworkScreen()
{
    const auto wifi = wifiManager.snapshot();
    if (wifi.mode != lastWifiMode) {
        lastWifiMode = wifi.mode;
        if (wifi.mode == WifiRunMode::Connecting) {
            displayStatus.showConnecting(wifi.ssid);
        } else if (wifi.mode == WifiRunMode::ApSetup) {
            displayStatus.showApSetup();
            ipShownAfterConnect = false;
        }
    }

    if (wifi.connected && !ipShownAfterConnect) {
        ipShownAfterConnect = true;
        displayStatus.showTemporaryIp(5000);
    }
}
}  // namespace

void setup()
{
    Serial.begin(115200);
    delay(300);
    Serial.printf("\n[%s] firmware %s booting\n", kFirmwareName, kFirmwareVersion);

    applyServoCalibration();
    M5StackChan.begin();
    displayStatus.begin(faceRenderer, wifiManager);
    displayStatus.showBoot();

    if (!deviceConfig.begin()) {
        Serial.println("[config] preferences init failed");
    }

    faceRenderer.begin();
    motionController.begin();
    ledStripController.begin();
    ttsController.begin(deviceConfig);
    llmController.begin(deviceConfig, ttsController, displayStatus);
    wifiManager.begin(deviceConfig);
    httpApi.begin(deviceConfig, wifiManager, motionController, faceRenderer, displayStatus, ttsController,
                  llmController, ledStripController);
    updateNetworkScreen();
}

void loop()
{
    M5StackChan.update();
    wifiManager.loop();
    httpApi.loop();
    motionController.update();
    ledStripController.update();
    updateNetworkScreen();
    displayStatus.loop();

    if (M5.BtnPWR.wasClicked()) {
        displayStatus.showTemporaryIp(5000);
    }

    delay(1);
}
