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

## API Examples

```sh
curl http://DEVICE_IP/api/status
curl -H 'Content-Type: application/json' -d '{"face":"happy"}' http://DEVICE_IP/api/face
curl -H 'Content-Type: application/json' -d '{"pan":0,"tilt":45,"speed":300}' http://DEVICE_IP/api/motor
curl -H 'Content-Type: application/json' -d '{"motion":"shake"}' http://DEVICE_IP/api/motion
curl -H 'Content-Type: application/json' -d '{"ssid":"YOUR_2G_WIFI","password":"YOUR_PASSWORD"}' http://DEVICE_IP/api/wifi
```

