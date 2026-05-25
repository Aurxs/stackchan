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

    void drawSimpleFace(FacePreset face);
    void drawSimpleEye(int16_t cx, int16_t cy, int16_t radius, int16_t eyelidWidth, int16_t eyelidHeight, float open,
                       FacePreset face, bool left);
    void drawSimpleMouth(int16_t cx, int16_t cy, int16_t minWidth, int16_t maxWidth, int16_t minHeight,
                         int16_t maxHeight, float open);
};
