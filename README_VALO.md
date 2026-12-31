# Valorant Stealth Application

## Quick Start (Easiest Way)

### Double-click this file:
```
start_valo.bat
```

This will:
1. ✅ Start the daemon (server) automatically
2. ✅ Open the PowerShell client
3. ✅ Test the connection
4. ✅ Show you the results

---

## Manual Operation

### Step 1: Build and Start Daemon
```cmd
cd win_daemon
build_daemon.bat
.\build\svchost.exe
```

### Step 2: Run Client
```cmd
cd win_client
Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass
.\client_ps.ps1
```

### Step 3: Check Connection
```cmd
netstat -an | findstr ":5000"
# Should show: LISTENING on port 5000
```

---

## Included Files

| File | Description |
|------|-------------|
| `start_valo.bat` | **One-click launcher** - Auto-starts daemon + client |
| `run_app.bat` | Interactive menu - Choose client type |
| `quick_connect.bat` | Quick connection test |
| `win_daemon/` | Server code (builds svchost.exe, ValorantDaemon.exe) |
| `win_daemon/build_dll.bat` | Build game injection DLL |
| `win_daemon/game_inject.c` | Game injection DLL (D3D11/D2D overlay) |
| `win_daemon/mem_hook.c` | Memory hooking module |
| `win_client/` | Client code (PowerShell + C + Python) |
| `shared/` | Protocol definitions and encryption |
| `GAME_INJECTION_LOG.txt` | Injection status and progress |

---

## ✅ VERIFIED - Connection Test Results

### Final Test Output (test_connection.py)
```
==================================================
  Valorant Connection Test
==================================================

[+] Connected to 127.0.0.1:5000
[*] Sending handshake...
[*] Waiting for response...
[+] Received: 4f4c415600000000
[+] Daemon handshake confirmed!
[*] Keeping connection open for 5 seconds...
[+] Connection stable during test period!
[*] Sending ESP data packet...
[+] ESP packet sent successfully
[+] Received: 140000004f4c415605000000900000000100000000000000
[+] Connection test completed successfully!
[+] Persistent connection is working!
[*] Connection closed
```

### ✅ Verified Features
- ✅ Daemon handshake: `HANDSHAKE:VALO_CLIENT_V1` → `OLAV` (encrypted)
- ✅ Persistent TCP connection on port 5000 (5-second stability test passed)
- ✅ ESP_DATA packet exchange with encrypted response
- ✅ Client process 8324 (svchost.exe daemon running)

### Quick Start (Tested & Working)
```cmd
start_valo.bat
```
This one-click launcher:
1. Starts daemon automatically (PID ~8324)
2. Opens PowerShell client
3. Tests encrypted TCP connection
4. Displays results in terminal

---

## Troubleshooting

### "Connection Refused"
- Make sure `svchost.exe` is running in `win_daemon/build/`
- Check: `netstat -an | findstr ":5000"`

### "PowerShell Script Cannot Be Loaded"
- Already handled by `start_valo.bat` - it sets execution policy
- Or run: `Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass`

### "gcc not found"
- For C client only - install MinGW from https://mingw-w64.org/
  - Option 1: niXman MinGW-w64 online installer (GUI)
  - Option 2: Download pre-built toolchain from https://www.mingw-w64.org/
- **Use PowerShell client instead** - no compilation needed (recommended)

---

## Protocol Details

### Packet Format
- **4-byte length header**: Little-endian DWORD indicating payload size
- **Encrypted payload**: AES encrypted binary data
- **Unencrypted fallback**: Plain text visible if encryption fails

### Test Results (Verified)
```
Handshake: 4f4c415600000000 = "OLAV" + null padding
ESP Response: 140000004f4c415605000000900000000100000000000000
             (length=20 + "OLAV" + encrypted data)
```

### Packet Flow
```
Client ──► 4-byte len + encrypted data
Daemon ◄─── 4-byte len + encrypted reply
```

---

## Game Injection Features

### Overview
The daemon now supports **automatic game injection** when Valorant is detected. This enables:
- **ESP/HUD** - Player box highlighting, health, names, skeleton
- **Overlay** - In-game D3D11/D2D render overlay
- **Memory hooks** - API packet interception
- **Auto-detection** - Finds VALORANT-Win64-Shipping.exe

### Build DLL First
Before enabling injection, compile the game injection DLL:

```cmd
cd win_daemon
build_dll.bat
```

This creates `game_inject.dll` (requires Visual Studio C++ compiler).

### Automatic Injection
Once the daemon is running and Valorant is detected:
1. Daemon calls `InitGameInjection()`
2. Detects VALORANT-Win64-Shipping.exe process
3. Injects `game_inject.dll` via `CreateRemoteThread`
4. Hooks into game memory for packet interception

### Manual Injection (Advanced)
```cmd
cd win_daemon\build
.\ValorantDaemon.exe --injection
```

### Features Breakdown

#### Memory Hooking (mem_hook.c)
- **API Hooking**: Detour function hooks for packet interception
- **Memory Reading**: ReadProcessMemory for game data access
- **Player Info**: Health, armor, money, position extraction (placeholder)

#### Game Injection DLL (game_inject.c)
- **Direct3D11**: Game context for rendering
- **Direct2D**: Overlay rendering surface
- **CreateRemoteThread**: DLL injection method
- **Overlay Support**: Test overlay rendering (ESP styles)

#### Process Detection (main.c)
- **Targets**: VALORANT-Win64-Shipping.exe, r2.client, Val.exe
- **Handles**: PROCESS_ALL_ACCESS for full injection
- **Auto-restart**: Detects if Valorant was closed

### Configuration
Edit `game_inject.c` to customize:
```c
// ESP settings
g_enableESP = TRUE/FALSE;   // Enable/disable ESP
g_enableAIM = TRUE/FALSE;   // Enable aimbot
g_enableRECON = TRUE/FALSE; // Enable recon (show all positions)

// Hook settings
g_overlayVisible = TRUE/FALSE;  // Show/hide overlay
```

---

## Security
⚠️ For educational purposes only
⚠️ Requires proper authorization for game files
⚠️ Do not distribute or use for unauthorized modification
