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
    const char* preset = "none";
    uint16_t speed = 0;
    const char* colorName = "";
    const char* colorMode = "rgb";
    uint32_t updatedMs = 0;
};

class LedStripController {
public:
    static constexpr uint8_t kMaxBrightness = 255;
    static constexpr uint16_t kMinPresetSpeed = 1;
    static constexpr uint16_t kMaxPresetSpeed = 600;

    enum class Preset : uint8_t {
        None,
        Rainbow,
        Sparkle,
        Breath,
    };

    enum class ColorMode : uint8_t {
        Rgb,
        Rainbow,
    };

    void begin();
    void update();
    bool setStrip(const String& target, bool hasEnabled, bool enabled, bool hasColor, uint8_t red, uint8_t green,
                  uint8_t blue, bool hasBrightness, uint8_t brightness, const char* colorName, String& error);
    bool setPixel(const String& target, int index, uint8_t red, uint8_t green, uint8_t blue, String& error);
    bool setPreset(const String& target, const String& preset, bool hasEnabled, bool enabled, bool hasColor,
                   bool colorRainbow, uint8_t red, uint8_t green, uint8_t blue, const char* colorName,
                   bool hasBrightness, uint8_t brightness, bool hasSpeed, uint16_t speed, String& error);
    LedStripState status(size_t index) const;
    size_t stripCount() const;

private:
    static constexpr size_t kStripCount = 2;

    struct StripRuntime {
        LedStripState state;
        Preset preset = Preset::None;
        ColorMode colorMode = ColorMode::Rgb;
        uint32_t presetStartedMs = 0;
        uint32_t lastFrameMs = 0;
    };

    StripRuntime strips_[kStripCount] = {};

    bool applyStrip(size_t index, String& error);
    void clearPreset(size_t index);
    void syncStateLabels(size_t index);
    void applyPresetFrame(size_t index, uint32_t now);
    void writeScaledPixel(size_t stripIndex, uint16_t pixelIndex, uint8_t red, uint8_t green, uint8_t blue,
                          uint8_t brightness);
    void writeDitheredPixel(size_t stripIndex, uint16_t pixelIndex, uint8_t red, uint8_t green, uint8_t blue,
                            uint8_t brightness, uint32_t frameSeed);
    uint16_t physicalLedIndex(size_t stripIndex, uint16_t logicalPixelIndex) const;
    bool resolveTarget(const String& target, size_t& index, bool& all, String& error) const;
};
