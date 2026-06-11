#pragma once

#include "config.h"
#include "display_status.h"
#include "tts_controller.h"

#include <Arduino.h>
#include <Client.h>

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

struct LlmChatRequest {
    String message;
    bool speak = true;
    bool interruptTts = true;
    String voice = "zh-CN-XiaoxiaoNeural";
    String rate = "+0%";
    String volume = "+0%";
    String pitch = "+0Hz";
};

struct LlmStatus {
    String state;
    String model;
    String partialText;
    String lastError;
    uint32_t updatedMs = 0;
    uint32_t queuedCount = 0;
};

class LlmController {
public:
    void begin(DeviceConfig& config, TtsController& ttsController, DisplayStatus& displayStatus);
    bool chat(const LlmChatRequest& request, String& error);
    bool stop(String& error);
    LlmStatus status() const;
    bool isBusy() const;

private:
    enum class State {
        Idle,
        Streaming,
        Done,
        Stopping,
        Error,
    };

    static constexpr size_t kMaxPromptBytes = 2048;
    static constexpr size_t kMaxSentenceBytes = 512;
    static constexpr size_t kMaxPartialBytes = 4096;
    static constexpr uint32_t kQueueWaitMs = 5000;
    static constexpr uint32_t kStreamIdleTimeoutMs = 45000;
    static constexpr uint32_t kStreamPauseFlushMs = 250;

    mutable SemaphoreHandle_t mutex_ = nullptr;
    mutable SemaphoreHandle_t httpMutex_ = nullptr;
    TaskHandle_t workerTask_ = nullptr;
    Client* activeHttpClient_ = nullptr;
    DeviceConfig* config_ = nullptr;
    TtsController* ttsController_ = nullptr;
    DisplayStatus* displayStatus_ = nullptr;
    LlmChatRequest activeRequest_;
    State state_ = State::Idle;
    String model_;
    String partialText_;
    String pendingSentence_;
    String lastError_;
    String initError_;
    bool ready_ = false;
    bool stopRequested_ = false;
    uint32_t updatedMs_ = 0;
    uint32_t queuedCount_ = 0;

    void workerLoop();
    void runRequest(const LlmChatRequest& request);
    bool streamChat(const LlmConfig& config, const LlmChatRequest& request, String& error);
    bool handleContentDelta(const String& delta, const LlmChatRequest& request, String& error);
    bool flushCompleteSentences(const LlmChatRequest& request, String& error);
    bool flushPendingSentence(const LlmChatRequest& request, String& error);
    bool enqueueSentence(const String& sentence, const LlmChatRequest& request, String& error);
    void appendPartial(const String& text);
    void requestStop();
    void registerActiveHttpClient(Client* client);
    void unregisterActiveHttpClient(Client* client);
    void stopActiveHttpClient();
    void cleanupInitFailure();
    bool shouldStop() const;
    bool ensureReady(String& error) const;
    void setInitError(const String& error);
    void setState(State state);
    void setError(const String& error);
    LlmStatus snapshotLocked() const;

    static void workerThunk(void* arg);
    static const char* stateName(State state);
};
