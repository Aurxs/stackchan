# StackChan CoreS3 LAN Firmware

Custom PlatformIO + Arduino firmware for M5Stack StackChan CoreS3.

## Features

- Uses M5Stack StackChan-BSP.
- Stores WiFi credentials in NVS Preferences.
- Falls back to `stackchan-setup-XXXX` AP setup mode when WiFi is not configured.
- Shows the assigned IP after WiFi connects, then returns to the face screen.
- Single-click `BtnPWR` temporarily shows the current IP address.
- Provides LAN HTTP JSON APIs for status, face, motor, motion, and WiFi setup.
- Applies motor angle and speed bounds before executing commands.

## Build

```sh
pio run
```

## Upload

```sh
pio run -t upload
```

## Development WiFi Preset

Create a local `wifi.dev.json` from `wifi.dev.example.json` to inject a WiFi preset during development builds.

```json
{
  "ssid": "YOUR_2G_WIFI",
  "password": "YOUR_PASSWORD",
  "force": true
}
```

When `force` is `true`, the firmware overwrites the saved NVS WiFi credentials on boot. Set it to `false` after the device has saved the desired network, or remove `wifi.dev.json` for production builds. The real `wifi.dev.json` file is ignored by git.

## API Examples

```sh
curl http://DEVICE_IP/api/status
curl -H 'Content-Type: application/json' -d '{"face":"happy"}' http://DEVICE_IP/api/face
curl -H 'Content-Type: application/json' -d '{"pan":0,"tilt":45,"speed":300}' http://DEVICE_IP/api/motor
curl -H 'Content-Type: application/json' -d '{"motion":"shake"}' http://DEVICE_IP/api/motion
curl -H 'Content-Type: application/json' -d '{"ssid":"YOUR_2G_WIFI","password":"YOUR_PASSWORD"}' http://DEVICE_IP/api/wifi
```
