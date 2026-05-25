#include "http_api.h"

#include <ArduinoJson.h>

void HttpApi::begin(DeviceConfig& config, StackChanWifiManager& wifiManager, MotionController& motionController,
                    FaceRenderer& faceRenderer, DisplayStatus& displayStatus)
{
    config_           = &config;
    wifiManager_      = &wifiManager;
    motionController_ = &motionController;
    faceRenderer_     = &faceRenderer;
    displayStatus_    = &displayStatus;
    registerRoutes();
    server_.begin();
    Serial.println("[http] server started on port 80");
}

void HttpApi::loop()
{
    server_.handleClient();
}

void HttpApi::registerRoutes()
{
    server_.on("/", HTTP_GET, [this]() { handleRoot(); });
    server_.on("/api/status", HTTP_GET, [this]() { handleStatus(); });
    server_.on("/api/face", HTTP_POST, [this]() { handleFace(); });
    server_.on("/api/motor", HTTP_POST, [this]() { handleMotor(); });
    server_.on("/api/motion", HTTP_POST, [this]() { handleMotion(); });
    server_.on("/api/wifi", HTTP_POST, [this]() { handleWifi(); });
    server_.onNotFound([this]() { handleNotFound(); });
}

void HttpApi::handleStatus()
{
    JsonDocument doc;
    const auto wifi = wifiManager_->snapshot();
    const auto motor = motionController_->status();

    doc["firmware"]["name"]       = kFirmwareName;
    doc["firmware"]["version"]    = kFirmwareVersion;
    doc["firmware"]["uptime_ms"]  = millis();
    doc["wifi"]["mode"]           = wifiManager_->modeName();
    doc["wifi"]["connected"]      = wifi.connected;
    doc["wifi"]["ssid"]           = wifi.ssid;
    doc["wifi"]["ip"]             = wifi.ip;
    doc["wifi"]["rssi"]           = wifi.rssi;
    doc["wifi"]["setup_ap_ssid"]  = wifi.apSsid;
    doc["wifi"]["setup_ap_ip"]    = wifi.apIp;
    doc["face"]["current"]        = faceRenderer_->currentName();
    doc["motor"]["pan"]           = motor.panDegrees;
    doc["motor"]["tilt"]          = motor.tiltDegrees;
    doc["motor"]["moving"]        = motor.moving;
    doc["motor"]["active_motion"] = motionController_->activeMotionName();

    sendJson(doc);
}

void HttpApi::handleFace()
{
    JsonDocument body;
    if (!parseJsonBody(body)) {
        sendError(400, "invalid_json", "Request body must be JSON");
        return;
    }

    const String face = body["face"] | "";
    if (!faceRenderer_->setFace(face)) {
        sendError(400, "unknown_face", "Face must be neutral, happy, sad, angry, sleepy, or surprised");
        return;
    }

    displayStatus_->showFace();
    JsonDocument response;
    response["ok"]              = true;
    response["face"]["current"] = faceRenderer_->currentName();
    sendJson(response);
}

void HttpApi::handleMotor()
{
    JsonDocument body;
    if (!parseJsonBody(body)) {
        sendError(400, "invalid_json", "Request body must be JSON");
        return;
    }

    if (!body["pan"].is<int>() || !body["tilt"].is<int>()) {
        sendError(400, "missing_angle", "pan and tilt are required integer degrees");
        return;
    }

    const int pan = body["pan"];
    const int tilt = body["tilt"];
    const int speed = body["speed"] | MotionController::kDefaultSpeed;
    String error;
    if (!motionController_->moveTo(pan, tilt, speed, error)) {
        sendError(error == "rate_limited" || error == "motion_busy" ? 429 : 400, error, "Motor command rejected");
        return;
    }

    JsonDocument response;
    const auto motor = motionController_->status();
    response["ok"]            = true;
    response["motor"]["pan"]  = motor.panDegrees;
    response["motor"]["tilt"] = motor.tiltDegrees;
    response["motor"]["speed"] = speed;
    sendJson(response);
}

void HttpApi::handleMotion()
{
    JsonDocument body;
    if (!parseJsonBody(body)) {
        sendError(400, "invalid_json", "Request body must be JSON");
        return;
    }

    const String motion = body["motion"] | "";
    String error;
    if (!motionController_->startMotion(motion, error)) {
        sendError(error == "motion_busy" ? 429 : 400, error, "Motion command rejected");
        return;
    }

    JsonDocument response;
    response["ok"]     = true;
    response["motion"] = motionController_->activeMotionName();
    sendJson(response);
}

void HttpApi::handleWifi()
{
    String ssid;
    String password;

    if (server_.hasArg("ssid")) {
        ssid     = server_.arg("ssid");
        password = server_.arg("password");
    } else {
        JsonDocument body;
        if (!parseJsonBody(body)) {
            sendError(400, "invalid_json", "Request body must be JSON or form data");
            return;
        }
        ssid     = body["ssid"] | "";
        password = body["password"] | "";
    }

    String error;
    if (!wifiManager_->saveAndReconnect(ssid, password, error)) {
        sendError(400, error, "WiFi credentials were not accepted");
        return;
    }

    displayStatus_->showConnecting(ssid);

    if (server_.hasArg("ssid")) {
        server_.send(200, "text/html",
                     "<!doctype html><html><head><meta charset='utf-8'><meta name='viewport' "
                     "content='width=device-width,initial-scale=1'><title>StackChan WiFi</title></head><body><h1>WiFi "
                     "saved</h1><p>StackChan is reconnecting. Watch the device screen for the IP address.</p></body></html>");
        return;
    }

    JsonDocument response;
    response["ok"]           = true;
    response["wifi"]["ssid"] = ssid;
    response["wifi"]["mode"] = wifiManager_->modeName();
    sendJson(response);
}

void HttpApi::handleRoot()
{
    const auto wifi = wifiManager_->snapshot();
    String html =
        "<!doctype html><html><head><meta charset='utf-8'><meta name='viewport' "
        "content='width=device-width,initial-scale=1'><title>StackChan Setup</title>"
        "<style>body{font-family:-apple-system,BlinkMacSystemFont,Segoe UI,sans-serif;margin:28px;line-height:1.4}"
        "input,button{font-size:16px;padding:10px;margin:6px 0;width:100%;box-sizing:border-box}"
        "button{background:#0b74de;color:white;border:0;border-radius:6px}</style></head><body>";
    html += "<h1>StackChan WiFi Setup</h1>";
    if (wifi.connected) {
        html += "<p>Connected to <b>" + wifi.ssid + "</b><br>IP: <b>" + wifi.ip + "</b></p>";
    } else {
        html += "<p>Connect StackChan to your WiFi network.</p>";
    }
    html +=
        "<form method='post' action='/api/wifi'><label>SSID</label><input name='ssid' maxlength='32' required>"
        "<label>Password</label><input name='password' type='password' maxlength='64'>"
        "<button type='submit'>Save WiFi</button></form><p><a href='/api/status'>View JSON status</a></p></body></html>";
    server_.send(200, "text/html", html);
}

void HttpApi::handleNotFound()
{
    if (server_.uri().startsWith("/api/")) {
        sendError(404, "not_found", "API route not found");
        return;
    }
    handleRoot();
}

bool HttpApi::parseJsonBody(JsonDocument& doc)
{
    const String body = server_.arg("plain");
    if (body.isEmpty()) {
        return false;
    }
    return deserializeJson(doc, body) == DeserializationError::Ok;
}

void HttpApi::sendJson(JsonDocument& doc, int status)
{
    String body;
    serializeJson(doc, body);
    server_.send(status, "application/json", body);
}

void HttpApi::sendError(int status, const String& code, const String& message)
{
    JsonDocument doc;
    doc["ok"]      = false;
    doc["error"]   = code;
    doc["message"] = message;
    sendJson(doc, status);
}
