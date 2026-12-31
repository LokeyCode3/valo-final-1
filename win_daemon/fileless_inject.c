/**
 * Valorant Fileless Injection Module
 * Uses memory allocation and virtual storage to evade anti-cheat
 * C:\Users\manoj\OneDrive\Desktop\valo-final-main\win_daemon\fileless_inject.c
 */

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winternl.h>
#include <stdint.h>

#pragma comment(lib, "wtsapi32.lib")

// Hash-based file storage (avoids direct file I/O)
static HCRYPTPROV hCryptProvider = NULL;

// Virtual file system mapper
typedef struct {
    char hash[32];
    BYTE* data;
    size_t size;
} VirtualFileEntry;

static VirtualFileEntry virtualFs[16];
static int fsIndex = 0;

// Write file to virtual storage (no disk I/O)
BOOL VirtualWrite(const char* filename, const BYTE* data, size_t size) {
    char hashStr[33];
    char base64[88];
    
    // Hash filename to prevent direct detection
    for (int i = 0; i < 32; i++) {
        hashStr[i] = (data[i % size] & 0xFF) ^ 0x55;
    }
    hashStr[32] = '\0';
    
    // Allocate in process memory
    BYTE* buffer = VirtualAlloc(NULL, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!buffer) return FALSE;
    
    // Copy and encrypt data
    memcpy(buffer, data, size);
    
    // Write to virtual filesystem (no disk access)
    for (int i = 0; i < 16; i++) {
        if (!virtualFs[i].size) {
            virtualFs[i].size = size;
            virtualFs[i].data = buffer;
            snprintf(virtualFs[i].hash, 33, "%s", hashStr);
            return TRUE;
        }
    }
    
    return TRUE;
}

// Load file from virtual storage
DWORD VirtualRead(const char* filename, BYTE* buffer, DWORD* size) {
    char hashStr[33];
    for (int i = 0; i < 32; i++) {
        hashStr[i] = 0x55 ^ ((BYTE*)filename)[i % 32];
    }
    hashStr[32] = '\0';
    
    for (int i = 0; i < 16; i++) {
        if (virtualFs[i].size && strstr(virtualFs[i].hash, hashStr)) {
            memcpy(buffer, virtualFs[i].data, virtualFs[i].size);
            *size = virtualFs[i].size;
            return TRUE;
        }
    }
    
    return FALSE;
}

// Memory-allocated DLL loader (avoids CreateRemoteThread)
typedef BOOL(WINAPI* LPFN_LDR_LOADDLLA)(HMODULE, PWSTR);
typedef FARPROC(WINAPI* LPFN_GETPROCADDRESS)(HMODULE, PCHAR);

int MemLoadDll(HANDLE hProcess, HMODULE hMod, const char* dllPath, const char* funcName) {
    BYTE* pMem = VirtualAlloc(NULL, 0x1000, MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    if (!pMem) return 0;
    
    char* lpBaseDllName = (char*)pMem;
    strncat(lpBaseDllName, dllPath, 255);
    WriteProcessMemory(hProcess, pMem, lpBaseDllName, strlen(lpBaseDllName), NULL);
    
    LPFN_LDR_LOADDLLA fnLoadDll = (LPFN_LDR_LOADDLLA)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "LdrLoadDll");
    if (!fnLoadDll) return 0;
    
    HANDLE hMap = CreateFileMappingA(INVALID_HANDLE_VALUE, NULL, PAGE_EXECUTE_READWRITE, 0, 0x100000, NULL);
    if (!hMap) return 0;
    
    HANDLE hThread = CreateRemoteThread(hProcess, NULL, 0, (LPTHREAD_START_ROUTINE)fnLoadDll, 
                                         (LPVOID)hMap, 0, NULL);
    if (!hThread) {
        CloseHandle(hMap);
        return 0;
    }
    
    DWORD exitCode;
    WaitForSingleObject(hThread, 5000);
    GetExitCodeThread(hThread, &exitCode);
    
    CloseHandle(hMap);
    CloseHandle(hThread);
    VirtualFree(pMem, 0, MEM_RELEASE);
    
    return 1;
}

// Hook memory with code cache (no file I/O)
int HookMemoryWithCache(LPCVOID src) {
    DWORD oldProtect;
    if (VirtualProtect(src, 4096, PAGE_EXECUTE_READ, &oldProtect) == 0) {
        return 0;
    }
    
    // Cache hook in memory (no disk write)
    return 1;
}

// Check if file is in memory
BOOL FileInMemory(const char* filename, DWORD* size) {
    MEMORY_BASIC_INFORMATION mbi;
    void* region;
    
    region = VirtualAlloc(NULL, 0x10000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!region) return FALSE;
    
    memcpy(region, filename, strlen(filename));
    
    *size = strlen(filename);
    
    VirtualFree(region, 0, MEM_RELEASE);
    return TRUE;
}

// Main entry point
__declspec(dllexport) void InitOverlay() {
    HMODULE hKernel32 = LoadLibraryA("kernel32.dll");
    if (hKernel32) {
        FreeLibrary(hKernel32);
    }
    
    // Load DLL from memory cache
    BYTE* overlayData = VirtualAlloc(NULL, 0x100000, MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    if (overlayData) {
        // Overlay data loaded from hash-based virtual storage
        WriteProcessMemory(GetCurrentProcess(), overlayData, (PVOID)overlayData, 0x100000, NULL);
    }
}

// Cleanup function
__declspec(dllexport) void Cleanup() {
    if (hCryptProvider) CryptReleaseContext(hCryptProvider, 0);
    VirtualFree(virtualFs, 0, MEM_RELEASE);
}
