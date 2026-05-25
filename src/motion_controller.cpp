#include "motion_controller.h"

#include <M5StackChan.h>

namespace {
constexpr uint32_t kMinMoveIntervalMs = 120;

int toInternalAngle(int degrees)
{
    return degrees * 10;
}

String normalizeMotion(const String& input)
{
    String value = input;
    value.trim();
    value.toLowerCase();
    return value;
}
}  // namespace

void MotionController::begin()
{
    M5StackChan.Motion.setAutoAngleSyncEnabled(true);
    String ignored;
    moveTo(kDefaultPanDegrees, kDefaultTiltDegrees, 200, ignored);
}

void MotionController::update()
{
    if (activeStepCount_ == 0 || millis() < nextStepAtMs_) {
        return;
    }

    if (activeStepIndex_ >= activeStepCount_) {
        activeStepCount_ = 0;
        activeStepIndex_ = 0;
        activeMotion_    = "";
        return;
    }

    String error;
    if (!applyStep(activeSteps_[activeStepIndex_], error)) {
        Serial.printf("[motion] stop sequence: %s\n", error.c_str());
        activeStepCount_ = 0;
        activeStepIndex_ = 0;
        activeMotion_    = "";
        return;
    }

    nextStepAtMs_ = millis() + activeSteps_[activeStepIndex_].holdMs;
    activeStepIndex_++;
}

bool MotionController::moveTo(int panDegrees, int tiltDegrees, int speed, String& error)
{
    if (activeStepCount_ > 0) {
        error = "motion_busy";
        return false;
    }

    MotionStep step{panDegrees, tiltDegrees, speed, 0};
    return applyStep(step, error);
}

bool MotionController::startMotion(const String& motionName, String& error)
{
    if (activeStepCount_ > 0) {
        error = "motion_busy";
        return false;
    }

    if (!copyMotion(motionName, error)) {
        return false;
    }

    activeStepIndex_ = 0;
    nextStepAtMs_    = millis();
    return true;
}

MotorStatus MotionController::status() const
{
    MotorStatus result;
    result.panDegrees  = targetPanDegrees_;
    result.tiltDegrees = targetTiltDegrees_;
    result.moving      = activeStepCount_ > 0 || M5StackChan.Motion.isMoving();
    return result;
}

String MotionController::activeMotionName() const
{
    return activeMotion_;
}

bool MotionController::validateAngles(int panDegrees, int tiltDegrees, String& error)
{
    if (panDegrees < kPanMinDegrees || panDegrees > kPanMaxDegrees) {
        error = "pan_out_of_range";
        return false;
    }
    if (tiltDegrees < kTiltMinDegrees || tiltDegrees > kTiltMaxDegrees) {
        error = "tilt_out_of_range";
        return false;
    }
    return true;
}

bool MotionController::validateSpeed(int speed, String& error)
{
    if (speed < kSpeedMin || speed > kSpeedMax) {
        error = "speed_out_of_range";
        return false;
    }
    return true;
}

bool MotionController::copyMotion(const String& motionName, String& error)
{
    const String normalized = normalizeMotion(motionName);
    activeStepCount_       = 0;
    activeMotion_          = normalized;

    if (normalized == "center") {
        activeSteps_[0]  = {kDefaultPanDegrees, kDefaultTiltDegrees, 250, 700};
        activeStepCount_ = 1;
    } else if (normalized == "nod") {
        activeSteps_[0]  = {targetPanDegrees_, 62, 260, 450};
        activeSteps_[1]  = {targetPanDegrees_, 28, 260, 450};
        activeSteps_[2]  = {targetPanDegrees_, 58, 260, 450};
        activeSteps_[3]  = {kDefaultPanDegrees, kDefaultTiltDegrees, 240, 700};
        activeStepCount_ = 4;
    } else if (normalized == "shake") {
        activeSteps_[0]  = {-35, targetTiltDegrees_, 280, 420};
        activeSteps_[1]  = {35, targetTiltDegrees_, 280, 420};
        activeSteps_[2]  = {-30, targetTiltDegrees_, 260, 420};
        activeSteps_[3]  = {30, targetTiltDegrees_, 260, 420};
        activeSteps_[4]  = {kDefaultPanDegrees, kDefaultTiltDegrees, 240, 700};
        activeStepCount_ = 5;
    } else {
        activeMotion_ = "";
        error         = "unknown_motion";
        return false;
    }

    return true;
}

bool MotionController::applyStep(const MotionStep& step, String& error)
{
    if (!validateAngles(step.panDegrees, step.tiltDegrees, error)) {
        return false;
    }
    if (!validateSpeed(step.speed, error)) {
        return false;
    }
    if (millis() - lastMoveAtMs_ < kMinMoveIntervalMs) {
        error = "rate_limited";
        return false;
    }

    M5StackChan.Motion.move(toInternalAngle(step.panDegrees), toInternalAngle(step.tiltDegrees), step.speed);
    targetPanDegrees_  = step.panDegrees;
    targetTiltDegrees_ = step.tiltDegrees;
    lastMoveAtMs_      = millis();
    return true;
}
