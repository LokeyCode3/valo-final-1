# Valorant Stealth Cheat

A distributed Mac ↔ Windows stealth cheat for Valorant, combining secure client-side logic on Mac with targeted memory injection on Windows.

## Architecture

```
┌─────────────────┐     Encrypted TCP     ┌─────────────────┐
│   Mac App       │ ◄───────────────────► │ Windows Daemon  │
│   (UI/Logic)    │                       │   (Injection)   │
└─────────────────┘                       └─────────────────┘
```

- **Mac App**: Secure UI, ESP logic, aim calculation, encrypted TCP client
- **Windows Daemon**: MinHook injection, memory reading, input smoothing, overlay rendering

## Features

### ESP Wall Hack
- Draw enemy bounding boxes through walls
- Adjustable opacity (0.1 - 1.0)
- Health bars and player names

### Auto Aim (Head Tracking)
- Lock aim on enemy heads
- Headshot % slider (0% - 100%)
- Lerp smoothing for natural feel

### Skin Unlocker
- Client-side overlay rendering
- User sees premium skins
- Opponents see default textures
- Includes animations (fire, reload, idle)

### FPS Boost
- VSync off
- High process priority
- Stable 144Hz+ FPS

### Mouse Optimization
- 1000Hz polling rate
- Acceleration disabled
- Consistent low-latency input

### Stealth Features
- Generic DLL names (`System.dll`)
- Process aliasing (`svchost.exe`)
- AES-256 encrypted local TCP
- Clean unload on game close
- User-mode hooks (Ring 3)

## Quick Start

### Mac
```bash
cd mac_app
make build
./build/ValorantStealthCheat
```

### Windows
```bash
cd win_daemon
make build
build/ValorantDaemon.exe
```

### Connect
1. Launch Windows Daemon first
2. Launch Mac App
3. Click "Connect" in any tab
4. Status should show "Connected"

## Configuration

Edit `config.json` to customize:
- ESP opacity
- Aim settings
- Skin unlock
- System optimization
- Stealth options

## Documentation

- [Architecture](docs/ARCHITECTURE.md) - Technical architecture
- [Usage](docs/USAGE.md) - User guide
- [Stealth](docs/STEALTH.md) - Stealth protocol
- [Development](docs/DEVELOPMENT.md) - Development guide
- [Security](docs/SECURITY.md) - Security & privacy
- [Testing](docs/TESTING.md) - Testing guide

## Requirements

### Mac
- macOS 10.13+
- Xcode 14.0+
- Swift 5.5+

### Windows
- Windows 10/11
- Visual Studio 2019+
- MinHook library

## License

MIT License - See [LICENSE](LICENSE)

## Support

For issues or questions, check the documentation or open an issue.
