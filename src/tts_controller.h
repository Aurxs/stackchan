#pragma once

#include <Arduino.h>
#include <vector>

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

#include "config.h"

struct TtsRequest {
    String text;
    String voice  = "zh-CN-XiaoxiaoNeural";
    String rate   = "+0%";
    String volume = "+0%";
    String pitch  = "+0Hz";
    String tencentVoiceType;
    bool hasTencentSpeed = false;
    float tencentSpeed = 0.0f;
    bool hasTencentVolume = false;
    float tencentVolume = 0.0f;
    bool interrupt = false;
};

struct TtsStatus {
    String state;
    String voice;
    String lastError;
    String provider;
    String activeProvider;
    bool configured = false;
    bool fallbackEnabled = true;
    bool muted = false;
    String lastFallbackReason;
    uint32_t audioBytes = 0;
    uint32_t updatedMs  = 0;
    size_t textQueueBytes = 0;
    size_t textQueueSentences = 0;
    size_t audioQueueSize = 0;
    uint32_t spokenCount = 0;
    uint32_t queuedCount = 0;
};

class TtsController {
public:
    void begin();
    void begin(DeviceConfig& config);
    bool speak(const TtsRequest& request, String& error);
    bool enqueue(const TtsRequest& request, String& error, uint32_t timeoutMs = 0);
    bool stop(String& error);
    void setMuted(bool muted);
    TtsStatus status() const;
    bool isBusy() const;
    bool isConfigured(String& error) const;

    bool appendAudioData(const uint8_t* data, size_t len, String& error);
    bool appendPcmAudioData(const uint8_t* data, size_t len, String& error);
    void finishPcmStream();
    void setError(const String& error);

private:
    enum class State {
        Idle,
        Queued,
        Connecting,
        Synthesizing,
        Playing,
        Stopping,
        Error,
    };

    struct AudioQueueItem {
        uint8_t* data = nullptr;
        size_t size = 0;
    };

    static constexpr size_t kMaxTextBytes  = 512;
    static constexpr size_t kMaxRequestTextBytes = 2048;
    static constexpr size_t kMaxTextQueueBytes = 32 * 1024;
    static constexpr size_t kMaxAudioBytes = 768 * 1024;
    static constexpr size_t kMaxInternalAudioFallbackBytes = 64 * 1024;
    static constexpr size_t kMaxAudioQueueItems = 2;
    static constexpr uint32_t kMinSynthesisIntervalMs = 300;
    static constexpr uint8_t kSpeakerChannel = 0;
    static constexpr size_t kPcmRingBytes = 384 * 1024;
    static constexpr size_t kPcmInternalFallbackRingBytes = 32 * 1024;
    static constexpr size_t kPcmStartBufferBytes = 9600;
    static constexpr uint32_t kPcmSampleRate = 16000;
    static constexpr size_t kPcmPlayBufferSamples = 2048;
    static constexpr int kTencentPcmGainQ8 = 384;

    mutable SemaphoreHandle_t mutex_ = nullptr;
    mutable SemaphoreHandle_t websocketMutex_ = nullptr;
    TaskHandle_t synthTask_          = nullptr;
    TaskHandle_t playTask_           = nullptr;
    DeviceConfig* config_            = nullptr;
    State state_                     = State::Idle;
    TtsRequest activeRequest_;
    String lastError_;
    String initError_;
    String activeProvider_;
    String lastFallbackReason_;
    bool ready_ = false;
    bool stopRequested_ = false;
    bool muted_ = false;
    bool synthesizing_ = false;
    bool playing_ = false;
    void* websocketClient_ = nullptr;
    uint8_t* audioData_ = nullptr;
    size_t audioSize_ = 0;
    size_t audioCapacity_ = 0;
    std::vector<TtsRequest> textQueue_;
    size_t textQueueBytes_ = 0;
    AudioQueueItem audioQueue_[kMaxAudioQueueItems];
    size_t audioQueueCount_ = 0;
    size_t playingAudioBytes_ = 0;
    uint8_t* pcmBuffer_ = nullptr;
    size_t pcmCapacity_ = 0;
    size_t pcmRead_ = 0;
    size_t pcmWrite_ = 0;
    size_t pcmSize_ = 0;
    bool pcmStreamActive_ = false;
    bool pcmStreamFinished_ = false;
    bool pcmStartedPlaying_ = false;
    uint32_t pcmReceivedBytes_ = 0;
    uint32_t pcmPlayedBytes_ = 0;
    int16_t pcmPlayBuffers_[3][kPcmPlayBufferSamples] = {};
    size_t pcmPlayBufferSlot_ = 0;
    uint32_t lastSynthesisAtMs_ = 0;
    uint32_t spokenCount_ = 0;
    uint32_t queuedCount_ = 0;
    uint8_t consecutiveSynthErrors_ = 0;
    uint32_t updatedMs_ = 0;

    void synthLoop();
    void playLoop();
    bool synthesize(const TtsRequest& request, String& error);
    bool synthesizeEdge(const TtsRequest& request, String& error);
    bool synthesizeTencent(const TtsRequest& request, const TtsConfig& config, String& error);
    bool playMp3(const uint8_t* data, size_t size, String& error);
    bool playPcmStream(String& error);
    void requestStop();
    bool enqueueLocked(const TtsRequest& request, String& error);
    bool popTextRequest(TtsRequest& request);
    bool pushAudioItem(uint8_t* data, size_t size, String& error);
    bool popAudioItem(AudioQueueItem& item);
    void clearQueuesLocked();
    void cleanupInitFailure();
    void releasePcmBuffer();

    bool ensureReady(String& error) const;
    void setInitError(const String& error);
    bool validateRequest(const TtsRequest& request, String& error) const;
    bool getCurrentTtsConfig(TtsConfig& config, String& error) const;
    bool isTencentConfigured(const TtsConfig& config) const;
    bool isMuted() const;
    bool waitUntilIdle(uint32_t timeoutMs) const;
    bool shouldStop() const;
    void resetAudioBuffer();
    void releaseAudioBuffer();
    bool startPcmStream(String& error);
    void clearPcmStreamLocked();
    bool hasPcmStreamLocked() const;
    bool isPcmStreamIdle() const;

    void setState(State state);
    TtsStatus snapshotLocked() const;
    void applyConfigStatus(TtsStatus& status) const;

    static void synthThunk(void* arg);
    static void playThunk(void* arg);
    static const char* stateName(State state);
};
