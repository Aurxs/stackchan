#pragma once

#include <Arduino.h>

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

struct TtsRequest {
    String text;
    String voice  = "zh-CN-XiaoxiaoNeural";
    String rate   = "+0%";
    String volume = "+0%";
    String pitch  = "+0Hz";
    bool interrupt = false;
};

struct TtsStatus {
    String state;
    String voice;
    String lastError;
    uint32_t audioBytes = 0;
    uint32_t updatedMs  = 0;
};

class TtsController {
public:
    void begin();
    bool speak(const TtsRequest& request, String& error);
    bool stop(String& error);
    TtsStatus status() const;
    bool isBusy() const;

    bool appendAudioData(const uint8_t* data, size_t len, String& error);
    void setError(const String& error);

private:
    enum class State {
        Idle,
        Connecting,
        Synthesizing,
        Playing,
        Stopping,
        Error,
    };

    static constexpr size_t kMaxTextBytes  = 2048;
    static constexpr size_t kMaxAudioBytes = 768 * 1024;
    static constexpr uint8_t kSpeakerChannel = 0;

    mutable SemaphoreHandle_t mutex_ = nullptr;
    TaskHandle_t workerTask_         = nullptr;
    State state_                     = State::Idle;
    TtsRequest activeRequest_;
    String lastError_;
    bool stopRequested_ = false;
    void* websocketClient_ = nullptr;
    uint8_t* audioData_ = nullptr;
    size_t audioSize_ = 0;
    size_t audioCapacity_ = 0;
    uint32_t updatedMs_ = 0;

    void workerLoop();
    void runRequest(const TtsRequest& request);
    bool synthesize(const TtsRequest& request, String& error);
    bool playMp3(String& error);
    void requestStop();

    bool validateRequest(const TtsRequest& request, String& error) const;
    bool waitUntilIdle(uint32_t timeoutMs) const;
    bool shouldStop() const;
    void resetAudioBuffer();
    void releaseAudioBuffer();

    void setState(State state);
    TtsStatus snapshotLocked() const;

    static void workerThunk(void* arg);
    static const char* stateName(State state);
};
