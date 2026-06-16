#include "tts_controller.h"

#include <ArduinoJson.h>
#include <AudioFileSource.h>
#include <AudioGeneratorMP3.h>
#include <AudioOutput.h>
#include <M5StackChan.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <esp_heap_caps.h>
#include <esp_random.h>
#include <esp_websocket_client.h>
#include <mbedtls/base64.h>
#include <mbedtls/md.h>
#include <mbedtls/sha256.h>
#include <sys/time.h>

#include "freertos/event_groups.h"
#include "freertos/task.h"

#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <vector>

namespace {
constexpr const char* kTrustedClientToken = "6A5AA1D4EAFF4E9FB37E23D68491D6F4";
constexpr const char* kSecMsGecVersion = "1-143.0.3650.75";
constexpr const char* kEdgeHost = "speech.platform.bing.com";
constexpr const char* kTencentHost = "tts.cloud.tencent.com";
constexpr const char* kTencentStreamPath = "/stream_ws";
constexpr const char* kEdgeUserAgent =
    "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
    "(KHTML, like Gecko) Chrome/143.0.0.0 Safari/537.36 Edg/143.0.0.0";
constexpr const char* kTencentUserAgent = "StackChan-LAN/0.1";
constexpr uint8_t kSpeakerVolume = 128;
constexpr const char* kMicrosoftTlsCaPem = R"PEM(-----BEGIN CERTIFICATE-----
MIIHuDCCBaCgAwIBAgITMwAAAAxJZKFvRCA7IgAAAAAADDANBgkqhkiG9w0BAQwF
ADBRMQswCQYDVQQGEwJVUzEeMBwGA1UEChMVTWljcm9zb2Z0IENvcnBvcmF0aW9u
MSIwIAYDVQQDExlNaWNyb3NvZnQgVExTIFJTQSBSb290IEcyMB4XDTI1MDgwMTIw
MDMwMFoXDTI5MDYwMzIwMDMwMFowVzELMAkGA1UEBhMCVVMxHjAcBgNVBAoTFU1p
Y3Jvc29mdCBDb3Jwb3JhdGlvbjEoMCYGA1UEAxMfTWljcm9zb2Z0IFRMUyBHMiBS
U0EgQ0EgT0NTUCAwMjCCAiIwDQYJKoZIhvcNAQEBBQADggIPADCCAgoCggIBALFf
yY9swhGdLUa31wstRz9z5Kg7nDbxaCBFQF5wYUrMSZceyBaSsy13mG08dhwgisMv
DGOfv69rBwYah+MKkNaUAN7gHXT1xc44NZMg+QhaZqjbsyA0nUOFRRIIF3ClrguD
qttEyOtoR1WahF3ZqRjCUoahH2JAZa7U81468pFe21rbtaROBWKY7N0Voa+FJ8ZL
rDKswmimzMnSfTdrxhCQBXkivGPm2X7ZwxCMknFtfeJ2FD0Ki8sjYBC4GBl2xOKh
dtoBzYO9Ae3YGK9XQu4Nha6pkhh5ywEzxk6CbETWKfTPxlF+4ZFi+Iyo6tr5QKBY
yHhumjrUQOdQGMmZHupCPme+dwWLnBsIthM85cE8p4yir0mhkUVlMZgDwPUhu8QP
3x4DFqW+OHlq2puE5aOXX4d3ypb/u1H47yEkwuK1fDl7ROViyRaIHNsTIuz4trEc
AFVOPpZ63AwFHI3jXiMALVv/4lWAQYU2lTD1mZO3buY0RbwzlYZzCimVwZdX1dbu
n8F0w8WgYj530r1tEONpi36oUbDYSsNBvqhP2mrDWCUWHFk8rQ113LE/VRzRdguI
56IxJQN7UUxZKzf+lSRUQqu6J1874QcvdqDAy8t2kR6dpuf9SkDi1I+hPbqGRJ1p
2Bkji1+hg+VlV4tN1nykYypkQ1RHhS8EsKrBL0o/AgMBAAGjggKBMIICfTAOBgNV
HQ8BAf8EBAMCAYYwEAYJKwYBBAGCNxUBBAMCAQAwHQYDVR0OBBYEFLgvM6Z8UU9/
Hy3VyBVCOKSyDo8vMBMGA1UdIAQMMAowCAYGZ4EMAQICMBMGA1UdJQQMMAoGCCsG
AQUFBwMBMBkGCSsGAQQBgjcUAgQMHgoAUwB1AGIAQwBBMBIGA1UdEwEB/wQIMAYB
Af8CAQAwHwYDVR0jBBgwFoAU3pGGSLehMVkx8UtfB6nciHnaqHYwgasGA1UdHwSB
ozCBoDCBnaCBmqCBl4ZJaHR0cDovL3d3dy5taWNyb3NvZnQuY29tL3BraW9wcy9j
cmwvTWljcm9zb2Z0JTIwVExTJTIwUlNBJTIwUm9vdCUyMEcyLmNybIZKaHR0cDov
L2NybDIubWljcm9zb2Z0LmNvbS9wa2lvcHMvY3JsL01pY3Jvc29mdCUyMFRMUyUy
MFJTQSUyMFJvb3QlMjBHMi5jcmwwggEQBggrBgEFBQcBAQSCAQIwgf8wYwYIKwYB
BQUHMAKGV2h0dHA6Ly93d3cubWljcm9zb2Z0LmNvbS9wa2lvcHMvY2VydHMvTWlj
cm9zb2Z0JTIwVExTJTIwUlNBJTIwUm9vdCUyMEcyJTIwLSUyMHhzaWduLmNydDBp
BggrBgEFBQcwAoZdaHR0cDovL2NhaXNzdWVycy5taWNyb3NvZnQuY29tL3BraW9w
cy9jZXJ0cy9NaWNyb3NvZnQlMjBUTFMlMjBSU0ElMjBSb290JTIwRzIlMjAtJTIw
eHNpZ24uY3J0MC0GCCsGAQUFBzABhiFodHRwOi8vb25lb2NzcC5taWNyb3NvZnQu
Y29tL29jc3AwDQYJKoZIhvcNAQEMBQADggIBACGusqgM8zXYTiHTNvrDXqobFI9g
GF1dNgkZIizyNNI8EMiG/fq7bhDwbokxZH2xDIfoNgtGI8r88DX8dQV3aUm07IKW
lu/qV9VJO8gF5/GyxHrgxCvW/IXBoJNnHGLyCWH6rJjuwG3cGIPYplNMUfRnyGCk
SYR1qcRW0Dx5OTh/JlrXAy7/UJIBU9COSAlKv1APr49CYz4iYl25la+tEonWkVE2
qZHrnRuCxyOR7mYlQWKIzdkQVnChmsvzjEjgkW3qv4dHGvanfUeKlou+t0tm4MB7
rm2wmTV4ydACIEzKDnV40wNz7JFHAgJ6KtGDk8KfhIk1Nn2iRPxzo34EIBWL9uuU
E6C3le07w3Z1LoABEJ2vYMKPFVUwG7v4A1+Y5QQtGrGs9NrpHA6QGOkOypPIyHp/
hoZ2Gp3WkyN5UXNDKJIGmE/clGQt86/K3MqZ9RiwwnHYM0+IO/KTinNTSbW+ZhMg
Fxki/Ug55kLA33b4T+cT6HUXWr5yM9iLAW3oyxTIhld1nD5esMt70bNF7WgLW0AA
txkxhDYDmKQ3oyHrrGPZWLz4N7wxHCZbyHbDgjCyiPYujpqsQ6fxthalQtkV6ycu
GLP2sZhSv89myfSgfHkwtcr7bRL0my0R94CXneQhqcXG3undRwlgikU9gfiuTaZG
h8VmoQHGVMiqVtXE
-----END CERTIFICATE-----
)PEM";
constexpr const char* kGlobalSignRootR3Pem = R"PEM(-----BEGIN CERTIFICATE-----
MIIDXzCCAkegAwIBAgILBAAAAAABIVhTCKIwDQYJKoZIhvcNAQELBQAwTDEgMB4G
A1UECxMXR2xvYmFsU2lnbiBSb290IENBIC0gUjMxEzARBgNVBAoTCkdsb2JhbFNp
Z24xEzARBgNVBAMTCkdsb2JhbFNpZ24wHhcNMDkwMzE4MTAwMDAwWhcNMjkwMzE4
MTAwMDAwWjBMMSAwHgYDVQQLExdHbG9iYWxTaWduIFJvb3QgQ0EgLSBSMzETMBEG
A1UEChMKR2xvYmFsU2lnbjETMBEGA1UEAxMKR2xvYmFsU2lnbjCCASIwDQYJKoZI
hvcNAQEBBQADggEPADCCAQoCggEBAMwldpB5BngiFvXAg7aEyiie/QV2EcWtiHL8
RgJDx7KKnQRfJMsuS+FggkbhUqsMgUdwbN1k0ev1LKMPgj0MK66X17YUhhB5uzsT
gHeMCOFJ0mpiLx9e+pZo34knlTifBtc+ycsmWQ1z3rDI6SYOgxXG71uL0gRgykmm
KPZpO/bLyCiR5Z2KYVc3rHQU3HTgOu5yLy6c+9C7v/U9AOEGM+iCK65TpjoWc4zd
QQ4gOsC0p6Hpsk+QLjJg6VfLuQSSaGjlOCZgdbKfd/+RFO+uIEn8rUAVSNECMWEZ
XriX7613t2Saer9fwRPvm2L7DWzgVGkWqQPabumDk3F2xmmFghcCAwEAAaNCMEAw
DgYDVR0PAQH/BAQDAgEGMA8GA1UdEwEB/wQFMAMBAf8wHQYDVR0OBBYEFI/wS3+o
LkUkrk1Q+mOai97i3Ru8MA0GCSqGSIb3DQEBCwUAA4IBAQBLQNvAUKr+yAzv95ZU
RUm7lgAJQayzE4aGKAczymvmdLm6AC2upArT9fHxD4q/c2dKg8dEe3jgr25sbwMp
jjM5RcOO5LlXbKr8EpbsU8Yt5CRsuZRj+9xTaGdWPoO4zzUhw8lo/s7awlOqzJCK
6fBdRoyV3XpYKBovHd7NADdBj+1EbddTKJd+82cEHhXXipa0095MJ6RMG3NzdvQX
mcIfeg7jLQitChws/zyrVQ4PkX4268NXSb7hLi18YIvDQVETI53O9zJrlAGomecs
Mx86OyXShkDOOyyGeMlhLxS67ttVb9+E7gUJTb0o2HLO02JQZR7rkpeDMdmztcpH
WD9f
-----END CERTIFICATE-----
)PEM";
constexpr EventBits_t kWsConnected = BIT0;
constexpr EventBits_t kWsTurnEnd = BIT1;
constexpr EventBits_t kWsError = BIT2;
constexpr EventBits_t kWsDisconnected = BIT3;
constexpr EventBits_t kWsFirstAudio = BIT4;
constexpr size_t kMaxWsFrameBytes = 64 * 1024;

class MemoryAudioFileSource : public AudioFileSource {
public:
    MemoryAudioFileSource(const uint8_t* data, uint32_t size) : data_(data), size_(size) {}

    uint32_t read(void* data, uint32_t len) override
    {
        if (!open_ || !data || pos_ >= size_) {
            return 0;
        }
        const uint32_t count = std::min(len, size_ - pos_);
        memcpy(data, data_ + pos_, count);
        pos_ += count;
        return count;
    }

    bool seek(int32_t pos, int dir) override
    {
        int64_t next = pos;
        if (dir == SEEK_CUR) {
            next = static_cast<int64_t>(pos_) + pos;
        } else if (dir == SEEK_END) {
            next = static_cast<int64_t>(size_) + pos;
        }
        if (next < 0 || next > size_) {
            return false;
        }
        pos_ = static_cast<uint32_t>(next);
        return true;
    }

    bool close() override
    {
        open_ = false;
        return true;
    }

    bool isOpen() override { return open_; }
    uint32_t getSize() override { return size_; }
    uint32_t getPos() override { return pos_; }

private:
    const uint8_t* data_ = nullptr;
    uint32_t size_ = 0;
    uint32_t pos_ = 0;
    bool open_ = true;
};

class AudioOutputM5Speaker : public AudioOutput {
public:
    explicit AudioOutputM5Speaker(m5::Speaker_Class* speaker, uint8_t channel)
        : speaker_(speaker), channel_(channel)
    {
    }

    bool begin() override { return speaker_ != nullptr; }

    bool ConsumeSample(int16_t sample[2]) override
    {
        int16_t pcm[2] = { sample[0], sample[1] };
        MakeSampleStereo16(pcm);

        if (bufferIndex_ + 1 < kBufferSize) {
            buffer_[bufferSlot_][bufferIndex_]     = pcm[0];
            buffer_[bufferSlot_][bufferIndex_ + 1] = pcm[1];
            bufferIndex_ += 2;
            return true;
        }
        flush();
        return false;
    }

    void flush() override
    {
        if (speaker_ && bufferIndex_ > 0) {
            speaker_->playRaw(buffer_[bufferSlot_], bufferIndex_, hertz, true, 1, channel_);
            bufferSlot_ = bufferSlot_ < 2 ? bufferSlot_ + 1 : 0;
            bufferIndex_ = 0;
        }
    }

    bool stop() override
    {
        flush();
        if (speaker_) {
            speaker_->stop(channel_);
        }
        return true;
    }

private:
    static constexpr size_t kBufferSize = 1536;
    m5::Speaker_Class* speaker_ = nullptr;
    uint8_t channel_ = 0;
    int16_t buffer_[3][kBufferSize] = {};
    size_t bufferIndex_ = 0;
    size_t bufferSlot_ = 0;
};

struct EdgeWsContext {
    TtsController* controller = nullptr;
    EventGroupHandle_t events = nullptr;
    std::vector<uint8_t> frame;
    uint8_t frameOp = 0;
};

struct TencentWsContext {
    TtsController* controller = nullptr;
    EventGroupHandle_t events = nullptr;
    std::vector<uint8_t> frame;
    uint8_t frameOp = 0;
    bool receivedAudio = false;
};

String xmlEscape(const String& value)
{
    String result;
    result.reserve(value.length() + 16);
    for (size_t i = 0; i < value.length(); ++i) {
        const char c = value[i];
        if (c == '&') {
            result += "&amp;";
        } else if (c == '<') {
            result += "&lt;";
        } else if (c == '>') {
            result += "&gt;";
        } else if (c == '"') {
            result += "&quot;";
        } else {
            const uint8_t code = static_cast<uint8_t>(c);
            result += ((code <= 8) || (code >= 11 && code <= 12) || (code >= 14 && code <= 31)) ? ' ' : c;
        }
    }
    return result;
}

String randomHex(size_t bytes)
{
    static constexpr char kHex[] = "0123456789ABCDEF";
    String result;
    result.reserve(bytes * 2);
    for (size_t i = 0; i < bytes; ++i) {
        const uint8_t b = static_cast<uint8_t>(esp_random() & 0xFF);
        result += kHex[b >> 4];
        result += kHex[b & 0x0F];
    }
    return result;
}

String connectId()
{
    String id = randomHex(16);
    id.toLowerCase();
    return id;
}

String tencentSessionId()
{
    return String("stackchan-") + connectId();
}

String compactFloat(float value)
{
    char buffer[24];
    snprintf(buffer, sizeof(buffer), "%.2f", value);
    String result(buffer);
    while (result.endsWith("0")) {
        result.remove(result.length() - 1);
    }
    if (result.endsWith(".")) {
        result.remove(result.length() - 1);
    }
    if (result == "-0") {
        result = "0";
    }
    return result;
}

bool isUrlUnreserved(uint8_t c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_' ||
           c == '.' || c == '~';
}

String urlEncode(const String& value)
{
    static constexpr char kHex[] = "0123456789ABCDEF";
    String result;
    result.reserve(value.length() * 3);
    for (size_t i = 0; i < value.length(); ++i) {
        const uint8_t c = static_cast<uint8_t>(value[i]);
        if (isUrlUnreserved(c)) {
            result += static_cast<char>(c);
        } else {
            result += '%';
            result += kHex[c >> 4];
            result += kHex[c & 0x0F];
        }
    }
    return result;
}

bool hmacSha1Base64(const String& text, const String& key, String& output)
{
    const mbedtls_md_info_t* mdInfo = mbedtls_md_info_from_type(MBEDTLS_MD_SHA1);
    if (!mdInfo) {
        return false;
    }

    uint8_t digest[20] = {};
    if (mbedtls_md_hmac(mdInfo, reinterpret_cast<const unsigned char*>(key.c_str()), key.length(),
                        reinterpret_cast<const unsigned char*>(text.c_str()), text.length(), digest) != 0) {
        return false;
    }

    unsigned char encoded[64] = {};
    size_t encodedLen = 0;
    if (mbedtls_base64_encode(encoded, sizeof(encoded), &encodedLen, digest, sizeof(digest)) != 0) {
        return false;
    }
    encoded[encodedLen] = '\0';
    output = reinterpret_cast<const char*>(encoded);
    return true;
}

struct TencentQueryParam {
    const char* key;
    String value;
};

String rawTencentQuery(const TencentQueryParam* params, size_t count)
{
    String query;
    for (size_t i = 0; i < count; ++i) {
        if (i > 0) {
            query += '&';
        }
        query += params[i].key;
        query += '=';
        query += params[i].value;
    }
    return query;
}

String encodedTencentQuery(const TencentQueryParam* params, size_t count)
{
    String query;
    for (size_t i = 0; i < count; ++i) {
        if (i > 0) {
            query += '&';
        }
        query += params[i].key;
        query += '=';
        query += urlEncode(params[i].value);
    }
    return query;
}

bool buildTencentWebsocketUri(const TtsConfig& config, const TtsRequest& request, String& uri, String& error)
{
    const time_t now = time(nullptr);
    const String voiceType = request.tencentVoiceType.isEmpty() ? config.tencentVoiceType : request.tencentVoiceType;
    const float speed = request.hasTencentSpeed ? request.tencentSpeed : config.tencentSpeed;
    const float volume = request.hasTencentVolume ? request.tencentVolume : config.tencentVolume;
    TencentQueryParam params[] = {
        {"Action", "TextToStreamAudioWS"},
        {"AppId", config.tencentAppId},
        {"Codec", "pcm"},
        {"EnableSubtitle", "True"},
        {"Expired", String(static_cast<unsigned long>(now + 86400))},
        {"SampleRate", "16000"},
        {"SecretId", config.tencentSecretId},
        {"SessionId", tencentSessionId()},
        {"Speed", compactFloat(speed)},
        {"Text", request.text},
        {"Timestamp", String(static_cast<unsigned long>(now))},
        {"VoiceType", voiceType},
        {"Volume", compactFloat(volume)},
    };

    const String rawQuery = rawTencentQuery(params, sizeof(params) / sizeof(params[0]));
    const String signText = String("GET") + kTencentHost + kTencentStreamPath + "?" + rawQuery;
    String signature;
    if (!hmacSha1Base64(signText, config.tencentSecretKey, signature)) {
        error = "tencent_signature_failed";
        return false;
    }

    uri = String("wss://") + kTencentHost + kTencentStreamPath + "?" +
          encodedTencentQuery(params, sizeof(params) / sizeof(params[0])) + "&Signature=" + urlEncode(signature);
    return true;
}

String jsTimestamp()
{
    time_t now = time(nullptr);
    struct tm tmUtc;
    gmtime_r(&now, &tmUtc);
    char buffer[80];
    strftime(buffer, sizeof(buffer), "%a %b %d %Y %H:%M:%S GMT+0000 (Coordinated Universal Time)", &tmUtc);
    return String(buffer);
}

String secMsGec()
{
    constexpr uint64_t kWindowsEpoch = 11644473600ULL;
    time_t now = time(nullptr);
    uint64_t seconds = static_cast<uint64_t>(now) + kWindowsEpoch;
    seconds -= seconds % 300ULL;
    const uint64_t ticks = seconds * 10000000ULL;

    char tickBuffer[32];
    snprintf(tickBuffer, sizeof(tickBuffer), "%llu", static_cast<unsigned long long>(ticks));
    String input = String(tickBuffer) + kTrustedClientToken;
    uint8_t hash[32];
    mbedtls_sha256_ret(reinterpret_cast<const unsigned char*>(input.c_str()), input.length(), hash, 0);

    static constexpr char kHex[] = "0123456789ABCDEF";
    String result;
    result.reserve(64);
    for (uint8_t b : hash) {
        result += kHex[b >> 4];
        result += kHex[b & 0x0F];
    }
    return result;
}

bool clockLooksValid()
{
    return time(nullptr) >= 1700000000;
}

int monthIndex(const char* month)
{
    static constexpr const char* kMonths[] = {
        "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec",
    };
    for (int i = 0; i < 12; ++i) {
        if (strcmp(month, kMonths[i]) == 0) {
            return i;
        }
    }
    return -1;
}

bool parseHttpDate(const String& value, time_t& epoch)
{
    char weekday[4] = {};
    char month[4] = {};
    int day = 0;
    int year = 0;
    int hour = 0;
    int minute = 0;
    int second = 0;
    if (sscanf(value.c_str(), "%3s, %d %3s %d %d:%d:%d GMT", weekday, &day, month, &year, &hour, &minute,
               &second) != 7) {
        return false;
    }

    const int mon = monthIndex(month);
    if (mon < 0 || year < 2023 || day < 1 || day > 31 || hour < 0 || hour > 23 || minute < 0 || minute > 59 ||
        second < 0 || second > 60) {
        return false;
    }

    struct tm tmUtc = {};
    tmUtc.tm_year = year - 1900;
    tmUtc.tm_mon = mon;
    tmUtc.tm_mday = day;
    tmUtc.tm_hour = hour;
    tmUtc.tm_min = minute;
    tmUtc.tm_sec = second;
    tmUtc.tm_isdst = 0;

    setenv("TZ", "UTC0", 1);
    tzset();
    epoch = mktime(&tmUtc);
    return epoch >= 1700000000;
}

bool syncClockFromHttpDate(const char* host, const char* path)
{
    WiFiClient client;
    client.setTimeout(5000);
    if (!client.connect(host, 80)) {
        return false;
    }

    client.print(String("GET ") + path + " HTTP/1.1\r\n"
                 "Host: " + host + "\r\n"
                 "User-Agent: " + kEdgeUserAgent + "\r\n"
                 "Connection: close\r\n\r\n");

    const uint32_t start = millis();
    while (client.connected() && millis() - start < 5000) {
        const String line = client.readStringUntil('\n');
        if (line.length() == 0) {
            delay(10);
            continue;
        }
        if (line == "\r") {
            break;
        }
        if (line.startsWith("Date: ")) {
            String date = line.substring(6);
            date.trim();
            time_t epoch = 0;
            if (parseHttpDate(date, epoch)) {
                timeval tv = {};
                tv.tv_sec = epoch;
                settimeofday(&tv, nullptr);
                Serial.printf("[tts] synced clock from HTTP Date via %s\n", host);
                client.stop();
                return true;
            }
        }
    }

    client.stop();
    return false;
}

bool ensureClock()
{
    if (clockLooksValid()) {
        return true;
    }

    configTime(0, 0, "ntp.aliyun.com", "pool.ntp.org", "time.nist.gov");
    const uint32_t start = millis();
    while (!clockLooksValid() && millis() - start < 20000) {
        delay(200);
    }
    if (clockLooksValid()) {
        return true;
    }

    return syncClockFromHttpDate("www.msftconnecttest.com", "/connecttest.txt") ||
           syncClockFromHttpDate("www.microsoft.com", "/") ||
           syncClockFromHttpDate("www.baidu.com", "/");
}

String normalizeVoiceName(const String& voice)
{
    if (voice.startsWith("Microsoft Server Speech Text to Speech Voice")) {
        return voice;
    }

    const int first = voice.indexOf('-');
    const int second = first >= 0 ? voice.indexOf('-', first + 1) : -1;
    if (first <= 0 || second <= first) {
        return voice;
    }

    const String lang = voice.substring(0, first);
    String region = voice.substring(first + 1, second);
    String name = voice.substring(second + 1);
    const int nameDash = name.indexOf('-');
    if (nameDash >= 0) {
        region += "-" + name.substring(0, nameDash);
        name = name.substring(nameDash + 1);
    }

    return "Microsoft Server Speech Text to Speech Voice (" + lang + "-" + region + ", " + name + ")";
}

String voiceLang(const String& voice)
{
    if (voice.startsWith("Microsoft Server Speech Text to Speech Voice")) {
        const int open = voice.indexOf('(');
        const int comma = voice.indexOf(',', open + 1);
        return (open >= 0 && comma > open) ? voice.substring(open + 1, comma) : "zh-CN";
    }
    const int first = voice.indexOf('-');
    const int second = first >= 0 ? voice.indexOf('-', first + 1) : -1;
    return (first > 0 && second > first) ? voice.substring(0, second) : "zh-CN";
}

String speechConfigMessage()
{
    return String("X-Timestamp:") + jsTimestamp() +
           "\r\nContent-Type:application/json; charset=utf-8\r\nPath:speech.config\r\n\r\n"
           "{\"context\":{\"synthesis\":{\"audio\":{\"metadataoptions\":{"
           "\"sentenceBoundaryEnabled\":\"true\",\"wordBoundaryEnabled\":\"false\"},"
           "\"outputFormat\":\"audio-24khz-48kbitrate-mono-mp3\"}}}}\r\n";
}

String ssmlMessage(const TtsRequest& request)
{
    const String voice = normalizeVoiceName(request.voice);
    const String lang = voiceLang(request.voice);
    String ssml;
    ssml.reserve(request.text.length() + voice.length() + 256);
    ssml += "<speak version=\"1.0\" xmlns=\"http://www.w3.org/2001/10/synthesis\" ";
    ssml += "xmlns:mstts=\"https://www.w3.org/2001/mstts\" xml:lang=\"";
    ssml += xmlEscape(lang);
    ssml += "\"><voice name=\"";
    ssml += xmlEscape(voice);
    ssml += "\"><prosody pitch=\"";
    ssml += xmlEscape(request.pitch);
    ssml += "\" rate=\"";
    ssml += xmlEscape(request.rate);
    ssml += "\" volume=\"";
    ssml += xmlEscape(request.volume);
    ssml += "\">";
    ssml += xmlEscape(request.text);
    ssml += "</prosody></voice></speak>";

    return String("X-RequestId:") + connectId() +
           "\r\nContent-Type:application/ssml+xml\r\nX-Timestamp:" + jsTimestamp() +
           "Z\r\nPath:ssml\r\n\r\n" + ssml;
}

String websocketUri()
{
    const String connectionId = connectId();
    return String("wss://") + kEdgeHost +
           "/consumer/speech/synthesize/readaloud/edge/v1?TrustedClientToken=" + kTrustedClientToken +
           "&ConnectionId=" + connectionId +
           "&Sec-MS-GEC=" + secMsGec() +
           "&Sec-MS-GEC-Version=" + kSecMsGecVersion;
}

String websocketHeaders()
{
    return String("Origin: chrome-extension://jdiccldimpdaibmpdkjnbmckianbfold\r\n")
           + "Accept-Language: en-US,en;q=0.9\r\n"
           + "Cookie: muid=" + randomHex(16) + ";\r\n";
}

bool hasPath(const String& headers, const char* path)
{
    return headers.indexOf(String("Path:") + path) >= 0;
}

void processTextFrame(EdgeWsContext* ctx, const uint8_t* data, size_t len)
{
    String text;
    text.reserve(len);
    for (size_t i = 0; i < len; ++i) {
        text += static_cast<char>(data[i]);
    }
    if (hasPath(text, "turn.end")) {
        xEventGroupSetBits(ctx->events, kWsTurnEnd);
    }
}

void processBinaryFrame(EdgeWsContext* ctx, const uint8_t* data, size_t len)
{
    if (len < 2) {
        return;
    }
    const uint16_t headerLen = (static_cast<uint16_t>(data[0]) << 8) | data[1];
    if (headerLen + 2 > len) {
        xEventGroupSetBits(ctx->events, kWsError);
        return;
    }

    String headers;
    headers.reserve(headerLen);
    for (uint16_t i = 0; i < headerLen; ++i) {
        headers += static_cast<char>(data[2 + i]);
    }

    if (!hasPath(headers, "audio") || headers.indexOf("Content-Type:audio/mpeg") < 0) {
        return;
    }

    String error;
    if (!ctx->controller->appendAudioData(data + 2 + headerLen, len - 2 - headerLen, error)) {
        ctx->controller->setError(error);
        xEventGroupSetBits(ctx->events, kWsError);
    }
}

void processWsFrame(EdgeWsContext* ctx, uint8_t op, const uint8_t* data, size_t len)
{
    if (op == 0x1) {
        processTextFrame(ctx, data, len);
    } else if (op == 0x2) {
        processBinaryFrame(ctx, data, len);
    }
}

void websocketEventHandler(void* arg, esp_event_base_t, int32_t eventId, void* eventData)
{
    auto* ctx = static_cast<EdgeWsContext*>(arg);
    auto* data = static_cast<esp_websocket_event_data_t*>(eventData);

    switch (eventId) {
    case WEBSOCKET_EVENT_CONNECTED:
        xEventGroupSetBits(ctx->events, kWsConnected);
        break;
    case WEBSOCKET_EVENT_ERROR:
        xEventGroupSetBits(ctx->events, kWsError);
        break;
    case WEBSOCKET_EVENT_DISCONNECTED:
    case WEBSOCKET_EVENT_CLOSED:
        xEventGroupSetBits(ctx->events, kWsDisconnected);
        break;
    case WEBSOCKET_EVENT_DATA:
        if (!data || data->data_len <= 0 || !data->data_ptr) {
            break;
        }
        if (data->payload_offset == 0) {
            ctx->frame.clear();
            ctx->frameOp = data->op_code;
        }
        if (data->payload_len > kMaxWsFrameBytes ||
            ctx->frame.size() + static_cast<size_t>(data->data_len) > kMaxWsFrameBytes) {
            ctx->frame.clear();
            ctx->controller->setError("frame_too_large");
            xEventGroupSetBits(ctx->events, kWsError);
            break;
        }
        ctx->frame.insert(ctx->frame.end(), data->data_ptr, data->data_ptr + data->data_len);
        if (data->payload_offset + data->data_len >= data->payload_len) {
            processWsFrame(ctx, ctx->frameOp, ctx->frame.data(), ctx->frame.size());
            ctx->frame.clear();
        }
        break;
    default:
        break;
    }
}

void processTencentTextFrame(TencentWsContext* ctx, const uint8_t* data, size_t len)
{
    String text;
    text.reserve(len);
    for (size_t i = 0; i < len; ++i) {
        text += static_cast<char>(data[i]);
    }

    JsonDocument doc;
    const DeserializationError parseError = deserializeJson(doc, text);
    if (parseError == DeserializationError::Ok) {
        int code = 0;
        if (doc["code"].is<int>()) {
            code = doc["code"].as<int>();
        } else if (doc["Code"].is<int>()) {
            code = doc["Code"].as<int>();
        }
        if (code != 0) {
            const String message = doc["message"].is<const char*>() ? doc["message"].as<String>() :
                                   (doc["Message"].is<const char*>() ? doc["Message"].as<String>() : "tencent_ws_error");
            ctx->controller->setError(message.isEmpty() ? "tencent_ws_error" : message);
            xEventGroupSetBits(ctx->events, kWsError);
            return;
        }

        const bool finalValue =
            (doc["final"].is<int>() && doc["final"].as<int>() == 1) ||
            (doc["final"].is<bool>() && doc["final"].as<bool>()) ||
            (doc["Final"].is<int>() && doc["Final"].as<int>() == 1) ||
            (doc["end"].is<int>() && doc["end"].as<int>() == 1) ||
            (doc["End"].is<int>() && doc["End"].as<int>() == 1);
        if (finalValue) {
            xEventGroupSetBits(ctx->events, kWsTurnEnd);
            return;
        }
    }

    if (text.indexOf("\"final\":1") >= 0 || text.indexOf("\"final\":true") >= 0 ||
        text.indexOf("\"end\":1") >= 0 || text.indexOf("\"End\":1") >= 0) {
        xEventGroupSetBits(ctx->events, kWsTurnEnd);
    }
}

void processTencentBinaryFrame(TencentWsContext* ctx, const uint8_t* data, size_t len)
{
    String error;
    if (!ctx->controller->appendPcmAudioData(data, len, error)) {
        ctx->controller->setError(error);
        xEventGroupSetBits(ctx->events, kWsError);
        return;
    }
    if (!ctx->receivedAudio && len > 0) {
        ctx->receivedAudio = true;
        xEventGroupSetBits(ctx->events, kWsFirstAudio);
    }
}

void processTencentWsFrame(TencentWsContext* ctx, uint8_t op, const uint8_t* data, size_t len)
{
    if (op == 0x1) {
        processTencentTextFrame(ctx, data, len);
    } else if (op == 0x2) {
        processTencentBinaryFrame(ctx, data, len);
    }
}

void tencentWebsocketEventHandler(void* arg, esp_event_base_t, int32_t eventId, void* eventData)
{
    auto* ctx = static_cast<TencentWsContext*>(arg);
    auto* data = static_cast<esp_websocket_event_data_t*>(eventData);

    switch (eventId) {
    case WEBSOCKET_EVENT_CONNECTED:
        xEventGroupSetBits(ctx->events, kWsConnected);
        break;
    case WEBSOCKET_EVENT_ERROR:
        xEventGroupSetBits(ctx->events, kWsError);
        break;
    case WEBSOCKET_EVENT_DISCONNECTED:
    case WEBSOCKET_EVENT_CLOSED:
        xEventGroupSetBits(ctx->events, kWsDisconnected);
        break;
    case WEBSOCKET_EVENT_DATA:
        if (!data || data->data_len <= 0 || !data->data_ptr) {
            break;
        }
        if (data->payload_offset == 0) {
            ctx->frame.clear();
            ctx->frameOp = data->op_code;
        }
        if (data->payload_len > kMaxWsFrameBytes ||
            ctx->frame.size() + static_cast<size_t>(data->data_len) > kMaxWsFrameBytes) {
            ctx->frame.clear();
            ctx->controller->setError("frame_too_large");
            xEventGroupSetBits(ctx->events, kWsError);
            break;
        }
        ctx->frame.insert(ctx->frame.end(), data->data_ptr, data->data_ptr + data->data_len);
        if (data->payload_offset + data->data_len >= data->payload_len) {
            processTencentWsFrame(ctx, ctx->frameOp, ctx->frame.data(), ctx->frame.size());
            ctx->frame.clear();
        }
        break;
    default:
        break;
    }
}

bool validateProsody(const String& value, const char* suffix)
{
    if (value.length() < 3 || (value[0] != '+' && value[0] != '-')) {
        return false;
    }
    const String tail = suffix;
    if (!value.endsWith(tail)) {
        return false;
    }
    for (size_t i = 1; i + tail.length() < value.length(); ++i) {
        if (!isDigit(value[i])) {
            return false;
        }
    }
    return true;
}

int safeTextCut(const String& text, int maxBytes)
{
    if (text.length() <= maxBytes) {
        return text.length();
    }
    for (int i = maxBytes; i >= 320; --i) {
        const char c = text[i - 1];
        if (c == ' ' || c == '\n' || c == ',' || c == ';') {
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
}  // namespace

void TtsController::begin()
{
    if (!mutex_) {
        mutex_ = xSemaphoreCreateMutex();
    }
    if (!mutex_) {
        initError_ = "tts_mutex_failed";
        Serial.printf("[tts] init failed: %s\n", initError_.c_str());
        return;
    }
    if (!websocketMutex_) {
        websocketMutex_ = xSemaphoreCreateMutex();
    }
    if (!websocketMutex_) {
        setInitError("tts_websocket_mutex_failed");
        cleanupInitFailure();
        return;
    }

    xSemaphoreTake(mutex_, portMAX_DELAY);
    ready_ = false;
    initError_ = "";
    xSemaphoreGive(mutex_);

    M5.Speaker.setVolume(kSpeakerVolume);
    M5.Speaker.begin();
    setState(State::Idle);
    if (!synthTask_) {
        if (xTaskCreatePinnedToCore(synthThunk, "tts_synth", 12288, this, 3, &synthTask_, 1) != pdPASS) {
            synthTask_ = nullptr;
            setInitError("tts_synth_task_failed");
            cleanupInitFailure();
            return;
        }
    }
    if (!playTask_) {
        if (xTaskCreatePinnedToCore(playThunk, "tts_play", 8192, this, 3, &playTask_, 1) != pdPASS) {
            playTask_ = nullptr;
            setInitError("tts_play_task_failed");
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

void TtsController::begin(DeviceConfig& config)
{
    config_ = &config;
    begin();
}

bool TtsController::speak(const TtsRequest& request, String& error)
{
    if (!ensureReady(error)) {
        return false;
    }
    if (!validateRequest(request, error)) {
        return false;
    }

    if (isBusy()) {
        if (!request.interrupt) {
            error = "tts_busy";
            return false;
        }
        requestStop();
        if (!waitUntilIdle(4000)) {
            error = "tts_stop_timeout";
            return false;
        }
    }

    String remaining = request.text;
    bool queuedAny = false;
    while (!remaining.isEmpty()) {
        const int cut = safeTextCut(remaining, kMaxTextBytes);
        TtsRequest chunk = request;
        chunk.text = remaining.substring(0, cut);
        chunk.text.trim();
        chunk.interrupt = false;
        remaining = remaining.substring(cut);
        if (chunk.text.isEmpty()) {
            continue;
        }
        if (!enqueue(chunk, error, 4000)) {
            return false;
        }
        queuedAny = true;
    }

    if (!queuedAny) {
        error = "missing_text";
        return false;
    }
    return true;
}

bool TtsController::enqueue(const TtsRequest& request, String& error, uint32_t timeoutMs)
{
    if (!ensureReady(error)) {
        return false;
    }
    if (!validateRequest(request, error)) {
        return false;
    }

    if (request.interrupt) {
        requestStop();
        waitUntilIdle(4000);
    }

    const uint32_t start = millis();
    while (true) {
        xSemaphoreTake(mutex_, portMAX_DELAY);
        const bool ok = enqueueLocked(request, error);
        xSemaphoreGive(mutex_);
        if (ok) {
            if (synthTask_) {
                xTaskNotifyGive(synthTask_);
            }
            return true;
        }
        if (error != "text_queue_full" || timeoutMs == 0 || millis() - start >= timeoutMs) {
            return false;
        }
        delay(25);
    }
}

bool TtsController::stop(String& error)
{
    if (!ensureReady(error)) {
        return false;
    }
    if (!isBusy()) {
        error = "tts_idle";
        return false;
    }
    requestStop();
    return true;
}

void TtsController::setMuted(bool muted)
{
    if (!mutex_) {
        return;
    }
    xSemaphoreTake(mutex_, portMAX_DELAY);
    muted_ = muted;
    updatedMs_ = millis();
    xSemaphoreGive(mutex_);
    M5.Speaker.setVolume(muted ? 0 : kSpeakerVolume);
    M5.Speaker.setChannelVolume(kSpeakerChannel, muted ? 0 : 255);
}

TtsStatus TtsController::status() const
{
    if (!mutex_) {
        TtsStatus result;
        result.state = "error";
        result.lastError = initError_.isEmpty() ? "tts_not_ready" : initError_;
        return result;
    }
    xSemaphoreTake(mutex_, portMAX_DELAY);
    TtsStatus result = snapshotLocked();
    xSemaphoreGive(mutex_);
    applyConfigStatus(result);
    return result;
}

bool TtsController::isBusy() const
{
    String ignored;
    if (!ensureReady(ignored)) {
        return false;
    }
    xSemaphoreTake(mutex_, portMAX_DELAY);
    const bool busy = synthesizing_ || playing_ || textQueue_.size() > 0 || audioQueueCount_ > 0 || hasPcmStreamLocked();
    xSemaphoreGive(mutex_);
    return busy;
}

bool TtsController::isConfigured(String& error) const
{
    TtsConfig config;
    if (!getCurrentTtsConfig(config, error)) {
        return false;
    }
    if (config.provider.isEmpty()) {
        error = "tts_not_configured";
        return false;
    }
    if (config.provider == "tencent" && !isTencentConfigured(config)) {
        error = "tencent_tts_not_configured";
        return false;
    }
    error = "";
    return true;
}

void TtsController::synthThunk(void* arg)
{
    static_cast<TtsController*>(arg)->synthLoop();
}

void TtsController::playThunk(void* arg)
{
    static_cast<TtsController*>(arg)->playLoop();
}

void TtsController::synthLoop()
{
    while (true) {
        String readyError;
        if (!ensureReady(readyError)) {
            delay(100);
            continue;
        }
        if (shouldStop()) {
            delay(20);
            continue;
        }

        TtsRequest request;
        if (!popTextRequest(request)) {
            ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(100));
            continue;
        }

        while (!shouldStop()) {
            xSemaphoreTake(mutex_, portMAX_DELAY);
            const bool hasSpace = audioQueueCount_ < kMaxAudioQueueItems;
            xSemaphoreGive(mutex_);
            if (hasSpace) {
                break;
            }
            delay(25);
        }

        const uint32_t now = millis();
        if (lastSynthesisAtMs_ > 0 && now - lastSynthesisAtMs_ < kMinSynthesisIntervalMs) {
            delay(kMinSynthesisIntervalMs - (now - lastSynthesisAtMs_));
        }

        resetAudioBuffer();
        xSemaphoreTake(mutex_, portMAX_DELAY);
        activeRequest_ = request;
        synthesizing_ = true;
        state_ = State::Synthesizing;
        updatedMs_ = millis();
        xSemaphoreGive(mutex_);

        String error;
        const bool ok = synthesize(request, error);
        lastSynthesisAtMs_ = millis();

        xSemaphoreTake(mutex_, portMAX_DELAY);
        synthesizing_ = false;
        const String completedProvider = activeProvider_;
        xSemaphoreGive(mutex_);

        if (ok && completedProvider == "tencent" && !shouldStop()) {
            releaseAudioBuffer();
            consecutiveSynthErrors_ = 0;
        } else if (ok && audioSize_ > 0 && !shouldStop()) {
            uint8_t* data = audioData_;
            const size_t size = audioSize_;
            audioData_ = nullptr;
            audioSize_ = 0;
            audioCapacity_ = 0;
            if (!pushAudioItem(data, size, error)) {
                heap_caps_free(data);
                setError(error);
            } else {
                consecutiveSynthErrors_ = 0;
            }
        } else {
            releaseAudioBuffer();
            if (!shouldStop() && !error.isEmpty()) {
                consecutiveSynthErrors_++;
                Serial.printf("[tts] sentence skipped: %s\n", error.c_str());
                if (consecutiveSynthErrors_ >= 3) {
                    setError(error);
                    requestStop();
                }
            }
        }
    }
}

void TtsController::playLoop()
{
    while (true) {
        String readyError;
        if (!ensureReady(readyError)) {
            delay(100);
            continue;
        }
        String pcmError;
        if (playPcmStream(pcmError)) {
            if (!pcmError.isEmpty() && !shouldStop()) {
                setError(pcmError);
            }
            continue;
        }
        AudioQueueItem item;
        if (!popAudioItem(item)) {
            if (!isBusy()) {
                setState(State::Idle);
            }
            delay(20);
            continue;
        }

        xSemaphoreTake(mutex_, portMAX_DELAY);
        playing_ = true;
        playingAudioBytes_ = item.size;
        state_ = State::Playing;
        updatedMs_ = millis();
        xSemaphoreGive(mutex_);

        String error;
        const bool ok = playMp3(item.data, item.size, error);
        if (item.data) {
            heap_caps_free(item.data);
        }

        xSemaphoreTake(mutex_, portMAX_DELAY);
        playing_ = false;
        playingAudioBytes_ = 0;
        if (ok && !stopRequested_) {
            spokenCount_++;
        }
        updatedMs_ = millis();
        xSemaphoreGive(mutex_);

        if (!ok && !shouldStop()) {
            setError(error.isEmpty() ? "playback_failed" : error);
        }
    }
}

bool TtsController::synthesize(const TtsRequest& request, String& error)
{
    TtsConfig config;
    if (!getCurrentTtsConfig(config, error)) {
        return false;
    }
    if (config.provider.isEmpty()) {
        error = "tts_not_configured";
        return false;
    }

    if (config.provider == "edge") {
        xSemaphoreTake(mutex_, portMAX_DELAY);
        activeProvider_ = "edge";
        xSemaphoreGive(mutex_);
        return synthesizeEdge(request, error);
    }

    if (config.provider != "tencent") {
        error = "tts_not_configured";
        return false;
    }
    if (!isTencentConfigured(config)) {
        error = "tencent_tts_not_configured";
        return false;
    }

    xSemaphoreTake(mutex_, portMAX_DELAY);
    activeProvider_ = "tencent";
    xSemaphoreGive(mutex_);

    String tencentError;
    const bool tencentOk = synthesizeTencent(request, config, tencentError);
    if (tencentOk || shouldStop()) {
        error = tencentError;
        return tencentOk;
    }

    if (!config.fallbackEnabled) {
        error = tencentError.isEmpty() ? "tencent_tts_failed" : tencentError;
        return false;
    }

    xSemaphoreTake(mutex_, portMAX_DELAY);
    lastFallbackReason_ = tencentError.isEmpty() ? "tencent_tts_failed" : tencentError;
    activeProvider_ = "edge";
    lastError_ = "";
    xSemaphoreGive(mutex_);
    Serial.printf("[tts] Tencent failed (%s), falling back to EdgeTTS\n", lastFallbackReason_.c_str());

    error = "";
    return synthesizeEdge(request, error);
}

bool TtsController::synthesizeEdge(const TtsRequest& request, String& error)
{
    if (WiFi.status() != WL_CONNECTED) {
        error = "no_wifi";
        return false;
    }

    if (!ensureClock()) {
        error = "time_sync_failed";
        return false;
    }

    EventGroupHandle_t events = xEventGroupCreate();
    if (!events) {
        error = "event_group_failed";
        return false;
    }

    EdgeWsContext context;
    context.controller = this;
    context.events = events;

    const String uri = websocketUri();
    const String headers = websocketHeaders();

    esp_websocket_client_config_t config = {};
    config.uri = uri.c_str();
    config.headers = headers.c_str();
    config.user_agent = kEdgeUserAgent;
    config.cert_pem = kMicrosoftTlsCaPem;
    config.buffer_size = 4096;
    config.task_stack = 8192;
    config.task_prio = 2;
    config.disable_auto_reconnect = true;

    esp_websocket_client_handle_t client = esp_websocket_client_init(&config);
    if (!client) {
        vEventGroupDelete(events);
        error = "websocket_init_failed";
        return false;
    }

    xSemaphoreTake(websocketMutex_, portMAX_DELAY);
    websocketClient_ = client;
    xSemaphoreGive(websocketMutex_);

    esp_websocket_register_events(client, WEBSOCKET_EVENT_ANY, websocketEventHandler, &context);
    if (esp_websocket_client_start(client) != ESP_OK) {
        error = "websocket_start_failed";
    } else {
        EventBits_t bits = xEventGroupWaitBits(events, kWsConnected | kWsError | kWsDisconnected, pdFALSE, pdFALSE,
                                               pdMS_TO_TICKS(15000));
        if (bits & kWsConnected) {
            setState(State::Synthesizing);
            const String speech = speechConfigMessage();
            const String ssml = ssmlMessage(request);
            if (esp_websocket_client_send_text(client, speech.c_str(), speech.length(), pdMS_TO_TICKS(5000)) < 0 ||
                esp_websocket_client_send_text(client, ssml.c_str(), ssml.length(), pdMS_TO_TICKS(5000)) < 0) {
                error = "websocket_send_failed";
            } else {
                bits = 0;
                const uint32_t synthStart = millis();
                while (!shouldStop() && !(bits & (kWsTurnEnd | kWsError)) && millis() - synthStart < 60000) {
                    bits = xEventGroupWaitBits(events, kWsTurnEnd | kWsError | kWsDisconnected, pdFALSE, pdFALSE,
                                               pdMS_TO_TICKS(250));
                }
                if (shouldStop()) {
                    error = "";
                } else if (bits & kWsError) {
                    error = lastError_.isEmpty() ? "websocket_error" : lastError_;
                } else if (!(bits & kWsTurnEnd)) {
                    error = "synthesis_timeout";
                } else if (audioSize_ == 0) {
                    error = "no_audio";
                }
            }
        } else if (bits & kWsError) {
            error = "websocket_error";
        } else {
            error = "websocket_connect_timeout";
        }
    }

    xSemaphoreTake(websocketMutex_, portMAX_DELAY);
    if (websocketClient_ == client) {
        websocketClient_ = nullptr;
    }
    if (esp_websocket_client_is_connected(client)) {
        esp_websocket_client_close(client, pdMS_TO_TICKS(1000));
    }
    esp_websocket_client_stop(client);
    esp_websocket_client_destroy(client);
    xSemaphoreGive(websocketMutex_);

    vEventGroupDelete(events);
    return error.isEmpty();
}

bool TtsController::synthesizeTencent(const TtsRequest& request, const TtsConfig& config, String& error)
{
    if (WiFi.status() != WL_CONNECTED) {
        error = "no_wifi";
        return false;
    }

    if (!ensureClock()) {
        error = "time_sync_failed";
        return false;
    }

    String uri;
    if (!buildTencentWebsocketUri(config, request, uri, error)) {
        return false;
    }

    EventGroupHandle_t events = xEventGroupCreate();
    if (!events) {
        error = "event_group_failed";
        return false;
    }

    if (!startPcmStream(error)) {
        vEventGroupDelete(events);
        return false;
    }

    TencentWsContext context;
    context.controller = this;
    context.events = events;

    esp_websocket_client_config_t wsConfig = {};
    wsConfig.uri = uri.c_str();
    wsConfig.user_agent = kTencentUserAgent;
    wsConfig.cert_pem = kGlobalSignRootR3Pem;
    wsConfig.buffer_size = 4096;
    wsConfig.task_stack = 8192;
    wsConfig.task_prio = 2;
    wsConfig.disable_auto_reconnect = true;
    wsConfig.skip_cert_common_name_check = true;

    esp_websocket_client_handle_t client = esp_websocket_client_init(&wsConfig);
    if (!client) {
        xSemaphoreTake(mutex_, portMAX_DELAY);
        clearPcmStreamLocked();
        xSemaphoreGive(mutex_);
        vEventGroupDelete(events);
        error = "websocket_init_failed";
        return false;
    }

    xSemaphoreTake(websocketMutex_, portMAX_DELAY);
    websocketClient_ = client;
    xSemaphoreGive(websocketMutex_);

    const uint32_t enqueueAt = millis();
    uint32_t connectedAt = 0;
    uint32_t firstAudioAt = 0;
    esp_websocket_register_events(client, WEBSOCKET_EVENT_ANY, tencentWebsocketEventHandler, &context);
    setState(State::Connecting);
    if (esp_websocket_client_start(client) != ESP_OK) {
        error = "websocket_start_failed";
    } else {
        EventBits_t bits = xEventGroupWaitBits(events, kWsConnected | kWsError | kWsDisconnected, pdFALSE, pdFALSE,
                                               pdMS_TO_TICKS(15000));
        if (bits & kWsConnected) {
            connectedAt = millis();
            Serial.printf("[tts] Tencent WS connected in %lu ms\n", static_cast<unsigned long>(connectedAt - enqueueAt));
            setState(State::Synthesizing);

            bits = 0;
            const uint32_t synthStart = millis();
            while (!shouldStop() && !(bits & (kWsTurnEnd | kWsError)) && millis() - synthStart < 60000) {
                bits = xEventGroupWaitBits(events, kWsTurnEnd | kWsError | kWsDisconnected | kWsFirstAudio, pdFALSE,
                                           pdFALSE, pdMS_TO_TICKS(250));
                if ((bits & kWsFirstAudio) && firstAudioAt == 0) {
                    firstAudioAt = millis();
                    Serial.printf("[tts] Tencent first PCM chunk in %lu ms\n",
                                  static_cast<unsigned long>(firstAudioAt - enqueueAt));
                }
                if ((bits & kWsDisconnected) && !(bits & kWsTurnEnd)) {
                    break;
                }
            }
            if (shouldStop()) {
                error = "";
            } else if (bits & kWsError) {
                error = lastError_.isEmpty() ? "websocket_error" : lastError_;
            } else if (!(bits & kWsTurnEnd)) {
                error = (bits & kWsDisconnected) ? "websocket_disconnected" : "synthesis_timeout";
            } else if (!context.receivedAudio) {
                error = "no_audio";
            }
        } else if (bits & kWsError) {
            error = "websocket_error";
        } else {
            error = "websocket_connect_timeout";
        }
    }

    xSemaphoreTake(websocketMutex_, portMAX_DELAY);
    if (websocketClient_ == client) {
        websocketClient_ = nullptr;
    }
    if (esp_websocket_client_is_connected(client)) {
        esp_websocket_client_close(client, pdMS_TO_TICKS(1000));
    }
    esp_websocket_client_stop(client);
    esp_websocket_client_destroy(client);
    xSemaphoreGive(websocketMutex_);

    if (error.isEmpty() && !shouldStop()) {
        finishPcmStream();
        const uint32_t waitStart = millis();
        while (!shouldStop() && !isPcmStreamIdle() && millis() - waitStart < 60000) {
            delay(20);
        }
        if (!shouldStop() && !isPcmStreamIdle()) {
            error = "pcm_playback_timeout";
        }
    } else {
        M5.Speaker.stop(kSpeakerChannel);
        xSemaphoreTake(mutex_, portMAX_DELAY);
        clearPcmStreamLocked();
        xSemaphoreGive(mutex_);
    }

    vEventGroupDelete(events);
    return !shouldStop() && error.isEmpty();
}

bool TtsController::playMp3(const uint8_t* data, size_t size, String& error)
{
    if (!data || size == 0) {
        error = "no_audio";
        return false;
    }

    M5.Speaker.begin();
    M5.Speaker.setVolume(isMuted() ? 0 : kSpeakerVolume);
    M5.Speaker.setChannelVolume(kSpeakerChannel, isMuted() ? 0 : 255);
    M5.Speaker.stop(kSpeakerChannel);

    MemoryAudioFileSource source(data, static_cast<uint32_t>(size));
    auto* output = new AudioOutputM5Speaker(&M5.Speaker, kSpeakerChannel);
    auto* mp3 = new AudioGeneratorMP3();
    if (!output || !mp3) {
        delete output;
        delete mp3;
        error = "play_alloc_failed";
        return false;
    }

    if (!mp3->begin(&source, output)) {
        delete mp3;
        delete output;
        error = "mp3_begin_failed";
        return false;
    }

    while (mp3->isRunning() && !shouldStop()) {
        const bool muted = isMuted();
        M5.Speaker.setVolume(muted ? 0 : kSpeakerVolume);
        M5.Speaker.setChannelVolume(kSpeakerChannel, muted ? 0 : 255);
        if (!mp3->loop()) {
            break;
        }
        delay(1);
    }

    mp3->stop();
    output->stop();
    delete mp3;
    delete output;
    return !shouldStop();
}

bool TtsController::playPcmStream(String& error)
{
    error = "";
    if (!mutex_) {
        return false;
    }

    static constexpr size_t kReadBufferBytes = kPcmPlayBufferSamples * sizeof(int16_t);
    size_t bytesToPlay = 0;

    xSemaphoreTake(mutex_, portMAX_DELAY);
    if (!hasPcmStreamLocked()) {
        xSemaphoreGive(mutex_);
        return false;
    }

    if (stopRequested_) {
        clearPcmStreamLocked();
        playing_ = false;
        playingAudioBytes_ = 0;
        updatedMs_ = millis();
        xSemaphoreGive(mutex_);
        return true;
    }

    if (!pcmStartedPlaying_) {
        if (pcmStreamActive_ && pcmSize_ < kPcmStartBufferBytes) {
            xSemaphoreGive(mutex_);
            delay(10);
            return true;
        }
        const size_t bufferedBytes = pcmSize_;
        const bool muted = muted_;
        pcmStartedPlaying_ = true;
        playing_ = true;
        state_ = State::Playing;
        updatedMs_ = millis();
        xSemaphoreGive(mutex_);

        M5.Speaker.begin();
        M5.Speaker.setVolume(muted ? 0 : 220);
        M5.Speaker.setChannelVolume(kSpeakerChannel, muted ? 0 : 255);
        M5.Speaker.stop(kSpeakerChannel);
        Serial.printf("[tts] Tencent PCM play start, buffered=%u bytes\n", static_cast<unsigned>(bufferedBytes));
        return true;
    }

    if (pcmSize_ < sizeof(int16_t)) {
        if (!pcmStreamActive_ && pcmStreamFinished_) {
            if (!muted_ && M5.Speaker.isPlaying(kSpeakerChannel) > 0) {
                xSemaphoreGive(mutex_);
                delay(5);
                return true;
            }
            const bool countSpoken = pcmStartedPlaying_ && !stopRequested_ && pcmPlayedBytes_ > 0;
            clearPcmStreamLocked();
            playing_ = false;
            playingAudioBytes_ = 0;
            if (countSpoken) {
                spokenCount_++;
            }
            if (textQueue_.empty() && audioQueueCount_ == 0) {
                state_ = State::Idle;
            }
            updatedMs_ = millis();
            xSemaphoreGive(mutex_);
            return true;
        }
        xSemaphoreGive(mutex_);
        delay(5);
        return true;
    }

    const bool muted = muted_;
    if (M5.Speaker.isPlaying(kSpeakerChannel) >= 2) {
        xSemaphoreGive(mutex_);
        delay(2);
        return true;
    }

    bytesToPlay = std::min(pcmSize_, kReadBufferBytes);
    bytesToPlay -= bytesToPlay % sizeof(int16_t);
    int16_t* samples = pcmPlayBuffers_[pcmPlayBufferSlot_];
    uint8_t* sampleBytes = reinterpret_cast<uint8_t*>(samples);
    const size_t first = std::min(bytesToPlay, pcmCapacity_ - pcmRead_);
    memcpy(sampleBytes, pcmBuffer_ + pcmRead_, first);
    if (first < bytesToPlay) {
        memcpy(sampleBytes + first, pcmBuffer_, bytesToPlay - first);
    }
    const size_t sampleCount = bytesToPlay / sizeof(int16_t);
    for (size_t i = 0; i < sampleCount; ++i) {
        int32_t value = (static_cast<int32_t>(samples[i]) * kTencentPcmGainQ8) >> 8;
        if (value > INT16_MAX) {
            value = INT16_MAX;
        } else if (value < INT16_MIN) {
            value = INT16_MIN;
        }
        samples[i] = static_cast<int16_t>(value);
    }
    pcmRead_ = (pcmRead_ + bytesToPlay) % pcmCapacity_;
    pcmSize_ -= bytesToPlay;
    pcmPlayedBytes_ += bytesToPlay;
    playingAudioBytes_ = pcmSize_;
    pcmPlayBufferSlot_ = pcmPlayBufferSlot_ < 2 ? pcmPlayBufferSlot_ + 1 : 0;
    updatedMs_ = millis();
    xSemaphoreGive(mutex_);

    M5.Speaker.setVolume(muted ? 0 : 220);
    M5.Speaker.setChannelVolume(kSpeakerChannel, muted ? 0 : 255);
    M5.Speaker.playRaw(samples, sampleCount, kPcmSampleRate, false, 1, kSpeakerChannel, false);
    delay(1);
    return true;
}

void TtsController::requestStop()
{
    xSemaphoreTake(mutex_, portMAX_DELAY);
    stopRequested_ = true;
    clearQueuesLocked();
    clearPcmStreamLocked();
    if (state_ != State::Idle && state_ != State::Error) {
        state_ = State::Stopping;
        updatedMs_ = millis();
    }
    xSemaphoreGive(mutex_);

    M5.Speaker.stop(kSpeakerChannel);
    if (websocketMutex_) {
        xSemaphoreTake(websocketMutex_, portMAX_DELAY);
        if (websocketClient_) {
            esp_websocket_client_stop(static_cast<esp_websocket_client_handle_t>(websocketClient_));
        }
        xSemaphoreGive(websocketMutex_);
    }
    releaseAudioBuffer();
}

bool TtsController::enqueueLocked(const TtsRequest& request, String& error)
{
    const size_t requestBytes = request.text.length();
    if (requestBytes > kMaxTextBytes) {
        error = "text_too_large";
        return false;
    }
    if (textQueueBytes_ + requestBytes > kMaxTextQueueBytes) {
        error = "text_queue_full";
        return false;
    }

    textQueue_.push_back(request);
    textQueueBytes_ += requestBytes;
    queuedCount_++;
    lastError_ = "";
    stopRequested_ = false;
    if (!playing_ && !synthesizing_) {
        state_ = State::Queued;
    }
    updatedMs_ = millis();
    return true;
}

bool TtsController::popTextRequest(TtsRequest& request)
{
    xSemaphoreTake(mutex_, portMAX_DELAY);
    if (textQueue_.empty() || audioQueueCount_ >= kMaxAudioQueueItems || hasPcmStreamLocked()) {
        xSemaphoreGive(mutex_);
        return false;
    }
    request = textQueue_.front();
    textQueueBytes_ -= request.text.length();
    textQueue_.erase(textQueue_.begin());
    xSemaphoreGive(mutex_);
    return true;
}

bool TtsController::pushAudioItem(uint8_t* data, size_t size, String& error)
{
    if (!data || size == 0) {
        error = "no_audio";
        return false;
    }

    xSemaphoreTake(mutex_, portMAX_DELAY);
    if (audioQueueCount_ >= kMaxAudioQueueItems) {
        xSemaphoreGive(mutex_);
        error = "audio_queue_full";
        return false;
    }
    audioQueue_[audioQueueCount_++] = AudioQueueItem{data, size};
    if (!playing_) {
        state_ = State::Queued;
    }
    updatedMs_ = millis();
    xSemaphoreGive(mutex_);
    return true;
}

bool TtsController::popAudioItem(AudioQueueItem& item)
{
    xSemaphoreTake(mutex_, portMAX_DELAY);
    if (audioQueueCount_ == 0) {
        xSemaphoreGive(mutex_);
        return false;
    }
    item = audioQueue_[0];
    for (size_t i = 1; i < audioQueueCount_; ++i) {
        audioQueue_[i - 1] = audioQueue_[i];
    }
    audioQueueCount_--;
    audioQueue_[audioQueueCount_] = AudioQueueItem{};
    xSemaphoreGive(mutex_);
    return true;
}

void TtsController::clearQueuesLocked()
{
    textQueue_.clear();
    textQueueBytes_ = 0;
    for (size_t i = 0; i < audioQueueCount_; ++i) {
        if (audioQueue_[i].data) {
            heap_caps_free(audioQueue_[i].data);
        }
        audioQueue_[i] = AudioQueueItem{};
    }
    audioQueueCount_ = 0;
}

void TtsController::cleanupInitFailure()
{
    if (synthTask_) {
        vTaskDelete(synthTask_);
        synthTask_ = nullptr;
    }
    if (playTask_) {
        vTaskDelete(playTask_);
        playTask_ = nullptr;
    }

    if (websocketClient_) {
        esp_websocket_client_stop(static_cast<esp_websocket_client_handle_t>(websocketClient_));
        websocketClient_ = nullptr;
    }

    if (mutex_) {
        xSemaphoreTake(mutex_, portMAX_DELAY);
        clearQueuesLocked();
        clearPcmStreamLocked();
        if (audioData_) {
            heap_caps_free(audioData_);
            audioData_ = nullptr;
            audioSize_ = 0;
            audioCapacity_ = 0;
        }
        ready_ = false;
        synthesizing_ = false;
        playing_ = false;
        playingAudioBytes_ = 0;
        xSemaphoreGive(mutex_);
    } else {
        textQueue_.clear();
        textQueueBytes_ = 0;
        audioQueueCount_ = 0;
    }

    releasePcmBuffer();

    if (websocketMutex_) {
        vSemaphoreDelete(websocketMutex_);
        websocketMutex_ = nullptr;
    }
    if (mutex_) {
        vSemaphoreDelete(mutex_);
        mutex_ = nullptr;
    }
}

bool TtsController::ensureReady(String& error) const
{
    if (!mutex_) {
        error = "tts_not_ready";
        return false;
    }
    xSemaphoreTake(mutex_, portMAX_DELAY);
    const bool ready = ready_;
    xSemaphoreGive(mutex_);
    if (!ready) {
        error = "tts_not_ready";
        return false;
    }
    return true;
}

void TtsController::setInitError(const String& error)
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
    Serial.printf("[tts] init failed: %s\n", error.c_str());
}

bool TtsController::validateRequest(const TtsRequest& request, String& error) const
{
    if (request.text.isEmpty()) {
        error = "missing_text";
        return false;
    }
    if (request.text.length() > kMaxRequestTextBytes) {
        error = "text_too_large";
        return false;
    }
    if (request.voice.isEmpty() || request.voice.length() > 120) {
        error = "invalid_voice";
        return false;
    }
    if (!validateProsody(request.rate, "%")) {
        error = "invalid_rate";
        return false;
    }
    if (!validateProsody(request.volume, "%")) {
        error = "invalid_volume";
        return false;
    }
    if (!validateProsody(request.pitch, "Hz")) {
        error = "invalid_pitch";
        return false;
    }
    if (!request.tencentVoiceType.isEmpty()) {
        if (request.tencentVoiceType.length() > 24) {
            error = "invalid_tencent_voice_type";
            return false;
        }
        for (size_t i = 0; i < request.tencentVoiceType.length(); ++i) {
            if (!isDigit(request.tencentVoiceType[i])) {
                error = "invalid_tencent_voice_type";
                return false;
            }
        }
    }
    if (request.hasTencentSpeed && (request.tencentSpeed < -2.0f || request.tencentSpeed > 6.0f)) {
        error = "invalid_tencent_speed";
        return false;
    }
    if (request.hasTencentVolume && (request.tencentVolume < -10.0f || request.tencentVolume > 10.0f)) {
        error = "invalid_tencent_volume";
        return false;
    }
    if (!isConfigured(error)) {
        return false;
    }
    if (WiFi.status() != WL_CONNECTED) {
        error = "no_wifi";
        return false;
    }
    return true;
}

bool TtsController::getCurrentTtsConfig(TtsConfig& config, String& error) const
{
    if (!config_) {
        error = "tts_not_configured";
        return false;
    }
    if (!config_->getTtsConfig(config)) {
        error = "config_read_failed";
        return false;
    }
    return true;
}

bool TtsController::isTencentConfigured(const TtsConfig& config) const
{
    return !config.tencentAppId.isEmpty() && !config.tencentSecretId.isEmpty() && !config.tencentSecretKey.isEmpty() &&
           !config.tencentVoiceType.isEmpty();
}

bool TtsController::isMuted() const
{
    if (!mutex_) {
        return false;
    }
    xSemaphoreTake(mutex_, portMAX_DELAY);
    const bool muted = muted_;
    xSemaphoreGive(mutex_);
    return muted;
}

bool TtsController::waitUntilIdle(uint32_t timeoutMs) const
{
    const uint32_t start = millis();
    while (isBusy() && millis() - start < timeoutMs) {
        delay(20);
    }
    return !isBusy();
}

bool TtsController::shouldStop() const
{
    if (!mutex_) {
        return true;
    }
    xSemaphoreTake(mutex_, portMAX_DELAY);
    const bool stop = stopRequested_;
    xSemaphoreGive(mutex_);
    return stop;
}

bool TtsController::appendAudioData(const uint8_t* data, size_t len, String& error)
{
    if (!data || len == 0) {
        return true;
    }
    if (!mutex_) {
        error = "tts_not_ready";
        return false;
    }

    xSemaphoreTake(mutex_, portMAX_DELAY);
    if (len > kMaxAudioBytes - audioSize_) {
        xSemaphoreGive(mutex_);
        error = "audio_too_large";
        return false;
    }

    if (audioSize_ + len > audioCapacity_) {
        size_t nextCapacity = audioCapacity_ == 0 ? 32768 : audioCapacity_;
        while (nextCapacity < audioSize_ + len) {
            nextCapacity *= 2;
        }
        nextCapacity = std::min(nextCapacity, kMaxAudioBytes);

        uint8_t* next = static_cast<uint8_t*>(
            heap_caps_realloc(audioData_, nextCapacity, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
        if (!next && nextCapacity <= kMaxInternalAudioFallbackBytes) {
            next = static_cast<uint8_t*>(heap_caps_realloc(audioData_, nextCapacity, MALLOC_CAP_8BIT));
        }
        if (!next) {
            xSemaphoreGive(mutex_);
            error = "audio_alloc_failed";
            return false;
        }
        audioData_ = next;
        audioCapacity_ = nextCapacity;
    }

    memcpy(audioData_ + audioSize_, data, len);
    audioSize_ += len;
    updatedMs_ = millis();
    xSemaphoreGive(mutex_);
    return true;
}

bool TtsController::startPcmStream(String& error)
{
    if (!mutex_) {
        error = "tts_not_ready";
        return false;
    }
    if (!pcmBuffer_) {
        pcmBuffer_ = static_cast<uint8_t*>(heap_caps_malloc(kPcmRingBytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
        if (!pcmBuffer_) {
            pcmBuffer_ = static_cast<uint8_t*>(heap_caps_malloc(kPcmInternalFallbackRingBytes, MALLOC_CAP_8BIT));
            if (!pcmBuffer_) {
                error = "pcm_buffer_alloc_failed";
                return false;
            }
            pcmCapacity_ = kPcmInternalFallbackRingBytes;
        } else {
            pcmCapacity_ = kPcmRingBytes;
        }
    }

    xSemaphoreTake(mutex_, portMAX_DELAY);
    clearPcmStreamLocked();
    pcmStreamActive_ = true;
    pcmStreamFinished_ = false;
    pcmStartedPlaying_ = false;
    pcmReceivedBytes_ = 0;
    pcmPlayedBytes_ = 0;
    updatedMs_ = millis();
    xSemaphoreGive(mutex_);
    return true;
}

bool TtsController::appendPcmAudioData(const uint8_t* data, size_t len, String& error)
{
    if (!data || len == 0) {
        return true;
    }
    if (!mutex_ || !pcmBuffer_ || pcmCapacity_ == 0) {
        error = "pcm_stream_not_ready";
        return false;
    }

    size_t written = 0;
    const uint32_t start = millis();
    while (written < len) {
        if (shouldStop()) {
            return true;
        }

        xSemaphoreTake(mutex_, portMAX_DELAY);
        if (!pcmStreamActive_) {
            xSemaphoreGive(mutex_);
            error = "pcm_stream_closed";
            return false;
        }

        const size_t space = pcmCapacity_ - pcmSize_;
        if (space > 0) {
            const size_t chunk = std::min(space, len - written);
            const size_t first = std::min(chunk, pcmCapacity_ - pcmWrite_);
            memcpy(pcmBuffer_ + pcmWrite_, data + written, first);
            if (first < chunk) {
                memcpy(pcmBuffer_, data + written + first, chunk - first);
            }
            pcmWrite_ = (pcmWrite_ + chunk) % pcmCapacity_;
            pcmSize_ += chunk;
            pcmReceivedBytes_ += chunk;
            playingAudioBytes_ = pcmSize_;
            updatedMs_ = millis();
            xSemaphoreGive(mutex_);
            written += chunk;
            continue;
        }
        xSemaphoreGive(mutex_);

        if (millis() - start > 2000) {
            error = "pcm_buffer_full";
            return false;
        }
        delay(5);
    }
    return true;
}

void TtsController::finishPcmStream()
{
    if (!mutex_) {
        return;
    }
    xSemaphoreTake(mutex_, portMAX_DELAY);
    pcmStreamActive_ = false;
    pcmStreamFinished_ = true;
    updatedMs_ = millis();
    xSemaphoreGive(mutex_);
}

void TtsController::resetAudioBuffer()
{
    if (!mutex_) {
        return;
    }
    xSemaphoreTake(mutex_, portMAX_DELAY);
    audioSize_ = 0;
    xSemaphoreGive(mutex_);
}

void TtsController::releaseAudioBuffer()
{
    if (!mutex_) {
        return;
    }
    xSemaphoreTake(mutex_, portMAX_DELAY);
    if (audioData_) {
        heap_caps_free(audioData_);
    }
    audioData_ = nullptr;
    audioSize_ = 0;
    audioCapacity_ = 0;
    xSemaphoreGive(mutex_);
}

void TtsController::releasePcmBuffer()
{
    if (pcmBuffer_) {
        heap_caps_free(pcmBuffer_);
    }
    pcmBuffer_ = nullptr;
    pcmCapacity_ = 0;
    pcmRead_ = 0;
    pcmWrite_ = 0;
    pcmSize_ = 0;
    pcmStreamActive_ = false;
    pcmStreamFinished_ = false;
    pcmStartedPlaying_ = false;
    pcmReceivedBytes_ = 0;
    pcmPlayedBytes_ = 0;
    pcmPlayBufferSlot_ = 0;
}

void TtsController::clearPcmStreamLocked()
{
    const bool wasPcmPlaying = pcmStartedPlaying_ || pcmStreamActive_ || pcmStreamFinished_ || pcmSize_ > 0;
    pcmRead_ = 0;
    pcmWrite_ = 0;
    pcmSize_ = 0;
    pcmStreamActive_ = false;
    pcmStreamFinished_ = false;
    pcmStartedPlaying_ = false;
    pcmReceivedBytes_ = 0;
    pcmPlayedBytes_ = 0;
    pcmPlayBufferSlot_ = 0;
    if (wasPcmPlaying) {
        playing_ = false;
        playingAudioBytes_ = 0;
    }
}

bool TtsController::hasPcmStreamLocked() const
{
    return pcmStreamActive_ || pcmStreamFinished_ || pcmSize_ > 0;
}

bool TtsController::isPcmStreamIdle() const
{
    if (!mutex_) {
        return true;
    }
    xSemaphoreTake(mutex_, portMAX_DELAY);
    const bool idle = !hasPcmStreamLocked();
    xSemaphoreGive(mutex_);
    return idle;
}

void TtsController::setState(State state)
{
    if (!mutex_) {
        return;
    }
    xSemaphoreTake(mutex_, portMAX_DELAY);
    state_ = state;
    updatedMs_ = millis();
    if (state == State::Idle) {
        stopRequested_ = false;
    }
    xSemaphoreGive(mutex_);
}

void TtsController::setError(const String& error)
{
    if (!mutex_) {
        initError_ = error;
        Serial.printf("[tts] error: %s\n", error.c_str());
        return;
    }
    xSemaphoreTake(mutex_, portMAX_DELAY);
    lastError_ = error;
    state_ = State::Error;
    stopRequested_ = false;
    updatedMs_ = millis();
    xSemaphoreGive(mutex_);
    Serial.printf("[tts] error: %s\n", error.c_str());
}

TtsStatus TtsController::snapshotLocked() const
{
    TtsStatus result;
    if (playing_) {
        result.state = "playing";
    } else if (synthesizing_) {
        result.state = "synthesizing";
    } else if (!textQueue_.empty() || audioQueueCount_ > 0) {
        result.state = "queued";
    } else {
        result.state = stateName(state_);
    }
    result.voice = activeRequest_.voice;
    result.lastError = lastError_;
    result.muted = muted_;
    result.activeProvider = activeProvider_;
    result.lastFallbackReason = lastFallbackReason_;
    result.audioBytes = audioSize_ + playingAudioBytes_;
    for (size_t i = 0; i < audioQueueCount_; ++i) {
        result.audioBytes += audioQueue_[i].size;
    }
    result.updatedMs = updatedMs_;
    result.textQueueBytes = textQueueBytes_;
    result.textQueueSentences = textQueue_.size();
    result.audioQueueSize = audioQueueCount_;
    result.spokenCount = spokenCount_;
    result.queuedCount = queuedCount_;
    return result;
}

void TtsController::applyConfigStatus(TtsStatus& status) const
{
    TtsConfig config;
    String error;
    if (!getCurrentTtsConfig(config, error)) {
        status.provider = "";
        status.configured = false;
        return;
    }

    status.provider = config.provider;
    status.fallbackEnabled = config.fallbackEnabled;
    status.configured = config.provider == "edge" || (config.provider == "tencent" && isTencentConfigured(config));
    if (status.activeProvider.isEmpty()) {
        status.activeProvider = config.provider;
    }
}

const char* TtsController::stateName(State state)
{
    switch (state) {
    case State::Idle:
        return "idle";
    case State::Queued:
        return "queued";
    case State::Connecting:
        return "connecting";
    case State::Synthesizing:
        return "synthesizing";
    case State::Playing:
        return "playing";
    case State::Stopping:
        return "stopping";
    case State::Error:
        return "error";
    }
    return "idle";
}
