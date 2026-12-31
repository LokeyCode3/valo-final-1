# Valorant Stealth Cheat - Development Guide

## Project Structure

```
ValorantStealthCheat/
├── README.md                 # Project overview
├── Makefile                  # Main build script
├── config.json               # Configuration file
├── CHANGELOG.md              # Version history
├── .gitignore                # Git ignore rules
│
├── mac_app/                  # Mac application
│   ├── src/
│   │   └── main.m           # Swift main file
│   ├── resources/           # UI assets, icons
│   ├── build/               # Build output
│   └── Makefile             # Mac build script
│
├── win_daemon/              # Windows daemon
│   ├── src/
│   │   └── main.c           # C main file
│   ├── MinHook.h            # MinHook header
│   ├── Makefile             # Windows build script
│   └── build/               # Build output
│
├── shared/                  # Shared code
│   ├── protocol.h           # Communication protocol
│   ├── encryption.c         # AES encryption
│   └── Makefile             # Shared build script
│
└── docs/                    # Documentation
    ├── ARCHITECTURE.md       # Technical architecture
    ├── USAGE.md              # User guide
    ├── STEALTH.md            # Stealth protocol
    ├── TESTING.md            # Testing guide
    └── SECURITY.md           # Security guide
```

## Development Environment

### Mac App

**Requirements**:
- macOS 10.13+
- Xcode 14.0+
- Swift 5.5+
- Cocoa framework
- OpenSSL 1.1.1+

**Build**:
```bash
cd mac_app
make build
```

**Run**:
```bash
./build/ValorantStealthCheat
```

### Windows Daemon

**Requirements**:
- Windows 10/11
- Visual Studio 2019+
- MinHook library
- OpenSSL (for AES)

**Build**:
```bash
cd win_daemon
make build
```

**Run**:
```bash
build/ValorantDaemon.exe
```

## Communication Protocol

### Packet Structure

```c
typedef struct {
    DWORD magic;              // 0x56414C4F ("VALO")
    DWORD type;               // Packet type
    DWORD dataLen;            // Payload length
    BYTE data[256];           // Packet data
} Packet;
```

### Packet Types

| Type | Value | Description |
|------|-------|-------------|
| HANDSHAKE | 0x01 | Initial connection |
| ESP_DATA | 0x02 | Player position data |
| AIM_DATA | 0x03 | Aim vector data |
| SKIN_UNLOCK | 0x04 | Skin unlock command |
| SYSTEM_CMD | 0x05 | System optimization |
| FEEDBACK | 0x06 | FPS/latency feedback |

### Protocol Flow

```
1. Mac App starts
2. Windows Daemon starts
3. Windows creates TCP server (port 5000)
4. Mac connects to Windows
5. Handshake exchange
6. ESP data sent from Mac
7. Windows processes and applies
8. Windows sends feedback
9. Loop continues
```

## Encryption Implementation

### AES-256-CBC

```c
// Initialize encryption
void InitEncryption() {
    // Set AES-256 key
    // Set initialization vector
}

// Encrypt packet
int EncryptPacket(const BYTE* packet, DWORD packetLen, BYTE* encrypted);

// Decrypt packet
int DecryptPacket(const BYTE* encrypted, DWORD encryptedLen, BYTE* decrypted);
```

### Key Exchange

Shared between Mac and Windows:
- Key: "ValorantStealth2026SecretKey!"
- IV: "SecureIV1234567890"

## ESP Implementation

### Mac Side (Calculation)

```swift
// Calculate enemy positions
func calculateESP(opponent: Player) -> ESPData {
    let distance = calculateDistance(from: camera, to: opponent)
    let angle = calculateAngle(from: camera, to: opponent)
    
    return ESPData(
        x: opponent.x,
        y: opponent.y,
        z: opponent.z,
        health: opponent.health,
        team: opponent.team,
        visible: isEnemyVisible(opponent)
    )
}
```

### Windows Side (Rendering)

```c
// Draw ESP overlay
void DrawESP(HWND hwnd) {
    if (!g_espEnabled) return;
    
    HDC hdc = GetDC(hwnd);
    
    // Draw bounding boxes
    for (int i = 0; i < g_playerCount; i++) {
        if (g_players[i].visible) {
            // Draw box
            // Draw health bar
            // Draw name
        }
    }
    
    ReleaseDC(hwnd, hdc);
}
```

## Aim Implementation

### Mac Side (Calculation)

```swift
// Calculate aim vector
func calculateAimVector(target: Player) -> Vector3 {
    let headPos = getHeadPosition(target)
    let currentPos = getCurrentCameraPosition()
    
    let vector = Vector3(
        x: headPos.x - currentPos.x,
        y: headPos.y - currentPos.y,
        z: headPos.z - currentPos.z
    )
    
    return vector
}

// Apply Lerp smoothing
func applySmoothing(current: Vector3, target: Vector3, factor: Float) -> Vector3 {
    return current + (target - current) * factor
}
```

### Windows Side (Hooking)

```c
// Input hook with Lerp smoothing
__declspec(naked) void InputProcHook() {
    // Apply Lerp smoothing
    // Blend calculated aim with physical mouse
    
    // Call original function
    __asm {
        jmp inputProc
    }
}
```

## Skin Unlock Implementation

### Overlay Approach

```c
// Hook texture loading
BOOL HookTextureLoad(HANDLE process) {
    FARPROC textureProc = GetProcAddress(
        GetModuleHandleA("VALORANT.exe"), 
        "LoadTexture"
    );
    
    MH_CreateHook(textureProc, &TextureLoadHook, (void**)&textureProc);
    MH_EnableHook(textureProc);
    
    return TRUE;
}

// Texture hook
__declspec(naked) void TextureLoadHook() {
    // Check if skin is unlocked
    // Swap texture ID to unlocked version
    
    // Call original function
    __asm {
        jmp textureProc
    }
}
```

## System Optimization

### FPS Boost

```c
// Disable VSync
void EnableFPSBoost(HANDLE process) {
    // Set process priority to HIGH
    HANDLE hProcess = OpenProcess(PROCESS_PRIORITY_CLASS, FALSE, process);
    if (hProcess) {
        SetProcessPriorityClass(hProcess, HIGH_PRIORITY_CLASS);
        CloseHandle(hProcess);
    }
    
    // Disable VSync via registry
    DWORD value = 0;
    RegSetValueExA(hKey, "VSync", 0, REG_DWORD, (BYTE*)&value, sizeof(value));
}
```

### Mouse Configuration

```c
// Configure mouse settings
void ConfigureMouse(HANDLE process) {
    // Set polling rate to 1000Hz
    // Disable acceleration
    // Set DPI
}
```

## Debugging

### Enable Debug Logging

```c
// In Windows daemon
#define DEBUG_MODE 1

#if DEBUG_MODE
    OutputDebugStringA("Debug: ");
    OutputDebugStringA("Packet received\n");
#endif
```

### Debug Build

```bash
cd win_daemon
make build DEBUG=1
```

## Testing

### Unit Tests

```bash
cd mac_app
make test

cd win_daemon
make test
```

### Integration Tests

```bash
# Start Windows daemon
cd win_daemon
build/ValorantDaemon.exe

# Start Mac app
cd mac_app
./build/ValorantStealthCheat
```

## Deployment

### Mac Deployment

```bash
cd mac_app
make package
# Creates: dist/ValorantStealthCheat-Mac.dmg
```

### Windows Deployment

```bash
cd win_daemon
make package
# Creates: dist/ValorantStealthCheat-Windows.msi
```

## Contributing

### Code Style

- Use 4-space indentation
- Comment complex logic
- Follow existing patterns
- Keep functions small

### Commit Messages

```
feat: Add new ESP style
fix: Resolve aim smoothing issue
docs: Update architecture guide
```

### Pull Requests

1. Create feature branch
2. Make changes
3. Run tests
4. Update documentation
5. Submit PR

## License

MIT License - See LICENSE file
