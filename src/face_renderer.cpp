#include "face_renderer.h"

#include <M5StackChan.h>

namespace {
constexpr uint16_t kBackground = TFT_BLACK;
constexpr uint16_t kFaceColor  = TFT_WHITE;

int16_t scaleX(int16_t value, int16_t width)
{
    return static_cast<int16_t>((static_cast<int32_t>(value) * width + 160) / 320);
}

int16_t scaleY(int16_t value, int16_t height)
{
    return static_cast<int16_t>((static_cast<int32_t>(value) * height + 120) / 240);
}

int16_t scaleMin(int16_t value, int16_t width, int16_t height)
{
    const int16_t scaledX = scaleX(value, width);
    const int16_t scaledY = scaleY(value, height);
    return scaledX < scaledY ? scaledX : scaledY;
}

int16_t clampMin(int16_t value, int16_t minimum)
{
    return value < minimum ? minimum : value;
}

String normalizeName(const String& input)
{
    String name = input;
    name.trim();
    name.toLowerCase();
    return name;
}
}  // namespace

void FaceRenderer::begin()
{
    draw();
}

bool FaceRenderer::setFace(const String& name)
{
    FacePreset parsed;
    if (!parseFace(name, parsed)) {
        return false;
    }

    currentFace_ = parsed;
    return true;
}

void FaceRenderer::draw()
{
    auto& display = M5StackChan.Display();

    display.startWrite();
    display.fillScreen(kBackground);
    drawSimpleFace(currentFace_);
    display.endWrite();
}

bool FaceRenderer::parseFace(const String& name, FacePreset& face)
{
    const String normalized = normalizeName(name);
    if (normalized == "neutral") {
        face = FacePreset::Neutral;
    } else if (normalized == "happy") {
        face = FacePreset::Happy;
    } else if (normalized == "sad") {
        face = FacePreset::Sad;
    } else if (normalized == "angry") {
        face = FacePreset::Angry;
    } else if (normalized == "sleepy") {
        face = FacePreset::Sleepy;
    } else if (normalized == "surprised") {
        face = FacePreset::Surprised;
    } else {
        return false;
    }
    return true;
}

String FaceRenderer::toName(FacePreset face)
{
    switch (face) {
    case FacePreset::Neutral:
        return "neutral";
    case FacePreset::Happy:
        return "happy";
    case FacePreset::Sad:
        return "sad";
    case FacePreset::Angry:
        return "angry";
    case FacePreset::Sleepy:
        return "sleepy";
    case FacePreset::Surprised:
        return "surprised";
    }
    return "neutral";
}

String FaceRenderer::currentName() const
{
    return toName(currentFace_);
}

void FaceRenderer::drawSimpleFace(FacePreset face)
{
    auto& display      = M5StackChan.Display();
    const int16_t w    = display.width();
    const int16_t h    = display.height();
    const int16_t eyeR = clampMin(scaleMin(8, w, h), 3);
    const int16_t lidW = clampMin(scaleMin(24, w, h), eyeR * 2);
    const int16_t lidH = clampMin(scaleMin(24, w, h), eyeR * 2);

    float eyeOpen  = 1.0f;
    float mouthOpen = 0.0f;
    switch (face) {
    case FacePreset::Neutral:
        break;
    case FacePreset::Happy:
        mouthOpen = 0.15f;
        break;
    case FacePreset::Sad:
        eyeOpen = 0.9f;
        break;
    case FacePreset::Angry:
        eyeOpen = 0.85f;
        break;
    case FacePreset::Sleepy:
        eyeOpen = 0.55f;
        break;
    case FacePreset::Surprised:
        mouthOpen = 0.75f;
        break;
    }

    drawSimpleEye(scaleX(90, w), scaleY(93, h), eyeR, lidW, lidH, eyeOpen, face, true);
    drawSimpleEye(scaleX(230, w), scaleY(96, h), eyeR, lidW, lidH, eyeOpen, face, false);
    drawSimpleMouth(scaleX(160, w), scaleY(148, h), scaleX(50, w), scaleX(90, w), clampMin(scaleY(8, h), 2),
                    clampMin(scaleY(58, h), 8), mouthOpen);
}

void FaceRenderer::drawSimpleEye(int16_t cx, int16_t cy, int16_t radius, int16_t eyelidWidth, int16_t eyelidHeight,
                                 float open, FacePreset face, bool left)
{
    auto& display = M5StackChan.Display();
    display.fillCircle(cx, cy, radius, kFaceColor);

    const int16_t x       = cx - eyelidWidth / 2;
    const int16_t y       = cy - eyelidHeight / 2;
    const int16_t closedH = static_cast<int16_t>(eyelidHeight * (1.0f - open));

    switch (face) {
    case FacePreset::Happy:
        if (closedH > 0) {
            display.fillRect(x, y, eyelidWidth, static_cast<int16_t>(closedH * 0.6f), kBackground);
        }
        display.fillRect(x, y + static_cast<int16_t>(eyelidHeight * 0.6f), eyelidWidth,
                         eyelidHeight - static_cast<int16_t>(eyelidHeight * 0.6f), kBackground);
        break;
    case FacePreset::Sleepy:
        display.fillRect(x, y, eyelidWidth, static_cast<int16_t>(eyelidHeight * 0.5f + closedH * 0.5f),
                         kBackground);
        break;
    case FacePreset::Angry:
    case FacePreset::Sad: {
        int16_t h1 = y + (eyelidHeight + closedH) / 2;
        int16_t h2 = y + closedH;
        if (left) {
            const int16_t tmp = h1;
            h1                = h2;
            h2                = tmp;
        }
        if (face == FacePreset::Sad) {
            const int16_t tmp = h1;
            h1                = h2;
            h2                = tmp;
        }
        display.fillTriangle(x, y, x, h1, x + eyelidWidth, h2, kBackground);
        display.fillTriangle(x, y, x + eyelidWidth, h2, x + eyelidWidth, y, kBackground);
        break;
    }
    default:
        if (closedH > 0) {
            display.fillRect(x, y, eyelidWidth, closedH, kBackground);
        }
        break;
    }
}

void FaceRenderer::drawSimpleMouth(int16_t cx, int16_t cy, int16_t minWidth, int16_t maxWidth, int16_t minHeight,
                                   int16_t maxHeight, float open)
{
    auto& display = M5StackChan.Display();
    const int16_t height =
        minHeight + static_cast<int16_t>((maxHeight - minHeight) * open);
    const int16_t width =
        minWidth + static_cast<int16_t>((maxWidth - minWidth) * (1.0f - open));
    const int16_t radius = height / 2;

    display.fillRoundRect(cx - width / 2, cy - height / 2, width, height, radius, kFaceColor);
}
