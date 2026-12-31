# Valorant Stealth Cheat - Testing Guide

## Build Verification

### Mac App Build

```bash
cd mac_app
make build
```

**Expected Output**:
- Compiled Swift binary
- Framework dependencies linked
- No warnings or errors

### Windows Daemon Build

```bash
cd win_daemon
make build
```

**Expected Output**:
- Compiled EXE with MinHook
- OpenSSL libraries linked
- No linker errors

## Unit Testing

### Encryption Tests

```c
// Test AES-256 encryption/decryption
BYTE key[32] = {0};
BYTE iv[16] = {0};
BYTE plaintext[256];
BYTE ciphertext[256];

// Initialize key and IV
InitEncryption();

// Encrypt
int encryptedLen = AES_Encrypt(key, iv, plaintext, sizeof(plaintext), ciphertext);
assert(encryptedLen > 0);

// Decrypt
int decryptedLen = AES_Decrypt(key, iv, ciphertext, encryptedLen, plaintext);
assert(decryptedLen == sizeof(plaintext));

// Verify
assert(memcmp(plaintext, decrypted, sizeof(plaintext)) == 0);
```

### Protocol Tests

```c
// Test packet structure
esp_packet_t packet = {0};
packet.magic = PROTOCOL_MAGIC;
packet.type = PKT_TYPE_ESP_DATA;
packet.player_count = 4;

// Verify magic
assert(packet.magic == 0x56414C4F);

// Verify type
assert(packet.type == PKT_TYPE_ESP_DATA);
```

### Lerp Smoothing Tests

```c
// Test Lerp formula
float currentPos = 0.0f;
float targetPos = 100.0f;
float smoothingFactor = 0.15f;

for (int i = 0; i < 10; i++) {
    currentPos = currentPos + (targetPos - currentPos) * smoothingFactor;
}

// Should approach target but not overshoot
assert(currentPos < targetPos);
assert(currentPos > 0.0f);
```

## Integration Testing

### Mac ↔ Windows Communication

1. **Start Windows Daemon**:
   ```bash
   cd win_daemon
   make build
   build/ValorantDaemon.exe
   ```

2. **Start Mac App**:
   ```bash
   cd mac_app
   make build
   ./build/ValorantStealthCheat
   ```

3. **Verify Connection**:
   - Mac app shows "Connected" status
   - Windows daemon shows client connected

4. **Test ESP Data**:
   - Send ESP packet from Mac
   - Verify Windows receives and processes
   - Check player count updates

5. **Test Aim Data**:
   - Send aim packet with target coordinates
   - Verify smoothing factor applied
   - Check Lerp smoothing in action

6. **Test Skin Unlock**:
   - Send skin unlock packet
   - Verify texture swap occurs
   - Check overlay rendering

7. **Test System Commands**:
   - Send FPS boost command
   - Verify VSync disabled
   - Check process priority set to HIGH
   - Verify polling rate configured

### Stealth Verification

1. **Check DLL Name**:
   - Verify daemon loads as `System.dll`
   - Not `ValorantCheat.dll`

2. **Check Process Alias**:
   - Verify daemon appears as `svchost.exe`
   - Not `ValorantDaemon.exe`

3. **Check Encryption**:
   - Verify no unencrypted traffic
   - Check packet headers are encrypted

4. **Check Clean Unload**:
   - Close game
   - Verify hooks removed
   - Check no residual modifications

## Performance Testing

### FPS Monitoring

```c
// In Windows daemon
DWORD fps = 0;
DWORD frameCount = 0;
DWORD lastTime = GetTickCount();

while (running) {
    frameCount++;
    DWORD currentTime = GetTickCount();
    
    if (currentTime - lastTime >= 1000) {
        fps = frameCount;
        frameCount = 0;
        lastTime = currentTime;
        
        // Send FPS to Mac
        SendFeedback(client);
    }
}
```

### Latency Measurement

```c
// Measure round-trip time
DWORD sendTime = GetTickCount();
send(client, buffer, encryptedLen, 0);
DWORD receiveTime = GetTickCount();

g_latency = receiveTime - sendTime;
```

### Memory Usage

```c
// Monitor memory reads
DWORD memoryReads = 0;

// In render hook
memoryReads++;

// Log periodically
if (memoryReads % 1000 == 0) {
    OutputDebugStringA("Memory reads: ");
    OutputDebugStringA(itoa(memoryReads));
}
```

## Stress Testing

### Long-Run Test

```bash
# Run for 30 minutes
cd win_daemon
build/ValorantDaemon.exe

# Monitor for:
# - FPS drops
# - Memory leaks
# - Hook stability
# - Connection drops
```

### High-FPS Test

```bash
# Run at 144Hz+
# Verify:
# - Smooth input handling
# - No frame drops
# - Stable FPS
```

### Multi-Player Test

```bash
# Test with 5-10 players
# Verify:
# - All players detected
# - ESP renders correctly
# - Aim works on all targets
```

## Detection Testing

### Signature Scan

```bash
# Check for cheat signatures
# Tools: Process Hacker, Process Explorer

# Look for:
# - Unknown DLLs in VALORANT.exe
# - Suspicious process names
# - Unusual memory patterns
```

### Network Monitoring

```bash
# Verify only local TCP
# Tools: Wireshark, tcpdump

# Should see:
# - Port 5000 (local only)
# - Encrypted traffic
# - No external connections
```

### Memory Integrity

```bash
# Verify no core memory modifications
# Tools: Cheat Engine, x64dbg

# Check:
# - Game memory unchanged
# - Only overlay rendering
# - Dynamic offsets working
```

## Debug Mode

### Enable Debug Logging

```c
// In Windows daemon
#define DEBUG_MODE 1

#if DEBUG_MODE
    OutputDebugStringA("Debug: ");
    OutputDebugStringA("Packet received\n");
#endif
```

### Enable Verbose ESP

```c
// In Windows daemon
#define VERBOSE_ESP 1

#if VERBOSE_ESP
    OutputDebugStringA("ESP: Player detected at ");
    OutputDebugStringA(itoa(player.x));
#endif
```

## Release Checklist

- [ ] All unit tests pass
- [ ] Integration tests pass
- [ ] Performance benchmarks met (144Hz+)
- [ ] Stealth verification complete
- [ ] Documentation updated
- [ ] CHANGELOG updated
- [ ] Build artifacts clean
- [ ] No debug logging in release
