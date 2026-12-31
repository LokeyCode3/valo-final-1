// ---------------------------------------------------------------------------
// Shield Mode loader - user-mode side of the kernel shield.
//
// Opens \\.\ValorantShield, exposes SetShieldEnabled()/ShieldGetStats() and
// a tiny self-test so the daemon can verify the driver is actually present
// before claiming shield mode is active.
//
// Build: linked into svchost.exe (see win_daemon/Makefile).
// ---------------------------------------------------------------------------

#include <windows.h>
#include <stdio.h>
#include <string.h>

#include "shield.h"

static HANDLE g_shieldHandle = INVALID_HANDLE_VALUE;
static BOOL   g_shieldAvailable = FALSE;

// ---------------------------------------------------------------------------
// Open the driver device. Returns TRUE if the shield driver is loaded.
// ---------------------------------------------------------------------------
BOOL ShieldOpen(void) {
    if (g_shieldHandle != INVALID_HANDLE_VALUE) {
        return g_shieldAvailable;
    }

    g_shieldHandle = CreateFileW(
        SHIELD_USER_MODE_NAME,
        GENERIC_READ | GENERIC_WRITE,
        0,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL);

    if (g_shieldHandle == INVALID_HANDLE_VALUE) {
        g_shieldAvailable = FALSE;
        return FALSE;
    }

    g_shieldAvailable = TRUE;
    return TRUE;
}

// ---------------------------------------------------------------------------
// Close the device.
// ---------------------------------------------------------------------------
VOID ShieldCloseHandle(void) {
    if (g_shieldHandle != INVALID_HANDLE_VALUE) {
        CloseHandle(g_shieldHandle);
        g_shieldHandle = INVALID_HANDLE_VALUE;
    }
    g_shieldAvailable = FALSE;
}

// ---------------------------------------------------------------------------
// Enable / disable shield mode in the kernel driver.
// Returns TRUE on success.
// ---------------------------------------------------------------------------
BOOL ShieldSetEnabled(BOOL enabled) {
    if (!ShieldOpen()) return FALSE;

    ULONG_PTR value = enabled ? 1 : 0;
    ULONG returned = 0;

    BOOL ok = DeviceIoControl(
        g_shieldHandle,
        IOCTL_SHIELD_SET,
        &value,
        sizeof(value),
        &value,
        sizeof(value),
        &returned,
        NULL);

    return ok && returned == sizeof(value);
}

// ---------------------------------------------------------------------------
// Query current shield state.
// ---------------------------------------------------------------------------
BOOL ShieldGetEnabled(void) {
    if (!ShieldOpen()) return FALSE;

    ULONG_PTR out = 0;
    ULONG returned = 0;

    BOOL ok = DeviceIoControl(
        g_shieldHandle,
        IOCTL_SHIELD_GET,
        NULL, 0,
        &out, sizeof(out),
        &returned,
        NULL);

    return ok && returned == sizeof(out) && out != 0;
}

// ---------------------------------------------------------------------------
// Full stats snapshot (for the overlay / diagnostics).
// ---------------------------------------------------------------------------
BOOL ShieldGetStats(SHIELD_STATS* out) {
    if (!out) return FALSE;
    if (!ShieldOpen()) return FALSE;

    ULONG returned = 0;
    BOOL ok = DeviceIoControl(
        g_shieldHandle,
        IOCTL_SHIELD_STATS,
        NULL, 0,
        out, sizeof(*out),
        &returned,
        NULL);

    return ok && returned == sizeof(*out);
}

// ---------------------------------------------------------------------------
// Bump the kernel-side obfuscation counter (called per memory-read batch).
// ---------------------------------------------------------------------------
ULONG64 ShieldBump(void) {
    if (!ShieldOpen()) return 0;

    ULONG_PTR out = 0;
    ULONG returned = 0;

    if (!DeviceIoControl(g_shieldHandle, IOCTL_SHIELD_BUMP,
                         NULL, 0, &out, sizeof(out), &returned, NULL)) {
        return 0;
    }
    return (ULONG64)out;
}

// ---------------------------------------------------------------------------
// Self-test: prints whether the driver is present and what state it is in.
// ---------------------------------------------------------------------------
int ShieldSelfTest(void) {
    SHIELD_STATS stats;
    memset(&stats, 0, sizeof(stats));

    if (!ShieldOpen()) {
        printf("[shield] kernel driver not loaded (\\\\.\\ValorantShield missing); user-mode fallback is active\n");
        printf("[shield] optional kernel shield unavailable - user-mode protection remains active\n");
        return 1;
    }

    if (!ShieldGetStats(&stats)) {
        printf("[shield] driver present but IOCTL_SHIELD_STATS failed\n");
        return 1;
    }

    printf("[shield] driver loaded - enabled=%u obfuscated=%llu handles=%u\n",
           stats.enabled,
           (unsigned long long)stats.requestsObfuscated,
           stats.handleCount);
    return 0;
}