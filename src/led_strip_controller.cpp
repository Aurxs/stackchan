#include "led_strip_controller.h"

#include <M5StackChan.h>

namespace {
constexpr uint8_t kStripFirstIndex[] = {0, 6};
constexpr uint16_t kStripCounts[] = {6, 6};
constexpr bool kStripReversePixelOrder[] = {false, true};
constexpr const char* kStripNames[] = {"left", "right"};
constexpr uint8_t kDefaultBrightness = 96;
constexpr uint16_t kDefaultRainbowSpeed = 20;
constexpr uint16_t kDefaultSparkleSpeed = 120;
constexpr uint16_t kDefaultBreathSpeed = 12;
constexpr uint32_t kLedFrameIntervalMs = 4;

uint8_t scaleChannel(uint8_t value, uint8_t brightness)
{
    return static_cast<uint8_t>((static_cast<uint16_t>(value) * brightness) / LedStripController::kMaxBrightness);
}

uint8_t ditherRgb565Channel(uint8_t value, uint8_t step, uint8_t phase)
{
    const uint8_t remainder = value & (step - 1U);
    if (remainder == 0U) {
        return value;
    }

    const uint8_t base = value & ~(step - 1U);
    if (base > 255U - step) {
        return base;
    }
    return (phase < remainder) ? static_cast<uint8_t>(base + step) : base;
}

uint8_t triangleWave(uint16_t phase)
{
    if (phase < 256U) {
        return static_cast<uint8_t>(phase);
    }
    return static_cast<uint8_t>(511U - phase);
}

uint8_t sqrt8(uint16_t value)
{
    uint16_t root = 0;
    uint16_t bit = 1U << 14;
    while (bit > value) {
        bit >>= 2;
    }
    while (bit != 0) {
        if (value >= root + bit) {
            value -= root + bit;
            root = (root >> 1) + bit;
        } else {
            root >>= 1;
        }
        bit >>= 2;
    }
    return static_cast<uint8_t>(root);
}

uint8_t smoothBrightness(uint16_t phase)
{
    const uint16_t level = triangleWave(phase);
    const uint8_t liftedLow = sqrt8(level * 255U);
    return static_cast<uint8_t>(((static_cast<uint16_t>(liftedLow) + (level * 3U)) + 2U) / 4U);
}

uint32_t hashLed(uint32_t cycle, size_t strip, uint16_t pixel)
{
    uint32_t value = cycle * 1103515245UL + 12345UL + static_cast<uint32_t>(strip * 97U + pixel * 313U);
    value ^= value >> 16;
    value *= 2246822519UL;
    value ^= value >> 13;
    return value;
}

void hueToRgb(uint8_t hue, uint8_t& red, uint8_t& green, uint8_t& blue)
{
    const uint8_t region = hue / 43;
    const uint8_t remainder = static_cast<uint8_t>((hue - (region * 43)) * 6);
    const uint8_t q = static_cast<uint8_t>(255 - remainder);
    switch (region) {
        case 0:
            red = 255;
            green = remainder;
            blue = 0;
            break;
        case 1:
            red = q;
            green = 255;
            blue = 0;
            break;
        case 2:
            red = 0;
            green = 255;
            blue = remainder;
            break;
        case 3:
            red = 0;
            green = q;
            blue = 255;
            break;
        case 4:
            red = remainder;
            green = 0;
            blue = 255;
            break;
        default:
            red = 255;
            green = 0;
            blue = q;
            break;
    }
}

const char* presetName(LedStripController::Preset preset)
{
    switch (preset) {
        case LedStripController::Preset::Rainbow:
            return "rainbow";
        case LedStripController::Preset::Sparkle:
            return "sparkle";
        case LedStripController::Preset::Breath:
            return "breath";
        case LedStripController::Preset::None:
        default:
            return "none";
    }
}

const char* colorModeName(LedStripController::ColorMode mode)
{
    return mode == LedStripController::ColorMode::Rainbow ? "rainbow" : "rgb";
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
        clearPreset(i);
    }

    String error;
    for (size_t i = 0; i < kStripCount; ++i) {
        applyStrip(i, error);
    }
    Serial.println("[leds] StackChan body RGB ready left=0..5 right=6..11");
}

void LedStripController::update()
{
    const uint32_t now = millis();
    bool wroteFrame = false;
    for (size_t i = 0; i < kStripCount; ++i) {
        auto& strip = strips_[i];
        if (!strip.state.enabled || strip.preset == Preset::None) {
            continue;
        }
        const uint32_t elapsedSinceFrame = now - strip.lastFrameMs;
        if (strip.lastFrameMs != 0 && elapsedSinceFrame < kLedFrameIntervalMs) {
            continue;
        }
        if (strip.lastFrameMs == 0 || elapsedSinceFrame > 1000U) {
            strip.lastFrameMs = now;
        } else {
            strip.lastFrameMs += (elapsedSinceFrame / kLedFrameIntervalMs) * kLedFrameIntervalMs;
        }
        applyPresetFrame(i, now);
        wroteFrame = true;
    }
    if (wroteFrame) {
        M5StackChan.refreshRgb();
    }
}

bool LedStripController::setStrip(const String& target, bool hasEnabled, bool enabled, bool hasColor, uint8_t red,
                                  uint8_t green, uint8_t blue, bool hasBrightness, uint8_t brightness,
                                  const char* colorName, String& error)
{
    size_t index = 0;
    bool all = false;
    if (!resolveTarget(target, index, all, error)) {
        return false;
    }

    const size_t beginIndex = all ? 0 : index;
    const size_t endIndex = all ? kStripCount : index + 1;
    for (size_t i = beginIndex; i < endIndex; ++i) {
        clearPreset(i);
        if (hasEnabled) {
            strips_[i].state.enabled = enabled;
        }
        if (hasColor) {
            strips_[i].state.red = red;
            strips_[i].state.green = green;
            strips_[i].state.blue = blue;
            strips_[i].state.colorName = colorName ? colorName : "";
            strips_[i].colorMode = ColorMode::Rgb;
        }
        if (hasBrightness) {
            strips_[i].state.brightness = brightness;
        }
        syncStateLabels(i);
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
        clearPreset(i);
        writeScaledPixel(i, static_cast<uint16_t>(index), red, green, blue, state.brightness);
        strips_[i].state.enabled = true;
        syncStateLabels(i);
        strips_[i].state.updatedMs = millis();
    }
    M5StackChan.refreshRgb();
    return true;
}

bool LedStripController::setPreset(const String& target, const String& preset, bool hasEnabled, bool enabled,
                                   bool hasColor, bool colorRainbow, uint8_t red, uint8_t green, uint8_t blue,
                                   const char* colorName, bool hasBrightness, uint8_t brightness, bool hasSpeed,
                                   uint16_t speed, String& error)
{
    size_t index = 0;
    bool all = false;
    if (!resolveTarget(target, index, all, error)) {
        return false;
    }

    String normalized = preset;
    normalized.trim();
    normalized.toLowerCase();

    Preset nextPreset = Preset::None;
    uint16_t defaultSpeed = 0;
    if (normalized == "rainbow") {
        nextPreset = Preset::Rainbow;
        defaultSpeed = kDefaultRainbowSpeed;
        if (hasColor) {
            error = "invalid_led_preset_color";
            return false;
        }
    } else if (normalized == "sparkle") {
        nextPreset = Preset::Sparkle;
        defaultSpeed = kDefaultSparkleSpeed;
        if (!hasColor) {
            error = "missing_color";
            return false;
        }
    } else if (normalized == "breath") {
        nextPreset = Preset::Breath;
        defaultSpeed = kDefaultBreathSpeed;
        if (!hasColor) {
            error = "missing_color";
            return false;
        }
    } else {
        error = "unknown_led_preset";
        return false;
    }

    const uint16_t nextSpeed = hasSpeed ? speed : defaultSpeed;
    const size_t beginIndex = all ? 0 : index;
    const size_t endIndex = all ? kStripCount : index + 1;
    for (size_t i = beginIndex; i < endIndex; ++i) {
        auto& strip = strips_[i];
        if (hasEnabled && !enabled) {
            clearPreset(i);
            strip.state.enabled = false;
            if (hasColor && !colorRainbow) {
                strip.state.red = red;
                strip.state.green = green;
                strip.state.blue = blue;
                strip.state.colorName = colorName ? colorName : "";
            }
            if (hasBrightness) {
                strip.state.brightness = brightness;
            }
            strip.state.updatedMs = millis();
            syncStateLabels(i);
            if (!applyStrip(i, error)) {
                return false;
            }
            continue;
        }
        strip.preset = nextPreset;
        strip.colorMode = colorRainbow ? ColorMode::Rainbow : ColorMode::Rgb;
        strip.state.enabled = hasEnabled ? enabled : true;
        strip.state.speed = nextSpeed;
        if (hasColor && !colorRainbow) {
            strip.state.red = red;
            strip.state.green = green;
            strip.state.blue = blue;
            strip.state.colorName = colorName ? colorName : "";
        } else if (colorRainbow) {
            strip.state.colorName = "";
        }
        if (hasBrightness) {
            strip.state.brightness = brightness;
        }
        strip.presetStartedMs = millis();
        strip.lastFrameMs = 0;
        strip.state.updatedMs = strip.presetStartedMs;
        syncStateLabels(i);
    }

    update();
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

void LedStripController::clearPreset(size_t index)
{
    if (index >= kStripCount) {
        return;
    }
    strips_[index].preset = Preset::None;
    strips_[index].colorMode = ColorMode::Rgb;
    strips_[index].state.speed = 0;
    syncStateLabels(index);
}

void LedStripController::syncStateLabels(size_t index)
{
    if (index >= kStripCount) {
        return;
    }
    strips_[index].state.preset = presetName(strips_[index].preset);
    strips_[index].state.colorMode = colorModeName(strips_[index].colorMode);
    if (strips_[index].colorMode == ColorMode::Rainbow) {
        strips_[index].state.colorName = "";
    }
    if (strips_[index].preset == Preset::None) {
        strips_[index].state.speed = 0;
    }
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
        M5StackChan.setRgbColor(physicalLedIndex(index, i), red, green, blue);
    }
    M5StackChan.refreshRgb();
    return true;
}

void LedStripController::applyPresetFrame(size_t index, uint32_t now)
{
    auto& strip = strips_[index];
    const auto& state = strip.state;
    if (state.speed == 0) {
        return;
    }

    const uint32_t periodMs = 60000UL / state.speed;
    const uint32_t elapsed = now - strip.presetStartedMs;
    const uint32_t cycle = periodMs == 0 ? 0 : elapsed / periodMs;
    const uint32_t cycleElapsed = periodMs == 0 ? 0 : elapsed % periodMs;
    const uint8_t phase8 = periodMs == 0 ? 0 : static_cast<uint8_t>((cycleElapsed * 256UL) / periodMs);
    const uint16_t phase512 = periodMs == 0 ? 0 : static_cast<uint16_t>((cycleElapsed * 512UL) / periodMs);
    const uint16_t sparklePixel =
        state.count == 0 ? 0 : static_cast<uint16_t>(hashLed(cycle, index, state.count) % state.count);

    for (uint16_t pixel = 0; pixel < state.count; ++pixel) {
        uint8_t red = state.red;
        uint8_t green = state.green;
        uint8_t blue = state.blue;
        uint8_t frameBrightness = state.brightness;

        if (strip.preset == Preset::Rainbow) {
            const uint8_t hue = static_cast<uint8_t>(phase8 + ((pixel * 255U) / state.count));
            hueToRgb(hue, red, green, blue);
        } else if (strip.preset == Preset::Sparkle) {
            const bool active = pixel == sparklePixel || (hashLed(cycle, index, pixel) % 4U) == 0U;
            frameBrightness = active ? scaleChannel(state.brightness, triangleWave(phase512)) : 0;
            if (strip.colorMode == ColorMode::Rainbow) {
                const uint8_t hue = static_cast<uint8_t>((cycle * 23U + pixel * 31U) & 0xffU);
                hueToRgb(hue, red, green, blue);
            }
        } else if (strip.preset == Preset::Breath) {
            frameBrightness = scaleChannel(state.brightness, smoothBrightness(phase512));
            if (strip.colorMode == ColorMode::Rainbow) {
                const uint8_t hue = phase8;
                hueToRgb(hue, red, green, blue);
            }
        }

        writeDitheredPixel(index, pixel, red, green, blue, frameBrightness, now / kLedFrameIntervalMs);
    }
}

void LedStripController::writeScaledPixel(size_t stripIndex, uint16_t pixelIndex, uint8_t red, uint8_t green,
                                          uint8_t blue, uint8_t brightness)
{
    M5StackChan.setRgbColor(physicalLedIndex(stripIndex, pixelIndex), scaleChannel(red, brightness),
                            scaleChannel(green, brightness), scaleChannel(blue, brightness));
}

void LedStripController::writeDitheredPixel(size_t stripIndex, uint16_t pixelIndex, uint8_t red, uint8_t green,
                                            uint8_t blue, uint8_t brightness, uint32_t frameSeed)
{
    const uint8_t scaledRed = scaleChannel(red, brightness);
    const uint8_t scaledGreen = scaleChannel(green, brightness);
    const uint8_t scaledBlue = scaleChannel(blue, brightness);
    const uint8_t seed = static_cast<uint8_t>(frameSeed + (stripIndex * 5U) + (pixelIndex * 3U));
    M5StackChan.setRgbColor(physicalLedIndex(stripIndex, pixelIndex),
                            ditherRgb565Channel(scaledRed, 8, seed & 0x07U),
                            ditherRgb565Channel(scaledGreen, 4, (seed >> 1) & 0x03U),
                            ditherRgb565Channel(scaledBlue, 8, (seed + 5U) & 0x07U));
}

uint16_t LedStripController::physicalLedIndex(size_t stripIndex, uint16_t logicalPixelIndex) const
{
    const auto& state = strips_[stripIndex].state;
    const uint16_t physicalOffset =
        kStripReversePixelOrder[stripIndex] ? state.count - 1U - logicalPixelIndex : logicalPixelIndex;
    return state.firstIndex + physicalOffset;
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
