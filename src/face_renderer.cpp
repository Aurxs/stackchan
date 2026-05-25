#include "face_renderer.h"

#include <M5StackChan.h>

namespace {
constexpr uint16_t kBackground = TFT_BLACK;
constexpr uint16_t kFaceColor  = TFT_WHITE;
constexpr uint16_t kAccent     = TFT_CYAN;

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
    const int16_t w = display.width();
    const int16_t h = display.height();
    const int16_t eyeY = h / 2 - 28;
    const int16_t leftX = w / 2 - 58;
    const int16_t rightX = w / 2 + 58;

    display.startWrite();
    display.fillScreen(kBackground);

    switch (currentFace_) {
    case FacePreset::Neutral:
        drawEyes(leftX, rightX, eyeY, 20, 26);
        display.drawFastHLine(w / 2 - 34, h / 2 + 46, 68, kFaceColor);
        break;
    case FacePreset::Happy:
        display.fillEllipse(leftX, eyeY, 22, 28, kFaceColor);
        display.fillEllipse(rightX, eyeY, 22, 28, kFaceColor);
        for (int i = 0; i < 4; ++i) {
            display.drawArc(w / 2, h / 2 + 20, 62 + i, 63 + i, 20, 160, kFaceColor);
        }
        break;
    case FacePreset::Sad:
        drawEyes(leftX, rightX, eyeY, 17, 24);
        for (int i = 0; i < 4; ++i) {
            display.drawArc(w / 2, h / 2 + 88, 56 + i, 57 + i, 200, 340, kFaceColor);
        }
        break;
    case FacePreset::Angry:
        display.fillEllipse(leftX, eyeY + 5, 20, 23, kFaceColor);
        display.fillEllipse(rightX, eyeY + 5, 20, 23, kFaceColor);
        display.drawLine(leftX - 32, eyeY - 32, leftX + 24, eyeY - 12, kAccent);
        display.drawLine(rightX - 24, eyeY - 12, rightX + 32, eyeY - 32, kAccent);
        display.drawFastHLine(w / 2 - 32, h / 2 + 52, 64, kFaceColor);
        break;
    case FacePreset::Sleepy:
        for (int i = 0; i < 4; ++i) {
            display.drawArc(leftX, eyeY + 16, 24 + i, 25 + i, 200, 340, kFaceColor);
            display.drawArc(rightX, eyeY + 16, 24 + i, 25 + i, 200, 340, kFaceColor);
        }
        display.drawFastHLine(w / 2 - 26, h / 2 + 48, 52, kFaceColor);
        break;
    case FacePreset::Surprised:
        drawEyes(leftX, rightX, eyeY, 21, 29);
        display.fillCircle(w / 2, h / 2 + 50, 24, kFaceColor);
        display.fillCircle(w / 2, h / 2 + 50, 13, kBackground);
        break;
    }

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

void FaceRenderer::drawEyes(int16_t cx1, int16_t cx2, int16_t cy, int16_t rx, int16_t ry)
{
    auto& display = M5StackChan.Display();
    display.fillEllipse(cx1, cy, rx, ry, kFaceColor);
    display.fillEllipse(cx2, cy, rx, ry, kFaceColor);
}
