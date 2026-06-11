#include "llm_controller.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <WiFiClientSecure.h>

#include <algorithm>

#include "freertos/task.h"

namespace {
struct BodyReadState {
    bool chunked = false;
    bool finished = false;
    size_t chunkRemaining = 0;
    uint8_t chunkCrLfBytesToSkip = 0;
    String chunkLine;
};

int readBodyByte(Client& stream, BodyReadState& state, String& error)
{
    if (!state.chunked) {
        return stream.read();
    }

    while (true) {
        if (state.finished) {
            return -2;
        }

        if (state.chunkCrLfBytesToSkip > 0) {
            if (!stream.available()) {
                return -1;
            }
            stream.read();
            state.chunkCrLfBytesToSkip--;
            continue;
        }

        if (state.chunkRemaining > 0) {
            const int next = stream.read();
            if (next < 0) {
                return -1;
            }
            state.chunkRemaining--;
            if (state.chunkRemaining == 0) {
                state.chunkCrLfBytesToSkip = 2;
            }
            return next;
        }

        if (!stream.available()) {
            return -1;
        }

        const int next = stream.read();
        if (next < 0) {
            return -1;
        }
        const char ch = static_cast<char>(next);
        if (ch == '\r') {
            continue;
        }
        if (ch != '\n') {
            if (state.chunkLine.length() > 32) {
                error = "chunk_header_too_large";
                return -2;
            }
            state.chunkLine += ch;
            continue;
        }

        const int extensionAt = state.chunkLine.indexOf(';');
        const String sizeText = extensionAt >= 0 ? state.chunkLine.substring(0, extensionAt) : state.chunkLine;
        char* end = nullptr;
        const unsigned long size = strtoul(sizeText.c_str(), &end, 16);
        state.chunkLine = "";
        if (end == sizeText.c_str()) {
            error = "invalid_chunk_header";
            return -2;
        }
        if (size == 0) {
            state.finished = true;
            return -2;
        }
        state.chunkRemaining = size;
    }
}

bool isSentenceDelimiterAt(const String& text, int index, int& length)
{
    static constexpr const char* kMultiByteDelimiters[] = {"。", "！", "？", "；"};
    for (const char* delimiter : kMultiByteDelimiters) {
        const int delimiterLength = strlen(delimiter);
        if (text.substring(index, index + delimiterLength) == delimiter) {
            length = delimiterLength;
            return true;
        }
    }

    const char c = text[index];
    if (c == '.' || c == '!' || c == '?' || c == ';' || c == '\n') {
        length = 1;
        return true;
    }
    length = 0;
    return false;
}

bool findSentenceEnd(const String& text, int& endExclusive)
{
    for (int i = 0; i < text.length(); ++i) {
        int delimiterLength = 0;
        if (isSentenceDelimiterAt(text, i, delimiterLength)) {
            endExclusive = i + delimiterLength;
            return true;
        }
    }
    return false;
}

int utf8CodepointCount(const String& text, int endExclusive)
{
    const int limit = std::min(endExclusive, static_cast<int>(text.length()));
    int count = 0;
    for (int i = 0; i < limit; ++i) {
        if ((static_cast<uint8_t>(text[i]) & 0xC0) != 0x80) {
            count++;
        }
    }
    return count;
}

bool isSoftDelimiterAt(const String& text, int index, int& length)
{
    static constexpr const char* kSoftDelimiters[] = {"，", "、"};
    for (const char* delimiter : kSoftDelimiters) {
        const int delimiterLength = strlen(delimiter);
        if (text.substring(index, index + delimiterLength) == delimiter) {
            length = delimiterLength;
            return true;
        }
    }
    length = 0;
    return false;
}

bool findSoftPhraseEnd(const String& text, int& endExclusive)
{
    static constexpr int kMinSoftPhraseChars = 18;
    for (int i = 0; i < text.length(); ++i) {
        int delimiterLength = 0;
        if (isSoftDelimiterAt(text, i, delimiterLength)) {
            const int candidateEnd = i + delimiterLength;
            if (utf8CodepointCount(text, candidateEnd) >= kMinSoftPhraseChars) {
                endExclusive = candidateEnd;
                return true;
            }
        }
    }
    return false;
}

int safeUtf8Cut(const String& text, int maxBytes)
{
    if (text.length() <= maxBytes) {
        return text.length();
    }

    for (int i = maxBytes; i >= 320; --i) {
        const char c = text[i - 1];
        if (c == ' ' || c == '\n' || c == ',') {
            return i;
        }
        if (i >= 3 && text.substring(i - 3, i) == "，") {
            return i;
        }
    }

    int cut = maxBytes;
    while (cut > 0 && (static_cast<uint8_t>(text[cut]) & 0xC0) == 0x80) {
        cut--;
    }
    return cut > 0 ? cut : maxBytes;
}

void addMessage(JsonArray messages, const char* role, const String& content)
{
    JsonObject message = messages.add<JsonObject>();
    message["role"] = role;
    message["content"] = content;
}
}  // namespace

void LlmController::begin(DeviceConfig& config, TtsController& ttsController, DisplayStatus& displayStatus)
{
    config_ = &config;
    ttsController_ = &ttsController;
    displayStatus_ = &displayStatus;
    if (!mutex_) {
        mutex_ = xSemaphoreCreateMutex();
    }
    if (!mutex_) {
        initError_ = "llm_mutex_failed";
        Serial.printf("[llm] init failed: %s\n", initError_.c_str());
        return;
    }
    if (!httpMutex_) {
        httpMutex_ = xSemaphoreCreateMutex();
    }
    if (!httpMutex_) {
        setInitError("llm_http_mutex_failed");
        cleanupInitFailure();
        return;
    }
    xSemaphoreTake(mutex_, portMAX_DELAY);
    ready_ = false;
    initError_ = "";
    xSemaphoreGive(mutex_);
    setState(State::Idle);
    if (!workerTask_) {
        if (xTaskCreatePinnedToCore(workerThunk, "llm", 12288, this, 2, &workerTask_, 1) != pdPASS) {
            workerTask_ = nullptr;
            setInitError("llm_worker_task_failed");
            cleanupInitFailure();
            return;
        }
    }
    xSemaphoreTake(mutex_, portMAX_DELAY);
    ready_ = true;
    initError_ = "";
    lastError_ = "";
    updatedMs_ = millis();
    xSemaphoreGive(mutex_);
}

bool LlmController::chat(const LlmChatRequest& request, String& error)
{
    if (!ensureReady(error)) {
        return false;
    }
    String message = request.message;
    message.trim();
    if (message.isEmpty()) {
        error = "missing_message";
        return false;
    }
    if (message.length() > kMaxPromptBytes) {
        error = "message_too_large";
        return false;
    }

    if (isBusy()) {
        if (!request.interruptTts) {
            error = "llm_busy";
            return false;
        }
        requestStop();
        const uint32_t start = millis();
        while (isBusy() && millis() - start < 3000) {
            delay(20);
        }
        if (isBusy()) {
            error = "llm_stop_timeout";
            return false;
        }
    }

    LlmConfig config;
    if (!config_ || !config_->getLlmConfig(config) || config.baseUrl.isEmpty() || config.apiKey.isEmpty() ||
        config.model.isEmpty()) {
        error = "llm_not_configured";
        return false;
    }
    if (request.speak && ttsController_ && !ttsController_->isConfigured(error)) {
        return false;
    }

    LlmChatRequest normalized = request;
    normalized.message = message;

    xSemaphoreTake(mutex_, portMAX_DELAY);
    activeRequest_ = normalized;
    model_ = config.model;
    partialText_ = "";
    pendingSentence_ = "";
    lastError_ = "";
    queuedCount_ = 0;
    stopRequested_ = false;
    state_ = State::Streaming;
    updatedMs_ = millis();
    xSemaphoreGive(mutex_);

    if (request.interruptTts && ttsController_) {
        String ignored;
        ttsController_->stop(ignored);
    }

    if (!workerTask_) {
        setInitError("llm_worker_task_failed");
        error = "llm_not_ready";
        return false;
    }
    xTaskNotifyGive(workerTask_);
    return true;
}

bool LlmController::stop(String& error)
{
    if (!ensureReady(error)) {
        return false;
    }
    if (!isBusy()) {
        error = "llm_idle";
        return false;
    }
    requestStop();
    return true;
}

LlmStatus LlmController::status() const
{
    if (!mutex_) {
        LlmStatus result;
        result.state = "error";
        result.lastError = initError_.isEmpty() ? "llm_not_ready" : initError_;
        return result;
    }
    xSemaphoreTake(mutex_, portMAX_DELAY);
    const LlmStatus result = snapshotLocked();
    xSemaphoreGive(mutex_);
    return result;
}

bool LlmController::isBusy() const
{
    String ignored;
    if (!ensureReady(ignored)) {
        return false;
    }
    xSemaphoreTake(mutex_, portMAX_DELAY);
    const bool busy = state_ == State::Streaming || state_ == State::Stopping;
    xSemaphoreGive(mutex_);
    return busy;
}

void LlmController::workerThunk(void* arg)
{
    static_cast<LlmController*>(arg)->workerLoop();
}

void LlmController::workerLoop()
{
    while (true) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        xSemaphoreTake(mutex_, portMAX_DELAY);
        const LlmChatRequest request = activeRequest_;
        xSemaphoreGive(mutex_);
        runRequest(request);
    }
}

void LlmController::runRequest(const LlmChatRequest& request)
{
    LlmConfig config;
    String error;
    if (!config_ || !config_->getLlmConfig(config)) {
        setError("llm_not_configured");
        return;
    }

    const bool ok = streamChat(config, request, error);
    if (shouldStop()) {
        setState(State::Idle);
        return;
    }
    if (!ok) {
        setError(error.isEmpty() ? "llm_failed" : error);
        return;
    }
    setState(State::Done);
}

bool LlmController::streamChat(const LlmConfig& config, const LlmChatRequest& request, String& error)
{
    if (WiFi.status() != WL_CONNECTED) {
        error = "no_wifi";
        return false;
    }

    JsonDocument body;
    body["model"] = config.model;
    body["stream"] = true;
    body["temperature"] = config.temperature;
    body["max_tokens"] = config.maxTokens;
    body["stream_options"]["include_usage"] = false;
    body["stream_options"]["include_obfuscation"] = false;
    if (!config.thinkingType.isEmpty()) {
        body["thinking"]["type"] = config.thinkingType;
    }
    JsonArray messages = body["messages"].to<JsonArray>();
    if (!config.systemPrompt.isEmpty()) {
        addMessage(messages, "system", config.systemPrompt);
    }
    addMessage(messages, "user", request.message);

    String payload;
    serializeJson(body, payload);

    HTTPClient http;
    WiFiClient plainClient;
    WiFiClientSecure secureClient;
    Client* responseStream = nullptr;
    const String url = config.baseUrl + config.chatPath;
    if (url.startsWith("https://")) {
        if (!config.tlsVerify) {
            secureClient.setInsecure();
        }
        secureClient.setTimeout(1000);
        if (!http.begin(secureClient, url)) {
            error = "http_begin_failed";
            return false;
        }
    } else {
        plainClient.setTimeout(1000);
        if (!http.begin(plainClient, url)) {
            error = "http_begin_failed";
            return false;
        }
    }

    http.setTimeout(45000);
    http.addHeader("Authorization", "Bearer " + config.apiKey);
    http.addHeader("Content-Type", "application/json");
    http.addHeader("Accept", "text/event-stream");
    const char* responseHeaders[] = {"Transfer-Encoding"};
    http.collectHeaders(responseHeaders, 1);

    registerActiveHttpClient(url.startsWith("https://") ? static_cast<Client*>(&secureClient)
                                                        : static_cast<Client*>(&plainClient));
    const int status = http.POST(payload);
    if (shouldStop()) {
        unregisterActiveHttpClient(url.startsWith("https://") ? static_cast<Client*>(&secureClient)
                                                              : static_cast<Client*>(&plainClient));
        http.end();
        return false;
    }
    if (status != HTTP_CODE_OK) {
        error = String("http_") + status;
        unregisterActiveHttpClient(url.startsWith("https://") ? static_cast<Client*>(&secureClient)
                                                              : static_cast<Client*>(&plainClient));
        http.end();
        return false;
    }

    responseStream = http.getStreamPtr();
    String transferEncoding = http.header("Transfer-Encoding");
    transferEncoding.toLowerCase();
    BodyReadState bodyReader;
    bodyReader.chunked = transferEncoding.indexOf("chunked") >= 0;
    uint32_t lastDataAt = millis();
    uint32_t lastContentAt = 0;
    String line;
    bool done = false;
    while (!shouldStop() && !done && http.connected()) {
        if (!responseStream || !responseStream->available()) {
            if (millis() - lastDataAt > kStreamIdleTimeoutMs) {
                error = "stream_timeout";
                break;
            }
            if (request.speak && lastContentAt > 0 && millis() - lastContentAt >= kStreamPauseFlushMs) {
                bool hasPending = false;
                xSemaphoreTake(mutex_, portMAX_DELAY);
                hasPending = !pendingSentence_.isEmpty();
                xSemaphoreGive(mutex_);
                if (hasPending && !flushPendingSentence(request, error)) {
                    break;
                }
                lastContentAt = millis();
            }
            delay(10);
            continue;
        }

        const int next = readBodyByte(*responseStream, bodyReader, error);
        if (!error.isEmpty()) {
            break;
        }
        if (next == -2) {
            done = true;
            break;
        }
        if (next < 0) {
            continue;
        }
        lastDataAt = millis();

        const char ch = static_cast<char>(next);
        if (ch != '\n') {
            if (ch != '\r') {
                line += ch;
                if (line.length() > 4096) {
                    error = "sse_line_too_large";
                    break;
                }
            }
            continue;
        }

        line.trim();
        if (line.isEmpty() || line.startsWith(":") || !line.startsWith("data:")) {
            line = "";
            continue;
        }

        String data = line.substring(5);
        line = "";
        data.trim();
        if (data == "[DONE]") {
            done = true;
            break;
        }

        JsonDocument chunk;
        if (deserializeJson(chunk, data) != DeserializationError::Ok) {
            continue;
        }

        const String content = chunk["choices"][0]["delta"]["content"].as<String>();
        if (!content.isEmpty()) {
            lastContentAt = millis();
            if (!handleContentDelta(content, request, error)) {
                break;
            }
        }
    }

    if (!shouldStop() && error.isEmpty()) {
        flushPendingSentence(request, error);
    }
    if (!shouldStop() && error.isEmpty() && !done) {
        error = "stream_interrupted";
    }

    unregisterActiveHttpClient(url.startsWith("https://") ? static_cast<Client*>(&secureClient)
                                                          : static_cast<Client*>(&plainClient));
    http.end();
    return !shouldStop() && error.isEmpty();
}

bool LlmController::handleContentDelta(const String& delta, const LlmChatRequest& request, String& error)
{
    appendPartial(delta);
    xSemaphoreTake(mutex_, portMAX_DELAY);
    pendingSentence_ += delta;
    xSemaphoreGive(mutex_);
    return flushCompleteSentences(request, error);
}

bool LlmController::flushCompleteSentences(const LlmChatRequest& request, String& error)
{
    while (!shouldStop()) {
        String sentence;
        xSemaphoreTake(mutex_, portMAX_DELAY);
        int endExclusive = 0;
        if (findSentenceEnd(pendingSentence_, endExclusive)) {
            sentence = pendingSentence_.substring(0, endExclusive);
            pendingSentence_ = pendingSentence_.substring(endExclusive);
        } else if (findSoftPhraseEnd(pendingSentence_, endExclusive)) {
            sentence = pendingSentence_.substring(0, endExclusive);
            pendingSentence_ = pendingSentence_.substring(endExclusive);
        } else if (pendingSentence_.length() > kMaxSentenceBytes) {
            const int cut = safeUtf8Cut(pendingSentence_, kMaxSentenceBytes);
            sentence = pendingSentence_.substring(0, cut);
            pendingSentence_ = pendingSentence_.substring(cut);
        }
        xSemaphoreGive(mutex_);

        if (sentence.isEmpty()) {
            return true;
        }
        if (!enqueueSentence(sentence, request, error)) {
            return false;
        }
    }
    return false;
}

bool LlmController::flushPendingSentence(const LlmChatRequest& request, String& error)
{
    while (!shouldStop()) {
        String sentence;
        xSemaphoreTake(mutex_, portMAX_DELAY);
        if (pendingSentence_.isEmpty()) {
            xSemaphoreGive(mutex_);
            return true;
        }
        const int cut = pendingSentence_.length() > kMaxSentenceBytes ? safeUtf8Cut(pendingSentence_, kMaxSentenceBytes)
                                                                      : pendingSentence_.length();
        sentence = pendingSentence_.substring(0, cut);
        pendingSentence_ = pendingSentence_.substring(cut);
        xSemaphoreGive(mutex_);

        if (!enqueueSentence(sentence, request, error)) {
            return false;
        }
    }
    return false;
}

bool LlmController::enqueueSentence(const String& sentence, const LlmChatRequest& request, String& error)
{
    String trimmed = sentence;
    trimmed.trim();
    if (trimmed.isEmpty() || !request.speak) {
        return true;
    }

    TtsRequest tts;
    tts.text = trimmed;
    tts.voice = request.voice;
    tts.rate = request.rate;
    tts.volume = request.volume;
    tts.pitch = request.pitch;
    tts.interrupt = false;
    if (!ttsController_->enqueue(tts, error, kQueueWaitMs)) {
        if (error == "text_queue_full") {
            error = "tts_text_queue_full";
        }
        return false;
    }

    xSemaphoreTake(mutex_, portMAX_DELAY);
    queuedCount_++;
    updatedMs_ = millis();
    xSemaphoreGive(mutex_);
    return true;
}

void LlmController::appendPartial(const String& text)
{
    xSemaphoreTake(mutex_, portMAX_DELAY);
    partialText_ += text;
    if (partialText_.length() > kMaxPartialBytes) {
        partialText_ = partialText_.substring(partialText_.length() - kMaxPartialBytes);
    }
    updatedMs_ = millis();
    xSemaphoreGive(mutex_);
}

void LlmController::requestStop()
{
    if (!mutex_) {
        return;
    }
    xSemaphoreTake(mutex_, portMAX_DELAY);
    stopRequested_ = true;
    pendingSentence_ = "";
    state_ = State::Stopping;
    updatedMs_ = millis();
    xSemaphoreGive(mutex_);
    stopActiveHttpClient();
    if (ttsController_) {
        String ignored;
        ttsController_->stop(ignored);
    }
}

void LlmController::registerActiveHttpClient(Client* client)
{
    if (!httpMutex_) {
        return;
    }
    xSemaphoreTake(httpMutex_, portMAX_DELAY);
    activeHttpClient_ = client;
    xSemaphoreGive(httpMutex_);
}

void LlmController::unregisterActiveHttpClient(Client* client)
{
    if (!httpMutex_) {
        return;
    }
    xSemaphoreTake(httpMutex_, portMAX_DELAY);
    if (activeHttpClient_ == client) {
        activeHttpClient_ = nullptr;
    }
    xSemaphoreGive(httpMutex_);
}

void LlmController::stopActiveHttpClient()
{
    if (!httpMutex_) {
        return;
    }
    xSemaphoreTake(httpMutex_, portMAX_DELAY);
    Client* client = activeHttpClient_;
    if (client) {
        client->stop();
    }
    xSemaphoreGive(httpMutex_);
}

void LlmController::cleanupInitFailure()
{
    if (workerTask_) {
        vTaskDelete(workerTask_);
        workerTask_ = nullptr;
    }
    if (httpMutex_) {
        xSemaphoreTake(httpMutex_, portMAX_DELAY);
        activeHttpClient_ = nullptr;
        xSemaphoreGive(httpMutex_);
        vSemaphoreDelete(httpMutex_);
        httpMutex_ = nullptr;
    }
    if (mutex_) {
        vSemaphoreDelete(mutex_);
        mutex_ = nullptr;
    }
}

bool LlmController::shouldStop() const
{
    if (!mutex_) {
        return true;
    }
    xSemaphoreTake(mutex_, portMAX_DELAY);
    const bool stop = stopRequested_;
    xSemaphoreGive(mutex_);
    return stop;
}

bool LlmController::ensureReady(String& error) const
{
    if (!mutex_) {
        error = "llm_not_ready";
        return false;
    }
    xSemaphoreTake(mutex_, portMAX_DELAY);
    const bool ready = ready_;
    xSemaphoreGive(mutex_);
    if (!ready) {
        error = "llm_not_ready";
        return false;
    }
    return true;
}

void LlmController::setInitError(const String& error)
{
    if (mutex_) {
        xSemaphoreTake(mutex_, portMAX_DELAY);
        ready_ = false;
        initError_ = error;
        lastError_ = error;
        state_ = State::Error;
        updatedMs_ = millis();
        xSemaphoreGive(mutex_);
    } else {
        initError_ = error;
    }
    Serial.printf("[llm] init failed: %s\n", error.c_str());
}

void LlmController::setState(State state)
{
    if (!mutex_) {
        return;
    }
    xSemaphoreTake(mutex_, portMAX_DELAY);
    state_ = state;
    if (state == State::Idle || state == State::Done) {
        stopRequested_ = false;
    }
    updatedMs_ = millis();
    xSemaphoreGive(mutex_);
}

void LlmController::setError(const String& error)
{
    if (!mutex_) {
        initError_ = error;
        Serial.printf("[llm] error: %s\n", error.c_str());
        return;
    }
    xSemaphoreTake(mutex_, portMAX_DELAY);
    lastError_ = error;
    state_ = State::Error;
    stopRequested_ = false;
    updatedMs_ = millis();
    xSemaphoreGive(mutex_);
    Serial.printf("[llm] error: %s\n", error.c_str());
}

LlmStatus LlmController::snapshotLocked() const
{
    LlmStatus result;
    result.state = stateName(state_);
    result.model = model_;
    result.partialText = partialText_;
    result.lastError = lastError_;
    result.updatedMs = updatedMs_;
    result.queuedCount = queuedCount_;
    return result;
}

const char* LlmController::stateName(State state)
{
    switch (state) {
    case State::Idle:
        return "idle";
    case State::Streaming:
        return "streaming";
    case State::Done:
        return "done";
    case State::Stopping:
        return "stopping";
    case State::Error:
        return "error";
    }
    return "idle";
}
