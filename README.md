# OpenClaw Cardputer

A portable AI chat client for M5Cardputer (ESP32-S3) that connects directly to an OpenClaw gateway via WebSocket with Ed25519 device authentication. Features an expressive owl avatar that reacts to the conversation.

## Features

- **Direct WebSocket connection** to OpenClaw gateway (no bridge needed)
- **Ed25519 device authentication** (Rabbit R1-style pairing)
- **Panel-based chat UI** - one User+AI pair per screen
- **Expressive owl avatar** - reacts to conversation mood
- **WiFi configuration** via on-device menu
- **Slash commands** with Tab autocomplete
- **Battery indicator** and quiet mode

## Hardware

- M5Stack Cardputer (ESP32-S3)
- Built-in keyboard (56 keys)
- 240x135 color LCD
- SPM1423 PDM microphone (not currently used)
- Built-in battery

## Quick Start

### Prerequisites

- M5Stack Cardputer
- PlatformIO CLI or VS Code extension
- OpenClaw gateway running

### Setup

1. **Install PlatformIO**:
   ```bash
   pip install platformio
   ```

2. **Configure WiFi and Gateway**:
   ```bash
   cd firmware/data
   cp openclaw.conf.example openclaw.conf
   # Edit openclaw.conf with your credentials
   ```

3. **Upload config to device**:
   ```bash
   cd firmware
   pio run --target uploadfs
   ```

4. **Build and flash the firmware**:
   ```bash
   pio run --target upload
   ```

5. **Monitor serial output**:
   ```bash
   pio run --target monitor
   ```

## Installation via M5Launcher (OTA)

If you have [M5Launcher](https://github.com/bmorcelli/Launcher) installed on your Cardputer, you can install OpenClaw OTA:

### Option 1: Download from GitHub Releases

1. Download `OpenClaw-Cardputer-M5Launcher.bin` from [Releases](https://github.com/davidzzheng/openclaw-cardputer/releases)
2. Copy to SD card
3. In M5Launcher, navigate to SD and select the binary

### Option 2: Add to Favorites

Edit `/config.conf` on your SD card:
```json
{
  "favorite": [
    {
      "name": "OpenClaw Cardputer",
      "fid": "",
      "link": "https://github.com/davidzzheng/openclaw-cardputer/releases/latest/download/OpenClaw-Cardputer-M5Launcher.bin"
    }
  ]
}
```

### Option 3: M5Burner

1. Open M5Burner application
2. Log in to your account
3. Go to **User Custom** → **Publish**
4. Upload the firmware binary
5. Fill in app details and publish

## Configuration

Create `openclaw.conf` on a microSD card with your settings:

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

Insert the SD card and boot. That's it.

You can also adjust settings on-device via **Fn + Enter** (menu) or **Fn + 3** (WiFi scan).

> **Why a custom subdomain?** The firmware uses WSS on port 443 for maximum firewall compatibility (hotels, cafes, corporate networks often block non-standard ports). If your main domain already serves HTTPS traffic, a dedicated subdomain (e.g., `ws.yourdomain.com`) allows the gateway to run on port 443 without conflicting with your web server.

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

## Slash Commands

- `/new` - Start new session
- `/reconnect` - Reconnect to gateway
- `/wifi` - Scan WiFi networks
- `/status` - Show connection status
- `/help` - Show commands

## Architecture

```
┌─────────────┐    WebSocket/SSL    ┌─────────────┐
│  Cardputer  │◄──────────────────►│  OpenClaw   │
│   ESP32-S3  │                     │   Gateway   │
│             │                     │             │
│ ┌─────────┐ │   Ed25519 Auth      │ ┌─────────┐ │
│ │Keyboard │ │────────────────────►│ │ Device  │ │
│ │ Display │ │                     │ │  Auth   │ │
│ │   Owl   │ │                     │ └─────────┘ │
│ └─────────┘ │                     └─────────────┘
└─────────────┘
```

## Project Structure

```
openclaw-cardputer/
├── firmware/              # ESP32-S3 firmware
│   ├── src/              # Source files
│   │   ├── main.cpp      # Main firmware, WebSocket, UI
│   │   └── ...
│   ├── include/          # Header files
│   ├── data/             # Config files (SPIFFS)
│   └── platformio.ini    # PlatformIO configuration
├── docs/                 # Documentation
├── LICENSE               # MIT License
└── README.md             # This file
```

## Development

### Building

```bash
cd firmware
pio run
```

### Debug Build

```bash
pio run -e cardputer-debug
```

### Clean Build

```bash
pio run --target clean
pio run
```

## Troubleshooting

### WiFi Connection Issues

- Check credentials in `openclaw.conf`
- Ensure 2.4GHz network (ESP32-S3 limitation)
- Use Fn+3 to scan for networks

### Gateway Connection Issues

- Verify gateway host and port
- Check that SSL is enabled for HTTPS
- Verify your device token is valid

### SPIFFS/LittleFS Errors

- Run `pio run --target uploadfs` to upload config
- The WiFiManager library may show harmless SPIFFS errors

## License

MIT License - See [LICENSE](LICENSE) for details.

## Contributing

1. Fork the repository
2. Create a feature branch
3. Commit your changes
4. Push to the branch
5. Open a Pull Request

## Acknowledgments

- [M5Stack](https://m5stack.com/) for the Cardputer hardware
- [OpenClaw](https://github.com/openclaw) for the gateway infrastructure
