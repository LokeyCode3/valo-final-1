#ifndef SHIELD_H
#define SHIELD_H

#include <windows.h>
#include <winioctl.h>

// Device naming -------------------------------------------------------------
#define SHIELD_DEVICE_NAME  L"\\Device\\ValorantShield"
#define SHIELD_SYMLINK_NAME L"\\??\\ValorantShield"
#define SHIELD_USER_MODE_NAME L"\\\\.\\ValorantShield"

// IOCTL codes ---------------------------------------------------------------
// FILE_DEVICE_UNKNOWN = 0x22, METHOD_BUFFERED, FILE_ANY_ACCESS
#define SHIELD_IOCTL_BASE 0x800

#define IOCTL_SHIELD_GET \
    CTL_CODE(FILE_DEVICE_UNKNOWN, SHIELD_IOCTL_BASE + 0, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define IOCTL_SHIELD_SET \
    CTL_CODE(FILE_DEVICE_UNKNOWN, SHIELD_IOCTL_BASE + 1, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define IOCTL_SHIELD_BUMP \
    CTL_CODE(FILE_DEVICE_UNKNOWN, SHIELD_IOCTL_BASE + 2, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define IOCTL_SHIELD_STATS \
    CTL_CODE(FILE_DEVICE_UNKNOWN, SHIELD_IOCTL_BASE + 3, METHOD_BUFFERED, FILE_ANY_ACCESS)

// Shared stats structure ----------------------------------------------------
typedef struct _SHIELD_STATS {
    ULONG  enabled;              // 1 = shield active, 0 = user-mode only
    ULONG64 requestsObfuscated;  // kernel-side read counter
    ULONG  handleCount;          // open handles to the device
    ULONG  reserved;
} SHIELD_STATS, *PSHIELD_STATS;

#endif // SHIELD_H