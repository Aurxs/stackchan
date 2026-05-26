#pragma once

#include <Arduino.h>

struct MotorStatus {
    float panDegrees  = 0.0f;
    float tiltDegrees = 45.0f;
    bool moving       = false;
};

class MotionController {
public:
    static constexpr int kPanMinDegrees      = -120;
    static constexpr int kPanMaxDegrees      = 120;
    static constexpr int kTiltMinDegrees     = 5;
    static constexpr int kTiltMaxDegrees     = 85;
    static constexpr int kDefaultPanDegrees  = 0;
    static constexpr int kDefaultTiltDegrees = 45;
    static constexpr int kSpeedMin           = 50;
    static constexpr int kSpeedMax           = 600;
    static constexpr int kDefaultSpeed       = 300;

    void begin();
    void update();

    bool moveTo(int panDegrees, int tiltDegrees, int speed, String& error);
    bool startMotion(const String& motionName, String& error);
    MotorStatus status() const;
    String activeMotionName() const;

    static bool validateAngles(int panDegrees, int tiltDegrees, String& error);
    static bool validateSpeed(int speed, String& error);

private:
    struct MotionStep {
        int panDegrees;
        int tiltDegrees;
        int speed;
        uint32_t holdMs;
    };

    static constexpr size_t kMaxSteps = 6;

    MotionStep activeSteps_[kMaxSteps] = {};
    size_t activeStepCount_            = 0;
    size_t activeStepIndex_            = 0;
    uint32_t nextStepAtMs_             = 0;
    uint32_t lastMoveAtMs_             = 0;
    int targetPanDegrees_              = kDefaultPanDegrees;
    int targetTiltDegrees_             = kDefaultTiltDegrees;
    int centerPanInternalAngle_        = kDefaultPanDegrees * 10;
    int centerTiltInternalAngle_       = kDefaultTiltDegrees * 10;
    String activeMotion_;

    bool copyMotion(const String& motionName, String& error);
    bool applyStep(const MotionStep& step, String& error);
    int toInternalPanAngle(int panDegrees) const;
    int toInternalTiltAngle(int tiltDegrees) const;
};
