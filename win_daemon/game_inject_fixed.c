/*
 * Valorant Game Injection DLL - Simplified Working Version
 * Educational demonstration of DLL injection
 */

#include <windows.h>
#include <tchar.h>
#include <stdio.h>

// Module handle
static HMODULE g_hModule = NULL;
static volatile LONG g_bInitialized = 0;

// Encryption key for obfuscation
static const char g_EncryptionKey[] = "ValorantStealth2026SecretKey!";

// Calculate encryption hash from key
void CalculateEncryptionHash(const char* key, DWORD* hash) {
    *hash = 0;
    for (DWORD i = 0; key[i] != '\0'; i++) {
        *hash = (*hash << 1) + key[i];
    }
}

// DllMain entry point
BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    if (ul_reason_for_call == DLL_PROCESS_ATTACH) {
        g_hModule = hModule;
        
        // Prevent debuggers from accessing this DLL
        DisableThreadLibraryCalls(hModule);
        
        // Calculate encryption hash
        CalculateEncryptionHash(g_EncryptionKey, NULL);
        
        // Mark as initialized
        if (InterlockedCompareExchange(&g_bInitialized, 1, 0) == 0) {
            // Set hidden/system attributes on DLL file
            char szPath[MAX_PATH];
            GetModuleFileNameA(hModule, szPath, MAX_PATH);
            
            DWORD dwAttrib = GetFileAttributesA(szPath);
            if (dwAttrib != INVALID_FILE_ATTRIBUTES) {
                SetFileAttributesA(szPath, dwAttrib | FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM);
            }
        }
        
        OutputDebugStringA("[VALO INJECT] DLL Loaded Successfully\n");
    }
    else if (ul_reason_for_call == DLL_PROCESS_DETACH) {
        OutputDebugStringA("[VALO INJECT] DLL Unloaded\n");
        g_bInitialized = 0;
    }
    
    return TRUE;
}

// Exported function to get module info
__declspec(dllexport) LPCSTR __stdcall GetModuleName(HMODULE hModule) {
    char szPath[MAX_PATH];
    GetModuleFileNameA(hModule, szPath, MAX_PATH);
    return szPath;
}

// Exported function to check if DLL is loaded
__declspec(dllexport) BOOL __stdcall IsDLLInitialized() {
    return g_bInitialized != 0;
}

// Exported function to read a DWORD from memory (placeholder)
__declspec(dllexport) DWORD __stdcall ReadMemory(DWORD baseAddr, DWORD offset) {
    if (baseAddr == 0 || offset > 0xFFFF) {
        return 0;
    }
    return *(DWORD*)((LPBYTE)baseAddr + offset);
}

// Exported function to simulate overlay toggle
__declspec(dllexport) void __stdcall ToggleOverlay() {
    OutputDebugStringA("[VALO INJECT] Overlay toggled\n");
}

// Exported function to get encryption hash
__declspec(dllexport) DWORD __stdcall GetEncryptionHash(void) {
    DWORD hash = 0;
    for (DWORD i = 0; g_EncryptionKey[i] != '\0'; i++) {
        hash = (hash << 1) + g_EncryptionKey[i];
    }
    return hash;
}
