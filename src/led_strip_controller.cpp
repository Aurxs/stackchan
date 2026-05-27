#include "led_strip_controller.h"

#include <M5StackChan.h>

namespace {
constexpr uint8_t kStripFirstIndex[] = {0, 6};
constexpr uint16_t kStripCounts[] = {6, 6};
constexpr const char* kStripNames[] = {"left", "right"};
constexpr uint8_t kDefaultBrightness = 96;

uint8_t scaleChannel(uint8_t value, uint8_t brightness)
{
    return static_cast<uint8_t>((static_cast<uint16_t>(value) * brightness) / LedStripController::kMaxBrightness);
}
}  // namespace

void LedStripController::begin()
{
    for (size_t i = 0; i < kStripCount; ++i) {
        strips_[i].state.name = kStripNames[i];
        strips_[i].state.firstIndex = kStripFirstIndex[i];
        strips_[i].state.count = kStripCounts[i];
        strips_[i].state.configured = true;
        strips_[i].state.enabled = false;
        strips_[i].state.brightness = kDefaultBrightness;
        strips_[i].state.updatedMs = millis();
    }

    String error;
    for (size_t i = 0; i < kStripCount; ++i) {
        applyStrip(i, error);
    }
    Serial.println("[leds] StackChan body RGB ready left=0..5 right=6..11");
}

bool LedStripController::setStrip(const String& target, bool hasEnabled, bool enabled, bool hasColor, uint8_t red,
                                  uint8_t green, uint8_t blue, bool hasBrightness, uint8_t brightness, String& error)
{
    size_t index = 0;
    bool all = false;
    if (!resolveTarget(target, index, all, error)) {
        return false;
    }

    const size_t beginIndex = all ? 0 : index;
    const size_t endIndex = all ? kStripCount : index + 1;
    for (size_t i = beginIndex; i < endIndex; ++i) {
        if (hasEnabled) {
            strips_[i].state.enabled = enabled;
        }
        if (hasColor) {
            strips_[i].state.red = red;
            strips_[i].state.green = green;
            strips_[i].state.blue = blue;
        }
        if (hasBrightness) {
            strips_[i].state.brightness = brightness;
        }
        strips_[i].state.updatedMs = millis();
        if (!applyStrip(i, error)) {
            return false;
        }
    }

    return true;
}

bool LedStripController::setPixel(const String& target, int index, uint8_t red, uint8_t green, uint8_t blue,
                                  String& error)
{
    size_t stripIndex = 0;
    bool all = false;
    if (!resolveTarget(target, stripIndex, all, error)) {
        return false;
    }
    if (index < 0) {
        error = "invalid_led_index";
        return false;
    }

    const size_t beginIndex = all ? 0 : stripIndex;
    const size_t endIndex = all ? kStripCount : stripIndex + 1;
    for (size_t i = beginIndex; i < endIndex; ++i) {
        if (index >= strips_[i].state.count) {
            error = "invalid_led_index";
            return false;
        }
    }

    for (size_t i = beginIndex; i < endIndex; ++i) {
        const auto& state = strips_[i].state;
        M5StackChan.setRgbColor(strips_[i].state.firstIndex + index, scaleChannel(red, state.brightness),
                                scaleChannel(green, state.brightness), scaleChannel(blue, state.brightness));
        strips_[i].state.enabled = true;
        strips_[i].state.updatedMs = millis();
    }
    M5StackChan.refreshRgb();
    return true;
}

LedStripState LedStripController::status(size_t index) const
{
    if (index >= kStripCount) {
        return {};
    }
    return strips_[index].state;
}

size_t LedStripController::stripCount() const
{
    return kStripCount;
}

bool LedStripController::applyStrip(size_t index, String& error)
{
    if (index >= kStripCount) {
        error = "unknown_led_strip";
        return false;
    }

    const auto& state = strips_[index].state;
    const uint8_t red = state.enabled ? scaleChannel(state.red, state.brightness) : 0;
    const uint8_t green = state.enabled ? scaleChannel(state.green, state.brightness) : 0;
    const uint8_t blue = state.enabled ? scaleChannel(state.blue, state.brightness) : 0;
    for (uint16_t i = 0; i < state.count; ++i) {
        M5StackChan.setRgbColor(strips_[index].state.firstIndex + i, red, green, blue);
    }
    M5StackChan.refreshRgb();
    return true;
}

bool LedStripController::resolveTarget(const String& target, size_t& index, bool& all, String& error) const
{
    String normalized = target;
    normalized.trim();
    normalized.toLowerCase();
    if (normalized.isEmpty() || normalized == "all") {
        all = true;
        return true;
    }
    for (size_t i = 0; i < kStripCount; ++i) {
        if (normalized == strips_[i].state.name || normalized == String(i)) {
            index = i;
            all = false;
            return true;
        }
    }
    error = "unknown_led_strip";
    return false;
}
