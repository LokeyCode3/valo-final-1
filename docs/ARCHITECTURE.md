# Valorant Stealth Cheat - Architecture Documentation

## Overview

This document describes the Mac ↔ Windows distributed architecture for the Valorant Stealth Cheat.

## Core Philosophy

- **Mac App (Client)**: Secure UI, ESP logic, aim calculation, encrypted TCP client
- **Windows Daemon**: MinHook injection, memory reading, input smoothing, overlay rendering

## Data Flow

```
┌─────────────────┐     Encrypted TCP     ┌─────────────────┐
│   Mac App       │ ◄───────────────────► │ Windows Daemon  │
│   (UI/Logic)    │                       │   (Injection)   │
└─────────────────┘                       └─────────────────┘
       │                                        │
       │ 1. User adjusts settings               │
       │ 2. Mac calculates vectors               │
       │ 3. Encrypted packet sent               │
       │ 4. Windows reads memory via MinHook     │
       │ 5. Windows applies adjustments          │
       │ 6. Windows sends feedback               │
       └─────────────────────────────────────────┘
```

## Communication Protocol

### Packet Structure

All packets follow this structure:
- `magic`: 0x56414C4F ("VALO")
- `type`: Packet type identifier
- `data`: Payload specific to packet type

### Packet Types

| Type | Description |
|------|-------------|
| HANDSHAKE | Initial connection handshake |
| ESP_DATA | Player position/health data |
| AIM_DATA | Aim vector and smoothing data |
| SKIN_UNLOCK | Skin unlock commands |
| SYSTEM_CMD | System optimization commands |
| FEEDBACK | FPS and latency feedback |

## Encryption

- **Algorithm**: AES-256-CBC
- **Key**: 256-bit (shared between Mac and Windows)
- **IV**: 128-bit initialization vector
- **Mode**: CBC (Cipher Block Chaining)

## Stealth Features

### 1. Generic DLL Names
- DLL loaded as `System.dll` instead of `ValorantCheat.dll`
- Prevents signature detection

### 2. Process Aliasing
- Windows daemon aliases to `svchost.exe`
- Appears as legitimate system process

### 3. Clean Unload
- All hooks removed when game closes
- No residual memory modifications

### 4. Encrypted Local Net
- AES-256 encryption prevents Vanguard from seeing suspicious traffic
- Local TCP only (not external)

### 5. Ring-3 (User Mode) Hooks
- MinHook operates in user mode
- Minimal kernel interaction
- Shield mode optional for kernel driver

## Memory Reading

### Dynamic Offsets
- Reads memory structures relative to current build
- Not hardcoded addresses
- Adapts to game updates

### Hooked Functions

| Function | Purpose |
|----------|---------|
| RenderScene | Read player positions |
| InputProc | Apply Lerp smoothing |
| LoadTexture | Swap skin textures |

## Input Smoothing

### Lerp Formula

```
currentPos = currentPos + (targetPos - currentPos) * smoothingFactor
```

### Humanization

- Blends calculated aim with physical mouse movement
- Prevents "teleportation" detection
- Mimics human muscle reaction

## FPS Boost

### Techniques

1. **VSync Off**: Disables vertical synchronization
2. **High Priority**: Sets process priority to HIGH
3. **Memory Optimization**: Reduces memory reads overhead

## Mouse Optimization

### Registry Edits

- **Polling Rate**: 1000Hz (via registry)
- **Acceleration**: Disabled
- **DPI**: Configurable (400-800)

## Skin Unlock (Client-Side)

### Overlay Injection

- Renders premium visuals on top of default graphics
- Does NOT modify core game memory
- User sees unlocked skins; opponents see defaults

### Animation Overlay

- Fire, reload, idle animations rendered as overlay
- Bypasses Vanguard memory integrity checks

## Shield Mode (Optional)

### Kernel Driver Toggle

- When enabled: Loads kernel driver for memory obfuscation
- When disabled: Pure user-mode operation
- Default: Disabled (for maximum stealth)

## Build Requirements

### Mac App

- macOS 10.13+
- Xcode 14.0+
- Swift 5.5+
- OpenSSL 1.1.1+

### Windows Daemon

- Windows 10/11
- Visual Studio 2019+
- MinHook library
- OpenSSL (for AES)

## Usage

### Mac App

```bash
cd mac_app
make build
./build/ValorantStealthCheat
```

### Windows Daemon

```bash
cd win_daemon
make build
build/ValorantDaemon.exe
```

## Configuration

Edit `config.json` to customize:
- ESP opacity
- Aim settings
- Skin unlock
- System optimization
- Stealth options
