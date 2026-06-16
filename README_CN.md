# StackChan CoreS3 局域网固件

这是一个面向 M5Stack StackChan CoreS3 的自定义 PlatformIO + Arduino 固件。固件基于 M5Stack StackChan-BSP，提供屏幕表情、舵机动作、WiFi 配网和局域网 HTTP JSON API，也内置了一个可直接在浏览器访问的控制台页面。

## 功能特性

- 使用 M5Stack StackChan-BSP 驱动 StackChan CoreS3。
- 将 WiFi 凭据保存到 ESP32 NVS Preferences。
- 未配置 WiFi 时自动进入 `stackchan-setup-XXXX` AP 配网模式。
- WiFi 连接成功后在屏幕显示设备 IP，然后返回表情页面。
- 单击 `BtnPWR` 可临时显示当前 IP 地址。
- 访问 `http://设备IP/` 可打开局域网 Web 控制台。
- 提供状态、表情、舵机、动作、StackChan 机身 RGB LED、Edge TTS 和 WiFi 配置的 HTTP JSON API。
- 执行舵机命令前会校验角度、速度范围，并对过快请求做限流。
- 可以通过 API 调用 Microsoft Edge TTS，并用内置扬声器播放语音。
- 可以配置 OpenAI-compatible 云端大模型，通过流式 Chat Completions 分句生成并排队朗读。

## 硬件与软件环境

- 硬件：M5Stack CoreS3 + StackChan 结构/舵机套件。
- 构建工具：PlatformIO。
- 框架：Arduino。
- 目标环境：`m5stack-cores3`。
- 主要依赖：
  - `StackChan-BSP`
  - `ArduinoJson`
  - `ESP8266Audio`

## 构建

```sh
pio run
```

## 烧录

```sh
pio run -t upload
```

默认上传端口在 [platformio.ini](/Users/aurxs/Program/stackchan/platformio.ini:15) 中配置为 `/dev/cu.usbmodem21101`。如果你的设备端口不同，请按本机实际端口调整 `upload_port`，或使用 PlatformIO 的上传端口参数覆盖。

## 舵机校准

本固件会在启动时、调用 `M5StackChan.begin()` 之前写入实测舵机零点：

```cpp
constexpr int kCalibratedYawZeroPos = 480;
constexpr int kCalibratedPitchZeroPos = 640;
```

基于这组值，本固件对外暴露的 `tilt` 是更容易理解的 `0..90` 度范围，其中 `45` 是中位。

如果你的 StackChan 开机后左右或俯仰中位明显偏，或者 pitch 不能到达预期机械范围，请先使用独立触屏校准固件进行校准：

[https://github.com/Aurxs/stackchan-servo-calibrator](https://github.com/Aurxs/stackchan-servo-calibrator)

基本流程：

```sh
git clone https://github.com/Aurxs/stackchan-servo-calibrator.git
cd stackchan-servo-calibrator
pio run -t upload
```

在 CoreS3 屏幕上先调整 `PITCH`，按 `SAVE`；再切换到 `YAW`，调整后再次按 `SAVE`。然后把校准得到的 `zero_pos_1` 和 `zero_pos_2` 写回本固件 [src/main.cpp](/Users/aurxs/Program/stackchan/src/main.cpp) 里的校准常量，重新构建并刷回本固件：

```sh
cd /path/to/stackchan
pio run -t upload
```

## 串口监视

```sh
pio device monitor
```

串口波特率为 `115200`。固件会在串口输出 WiFi 连接、AP 配网和 API 服务启动等调试信息。

## WiFi 配置

固件启动时会优先读取已保存到 NVS 的 WiFi 凭据。

如果没有保存过 WiFi，设备会创建一个类似 `stackchan-setup-XXXX` 的热点。连接该热点后，打开设备屏幕上显示的 AP 地址，在网页里填写新的 WiFi 信息即可。保存后设备会重新连接目标 WiFi，并在屏幕上显示新的 IP 地址。

也可以通过 API 配置 WiFi：

```sh
curl -H 'Content-Type: application/json' \
  -d '{"ssid":"YOUR_2G_WIFI","password":"YOUR_PASSWORD"}' \
  http://DEVICE_IP/api/wifi
```

## 开发预设

开发时可以从 `dev.example.json` 复制一份本地文件：

```sh
cp dev.example.json dev.json
```

然后填入本地 2.4 GHz WiFi 和 OpenAI-compatible LLM 配置：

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

构建时 `scripts/load_dev_config.py` 会读取 `dev.json` 并把预设注入固件。

- `wifi.force: true`：设备每次启动都会用该文件覆盖 NVS 中已保存的 WiFi。
- `llm.force: true`：设备每次启动都会用该文件覆盖 NVS 中已保存的 LLM 配置。
- `llm.thinking: "disabled"`：DeepSeek V4 Pro 不输出 reasoning chunk，优先首句响应速度。
- 生产构建前建议删除 `dev.json`，或把 `force` 改为 `false`。

真实的 `dev.json` 已被 git 忽略，不应提交到仓库。

## Web 控制台

设备连入 WiFi 后，在同一局域网浏览器中打开：

```text
http://DEVICE_IP/
```

控制台支持：

- 查看固件版本、运行时间、WiFi 状态、RSSI、当前表情和舵机状态。
- 切换表情：`neutral`、`happy`、`sad`、`angry`、`sleepy`、`surprised`。
- 控制舵机 pan / tilt 角度和速度。
- 执行动作：`center`、`nod`、`shake`。
- 控制 StackChan-BSP 原生 12 颗机身 RGB LED：左侧 `0..5`，右侧 `6..11`。
- 通过 API 触发 Edge TTS 播放。
- 通过 `/api/tts/mute` 临时静音 TTS 输出；该开关不写入 NVS，重启后默认出声。
- 保存新的 WiFi 凭据。
- 查看原始 `/api/status` JSON。

## HTTP API

所有 API 都返回 JSON。POST 请求请设置 `Content-Type: application/json`。

### 获取状态

```sh
curl http://DEVICE_IP/api/status
```

返回内容包含：

- `firmware`：固件名称、版本、运行时间。
- `wifi`：运行模式、连接状态、SSID、IP、RSSI、配网 AP 信息。
- `face`：当前表情。
- `motor`：当前 pan / tilt、是否移动、当前动作名。
- `leds`：左右两侧 RGB LED 的 BSP 起始索引、数量、开关、颜色、亮度和动画预设状态。
- `tts`：当前 TTS 状态、音色、最近错误和已接收音频字节数。

### 设置表情

```sh
curl -H 'Content-Type: application/json' \
  -d '{"face":"happy"}' \
  http://DEVICE_IP/api/face
```

可用表情：

- `neutral`
- `happy`
- `sad`
- `angry`
- `sleepy`
- `surprised`

### 控制舵机

```sh
curl -H 'Content-Type: application/json' \
  -d '{"pan":0,"tilt":45,"speed":300}' \
  http://DEVICE_IP/api/motor
```

参数范围：

- `pan`：`-120` 到 `120`，单位为度。
- `tilt`：`0` 到 `90`，单位为度；`45` 为中位。
- `speed`：`50` 到 `600`，可省略，默认 `300`。

如果当前有动作正在执行，或请求过于频繁，接口会返回 `429`。

### 执行动作

```sh
curl -H 'Content-Type: application/json' \
  -d '{"motion":"shake"}' \
  http://DEVICE_IP/api/motion
```

可用动作：

- `center`：回到默认中位。
- `nod`：点头。
- `shake`：摇头。

### 控制机身 RGB LED

```sh
curl -H 'Content-Type: application/json' \
  -d '{"strip":"left","enabled":true,"color":"red","brightness":96}' \
  http://DEVICE_IP/api/leds
```

该接口使用 StackChan-BSP 原生 RGB LED 接口。静态颜色使用 `/api/leds`；动画预设建议使用 `/api/leds/preset`，也兼容在 `/api/leds` 请求体里传 `preset`。`strip` 可选：

- `left`：左侧 6 颗，BSP 索引 `0..5`。
- `right`：右侧 6 颗，BSP 索引 `6..11`。
- `all`：两侧共 12 颗。

参数分组：

| 分组 | 字段 |
| --- | --- |
| 通用参数 | `strip`：`left`、`right`、`all`；`enabled`/`on`：开关；`brightness`：`0..255`，默认 `96` |
| 静态颜色参数 | `color`：命名颜色、`#RRGGBB`，或 `r/g/b`、`red/green/blue`；`index`：可选，控制单侧内部 `0..5` 单颗 LED |
| 命名颜色 | `red`、`pink`、`orange`、`yellow`、`green`、`cyan`、`blue`、`purple`、`white`、`warm_white` |
| 动画参数 | `preset`：`rainbow`、`sparkle`、`breath`；`speed`：可选 int，单位为每分钟循环次数，范围 `1..600` |
| 动画颜色 | `rainbow` 预设不传 `color`；`sparkle` 和 `breath` 可传普通颜色或 `color:"rainbow"` 循环颜色 |
| 状态返回 | 新增 `preset`、`speed`、`color_name`、`color_mode`，并保留 `enabled`、`brightness`、`color.r/g/b` |

常用示例：

```sh
curl -H 'Content-Type: application/json' -d '{"strip":"left","color":"red","brightness":96}' http://DEVICE_IP/api/leds
curl -H 'Content-Type: application/json' -d '{"strip":"right","color":"#ff8800","brightness":128}' http://DEVICE_IP/api/leds
curl -H 'Content-Type: application/json' -d '{"strip":"all","preset":"rainbow"}' http://DEVICE_IP/api/leds/preset
curl -H 'Content-Type: application/json' -d '{"strip":"left","preset":"sparkle","color":"rainbow"}' http://DEVICE_IP/api/leds/preset
curl -H 'Content-Type: application/json' -d '{"strip":"right","preset":"breath","color":"pink","brightness":160}' http://DEVICE_IP/api/leds/preset
```

查询 LED 状态：

```sh
curl http://DEVICE_IP/api/leds
```

### 播放 TTS

```sh
curl -H 'Content-Type: application/json' \
  -d '{"text":"你好，我是 StackChan。"}' \
  http://DEVICE_IP/api/tts
```

接口会异步返回 `202`，设备在后台连接 Edge TTS、接收 MP3 并播放。可选参数：

- `voice`：默认 `zh-CN-XiaoxiaoNeural`。
- `rate`：默认 `+0%`。
- `volume`：默认 `+0%`。
- `pitch`：默认 `+0Hz`。
- `interrupt`：默认 `false`。设为 `true` 时会先停止当前 TTS。

查询 TTS 状态：

```sh
curl http://DEVICE_IP/api/tts
```

临时静音 TTS 输出：

```sh
curl -H 'Content-Type: application/json' \
  -d '{"muted":true}' \
  http://DEVICE_IP/api/tts/mute
```

该开关只保存在运行时内存中。调用 `{"muted":false}` 会恢复出声，设备重启后也会自动恢复默认出声。静音不会改变 TTS 排队或合成流程，只会让扬声器通道不出声。

停止当前 TTS：

```sh
curl -H 'Content-Type: application/json' \
  -d '{}' \
  http://DEVICE_IP/api/tts/stop
```

### 配置并调用云端大模型

LLM 配置保存在设备 NVS 中。`api_key` 不会在查询接口中明文返回。

```sh
curl -H 'Content-Type: application/json' \
  -d '{"base_url":"https://api.deepseek.com","chat_path":"/chat/completions","api_key":"YOUR_API_KEY","model":"deepseek-v4-flash","system_prompt":"你是 StackChan，回答要简短。","thinking":"disabled"}' \
  http://DEVICE_IP/api/llm
```

发起流式聊天并自动朗读：

```sh
curl -H 'Content-Type: application/json' \
  -d '{"message":"用一句话介绍你自己","speak":true,"interrupt_tts":true}' \
  http://DEVICE_IP/api/chat
```

设备会边接收模型输出边按句切分。文本句子队列按 32KB 总字节数限流，音频队列最多保留 2 条待播放 MP3，播放完会释放对应音频内存。

查询聊天与队列状态：

```sh
curl http://DEVICE_IP/api/chat
```

停止当前聊天和朗读队列：

```sh
curl -H 'Content-Type: application/json' \
  -d '{}' \
  http://DEVICE_IP/api/chat/stop
```

### 设置 WiFi

```sh
curl -H 'Content-Type: application/json' \
  -d '{"ssid":"YOUR_2G_WIFI","password":"YOUR_PASSWORD"}' \
  http://DEVICE_IP/api/wifi
```

保存后设备会尝试重新连接新 WiFi。请观察设备屏幕上的连接状态和新 IP 地址。

## 常见问题

### 找不到设备 IP

- 确认设备屏幕是否显示了 `Network Ready` 或 AP 配网信息。
- 单击 `BtnPWR` 可重新显示当前网络信息。
- 查看串口日志，固件会输出连接成功后的 IP。

### 烧录失败

- 检查 `platformio.ini` 中的 `upload_port` 是否匹配本机实际串口。
- 确认 USB 线支持数据传输。
- 如遇到上传握手问题，可保留当前 `--no-stub` 上传参数再重试。

### API 请求失败

- 确认电脑和 StackChan 在同一局域网。
- 确认 URL 使用设备屏幕显示的 IP。
- POST 请求需要合法 JSON，并设置 `Content-Type: application/json`。
- 舵机命令需要在允许的角度和速度范围内。

## 项目结构

```text
.
├── include/              # PlatformIO include 目录
├── lib/                  # PlatformIO 本地库目录
├── scripts/              # 构建辅助脚本
│   └── load_dev_config.py # 开发预设注入脚本
├── src/                  # 固件源码
├── test/                 # PlatformIO 测试目录
├── platformio.ini        # PlatformIO 项目配置
├── dev.example.json      # 开发配置示例
└── README.md             # 英文 README
```
