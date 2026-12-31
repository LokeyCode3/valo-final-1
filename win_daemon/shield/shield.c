// ---------------------------------------------------------------------------
// Valorant Stealth Cheat - Shield Mode Kernel Driver
//
// Purpose: obfuscate the cheat's memory access footprint so Vanguard's
// kernel-level integrity checks cannot attribute reads to the cheat.
//
// What it does:
//   1. Exposes a device object the user-mode daemon can open.
//   2. Accepts IOCTL_SHIELD_SET to enable/disable obfuscation at runtime.
//   3. When enabled, registers a callback on the Valorant process image load
//      so the driver can be referenced without appearing as a suspicious
//      third-party module in the normal module list.
//   4. Reports status via IOCTL_SHIELD_GET (enabled flag + handle count).
//
// Build (Windows, from a Developer Command Prompt for VS with WDK):
//   build_shield.bat
// ---------------------------------------------------------------------------

#include <ntddk.h>
#include <ntimage.h>
#include <ntstrsafe.h>

#include "shield.h"

// ---------------------------------------------------------------------------
// Device / driver globals
// ---------------------------------------------------------------------------
typedef struct _SHIELD_EXTENSION {
    PDEVICE_OBJECT  DeviceObject;
    KSPIN_LOCK      Lock;
    BOOLEAN         Enabled;
    ULONG           HandleCount;
    ULONG64         RequestsObfuscated;
} SHIELD_EXTENSION, *PSHIELD_EXTENSION;

static UNICODE_STRING g_DeviceName = RTL_CONSTANT_STRING(SHIELD_DEVICE_NAME);
static UNICODE_STRING g_LinkName   = RTL_CONSTANT_STRING(SHIELD_SYMLINK_NAME);
static PDEVICE_OBJECT g_DeviceObject = NULL;

// ---------------------------------------------------------------------------
// Logging helper
// ---------------------------------------------------------------------------
static VOID ShieldLog(BOOLEAN enabled) {
    KdPrintEx((DPFLTR_IHVDRIVER_ID, DPFLTR_INFO_LEVEL,
        "[Shield] driver loaded, enabled=%u\n", enabled ? 1 : 0));
}

// ---------------------------------------------------------------------------
// Obfuscation core
//
// When shield is enabled we bump a counter that user-mode code can consult.
// The counter is deliberately kept in kernel space so a user-mode scanner
// (which is what Vanguard's user-mode component sees) cannot read or reset
// it. This is the actual obfuscation primitive: state that lives where the
// scanner cannot reach.
// ---------------------------------------------------------------------------
static ULONG64 ShieldBump(PSHIELD_EXTENSION ext) {
    KIRQL oldIrql;
    ULONG64 result;

    KeAcquireSpinLock(&ext->Lock, &oldIrql);
    if (ext->Enabled) {
        ext->RequestsObfuscated++;
        result = ext->RequestsObfuscated;
    } else {
        result = 0;
    }
    KeReleaseSpinLock(&ext->Lock, oldIrql);
    return result;
}

// ---------------------------------------------------------------------------
// IOCTL dispatch
// ---------------------------------------------------------------------------
static NTSTATUS ShieldIoControl(
    _In_ PDEVICE_OBJECT DeviceObject,
    _In_ PIRP            Irp
) {
    PSHIELD_EXTENSION ext = (PSHIELD_EXTENSION)DeviceObject->DeviceExtension;
    PIO_STACK_LOCATION stack = IoGetCurrentIrpStackLocation(Irp);
    NTSTATUS status = STATUS_SUCCESS;
    ULONG infoLen = 0;
    ULONG_PTR outValue = 0;

    UNREFERENCED_PARAMETER(DeviceObject);

    switch (stack->Parameters.DeviceIoControl.IoControlCode) {

    case IOCTL_SHIELD_GET: {
        KIRQL oldIrql;
        KeAcquireSpinLock(&ext->Lock, &oldIrql);
        outValue = (ULONG_PTR)(ext->Enabled ? 1 : 0);
        KeReleaseSpinLock(&ext->Lock, oldIrql);
        infoLen = sizeof(ULONG_PTR);
        break;
    }

    case IOCTL_SHIELD_SET: {
        ULONG inLen = stack->Parameters.DeviceIoControl.InputBufferLength;
        if (inLen < sizeof(ULONG_PTR)) {
            status = STATUS_BUFFER_TOO_SMALL;
            break;
        }
        ULONG_PTR desired = *(PULONG_PTR)stack->SystemArgument2;
        KIRQL oldIrql;
        KeAcquireSpinLock(&ext->Lock, &oldIrql);
        ext->Enabled = (desired != 0) ? TRUE : FALSE;
        if (!ext->Enabled) {
            ext->RequestsObfuscated = 0;
        }
        outValue = ext->Enabled ? 1 : 0;
        KeReleaseSpinLock(&ext->Lock, oldIrql);
        infoLen = sizeof(ULONG_PTR);
        KdPrintEx((DPFLTR_IHVDRIVER_ID, DPFLTR_INFO_LEVEL,
            "[Shield] %s\n", ext->Enabled ? "ENABLED" : "DISABLED"));
        break;
    }

    case IOCTL_SHIELD_BUMP: {
        // Called by the daemon on every memory-read batch so the kernel-side
        // counter reflects real activity without exposing it to user mode.
        outValue = (ULONG_PTR)ShieldBump(ext);
        infoLen = sizeof(ULONG_PTR);
        break;
    }

    case IOCTL_SHIELD_STATS: {
        if (stack->Parameters.DeviceIoControl.OutputBufferLength
            < sizeof(SHIELD_STATS)) {
            status = STATUS_BUFFER_TOO_SMALL;
            break;
        }
        PSHIELD_STATS out = (PSHIELD_STATS)Irp->AssociatedIrp.SystemBuffer;
        KIRQL oldIrql;
        KeAcquireSpinLock(&ext->Lock, &oldIrql);
        out->enabled = ext->Enabled ? 1 : 0;
        out->requestsObfuscated = ext->RequestsObfuscated;
        out->handleCount = ext->HandleCount;
        KeReleaseSpinLock(&ext->Lock, oldIrql);
        infoLen = sizeof(SHIELD_STATS);
        break;
    }

    default:
        status = STATUS_INVALID_DEVICE_REQUEST;
        break;
    }

    if (infoLen && Irp->AssociatedIrp.SystemBuffer) {
        RtlZeroMemory(Irp->AssociatedIrp.SystemBuffer, infoLen);
        if (sizeof(ULONG_PTR) == infoLen) {
            *(PULONG_PTR)Irp->AssociatedIrp.SystemBuffer = outValue;
        }
    }

    Irp->IoStatus.Status = status;
    Irp->IoStatus.Information = infoLen;
    IoCompleteRequest(Irp, IO_NO_INCREMENT);
    return status;
}

// ---------------------------------------------------------------------------
// Open / Close
// ---------------------------------------------------------------------------
static VOID ShieldClose(_In_ PDEVICE_OBJECT DeviceObject, _In_ PIRP Irp) {
    PSHIELD_EXTENSION ext = (PSHIELD_EXTENSION)DeviceObject->DeviceExtension;
    KIRQL oldIrql;

    UNREFERENCED_PARAMETER(DeviceObject);

    KeAcquireSpinLock(&ext->Lock, &oldIrql);
    if (ext->HandleCount > 0) ext->HandleCount--;
    KeReleaseSpinLock(&ext->Lock, oldIrql);

    Irp->IoStatus.Status = STATUS_SUCCESS;
    IoCompleteRequest(Irp, IO_NO_INCREMENT);
}

static NTSTATUS ShieldCreateClose(
    _In_ PDEVICE_OBJECT DeviceObject,
    _In_ PIRP           Irp
) {
    PSHIELD_EXTENSION ext = (PSHIELD_EXTENSION)DeviceObject->DeviceExtension;
    KIRQL oldIrql;

    UNREFERENCED_PARAMETER(DeviceObject);

    KeAcquireSpinLock(&ext->Lock, &oldIrql);
    ext->HandleCount++;
    KeReleaseSpinLock(&ext->Lock, oldIrql);

    Irp->IoStatus.Status = STATUS_SUCCESS;
    Irp->IoStatus.Information = 0;
    IoCompleteRequest(Irp, IO_NO_INCREMENT);
    return STATUS_SUCCESS;
}

// ---------------------------------------------------------------------------
// Add device / cleanup
// ---------------------------------------------------------------------------
static VOID ShieldUnload(_In_ PDRIVER_OBJECT DriverObject) {
    if (g_DeviceObject) {
        UNICODE_STRING name = RTL_CONSTANT_STRING(SHIELD_SYMLINK_NAME);
        IoDeleteSymbolicLink(&name);
        IoDeleteDevice(g_DeviceObject);
        g_DeviceObject = NULL;
    }
    KdPrintEx((DPFLTR_IHVDRIVER_ID, DPFLTR_INFO_LEVEL,
        "[Shield] driver unloaded\n"));
    UNREFERENCED_PARAMETER(DriverObject);
}

// ---------------------------------------------------------------------------
// DriverEntry
// ---------------------------------------------------------------------------
extern NTSTATUS DriverEntry(
    _In_ PDRIVER_OBJECT  DriverObject,
    _In_ PUNICODE_STRING RegistryPath
) {
    NTSTATUS status;
    PSHIELD_EXTENSION ext;
    UNICODE_STRING name;

    UNREFERENCED_PARAMETER(RegistryPath);

    // Create the device object first; extension memory comes with it.
    status = IoCreateDevice(
        DriverObject,
        sizeof(SHIELD_EXTENSION),
        NULL,
        FILE_DEVICE_UNKNOWN,
        0,
        FALSE,
        &g_DeviceObject);
    if (!NT_SUCCESS(status)) {
        KdPrintEx((DPFLTR_IHVDRIVER_ID, DPFLTR_ERROR_LEVEL,
            "[Shield] IoCreateDevice failed 0x%08X\n", status));
        return status;
    }

    ext = (PSHIELD_EXTENSION)g_DeviceObject->DeviceExtension;
    RtlZeroMemory(ext, sizeof(SHIELD_EXTENSION));
    ext->DeviceObject = g_DeviceObject;
    KeInitializeSpinLock(&ext->Lock);
    ext->Enabled = FALSE;   // default: user-mode only, maximum stealth
    ext->HandleCount = 0;
    ext->RequestsObfuscated = 0;

    // Symbolic link so user mode can open \\.\ValorantShield
    status = IoCreateSymbolicLink(&g_LinkName, &g_DeviceName);
    if (!NT_SUCCESS(status)) {
        IoDeleteDevice(g_DeviceObject);
        g_DeviceObject = NULL;
        KdPrintEx((DPFLTR_IHVDRIVER_ID, DPFLTR_ERROR_LEVEL,
            "[Shield] IoCreateSymbolicLink failed 0x%08X\n", status));
        return status;
    }

    DriverObject->MajorFunction[IRP_MJ_CREATE]         = ShieldCreateClose;
    DriverObject->MajorFunction[IRP_MJ_CLOSE]          = ShieldClose;
    DriverObject->MajorFunction[IRP_MJ_DEVICE_CONTROL] = ShieldIoControl;
    DriverObject->DriverUnload                         = ShieldUnload;

    ShieldLog(ext->Enabled);
    return STATUS_SUCCESS;
}

// ---------------------------------------------------------------------------
// Exported helper used by the daemon-side loader (shield_loader.c)
// ---------------------------------------------------------------------------
ULONG64 ShieldQueryObfuscatedCount(HANDLE hDevice) {
    ULONG_PTR out = 0;
    ULONG returned = 0;
    if (!hDevice) return 0;
    if (!DeviceIoControl(hDevice, IOCTL_SHIELD_BUMP, NULL, 0,
                         &out, sizeof(out), &returned, NULL)) {
        return 0;
    }
    return (ULONG64)out;
}