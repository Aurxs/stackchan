#pragma once

#include <Arduino.h>

struct LedStripState {
    const char* name = "";
    uint8_t firstIndex = 0;
    uint16_t count = 0;
    bool configured = false;
    bool enabled = false;
    uint8_t red = 255;
    uint8_t green = 255;
    uint8_t blue = 255;
    uint8_t brightness = 96;
    uint32_t updatedMs = 0;
};

class LedStripController {
public:
    static constexpr uint8_t kMaxBrightness = 255;

    void begin();
    bool setStrip(const String& target, bool hasEnabled, bool enabled, bool hasColor, uint8_t red, uint8_t green,
                  uint8_t blue, bool hasBrightness, uint8_t brightness, String& error);
    bool setPixel(const String& target, int index, uint8_t red, uint8_t green, uint8_t blue, String& error);
    LedStripState status(size_t index) const;
    size_t stripCount() const;

private:
    static constexpr size_t kStripCount = 2;

    struct StripRuntime {
        LedStripState state;
    };

    StripRuntime strips_[kStripCount] = {};

    bool applyStrip(size_t index, String& error);
    bool resolveTarget(const String& target, size_t& index, bool& all, String& error) const;
};
