# OpenClaw Cardputer Documentation

## Overview

Portable AI chat client for M5Cardputer (ESP32-S3) that connects directly to an OpenClaw gateway via WebSocket with Ed25519 device authentication.

## Hardware

- M5Stack Cardputer (ESP32-S3)
- USB-C cable for programming
- microSD card (for configuration)
- WiFi network (2.4GHz)

## Configuration

Create `openclaw.conf` on a microSD card:

```ini
[wifi]
wifi.ssid=YourWiFiName
wifi.password=YourWiFiPassword

[gateway]
gateway.host=your-gateway.example.com
gateway.port=443
gateway.path=/
gateway.ssl=true
gateway.token=your-token-here

[device]
device.id=cardputer-001
device.name=My Cardputer
```

Insert SD card and boot. The device will load config automatically.

## Building

```bash
cd firmware
pio run                    # Build
pio run --target upload    # Flash
pio run --target monitor   # Serial monitor
```

## Controls

| Key | Action |
|-----|--------|
| Type + Enter | Send message |
| Fn + Enter | Open menu |
| Fn + , / / | Navigate panels |
| Fn + ; / . | Scroll long messages |
| Fn + Q | Toggle quiet mode |
| Fn + 1 | New session |
| Fn + 2 | Reconnect |
| Fn + 3 | WiFi scan |
| Tab | Autocomplete commands |

## Troubleshooting

**WiFi won't connect:**
- Verify SSID/password in config
- Ensure 2.4GHz network (not 5GHz)
- Use Fn+3 to scan networks

**Gateway connection fails:**
- Check gateway host and port
- Verify token is valid
- Check gateway allows your origin

**No SD card detected:**
- Use FAT32 formatted card
- Check card is inserted correctly (contacts facing away from screen)

## License

MIT License
