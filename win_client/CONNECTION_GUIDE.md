# Valorant Stealth - Connection Guide

## How to Connect Client and Daemon

This guide explains how to establish a persistent connection between the Valorant client and the daemon.

## Prerequisites

- ValorantDaemon.exe (or svchost.exe wrapper) built and running
- Client executable or script available
- Port 5000 must be available

## Starting the Daemon

### Method 1: Using svchost.exe (Recommended)
```powershell
Invoke-Item "C:\Users\manoj\OneDrive\Desktop\valo-final-main\win_daemon\build\svchost.exe"
```

### Method 2: Direct Execution
```powershell
Invoke-Item "C:\Users\manoj\OneDrive\Desktop\valo-final-main\win_daemon\build\ValorantDaemon.exe"
```

**Verify daemon is listening:**
```powershell
netstat -an | findstr ":5000"
```

Expected output:
```
TCP    0.0.0.0:5000           0.0.0.0:0              LISTENING
```

## Testing the Connection

### Using Python Test Script (Recommended)
```powershell
python C:\Users\manoj\OneDrive\Desktop\valo-final-main\win_client\test_connection.py
```

This script will:
1. Connect to the daemon
2. Send a handshake
3. Keep the connection open for 5 seconds
4. Send test packets
5. Confirm persistent connection

### Expected Output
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
```

## Using Interactive Client

### PowerShell Interactive Client
```powershell
powershell -ExecutionPolicy Bypass -File "C:\Users\manoj\OneDrive\Desktop\valo-final-main\win_client\client_interactive.ps1"
```

### Commands Available:
- `HANDSHAKE` - Send handshake
- `ESP_DATA n` - Send ESP data for n players
- `AIM` - Send AIM data
- `SKIN` - Send skin unlock
- `PING` - Send ping
- `QUIT` - Exit

### Protocol Details

**Packet Format:**
- 4-byte length header (little-endian)
- UTF-8 encoded payload

**Packet Types:**
- `PKT_TYPE_HANDSHAKE` (0x00) - Initial handshake
- `PKT_TYPE_ESP_DATA` (0x01) - ESP data
- `PKT_TYPE_AIM_DATA` (0x02) - AIM data
- `PKT_TYPE_SYSTEM_CMD` (0x04) - System commands
- `PKT_TYPE_FEEDBACK` (0x05) - Server feedback

**Magic Number:**
- `PROTOCOL_MAGIC` = 0x56414C4F = "VALO"

## Troubleshooting

### "An existing connection was forcibly closed by the remote host"
- Ensure daemon is running on port 5000
- Check firewall settings
- Verify packet format matches daemon expectations

### "Connection refused"
- Daemon is not running
- Wrong port number
- Network issue

### Connection drops after handshake
- Packet format mismatch
- Daemon crash or timeout
- Check daemon logs in `win_daemon/build/daemon.log`

## Files

| File | Purpose |
|------|---------|
| `win_daemon/build/svchost.exe` | Daemon executable (wrapper) |
| `win_daemon/build/ValorantDaemon.exe` | Original daemon |
| `win_client/test_connection.py` | Connection test script |
| `win_client/client_interactive.ps1` | Interactive PowerShell client |
| `win_client/test_connection.bat` | Batch file for testing |

## Notes

- The daemon uses AES-256-CBC encryption for packets
- Default encryption key: `ValorantStealth2026SecretKey!`
- Default IV: `SecureIV1234567890`
- Handshake response: "OLAV" (magic number in reverse)
- Connection is TCP on localhost:5000
