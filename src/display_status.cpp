#include "display_status.h"

#include <M5StackChan.h>

void DisplayStatus::begin(FaceRenderer& faceRenderer, StackChanWifiManager& wifiManager)
{
    faceRenderer_ = &faceRenderer;
    wifiManager_  = &wifiManager;
    showBoot();
}

void DisplayStatus::loop()
{
    if ((mode_ == ScreenMode::TemporaryIp || mode_ == ScreenMode::TemporaryMessage) && millis() > temporaryUntilMs_) {
        if (returnMode_ == ScreenMode::Face) {
            showFace();
        } else if (returnMode_ == ScreenMode::ApSetup) {
            showApSetup();
        }
    }
}

void DisplayStatus::showBoot()
{
    mode_ = ScreenMode::Boot;
    drawTitleBody("StackChan", "Booting firmware...", TFT_GREENYELLOW);
}

void DisplayStatus::showConnecting(const String& ssid)
{
    mode_ = ScreenMode::Connecting;
    drawTitleBody("Connecting WiFi", ssid, TFT_YELLOW);
}

void DisplayStatus::showApSetup()
{
    mode_       = ScreenMode::ApSetup;
    returnMode_ = ScreenMode::ApSetup;
    const auto status = wifiManager_->snapshot();
    String body = "SSID: " + status.apSsid + "\nOpen: http://" + status.apIp;
    drawTitleBody("Setup Mode", body, TFT_ORANGE);
}

void DisplayStatus::showTemporaryIp(uint32_t durationMs)
{
    returnMode_         = wifiManager_ && wifiManager_->isApMode() ? ScreenMode::ApSetup : ScreenMode::Face;
    mode_               = ScreenMode::TemporaryIp;
    temporaryUntilMs_   = millis() + durationMs;
    drawIpPage();
}

void DisplayStatus::showFace()
{
    mode_       = ScreenMode::Face;
    returnMode_ = ScreenMode::Face;
    if (faceRenderer_) {
        faceRenderer_->draw();
    }
}

void DisplayStatus::showMessage(const String& title, const String& body, uint32_t durationMs)
{
    returnMode_       = wifiManager_ && wifiManager_->isApMode() ? ScreenMode::ApSetup : ScreenMode::Face;
    mode_             = ScreenMode::TemporaryMessage;
    temporaryTitle_   = title;
    temporaryBody_    = body;
    temporaryUntilMs_ = millis() + durationMs;
    drawTitleBody(title, body, TFT_CYAN);
}

void DisplayStatus::drawTitleBody(const String& title, const String& body, uint16_t accent)
{
    auto& display = M5StackChan.Display();
    display.startWrite();
    display.fillScreen(TFT_BLACK);
    display.setTextDatum(top_left);
    display.setTextSize(2);
    display.setTextColor(accent, TFT_BLACK);
    display.drawString(title, 14, 18);
    display.drawFastHLine(14, 48, display.width() - 28, accent);
    display.setTextSize(1);
    display.setTextColor(TFT_WHITE, TFT_BLACK);

    int16_t y = 68;
    int start = 0;
    while (start < body.length()) {
        int end = body.indexOf('\n', start);
        if (end < 0) {
            end = body.length();
        }
        display.drawString(body.substring(start, end), 14, y);
        y += 22;
        start = end + 1;
    }
    display.endWrite();
}

void DisplayStatus::drawIpPage()
{
    if (!wifiManager_) {
        drawTitleBody("Network", "WiFi manager is not ready", TFT_RED);
        return;
    }

    const auto status = wifiManager_->snapshot();
    if (status.connected) {
        drawTitleBody("Network Ready", "SSID: " + status.ssid + "\nIP: " + status.ip + "\nAPI: http://" + status.ip +
                                           "/api/status",
                      TFT_GREEN);
    } else if (status.mode == WifiRunMode::ApSetup) {
        drawTitleBody("Setup Mode", "SSID: " + status.apSsid + "\nOpen: http://" + status.apIp, TFT_ORANGE);
    } else {
        drawTitleBody("Network", "Connecting to:\n" + status.ssid, TFT_YELLOW);
    }
}
