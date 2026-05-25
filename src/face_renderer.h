#pragma once

#include <Arduino.h>

enum class FacePreset {
    Neutral,
    Happy,
    Sad,
    Angry,
    Sleepy,
    Surprised,
};

class FaceRenderer {
public:
    void begin();
    bool setFace(const String& name);
    void draw();
    FacePreset current() const { return currentFace_; }
    String currentName() const;

    static bool parseFace(const String& name, FacePreset& face);
    static String toName(FacePreset face);

private:
    FacePreset currentFace_ = FacePreset::Neutral;

    void drawEyes(int16_t cx1, int16_t cx2, int16_t cy, int16_t rx, int16_t ry);
    void drawMouth(int16_t centerX, int16_t y);
};
