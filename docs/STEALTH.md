# Valorant Stealth Cheat - Stealth Protocol

## Overview

This document details the stealth techniques employed to evade Vanguard detection while maintaining full functionality.

## Core Stealth Principles

### 1. User-Mode Operation (Ring 3)

**Default Mode**: All operations occur in user mode via MinHook
- Hooks game functions without kernel interaction
- Minimal signature surface
- Fast cleanup on game close

**Shield Mode (Optional)**: Kernel driver for memory obfuscation
- Loads only when explicitly enabled
- Provides additional memory read protection
- Toggle via System Optimizer tab

### 2. Client-Side Overlay Injection

**Philosophy**: Render premium visuals WITHOUT modifying core game memory

**Implementation**:
- ESP drawn via ImGui overlay
- Skin textures rendered as overlay layer
- Animations composited on top of game render

**Benefits**:
- Bypasses Vanguard memory integrity checks
- User sees unlocked content
- Opponents see default textures (invisible cheat)

### 3. Encrypted Local Communication

**Protocol**: AES-256-CBC encryption
- All TCP traffic between Mac and Windows encrypted
- Prevents Vanguard from seeing "suspicious" external connections
- Local TCP only (not external network)

**Key Exchange**:
- Shared AES-256 key: "ValorantStealth2026SecretKey!"
- Initialization vector: "SecureIV1234567890"
- PKCS7 padding for block alignment

### 4. Process Masking

**Generic DLL Names**:
- Loaded as `System.dll` instead of `ValorantCheat.dll`
- Appears as legitimate system utility

**Process Aliasing**:
- Windows daemon aliases to `svchost.exe`
- Blends with system processes
- Harder for signature detection

**Clean Unload**:
- All hooks removed when game closes
- No residual memory modifications
- Restores original function pointers

## Memory Reading Strategy

### Dynamic Offsets

Instead of hardcoded addresses, use relative offsets:
- Read base game address from process
- Apply relative offsets for player data
- Adapts to game updates automatically

### Pattern Scanning

For unknown structures:
- Scan for known patterns (e.g., health values)
- Calculate offsets dynamically
- Store in memory for reuse

### Minimal Reads

- Only read necessary data (positions, health, team)
- Avoid reading sensitive memory
- Batch reads for efficiency

## Input Hooking

### Lerp Smoothing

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

## Texture Swapping

### Overlay Approach

1. Hook texture loading function
2. Check if skin is unlocked
3. Swap texture ID to unlocked version
4. Render overlay for animations

### Animation Overlay

- Fire animations: Render as overlay
- Reload animations: Render as overlay
- Idle animations: Render as overlay

**Why Overlay?**:
- Doesn't modify game memory
- Bypasses integrity checks
- User sees premium content

## Vanguard Evasion Checklist

- [x] Generic DLL names (`System.dll`)
- [x] Process aliasing (`svchost.exe`)
- [x] AES-256 encrypted local TCP
- [x] Clean unload on game close
- [x] User-mode hooks (Ring 3)
- [x] Dynamic memory offsets
- [x] Minimal memory reads
- [x] Client-side overlay rendering
- [x] Humanized input smoothing
- [x] Optional kernel driver toggle

## Risk Mitigation

### Low Risk Operations
- ESP rendering (overlay)
- Aim calculation (Mac side)
- Skin unlock (overlay)
- FPS boost (registry)
- Mouse config (registry)

### Medium Risk Operations
- Memory reading (dynamic offsets)
- Input hooking (Lerp smoothing)
- Texture swapping (overlay)

### High Risk Operations (Optional)
- Kernel driver (Shield Mode)
- Direct memory writes (avoided)

## Best Practices

1. **Keep Shield Mode Disabled**: Default is user-mode only
2. **Use Clean Unload**: Always restore hooks on close
3. **Encrypt All Traffic**: Never send unencrypted packets
4. **Monitor FPS**: Drop indicates potential detection
5. **Test Updates**: Game updates may require offset refresh

## Detection Evasion

### Signature Avoidance
- Generic DLL name prevents "Cheat.dll" signature
- Process aliasing blends with svchost
- Encrypted traffic looks like system utility

### Behavior Mimicry
- Humanized aim movement
- Natural mouse acceleration (when enabled)
- Gradual cursor changes

### Memory Integrity
- Overlay rendering doesn't modify game memory
- Dynamic offsets adapt to updates
- Pattern scanning for structure changes

## Monitoring

### Self-Monitoring
- FPS feedback to Mac app
- Latency monitoring
- Hook status indicators

### External Monitoring
- Check for unknown DLLs in VALORANT.exe
- Monitor network connections (should be local only)
- Verify process aliases

## Conclusion

The stealth protocol combines multiple techniques to minimize detection risk:
- User-mode operation when possible
- Encrypted communication
- Process and DLL masking
- Client-side overlay rendering
- Dynamic memory access
- Humanized behavior

This layered approach ensures maximum stealth while maintaining full functionality.
