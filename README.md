# StackChan CoreS3 LAN Firmware

Custom PlatformIO + Arduino firmware for M5Stack StackChan CoreS3.

## Features

- Uses M5Stack StackChan-BSP.
- Stores WiFi credentials in NVS Preferences.
- Falls back to `stackchan-setup-XXXX` AP setup mode when WiFi is not configured.
- Shows the assigned IP after WiFi connects, then returns to the face screen.
- Single-click `BtnPWR` temporarily shows the current IP address.
- Provides LAN HTTP JSON APIs for status, face, motor, motion, StackChan body RGB LEDs, Edge TTS, and WiFi setup.
- Applies motor angle and speed bounds before executing commands.
- Plays Microsoft Edge TTS audio from API requests using the built-in speaker.
- Supports OpenAI-compatible streaming chat with sentence-based TTS queue playback.

## Build

```sh
pio run
```

## Upload

```sh
pio run -t upload
```

## Servo Calibration

This firmware writes the measured StackChan servo zero positions on boot before
`M5StackChan.begin()`:

```cpp
constexpr int kCalibratedYawZeroPos = 480;
constexpr int kCalibratedPitchZeroPos = 640;
```

With these values, the firmware exposes motor tilt as a friendlier `0..90`
degree range, with `45` as the center.

If your StackChan boots with a biased yaw/pitch center, or pitch cannot reach the
expected mechanical range, calibrate it first with the standalone touch-screen
calibrator:

[https://github.com/Aurxs/stackchan-servo-calibrator](https://github.com/Aurxs/stackchan-servo-calibrator)

Basic flow:

```sh
git clone https://github.com/Aurxs/stackchan-servo-calibrator.git
cd stackchan-servo-calibrator
pio run -t upload
```

On the CoreS3 screen, adjust `PITCH`, press `SAVE`, switch to `YAW`, adjust it,
then press `SAVE` again. After that, copy the saved `zero_pos_1` and
`zero_pos_2` values into this firmware's calibration constants in
`src/main.cpp`, rebuild, and flash this firmware back:

```sh
cd /path/to/stackchan
pio run -t upload
```

## Development Preset

Create a local `dev.json` from `dev.example.json` to inject WiFi and LLM presets during development builds.

```json
{
  "wifi": {
    "ssid": "YOUR_2G_WIFI",
    "password": "YOUR_PASSWORD",
    "force": true
  },
  "llm": {
    "base_url": "https://api.deepseek.com",
    "chat_path": "/chat/completions",
    "api_key": "YOUR_API_KEY",
    "model": "deepseek-v4-flash",
    "thinking": "disabled",
    "force": true
  }
}
```

When `force` is `true` under `wifi` or `llm`, the firmware overwrites the saved NVS values on boot. Set it to `false` after the device has saved the desired settings, or remove `dev.json` for production builds. The real `dev.json` file is ignored by git.

## API Examples

```sh
curl http://DEVICE_IP/api/status
curl -H 'Content-Type: application/json' -d '{"face":"happy"}' http://DEVICE_IP/api/face
curl -H 'Content-Type: application/json' -d '{"pan":0,"tilt":45,"speed":300}' http://DEVICE_IP/api/motor
curl -H 'Content-Type: application/json' -d '{"motion":"shake"}' http://DEVICE_IP/api/motion
curl -H 'Content-Type: application/json' -d '{"strip":"left","enabled":true,"color":"red","brightness":96}' http://DEVICE_IP/api/leds
curl http://DEVICE_IP/api/leds
curl -H 'Content-Type: application/json' -d '{"text":"你好，我是 StackChan。"}' http://DEVICE_IP/api/tts
curl -H 'Content-Type: application/json' -d '{"muted":true}' http://DEVICE_IP/api/tts/mute
curl http://DEVICE_IP/api/tts
curl -H 'Content-Type: application/json' -d '{}' http://DEVICE_IP/api/tts/stop
curl -H 'Content-Type: application/json' -d '{"ssid":"YOUR_2G_WIFI","password":"YOUR_PASSWORD"}' http://DEVICE_IP/api/wifi
```

Motor `pan` accepts `-120..120` degrees. Motor `tilt` accepts `0..90` degrees, with `45` as the center.

`/api/leds` controls the 12 RGB LEDs exposed by StackChan-BSP. `strip` accepts `left`, `right`, or `all`; left maps to LED indexes `0..5`, right maps to `6..11`. Static calls use `/api/leds`; preset calls can use `/api/leds/preset` or the compatible `preset` field on `/api/leds`.

LED parameters:

| Group | Fields |
| --- | --- |
| Common | `strip`: `left`, `right`, `all`; `enabled`/`on`: boolean; `brightness`: `0..255`, default `96` |
| Static color | `color`: named color, `#RRGGBB`, or `r/g/b` / `red/green/blue`; `index`: optional `0..5` single LED |
| Named colors | `red`, `pink`, `orange`, `yellow`, `green`, `cyan`, `blue`, `purple`, `white`, `warm_white` |
| Presets | `preset`: `rainbow`, `sparkle`, `breath`; `speed`: optional int cycles per minute, `1..600` |
| Preset colors | `rainbow` preset has no `color`; `sparkle` and `breath` accept normal colors or `color:"rainbow"` |
| Status fields | `preset`, `speed`, `color_name`, `color_mode`, plus the existing `enabled`, `brightness`, `color.r/g/b` |

LED examples:

```sh
curl -H 'Content-Type: application/json' -d '{"strip":"left","color":"red","brightness":96}' http://DEVICE_IP/api/leds
curl -H 'Content-Type: application/json' -d '{"strip":"right","color":"#ff8800","brightness":128}' http://DEVICE_IP/api/leds
curl -H 'Content-Type: application/json' -d '{"strip":"all","preset":"rainbow"}' http://DEVICE_IP/api/leds/preset
curl -H 'Content-Type: application/json' -d '{"strip":"left","preset":"sparkle","color":"rainbow"}' http://DEVICE_IP/api/leds/preset
curl -H 'Content-Type: application/json' -d '{"strip":"right","preset":"breath","color":"pink","brightness":160}' http://DEVICE_IP/api/leds/preset
```

`/api/tts` accepts optional `voice`, `rate`, `volume`, `pitch`, and `interrupt` fields. Defaults are `zh-CN-XiaoxiaoNeural`, `+0%`, `+0%`, `+0Hz`, and `false`.

`POST /api/tts/mute` accepts `{"muted": true}` or `{"muted": false}`. This is a runtime-only switch: the robot boots with TTS output enabled, and mute does not change TTS queuing or synthesis behavior.

Configure an OpenAI-compatible cloud model:

```sh
curl -H 'Content-Type: application/json' \
  -d '{"base_url":"https://api.deepseek.com","chat_path":"/chat/completions","api_key":"YOUR_API_KEY","model":"deepseek-v4-flash","system_prompt":"You are StackChan. Keep replies short.","thinking":"disabled"}' \
  http://DEVICE_IP/api/llm
```

Start streaming chat and sentence-by-sentence speech:

```sh
curl -H 'Content-Type: application/json' \
  -d '{"message":"Introduce yourself in one sentence.","speak":true,"interrupt_tts":true}' \
  http://DEVICE_IP/api/chat
```

`GET /api/chat` returns the LLM/TTS queue state. `POST /api/chat/stop` stops the stream, clears queued text and queued audio, and stops current playback.
