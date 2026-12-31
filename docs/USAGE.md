# Valorant Stealth Cheat - User Guide

## Quick Start

### Installation

#### Mac
1. Build the app: `cd mac_app && make build`
2. Run: `./build/ValorantStealthCheat`
3. Or install: `make install`

#### Windows
1. Build the daemon: `cd win_daemon && make build`
2. Run: `build/ValorantDaemon.exe`
3. Or install: `make install`

### Connection

1. Launch Windows Daemon first
2. Launch Mac App
3. Click "Connect" in any tab
4. Status should show "Connected"

## ESP Settings Tab

### Controls

- **Enable ESP**: Toggle ESP wall hack
- **Opacity**: Adjust ESP visibility (0.1 - 1.0)
- **Health Bars**: Show enemy health
- **Names**: Show player names

### Features

- Draws bounding boxes through walls
- Health bars indicate enemy status
- Names identify teammates/enemies

## Aim Settings Tab

### Controls

- **Enable Aim**: Toggle auto aim
- **Headshot %**: Aim accuracy (0% - 100%)
- **Smoothing**: Lerp smoothing factor (0.01 - 0.5)
- **Aim Strength**: Aimbot strength (0.1 - 1.0)

### Features

- Locks aim on enemy heads
- Humanized movement prevents detection
- Blends with physical mouse input

## Skin Unlocker Tab

### Controls

- **Enable Skin Unlock**: Toggle skin unlock
- **Unlocked Skins**: View unlocked skins
- **Unlock All**: Unlock all premium skins

### Features

- Client-side overlay rendering
- User sees premium skins
- Opponents see default textures
- Includes animations (fire, reload, idle)

## System Optimizer Tab

### Controls

- **FPS Boost**: Enable VSync off + High Priority
- **Polling Rate**: Mouse polling rate (500Hz / 1000Hz / 2000Hz)
- **Acceleration Off**: Disable mouse acceleration
- **Shield Mode**: Enable kernel driver obfuscation

### Features

- Stable 144Hz+ FPS
- Consistent low-latency input
- Vanguard evasion via generic DLL names
- Process aliasing to svchost.exe

## Keyboard Shortcuts

| Shortcut | Action |
|----------|--------|
| Cmd+Shift+F | Toggle FPS Boost |
| Cmd+Ctrl+S | Toggle Shield Mode |

## Tips

### Maximum Stealth
1. Keep Shield Mode disabled (default)
2. Use generic DLL names
3. Enable clean unload
4. Encrypt all traffic

### Performance
1. Enable FPS Boost
2. Set polling rate to 1000Hz
3. Disable acceleration
4. Close unnecessary apps

### Customization
1. Edit `config.json` for presets
2. Adjust ESP opacity for visibility
3. Tune aim smoothing for feel

## Troubleshooting

### "VALORANT.exe not found"
- Ensure Valorant is running
- Check process name is exactly "VALORANT.exe"

### "Daemon process not found"
- Ensure daemon is running
- Check svchost.exe alias

### "Failed to create TCP server"
- Ensure port 5000 is free
- Check firewall settings

### "Connect failed"
- Verify Windows Daemon is running
- Check encryption key matches
- Ensure local network connection

## Support

For issues or questions, check:
- `docs/ARCHITECTURE.md` for technical details
- `config.json` for configuration options
- Build logs for error details
