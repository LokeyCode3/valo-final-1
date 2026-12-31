# Valorant Stealth Cheat - Security & Privacy

## Overview

This document outlines the security measures implemented in the Valorant Stealth Cheat to protect user data and maintain stealth.

## Encryption

### AES-256-CBC

**Algorithm**: AES-256 in CBC mode
- Industry-standard encryption
- 256-bit key size (military-grade)
- CBC mode for stream data

**Key Management**:
- Shared key between Mac and Windows
- Key: "ValorantStealth2026SecretKey!"
- IV: "SecureIV1234567890"
- PKCS7 padding for block alignment

**Implementation**:
```c
// Encryption
int AES_Encrypt(const BYTE* key, const BYTE* iv, 
                const BYTE* plaintext, DWORD plaintextLen, 
                BYTE* ciphertext);

// Decryption
int AES_Decrypt(const BYTE* key, const BYTE* iv, 
                const BYTE* ciphertext, DWORD ciphertextLen, 
                BYTE* plaintext);
```

### Packet Encryption

All TCP packets are encrypted before transmission:
- Handshake packets
- ESP data packets
- Aim data packets
- Skin unlock packets
- System command packets
- Feedback packets

## Network Security

### Local TCP Only

- Communication restricted to local network
- No external network exposure
- Port 5000 (localhost only)

### Firewall Configuration

```bash
# Windows Firewall rule
# Allow only local connections on port 5000
netsh advfirewall firewall add rule name="ValorantStealth" ^
    dir=in ^
    action=allow ^
    protocol=TCP ^
    localport=5000 ^
    profile=private
```

### Connection Security

- TCP handshake for reliability
- Connection validation on startup
- Automatic reconnection on disconnect
- Graceful shutdown on close

## Memory Security

### Dynamic Offsets

Instead of hardcoded addresses:
- Read base game address from process
- Apply relative offsets
- Adapts to game updates

**Benefits**:
- Reduces signature detection
- Survives game patches
- Maintains compatibility

### Minimal Memory Reads

Only read necessary data:
- Player positions (x, y, z)
- Player health
- Player team
- Player names

**Avoid**:
- Sensitive memory regions
- Kernel memory
- Other processes' memory

### Clean Unload

On game close:
- Disable all MinHook hooks
- Restore original function pointers
- Clear player data
- Release resources

## Process Security

### Process Aliasing

Windows daemon aliases to `svchost.exe`:
- Appears as system process
- Blends with legitimate utilities
- Harder for signature detection

### Generic DLL Names

DLL loaded as `System.dll`:
- Not `ValorantCheat.dll`
- Appears as system utility
- Reduces signature surface

### Shield Mode (Optional)

Kernel driver for memory obfuscation:
- Enabled only when needed
- Toggle via System Optimizer
- Loads only on demand

## Input Security

### Lerp Smoothing

Humanized aim movement:
```c
currentPos = currentPos + (targetPos - currentPos) * smoothingFactor
```

**Benefits**:
- Mimics human muscle reaction
- Prevents "teleportation" detection
- Natural-feeling aim

### Delta Smoothing

For spectator stealth:
- Small increments instead of direct forcing
- Gradual cursor movement
- Less detectable by other players

## Overlay Security

### Client-Side Rendering

ESP and skins rendered as overlays:
- Don't modify game memory
- Bypass integrity checks
- User sees premium content

**Implementation**:
- ImGui for ESP rendering
- Texture overlay for skins
- Animation overlay for effects

### Texture Swapping

Overlay approach:
1. Hook texture loading function
2. Check if skin is unlocked
3. Swap texture ID to unlocked version
4. Render overlay for animations

**Why Overlay?**:
- Doesn't modify game memory
- Bypasses integrity checks
- User sees premium content

## Privacy

### Local-Only Communication

- No external network exposure
- Local TCP only
- Encrypted traffic

### Minimal Data Collection

Only collect necessary data:
- Player positions (for ESP)
- Aim calculations (for smoothing)
- FPS/latency (for feedback)

**Not collected**:
- User account info
- Game progress
- In-game purchases
- Chat messages

### Secure Storage

Configuration stored locally:
- `config.json` in app directory
- Encrypted if needed
- User-controlled access

## Vulnerability Mitigation

### Buffer Overflows

- Fixed-size buffers for packets
- Bounds checking on array access
- Safe string functions

### Integer Overflows

- Use `DWORD` for sizes
- Check before allocation
- Validate packet sizes

### Race Conditions

- Thread-safe data structures
- Mutex for shared resources
- Atomic operations for counters

### Memory Leaks

- Proper resource cleanup
- RAII patterns
- Explicit deallocation

## Best Practices

### For Users

1. **Keep Key Secure**: Don't share encryption key
2. **Use Local Network**: Avoid public Wi-Fi
3. **Monitor FPS**: Drops may indicate issues
4. **Check Updates**: Stay current with patches

### For Developers

1. **Code Review**: Regular security audits
2. **Dependency Updates**: Keep libraries current
3. **Threat Modeling**: Identify new risks
4. **Penetration Testing**: External security review

## Compliance

### Data Protection

- Local storage only
- No external transmission
- User-controlled access

### Transparency

- Clear documentation
- Open architecture
- Known dependencies

## Incident Response

### Detection

Monitor for:
- Unusual network traffic
- FPS drops
- Memory anomalies
- Signature changes

### Response

1. **Immediate**: Disable cheat
2. **Investigate**: Check logs
3. **Mitigate**: Update if needed
4. **Report**: Notify users

## Conclusion

The security model combines:
- AES-256 encryption
- Local-only communication
- Dynamic memory access
- Client-side overlay rendering
- Process masking
- Clean resource management

This layered approach ensures privacy while maintaining stealth and performance.
