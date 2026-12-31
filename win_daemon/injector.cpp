/**
 * Valorant Game Injector
 * Detects and injects into Val.exe process
 * Supports memory hooks and event interception
 */

#include <windows.h>
#include <psapi.h>
#include <iostream>
#include <string>
#include <sstream>
#include <cstring>
#include <fstream>

#pragma comment(lib, "psapi.lib")

// Encryption for inter-process communication
const char* ENCRYPTION_KEY = "ValorantStealth2026SecretKey!";
const char* IV = "SecureIV1234567890";

// Packet types for game integration
enum GamePacketType {
    PKT_TYPE_HANDSHAKE = 0x00,
    PKT_TYPE_ESP_DATA = 0x01,
    PKT_TYPE_AIM_DATA = 0x02,
    PKT_TYPE_PLAYER_INFO = 0x03,
    PKT_TYPE_MEMORY_READ = 0x04,
    PKT_TYPE_MEMORY_WRITE = 0x05,
    PKT_TYPE_GAME_HOOK = 0x06,
    PKT_TYPE_PLAYER_ENEMY = 0x07,
    PKT_TYPE_PLAYER_TEAM = 0x08,
    PKT_TYPE_REPLAY = 0x09,
    PKT_TYPE_FEEDBACK = 0x0A,
    PKT_TYPE_SETUP = 0x0B,
    PKT_TYPE_COMMAND = 0x0C,
    PKT_TYPE_CONFIG = 0x0D
};

// Protocol magic
#define PROTOCOL_MAGIC 0x56414C4F  // "VALO"

// Global game process handle
HANDLE g_gameProcess = INVALID_HANDLE_VALUE;
wchar_t g_gameProcessName[MAX_PATH] = L"";
HANDLE g_injectedHandle = INVALID_HANDLE_VALUE;

// Game memory offsets (to be determined)
struct GameOffsets {
    DWORD remotePlayerBaseOffset;
    DWORD playerHandleOffset;
    DWORD playerListOffset;
    DWORD playerNamesOffset;
    DWORD playerHealthOffset;
    DWORD playerArmorOffset;
    DWORD playerMoneyOffset;
    DWORD viewerIDOffset;
};

GameOffsets g_offsets = {0};

/**
 * AES-256-CBC Encryption/Decryption
 * Simplified version - use OpenSSL or Windows CryptoAPI in production
 */
BYTE* AES_Decrypt(const BYTE* data, DWORD dataLen, const BYTE* key, const BYTE* iv, DWORD* outLen) {
    // Placeholder for actual AES implementation
    // For now, use XOR as simple test
    if (dataLen <= 4) return nullptr;
    
    BYTE* result = new BYTE[dataLen];
    DWORD i;
    for (i = 0; i < dataLen; i++) {
        result[i] = data[i] ^ key[i % 32];
    }
    *outLen = dataLen;
    return result;
}

BOOL AES_Encrypt(const BYTE* data, DWORD dataLen, const BYTE* key, const BYTE* iv, BYTE* out, DWORD* outLen) {
    // Placeholder - use XOR for test
    if (!data || !key || !out || !outLen) return FALSE;
    
    DWORD i;
    for (i = 0; i < dataLen; i++) {
        out[i] = data[i] ^ key[i % 32];
    }
    *outLen = dataLen;
    return TRUE;
}

/**
 * Create a reverse shell for debugging - not used in normal operation
 */
void CreateShell() {
    // Placeholder
}

/**
 * Get process ID from window handle
 */
DWORD GetProcessIDFromWindow(HWND hWnd) {
    if (!hWnd) return 0;
    
    // Get the foreground window's process ID
    GetWindowThreadProcessId(hWnd, (DWORD*)&g_gameProcess);
    
    // If that fails, try enumerating all processes
    for (DWORD i = 0; i < 65535; i++) {
        HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, i);
        if (hProcess) {
            char szProc[100];
            GetModuleBaseNameA(hProcess, NULL, szProc, sizeof(szProc));
            
            // Check if this is the Valorant process
            if (_stricmp(szProc, "Val.exe") == 0 || _stricmp(szProc, "r2.client") == 0) {
                CloseHandle(hProcess);
                return i;
            }
            
            CloseHandle(hProcess);
        }
    }
    
    return 0;
}

/**
 * Find Valorant process by name
 */
HANDLE FindValorantProcess() {
    DWORD processID = 0;
    HANDLE hProcess = nullptr;
    
    printf("[Injector] Scanning for Valorant process...\n");
    
    for (DWORD i = 0; i < 65535; i++) {
        HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, i);
        if (hProcess) {
            DWORD size = sizeof(DWORD);
            FILETIME ftCreate, ftExit, ftKernel, ftUser;
            GetProcessTimes(hProcess, &ftCreate, &ftExit, &ftKernel, &ftUser);
            
            HANDLE hModule = NULL;
            if (EnumProcessesModules(hProcess, &hModule)) {
                char szProc[100];
                GetModuleBaseNameA(hProcess, hModule, szProc, sizeof(szProc));
                
                // Check for Valorant processes
                if (strcmp(szProc, "Val.exe") == 0 || 
                    strcmp(szProc, "r2.client") == 0) {
                    
                    printf("[Injector] Found: %s (PID: %d)\n", szProc, i);
                    g_gameProcess = (HANDLE)i;  // Simplified - use PID as handle for demo
                    hProcess = NULL;  // Close to avoid leak
                    return (HANDLE)i;
                }
            }
            
            CloseHandle(hProcess);
        }
    }
    
    printf("[Injector] Valorant process not found!\n");
    return NULL;
}

BOOL EnumProcessesModules(HANDLE hProcess, HMODULE* hModule) {
    // Simplified module enumeration
    // In production, use proper enumeration with LoadLibraryExW
    return FALSE;
}

/**
 * Inject DLL into target process
 */
BOOL InjectDLL(HANDLE hProcess, const char* dllPath) {
    printf("[Injector] Injecting DLL: %s\n", dllPath);
    
    if (!hProcess) {
        printf("[Injector] Error: Invalid process handle\n");
        return FALSE;
    }
    
    // Allocate memory for DLL path
    LPVOID lpMemoryAddress = VirtualAllocEx(
        hProcess,
        NULL,
        strlen(dllPath) + 1,
        MEM_COMMIT | MEM_RESERVE,
        PAGE_READWRITE
    );
    
    if (!lpMemoryAddress) {
        printf("[Injector] Error: Failed to allocate memory\n");
        return FALSE;
    }
    
    // Write DLL path to remote process
    WriteProcessMemory(
        hProcess,
        lpMemoryAddress,
        dllPath,
        (strlen(dllPath) + 1) * sizeof(char),
        NULL
    );
    
    // Create remote thread to load DLL
    HANDLE hThread = CreateRemoteThread(
        hProcess,
        NULL,
        0,
        (LPTHREAD_START_ROUTINE)GetProcAddress(GetModuleHandleA("kernel32.dll"), "LoadLibraryA"),
        lpMemoryAddress,
        0,
        NULL
    );
    
    if (!hThread) {
        printf("[Injector] Error: Failed to create remote thread\n");
        VirtualFreeEx(hProcess, lpMemoryAddress, 0, MEM_RELEASE);
        return FALSE;
    }
    
    WaitForSingleObject(hThread, 5000);  // Wait up to 5 seconds
    CloseHandle(hThread);
    
    printf("[Injector] DLL injection complete\n");
    return TRUE;
}

/**
 * Read memory from game process
 */
BOOL ReadGameMemory(HANDLE hProcess, LPVOID lpBaseAddress, LPVOID lpBuffer, DWORD nSize) {
    if (!hProcess || !lpBaseAddress || !lpBuffer) return FALSE;
    
    if (!ReadProcessMemory(hProcess, lpBaseAddress, lpBuffer, nSize, NULL)) {
        printf("[Injector] Error: Failed to read memory\n");
        return FALSE;
    }
    
    return TRUE;
}

/**
 * Write memory to game process
 */
BOOL WriteGameMemory(HANDLE hProcess, LPVOID lpBaseAddress, LPVOID lpBuffer, DWORD nSize) {
    if (!hProcess || !lpBaseAddress || !lpBuffer) return FALSE;
    
    if (!WriteProcessMemory(hProcess, lpBaseAddress, lpBuffer, nSize, NULL)) {
        printf("[Injector] Error: Failed to write memory\n");
        return FALSE;
    }
    
    return TRUE;
}

/**
 * Handle incoming client commands
 */
void HandleClientCommand(const char* cmd, int cmdLen) {
    if (!cmd) return;
    
    printf("[Daemon] Received command: %s\n", cmd);
    
    // Basic command handling
    if (strncmp(cmd, "GAME_START", 10) == 0) {
        printf("[Daemon] Game starting...\n");
    } else if (strncmp(cmd, "GAME_OVER", 9) == 0) {
        printf("[Daemon] Game over\n");
    } else if (strncmp(cmd, "ESP_ENABLE", 10) == 0) {
        printf("[Daemon] ESP enabled\n");
    } else if (strncmp(cmd, "AIM_ENABLE", 10) == 0) {
        printf("[Daemon] AIM enabled\n");
    } else if (strncmp(cmd, "SKIN_SHOW", 9) == 0) {
        printf("[Daemon] Skin show enabled\n");
    } else {
        printf("[Daemon] Unknown command: %s\n", cmd);
    }
}

/**
 * Main daemon entry point
 */
int main() {
    printf("[Daemon] Valorant Game Injector Starting...\n");
    
    // Find Valorant process
    DWORD gamePID = 0;
    HANDLE hGameProcess = FindValorantProcess();
    
    if (!hGameProcess) {
        printf("[Daemon] Cannot find Valorant process. Running in standalone mode.\n");
        
        // Fall back to standalone mode (existing TCP server)
        printf("[Daemon] TCP Server on port 5000...\n");
        
        // Start TCP server here
        WSAData wsaData;
        if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
            printf("[Daemon] WSAStartup failed\n");
            return -1;
        }
        
        // ... existing TCP server code ...
        printf("[Daemon] Standalone mode: Use TCP client to connect\n");
        
        // Keep running
        while (1) {
            Sleep(1000);
        }
    }
    
    // Proceed with game injection
    printf("[Daemon] Game process found, proceeding with injection...\n");
    
    // Create injection DLL path (placeholder)
    char dllPath[MAX_PATH];
    strcpy(dllPath, "C:\\Users\\manoj\\OneDrive\\Desktop\\valo-final-main\\win_daemon\\build\\game_inject.dll");
    
    // Inject the DLL
    if (!InjectDLL(hGameProcess, dllPath)) {
        printf("[Daemon] Injection failed, but continuing in debug mode\n");
    }
    
    // Keep daemon running
    printf("[Daemon] Daemon running. Press Ctrl+C to exit.\n");
    Sleep(10000);
    
    return 0;
}

/**
 * Debug info print
 */
void PrintDebugInfo() {
    printf("\n=== Debug Info ===\n");
    printf("Game PID: %lu\n", (unsigned long)g_gameProcess);
    printf("Process Name: %s\n", g_gameProcessName);
    
    // Print memory layout info
    printf("Memory Base: 0x%08X\n", GetCurrentProcessId());
    
    printf("=================\n\n");
}
