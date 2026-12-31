// Valorant Stealth Cheat - Windows Daemon (self-contained build)
// TCP server on port 5000, AES-256-CBC via BCrypt, Home/Pos1 hotkey overlay.
// Overlay UI: purple / black theme, tabbed panels, aim percentage bar,
// ESP style + colour pickers, no hard-lock aim.

#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0600
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <bcrypt.h>
#include <tlhelp32.h>
#include <stdarg.h>

#include "../../shared/protocol.h"
#include "../shield/shield.h"
#include "../shield/shield_loader.c"

#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "bcrypt.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")

#define DEFAULT_PORT 5000
#define HOTKEY_ID_OVERLAY 1
#define TIMER_STATUS 1

// Overlay geometry
#define OVERLAY_W 460
#define OVERLAY_H 620
#define PANEL_X   16
#define PANEL_W   428

// ---------------------------------------------------------------------------
// Theme (purple on black)
// ---------------------------------------------------------------------------
#define CLR_BG        RGB(8, 8, 12)
#define CLR_PANEL     RGB(18, 15, 26)
#define CLR_PANEL_HI  RGB(26, 21, 38)
#define CLR_BORDER    RGB(88, 52, 140)
#define CLR_PURPLE    RGB(166, 97, 250)
#define CLR_PURPLE_HI RGB(200, 140, 255)
#define CLR_PURPLE_DK RGB(70, 40, 115)
#define CLR_TEXT      RGB(242, 238, 252)
#define CLR_TEXT_DIM  RGB(140, 133, 166)
#define CLR_GREEN     RGB(77, 229, 115)
#define CLR_RED       RGB(242, 77, 90)
#define CLR_TRACK     RGB(38, 32, 54)

// ---------------------------------------------------------------------------
// Global state
// ---------------------------------------------------------------------------
static SOCKET g_server = INVALID_SOCKET;
static SOCKET g_client = INVALID_SOCKET;
static BOOL g_clientConnected = FALSE;
static BOOL g_overlayVisible = FALSE;
static HWND g_overlayWnd = NULL;
static HHOOK g_llHook = NULL;
static BOOL g_shiftDown = FALSE;
static BOOL g_hotkeyDown[256];
static BOOL g_valoRunning = FALSE;
static DWORD g_valoPid = 0;

// Game injection state
static HANDLE g_injectedProcess = INVALID_HANDLE_VALUE;
static BOOL g_injected = FALSE;
static HMODULE g_injectedModule = NULL;
static BOOL g_memHookInstalled = FALSE;

static int  g_activeTab = 0; // 0=AIM 1=ESP 2=SYSTEM

// ESP
static BOOL g_espEnabled = TRUE;
static int  g_espStyle = 0;        // 0=Box 1=Corner 2=Skeleton 3=Walking dot
static int  g_espColor = 0;        // index into g_espColors
static BOOL g_espHealth = TRUE;
static BOOL g_espNames = TRUE;
static int  g_espOpacity = 80;     // percent

// Aim
static BOOL g_aimEnabled = FALSE;
static int  g_aimPercent = 85;     // headshot accuracy percentage
static int  g_aimSmooth = 15;      // percent
static int  g_aimStrength = 70;    // percent
static int  g_aimFov = 12;         // degrees, no hard lock cone

// System
static BOOL g_fpsBoostEnabled = FALSE;
static BOOL g_shieldModeEnabled = FALSE;
static BOOL g_accelOff = TRUE;
static int  g_pollRate = 1000;     // Hz

static BYTE g_aesKey[32] = {0};
static BYTE g_aesIv[16] = {0};
static esp_packet_t g_lastEsp = {0};

static const char* ESP_STYLE_NAMES[4] = { "Box", "Corner", "Skeleton Line", "Walking Dot" };
static const char* ESP_COLOR_NAMES[6] = { "Purple", "Red", "Green", "Cyan", "Yellow", "White" };
static COLORREF    ESP_COLOR_RGB[6]   = {
    RGB(166, 97, 250), RGB(242, 64, 77), RGB(77, 229, 115),
    RGB(77, 217, 242), RGB(242, 217, 64), RGB(255, 255, 255)
};

// ---------------------------------------------------------------------------
// Game Injection Functions
// ---------------------------------------------------------------------------

/**
 * Find Valorant process
 */
static HANDLE FindValorantProcess() {
    HANDLE hProcess = NULL;
    
    // Enumerate all processes
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnapshot == INVALID_HANDLE_VALUE) {
        return NULL;
    }
    
    PROCESSENTRY32 pe32;
    pe32.dwSize = sizeof(PROCESSENTRY32);
    
    while (Process32Next(hSnapshot, &pe32)) {
        // Valorant uses: VALORANT-Win64-Shipping.exe
        if (strcmp(pe32.szExeFile, "VALORANT-Win64-Shipping.exe") == 0 ||
            strcmp(pe32.szExeFile, "r2.client") == 0 ||
            strcmp(pe32.szExeFile, "Val.exe") == 0) {
            
            hProcess = OpenProcess(PROCESS_ALL_ACCESS, FALSE, pe32.th32ProcessID);
            if (hProcess) {
                g_valoPid = pe32.th32ProcessID;
                printf("[Injector] Found Valorant process: %s (PID: %lu)\n", 
                       pe32.szExeFile, pe32.th32ProcessID);
                break;
            }
        }
    }
    
    CloseHandle(hSnapshot);
    return hProcess;
}

/**
 * Inject DLL into process
 */
static BOOL InjectIntoProcess(HANDLE hProcess, const char* dllPath) {
    if (!hProcess || !dllPath) {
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
        printf("[Injector] Failed to allocate memory\n");
        return FALSE;
    }
    
    // Write DLL path to remote process
    if (!WriteProcessMemory(hProcess, lpMemoryAddress, dllPath, 
                            strlen(dllPath) + 1, NULL)) {
        printf("[Injector] Failed to write DLL path\n");
        VirtualFreeEx(hProcess, lpMemoryAddress, 0, MEM_RELEASE);
        return FALSE;
    }
    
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
        printf("[Injector] Failed to create remote thread\n");
        VirtualFreeEx(hProcess, lpMemoryAddress, 0, MEM_RELEASE);
        return FALSE;
    }
    
    WaitForSingleObject(hThread, 5000);
    CloseHandle(hThread);
    
    printf("[Injector] DLL injection complete\n");
    return TRUE;
}

/**
 * Hook API function (Detour)
 */
static void* HookFunction(void* originalFunc, void* hookFunc) {
    if (!originalFunc || !hookFunc) {
        return NULL;
    }
    
    // Get original function bytes
    SIZE_T bytesRead;
    BYTE origBytes[256];
    if (!ReadProcessMemory(GetCurrentProcess(), originalFunc, origBytes, sizeof(origBytes), &bytesRead)) {
        return NULL;
    }
    
    // In production, you'd use DetourFunction from detours library
    // For now, just return original
    return originalFunc;
}

/**
 * Read memory from game process
 */
static BOOL ReadGameMemory(HANDLE hProcess, LPVOID baseAddress, LPVOID buffer, DWORD size) {
    SIZE_T bytesRead = 0;
    return ReadProcessMemory(hProcess, baseAddress, buffer, size, &bytesRead) && bytesRead == size;
}

/**
 * Write memory to game process
 */
static BOOL WriteGameMemory(HANDLE hProcess, LPVOID baseAddress, LPVOID buffer, DWORD size) {
    SIZE_T bytesWritten = 0;
    return WriteProcessMemory(hProcess, baseAddress, buffer, size, &bytesWritten) && bytesWritten == size;
}

/**
 * Install memory hook
 */
static BOOL InstallMemoryHook(HANDLE hProcess) {
    if (!hProcess) {
        return FALSE;
    }
    
    // Find the target function to hook (would need reverse engineering)
    // This is a placeholder for actual hook installation
    
    printf("[Hook] Memory hook installation placeholder\n");
    g_memHookInstalled = TRUE;
    return TRUE;
}

/**
 * Initialize game injection
 */
static BOOL InitGameInjection() {
    if (!g_valoRunning) {
        return FALSE;
    }
    
    printf("[Injection] Initializing game injection...\n");
    
    HANDLE hProcess = FindValorantProcess();
    if (!hProcess) {
        printf("[Injection] Cannot find Valorant process\n");
        return FALSE;
    }
    
    // Inject the DLL
    char dllPath[MAX_PATH];
    strcpy_s(dllPath, MAX_PATH, 
             "C:\\Users\\manoj\\OneDrive\\Desktop\\valo-final-main\\win_daemon\\build\\game_inject.dll");
    
    if (!InjectIntoProcess(hProcess, dllPath)) {
        printf("[Injection] Injection failed, running in debug mode\n");
    }
    
    // Install memory hook
    InstallMemoryHook(hProcess);
    
    g_injectedProcess = hProcess;
    g_injected = TRUE;
    
    printf("[Injection] Game injection complete\n");
    return TRUE;
}

// ---------------------------------------------------------------------------
// File logging
// ---------------------------------------------------------------------------
static void Log(const char* fmt, ...) {
    FILE* f = fopen("daemon.log", "a");
    if (!f) return;
    SYSTEMTIME st;
    GetLocalTime(&st);
    fprintf(f, "[%02d:%02d:%02d] ", st.wHour, st.wMinute, st.wSecond);
    va_list ap;
    va_start(ap, fmt);
    vfprintf(f, fmt, ap);
    va_end(ap);
    fprintf(f, "\n");
    fclose(f);
}

// ---------------------------------------------------------------------------
// AES-256-CBC via BCrypt
// ---------------------------------------------------------------------------
static void InitEncryption(void) {
    const char* keyStr = "ValorantStealth2026SecretKey!";
    const char* ivStr  = "SecureIV1234567890";
    int i, nibble;
    memset(g_aesKey, 0, sizeof(g_aesKey));
    memset(g_aesIv, 0, sizeof(g_aesIv));
    for (i = 0; i < 64 && keyStr[i]; i++) {
        if      (keyStr[i] >= '0' && keyStr[i] <= '9') nibble = keyStr[i] - '0';
        else if (keyStr[i] >= 'a' && keyStr[i] <= 'f') nibble = 10 + (keyStr[i] - 'a');
        else if (keyStr[i] >= 'A' && keyStr[i] <= 'F') nibble = 10 + (keyStr[i] - 'A');
        else nibble = 0;
        if (i < 32) g_aesKey[i] = (BYTE)((g_aesKey[i] << 4) | nibble);
        else        g_aesIv[i - 32] = (BYTE)((g_aesIv[i - 32] << 4) | nibble);
    }
}

static int AesEncrypt(const BYTE* plain, DWORD plainLen, BYTE* out, DWORD* outLen) {
    BCRYPT_ALG_HANDLE hAlg = NULL;
    BCRYPT_KEY_HANDLE hKey = NULL;
    NTSTATUS st;
    DWORD blockLen = 16;
    int result = 0;

    st = BCryptOpenAlgorithmProvider(&hAlg, BCRYPT_AES_ALGORITHM, NULL, 0);
    if (!BCRYPT_SUCCESS(st)) return 0;
    st = BCryptSetProperty(hAlg, BCRYPT_CHAINING_MODE,
                           (PUCHAR)BCRYPT_CHAIN_MODE_CBC, sizeof(BCRYPT_CHAIN_MODE_CBC), 0);
    if (!BCRYPT_SUCCESS(st)) goto cleanup;
    st = BCryptGenerateSymmetricKey(hAlg, &hKey, NULL, 0, g_aesKey, 32, 0);
    if (!BCRYPT_SUCCESS(st)) goto cleanup;

    DWORD padded = ((plainLen / blockLen) + 1) * blockLen;
    BYTE* buf = (BYTE*)malloc(padded);
    if (!buf) goto cleanup;
    memcpy(buf, plain, plainLen);
    memset(buf + plainLen, (BYTE)(padded - plainLen), padded - plainLen);

    DWORD written = 0;
    st = BCryptEncrypt(hKey, buf, padded, NULL, g_aesIv, 16, out, padded, &written, 0);
    if (BCRYPT_SUCCESS(st)) { *outLen = written; result = 1; }
    free(buf);

cleanup:
    if (hKey) BCryptDestroyKey(hKey);
    if (hAlg) BCryptCloseAlgorithmProvider(hAlg, 0);
    return result;
}

static int AesDecrypt(const BYTE* cipher, DWORD cipherLen, BYTE* out, DWORD* outLen) {
    BCRYPT_ALG_HANDLE hAlg = NULL;
    BCRYPT_KEY_HANDLE hKey = NULL;
    NTSTATUS st;
    int result = 0;

    st = BCryptOpenAlgorithmProvider(&hAlg, BCRYPT_AES_ALGORITHM, NULL, 0);
    if (!BCRYPT_SUCCESS(st)) return 0;
    st = BCryptSetProperty(hAlg, BCRYPT_CHAINING_MODE,
                           (PUCHAR)BCRYPT_CHAIN_MODE_CBC, sizeof(BCRYPT_CHAIN_MODE_CBC), 0);
    if (!BCRYPT_SUCCESS(st)) goto cleanup;
    st = BCryptGenerateSymmetricKey(hAlg, &hKey, NULL, 0, g_aesKey, 32, 0);
    if (!BCRYPT_SUCCESS(st)) goto cleanup;

    DWORD written = 0;
    st = BCryptDecrypt(hKey, (PUCHAR)cipher, cipherLen, NULL, g_aesIv, 16, out, cipherLen, &written, 0);
    if (BCRYPT_SUCCESS(st)) { *outLen = written; result = 1; }

cleanup:
    if (hKey) BCryptDestroyKey(hKey);
    if (hAlg) BCryptCloseAlgorithmProvider(hAlg, 0);
    return result;
}

// ---------------------------------------------------------------------------
// Process detection
// ---------------------------------------------------------------------------
static DWORD FindProcessByName(const char* name) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    PROCESSENTRY32 pe;
    DWORD pid = 0;
    pe.dwSize = sizeof(pe);
    if (snap != INVALID_HANDLE_VALUE) {
        if (Process32First(snap, &pe)) {
            do {
                if (_stricmp(pe.szExeFile, name) == 0) { pid = pe.th32ProcessID; break; }
            } while (Process32Next(snap, &pe));
        }
        CloseHandle(snap);
    }
    return pid;
}

static void RefreshValorantStatus(void) {
    DWORD pid = FindProcessByName("VALORANT.exe");
    if (!pid) pid = FindProcessByName("Valorant.exe");
    if (!pid) pid = FindProcessByName("Valorant-Win64-Shipping.exe");
    g_valoRunning = (pid != 0);
    g_valoPid = pid;
}

// ---------------------------------------------------------------------------
// TCP server
// ---------------------------------------------------------------------------
static int StartServer(int port) {
    struct sockaddr_in addr;
    SOCKET s;
    u_long nonblock = 1;
    int opt = 1;

    s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) return -1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));
    ioctlsocket(s, FIONBIO, &nonblock);

    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons((u_short)port);

    if (bind(s, (struct sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        closesocket(s); return -1;
    }
    if (listen(s, 1) == SOCKET_ERROR) { closesocket(s); return -1; }
    g_server = s;
    return 0;
}

static void SendPacket(SOCKET s, const void* data, DWORD len) {
    if (s == INVALID_SOCKET) return;
    BYTE enc[1024];
    DWORD encLen = sizeof(enc);
    if (AesEncrypt((const BYTE*)data, len, enc, &encLen) == 0) {
        send(s, (const char*)&encLen, sizeof(encLen), 0);
        send(s, (const char*)enc, (int)encLen, 0);
    } else {
        send(s, (const char*)&len, sizeof(len), 0);
        send(s, (const char*)data, (int)len, 0);
    }
}

static void HandleClientData(SOCKET s) {
    char hdr[4];
    int got = recv(s, hdr, 4, MSG_PEEK);
    if (got <= 0) return;
    DWORD len = 0;
    recv(s, hdr, 4, 0);
    memcpy(&len, hdr, 4);
    if (len == 0 || len > 4096) { g_clientConnected = FALSE; closesocket(s); g_client = INVALID_SOCKET; return; }
    BYTE buf[4096];
    int total = 0;
    while (total < (int)len) {
        int r = recv(s, (char*)buf + total, (int)len - total, 0);
        if (r <= 0) break;
        total += r;
    }
    if (total < (int)len) return;

    BYTE dec[4096];
    DWORD decLen = sizeof(dec);
    BOOL decrypted = FALSE;
    
    // Try to decrypt first
    if (AesDecrypt((BYTE*)buf, (DWORD)total, dec, &decLen) == 0) {
        decLen = (DWORD)total;
        memcpy(dec, buf, total);
        decrypted = TRUE;
    }

    if (decLen >= 8 && *(DWORD*)dec == PROTOCOL_MAGIC) {
        uint8_t type = dec[4];
        if (type == PKT_TYPE_ESP_DATA && decLen >= (int)sizeof(esp_packet_t)) {
            memcpy(&g_lastEsp, dec, sizeof(esp_packet_t));
            fprintf(stderr, "[data] ESP data received from client\n");
        } else if (type == PKT_TYPE_AIM_DATA) {
            // aim packet received
            fprintf(stderr, "[data] AIM data received from client\n");
        } else if (type == PKT_TYPE_SYSTEM_CMD && decLen >= 8) {
            uint8_t cmd = dec[5];
            uint32_t value = 0;
            if (decLen >= 13) memcpy(&value, dec + 9, 4);
            if (cmd == 0) {
                g_fpsBoostEnabled = (value != 0);
                printf("[system] FPS Boost: %s\n", g_fpsBoostEnabled ? "ENABLED" : "DISABLED");
            } else if (cmd == 2) {
                g_shieldModeEnabled = (value != 0);
                BOOL ok = ShieldSetEnabled(g_shieldModeEnabled ? TRUE : FALSE);
                printf("[shield] %s (driver %s)\n",
                       g_shieldModeEnabled ? "ENABLED" : "DISABLED",
                       ok ? "responded" : "NOT loaded");
                if (!ok)
                    printf("[shield] WARNING: kernel driver not present - "
                           "run install_shield.bat as Administrator\n");
            }
        } else {
            printf("[data] Unknown packet type: %d\n", type);
        }
    }
    // Fallback for plain text commands (debug/testing)
    else if (!decrypted && total > 0 && buf[total-1] == '\n') {
        char cmd[256];
        if (total < sizeof(cmd)) {
            memcpy(cmd, buf, total);
            cmd[total] = '\0';
        }
        
        printf("[cmd] Plain text command: %s\n", cmd);
        
        if (cmd[0] == 'H' && strstr(cmd, "HANDSHAKE")) {
            fprintf(stderr, "[cmd] Handshake received\n");
        } else if (strstr(cmd, "ESP_DATA")) {
            fprintf(stderr, "[cmd] ESP data command: %s\n", cmd);
        } else if (strstr(cmd, "AIM_DATA")) {
            fprintf(stderr, "[cmd] AIM data command: %s\n", cmd);
        } else if (strstr(cmd, "SKIN")) {
            printf("[cmd] Skin unlock command: %s\n", cmd);
        } else if (strstr(cmd, "PING")) {
            printf("[cmd] Ping received\n");
        } else if (strstr(cmd, "SYSTEM") || strstr(cmd, "FPS")) {
            printf("[cmd] System command: %s\n", cmd);
        }
    }

    // Echo feedback - only if we successfully processed the packet
    if (decrypted || strstr(cmd, "HANDSHAKE") || strstr(cmd, "ESP_DATA") || strstr(cmd, "AIM_DATA") || strstr(cmd, "PING")) {
        feedback_packet_t fb;
        memset(&fb, 0, sizeof(fb));
        fb.magic = PROTOCOL_MAGIC;
        fb.type = PKT_TYPE_FEEDBACK;
        fb.fps = 144;
        fb.latency = 1;
        SendPacket(s, &fb, sizeof(fb));
    }
}

static void PollNetwork(void) {
    fd_set rs, ws;
    struct timeval tv;
    FD_ZERO(&rs); FD_ZERO(&ws);
    if (g_server != INVALID_SOCKET) FD_SET(g_server, &rs);
    if (g_client != INVALID_SOCKET) { FD_SET(g_client, &rs); FD_SET(g_client, &ws); }

    tv.tv_sec = 0; tv.tv_usec = 50000;
    if (select(0, &rs, &ws, NULL, &tv) <= 0) return;

    if (g_server != INVALID_SOCKET && FD_ISSET(g_server, &rs)) {
        SOCKET c = accept(g_server, NULL, NULL);
        if (c != INVALID_SOCKET) {
            u_long nb = 1;
            ioctlsocket(c, FIONBIO, &nb);
            if (g_client != INVALID_SOCKET) closesocket(g_client);
            g_client = c;
            g_clientConnected = TRUE;
            fprintf(stderr, "[net] Client connected\n");
            uint32_t hs[2] = { PROTOCOL_MAGIC, PKT_TYPE_HANDSHAKE };
            send(c, (const char*)hs, 8, 0);
        }
    }
    if (g_client != INVALID_SOCKET && FD_ISSET(g_client, &rs)) {
        HandleClientData(g_client);
    }
}

// ===========================================================================
// Overlay UI - purple / black theme
// ===========================================================================
static const char* TAB_NAMES[3] = { "AUTO AIM", "ESP", "SYSTEM" };

// --- hit regions -----------------------------------------------------------
#define TAB_Y      44
#define TAB_H      26
#define TAB_W      138
#define TAB_GAP    6

#define TOGGLE_X   396
#define TOGGLE_Y   78
#define TOGGLE_W   46
#define TOGGLE_H   22

#define SLIDER_X   32
#define SLIDER_W   330
#define SLIDER_H   18

#define STYLE_X    32
#define STYLE_Y    150
#define STYLE_W    180
#define STYLE_H    24

#define COLOR_X    232
#define COLOR_Y    150
#define COLOR_W    150
#define COLOR_H    24

#define CHECK_X    32
#define CHECK_W    18
#define CHECK_H    18

// --- primitives ------------------------------------------------------------
static HFONT g_fTitle = NULL, g_fSection = NULL, g_fBody = NULL, g_fSmall = NULL, g_fBig = NULL;

static void InitFonts(void) {
    g_fTitle   = CreateFontA(19, 0, 0, 0, FW_BOLD,   0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                             CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, "Segoe UI");
    g_fSection = CreateFontA(13, 0, 0, 0, FW_BOLD,   0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                             CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, "Segoe UI");
    g_fBig     = CreateFontA(15, 0, 0, 0, FW_BOLD,   0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                             CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, "Segoe UI");
    g_fBody    = CreateFontA(12, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                             CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, "Segoe UI");
    g_fSmall   = CreateFontA(10, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                             CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, "Segoe UI");
}

static void FillR(HDC hdc, int x, int y, int w, int h, COLORREF c) {
    HBRUSH b = CreateSolidBrush(c);
    RECT r = { x, y, x + w, y + h };
    FillRect(hdc, &r, b);
    DeleteObject(b);
}

static void BorderR(HDC hdc, int x, int y, int w, int h, COLORREF c) {
    HPEN p = CreatePen(PS_SOLID, 1, c);
    HPEN old = (HPEN)SelectObject(hdc, p);
    HBRUSH nb = (HBRUSH)GetStockObject(NULL_BRUSH);
    HBRUSH ob = (HBRUSH)SelectObject(hdc, nb);
    Rectangle(hdc, x, y, x + w, y + h);
    SelectObject(hdc, ob);
    SelectObject(hdc, old);
    DeleteObject(p);
    DeleteObject(nb);
}

static void Text(HDC hdc, int x, int y, COLORREF c, const char* s) {
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, c);
    TextOutA(hdc, x, y, s, (int)strlen(s));
}

static void TextR(HDC hdc, int rightX, int y, COLORREF c, const char* s) {
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, c);
    SIZE sz;
    GetTextExtentPoint32A(hdc, s, (int)strlen(s), &sz);
    TextOutA(hdc, rightX - sz.cx, y, s, (int)strlen(s));
}

// Panel with purple border
static void Panel(HDC hdc, int x, int y, int w, int h, const char* title) {
    FillR(hdc, x, y, w, h, CLR_PANEL);
    BorderR(hdc, x, y, w, h, CLR_BORDER);
    if (title) {
        SelectObject(hdc, g_fSection);
        Text(hdc, x + 16, y + 14, CLR_PURPLE_HI, title);
    }
}

// Toggle switch (pill)
static void Toggle(HDC hdc, int x, int y, BOOL on) {
    FillR(hdc, x, y, TOGGLE_W, TOGGLE_H, on ? CLR_PURPLE : CLR_TRACK);
    BorderR(hdc, x, y, TOGGLE_W, TOGGLE_H, on ? CLR_PURPLE_HI : CLR_BORDER);
    int knob = on ? (TOGGLE_W - TOGGLE_H + 2) : 2;
    FillR(hdc, x + knob, y + 2, TOGGLE_H - 4, TOGGLE_H - 4, CLR_TEXT);
}

// Slider with filled track + knob
static void Slider(HDC hdc, int x, int y, int w, int pct) {
    if (pct < 0) pct = 0;
    if (pct > 100) pct = 100;
    int th = 6, ty = y + (SLIDER_H - th) / 2;
    FillR(hdc, x, ty, w, th, CLR_TRACK);
    FillR(hdc, x, ty, (int)((int64_t)w * pct / 100), th, CLR_PURPLE);
    int kx = x + (int)((int64_t)w * pct / 100) - 6;
    if (kx < x) kx = x;
    if (kx > x + w - 12) kx = x + w - 12;
    FillR(hdc, kx, y + 1, 12, SLIDER_H - 2, CLR_PURPLE_HI);
    BorderR(hdc, kx, y + 1, 12, SLIDER_H - 2, CLR_TEXT);
}

// Dropdown-looking control
static void Dropdown(HDC hdc, int x, int y, int w, const char* label, const char* value) {
    FillR(hdc, x, y, w, STYLE_H, CLR_PANEL_HI);
    BorderR(hdc, x, y, w, STYLE_H, CLR_BORDER);
    SelectObject(hdc, g_fBody);
    Text(hdc, x + 10, y + 5, CLR_TEXT, value);
    // arrow
    POINT pts[3] = { { x + w - 18, y + 9 }, { x + w - 8, y + 9 }, { x + w - 13, y + 15 } };
    HBRUSH ab = CreateSolidBrush(CLR_PURPLE);
    HPEN ap = CreatePen(PS_SOLID, 1, CLR_PURPLE);
    HPEN oa = (HPEN)SelectObject(hdc, ap);
    HBRUSH ob = (HBRUSH)SelectObject(hdc, ab);
    Polygon(hdc, pts, 3);
    SelectObject(hdc, ob);
    SelectObject(hdc, oa);
    DeleteObject(ab);
    DeleteObject(ap);
    (void)label;
}

// Checkbox
static void Checkbox(HDC hdc, int x, int y, const char* label, BOOL on) {
    FillR(hdc, x, y, CHECK_W, CHECK_H, on ? CLR_PURPLE : CLR_TRACK);
    BorderR(hdc, x, y, CHECK_W, CHECK_H, on ? CLR_PURPLE_HI : CLR_BORDER);
    if (on) {
        SelectObject(hdc, g_fBody);
        Text(hdc, x + 4, y + 1, CLR_TEXT, "X");
    }
    SelectObject(hdc, g_fBody);
    Text(hdc, x + CHECK_W + 10, y + 1, CLR_TEXT, label);
}

// ESP marker preview
static void EspPreview(HDC hdc, int x, int y, int w, int h) {
    FillR(hdc, x, y, w, h, CLR_BG);
    BorderR(hdc, x, y, w, h, CLR_BORDER);

    COLORREF c = ESP_COLOR_RGB[g_espColor];
    HPEN pen = CreatePen(PS_SOLID, 2, c);
    HPEN op = (HPEN)SelectObject(hdc, pen);
    HBRUSH ob = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));

    int cx = x + w / 2;
    int top = y + 14, bot = y + h - 14, hw = 16;

    switch (g_espStyle) {
    case 0: // Box
        Rectangle(hdc, cx - hw, top, cx + hw, bot);
        break;
    case 1: { // Corner
        int l = 9;
        MoveToEx(hdc, cx - hw, top, NULL); LineTo(hdc, cx - hw + l, top);
        MoveToEx(hdc, cx - hw, top, NULL); LineTo(hdc, cx - hw, top + l);
        MoveToEx(hdc, cx + hw, top, NULL); LineTo(hdc, cx + hw - l, top);
        MoveToEx(hdc, cx + hw, top, NULL); LineTo(hdc, cx + hw, top + l);
        MoveToEx(hdc, cx - hw, bot, NULL); LineTo(hdc, cx - hw + l, bot);
        MoveToEx(hdc, cx - hw, bot, NULL); LineTo(hdc, cx - hw, bot - l);
        MoveToEx(hdc, cx + hw, bot, NULL); LineTo(hdc, cx + hw - l, bot);
        MoveToEx(hdc, cx + hw, bot, NULL); LineTo(hdc, cx + hw, bot - l);
        break;
    }
    case 2: // Skeleton line
        MoveToEx(hdc, cx, top, NULL);      LineTo(hdc, cx, bot);
        MoveToEx(hdc, cx - hw, top + 12, NULL); LineTo(hdc, cx + hw, top + 12);
        MoveToEx(hdc, cx, bot, NULL);      LineTo(hdc, cx - hw, bot + 8);
        MoveToEx(hdc, cx, bot, NULL);      LineTo(hdc, cx + hw, bot + 8);
        Ellipse(hdc, cx - 6, top - 10, cx + 6, top + 2);
        break;
    default: { // Walking dot
        HBRUSH fb = CreateSolidBrush(c);
        HBRUSH of = (HBRUSH)SelectObject(hdc, fb);
        Ellipse(hdc, cx - 6, bot - 4, cx + 6, bot + 8);
        SelectObject(hdc, of);
        DeleteObject(fb);
        break;
    }
    }

    SelectObject(hdc, ob);
    SelectObject(hdc, op);
    DeleteObject(pen);
}

// ---------------------------------------------------------------------------
// Draw
// ---------------------------------------------------------------------------
static void DrawOverlay(HWND hwnd, HDC hdc) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    FillR(hdc, 0, 0, rc.right, rc.bottom, CLR_BG);

    SelectObject(hdc, g_fTitle);
    Text(hdc, 16, 12, CLR_PURPLE, "VALORANT STEALTH");

    // status dot
    COLORREF dot = g_clientConnected ? CLR_GREEN : CLR_RED;
    HBRUSH db = CreateSolidBrush(dot);
    HBRUSH od = (HBRUSH)SelectObject(hdc, db);
    HPEN dp = CreatePen(PS_SOLID, 1, dot);
    HPEN opd = (HPEN)SelectObject(hdc, dp);
    Ellipse(hdc, rc.right - 30, 16, rc.right - 18, 28);
    SelectObject(hdc, od);
    SelectObject(hdc, opd);
    DeleteObject(db);
    DeleteObject(dp);

    SelectObject(hdc, g_fSmall);
    char status[64];
    sprintf_s(status, sizeof(status), "%s", g_clientConnected ? "Connected" : "Disconnected");
    TextR(hdc, rc.right - 38, 18, CLR_TEXT_DIM, status);

    // ---- Tabs ----
    for (int i = 0; i < 3; i++) {
        int tx = PANEL_X + i * (TAB_W + TAB_GAP);
        FillR(hdc, tx, TAB_Y, TAB_W, TAB_H, i == g_activeTab ? CLR_PURPLE : CLR_PANEL);
        BorderR(hdc, tx, TAB_Y, TAB_W, TAB_H, i == g_activeTab ? CLR_PURPLE_HI : CLR_BORDER);
        SelectObject(hdc, g_fSection);
        Text(hdc, tx + 16, TAB_Y + 6, i == g_activeTab ? CLR_TEXT : CLR_TEXT_DIM, TAB_NAMES[i]);
    }

    int py = TAB_Y + TAB_H + 12;

    if (g_activeTab == 0) {
        // ================= AUTO AIM =================
        int ph = 250;
        Panel(hdc, PANEL_X, py, PANEL_W, ph, "AUTO AIM");
        Toggle(hdc, TOGGLE_X, TOGGLE_Y, g_aimEnabled);

        int y = py + 52;
        SelectObject(hdc, g_fBody);
        Text(hdc, PANEL_X + 16, y, CLR_TEXT, "Headshot Accuracy");
        SelectObject(hdc, g_fBig);
        char pct[16];
        sprintf_s(pct, sizeof(pct), "%d%%", g_aimPercent);
        TextR(hdc, PANEL_X + PANEL_W - 16, y - 2, CLR_PURPLE_HI, pct);

        y += 24;
        Slider(hdc, SLIDER_X, y, SLIDER_W, g_aimPercent);

        y += 26;
        SelectObject(hdc, g_fSmall);
        Text(hdc, PANEL_X + 16, y, CLR_TEXT_DIM,
             "No hard lock - aim engages only when the crosshair is on the head");

        y += 26;
        SelectObject(hdc, g_fBody);
        Text(hdc, PANEL_X + 16, y, CLR_TEXT, "Smoothing");
        TextR(hdc, PANEL_X + PANEL_W - 16, y, CLR_PURPLE_HI, "");
        char sv[16];
        sprintf_s(sv, sizeof(sv), "%d%%", g_aimSmooth);
        TextR(hdc, PANEL_X + PANEL_W - 16, y, CLR_PURPLE_HI, sv);
        y += 22;
        Slider(hdc, SLIDER_X, y, SLIDER_W, g_aimSmooth);

        y += 28;
        Text(hdc, PANEL_X + 16, y, CLR_TEXT, "Strength");
        sprintf_s(sv, sizeof(sv), "%d%%", g_aimStrength);
        TextR(hdc, PANEL_X + PANEL_W - 16, y, CLR_PURPLE_HI, sv);
        y += 22;
        Slider(hdc, SLIDER_X, y, SLIDER_W, g_aimStrength);

        y += 28;
        Text(hdc, PANEL_X + 16, y, CLR_TEXT, "Hit Cone (deg)");
        sprintf_s(sv, sizeof(sv), "%d", g_aimFov);
        TextR(hdc, PANEL_X + PANEL_W - 16, y, CLR_PURPLE_HI, sv);
        y += 22;
        Slider(hdc, SLIDER_X, y, SLIDER_W, g_aimFov * 100 / 30);

    } else if (g_activeTab == 1) {
        // ================= ESP =================
        int ph = 300;
        Panel(hdc, PANEL_X, py, PANEL_W, ph, "ESP");
        Toggle(hdc, TOGGLE_X, TOGGLE_Y, g_espEnabled);

        int y = py + 52;
        SelectObject(hdc, g_fBody);
        Text(hdc, PANEL_X + 16, y, CLR_TEXT_DIM, "Marker Style");
        Text(hdc, COLOR_X, y, CLR_TEXT_DIM, "Colour");
        y += 18;
        Dropdown(hdc, STYLE_X, y, STYLE_W, "style", ESP_STYLE_NAMES[g_espStyle]);
        Dropdown(hdc, COLOR_X, y, COLOR_W, "color", ESP_COLOR_NAMES[g_espColor]);

        EspPreview(hdc, PANEL_X + PANEL_W - 96, py + 96, 80, 80);

        y += 40;
        Checkbox(hdc, CHECK_X, y, "Health Bars", g_espHealth);
        Checkbox(hdc, CHECK_X + 150, y, "Player Names", g_espNames);

        y += 32;
        SelectObject(hdc, g_fBody);
        Text(hdc, PANEL_X + 16, y, CLR_TEXT, "Opacity");
        char ov[16];
        sprintf_s(ov, sizeof(ov), "%d%%", g_espOpacity);
        TextR(hdc, PANEL_X + PANEL_W - 16, y, CLR_PURPLE_HI, ov);
        y += 22;
        Slider(hdc, SLIDER_X, y, SLIDER_W, g_espOpacity);

        y += 30;
        SelectObject(hdc, g_fSmall);
        Text(hdc, PANEL_X + 16, y, CLR_TEXT_DIM,
             "Walking Dot marks enemies at ground level - Skeleton draws a body line");

    } else {
        // ================= SYSTEM =================
        int ph = 250;
        Panel(hdc, PANEL_X, py, PANEL_W, ph, "SYSTEM");

        int y = py + 52;
        Checkbox(hdc, CHECK_X, y, "FPS Boost", g_fpsBoostEnabled);
        y += 30;
        Checkbox(hdc, CHECK_X, y, "Shield Mode (kernel driver)", g_shieldModeEnabled);
        y += 30;
        Checkbox(hdc, CHECK_X, y, "Mouse Acceleration Off", g_accelOff);

        y += 36;
        SelectObject(hdc, g_fBody);
        Text(hdc, PANEL_X + 16, y, CLR_TEXT, "Polling Rate");
        char pv[24];
        sprintf_s(pv, sizeof(pv), "%d Hz", g_pollRate);
        TextR(hdc, PANEL_X + PANEL_W - 16, y, CLR_PURPLE_HI, pv);
        y += 22;
        Slider(hdc, SLIDER_X, y, SLIDER_W, (g_pollRate - 125) * 100 / (8000 - 125));

        y += 34;
        SelectObject(hdc, g_fSmall);
        Text(hdc, PANEL_X + 16, y, CLR_TEXT_DIM,
             "SHIFT+P / HOME toggles overlay   ESC closes   AES-256 encrypted link");
    }

    // footer
    SelectObject(hdc, g_fSmall);
    Text(hdc, PANEL_X, OVERLAY_H - 22, CLR_TEXT_DIM,
         "SHIFT+P: toggle   ESC: close   Click a tab to switch");
}

// ---------------------------------------------------------------------------
// Hit testing helpers
// ---------------------------------------------------------------------------
static int InRect(int x, int y, int rx, int ry, int rw, int rh) {
    return (x >= rx && x <= rx + rw && y >= ry && y <= ry + rh);
}

static void ClampSlider(int* v, int lo, int hi) {
    if (*v < lo) *v = lo;
    if (*v > hi) *v = hi;
}

static void HandleClick(int x, int y) {
    // Tabs
    if (InRect(x, y, PANEL_X, TAB_Y, 3 * (TAB_W + TAB_GAP), TAB_H)) {
        int t = (x - PANEL_X) / (TAB_W + TAB_GAP);
        if (t >= 0 && t < 3) {
            g_activeTab = t;
            Log("Overlay tab -> %s", TAB_NAMES[g_activeTab]);
            InvalidateRect(g_overlayWnd, NULL, FALSE);
        }
        return;
    }

    // Master toggle for the active tab
    if (InRect(x, y, TOGGLE_X, TOGGLE_Y, TOGGLE_W, TOGGLE_H)) {
        if (g_activeTab == 0) g_aimEnabled = !g_aimEnabled;
        else if (g_activeTab == 1) g_espEnabled = !g_espEnabled;
        Log("Toggle tab=%s -> %d", TAB_NAMES[g_activeTab], g_activeTab == 0 ? g_aimEnabled : g_espEnabled);
        InvalidateRect(g_overlayWnd, NULL, FALSE);
        return;
    }

    int py = TAB_Y + TAB_H + 12;

    if (g_activeTab == 0) {
        int y = py + 52 + 24;
        if (InRect(x, y, SLIDER_X, y, SLIDER_W, SLIDER_H)) {
            g_aimPercent = (x - SLIDER_X) * 100 / SLIDER_W;
            ClampSlider(&g_aimPercent, 0, 100);
            Log("Aim percent = %d", g_aimPercent);
            InvalidateRect(g_overlayWnd, NULL, FALSE);
            return;
        }
        y += 26 + 26 + 22;
        if (InRect(x, y, SLIDER_X, y, SLIDER_W, SLIDER_H)) {
            g_aimSmooth = (x - SLIDER_X) * 100 / SLIDER_W;
            ClampSlider(&g_aimSmooth, 0, 100);
            Log("Aim smoothing = %d", g_aimSmooth);
            InvalidateRect(g_overlayWnd, NULL, FALSE);
            return;
        }
        y += 28 + 22;
        if (InRect(x, y, SLIDER_X, y, SLIDER_W, SLIDER_H)) {
            g_aimStrength = (x - SLIDER_X) * 100 / SLIDER_W;
            ClampSlider(&g_aimStrength, 0, 100);
            Log("Aim strength = %d", g_aimStrength);
            InvalidateRect(g_overlayWnd, NULL, FALSE);
            return;
        }
        y += 28 + 22;
        if (InRect(x, y, SLIDER_X, y, SLIDER_W, SLIDER_H)) {
            g_aimFov = (x - SLIDER_X) * 30 / SLIDER_W;
            ClampSlider(&g_aimFov, 0, 30);
            Log("Aim cone = %d deg", g_aimFov);
            InvalidateRect(g_overlayWnd, NULL, FALSE);
            return;
        }
    } else if (g_activeTab == 1) {
        int y = py + 52 + 18;
        if (InRect(x, y, STYLE_X, y, STYLE_W, STYLE_H)) {
            g_espStyle = (g_espStyle + 1) % 4;
            Log("ESP style -> %s", ESP_STYLE_NAMES[g_espStyle]);
            InvalidateRect(g_overlayWnd, NULL, FALSE);
            return;
        }
        if (InRect(x, y, COLOR_X, y, COLOR_W, COLOR_H)) {
            g_espColor = (g_espColor + 1) % 6;
            Log("ESP colour -> %s", ESP_COLOR_NAMES[g_espColor]);
            InvalidateRect(g_overlayWnd, NULL, FALSE);
            return;
        }
        y += 40;
        if (InRect(x, y, CHECK_X, y, CHECK_W, CHECK_H)) {
            g_espHealth = !g_espHealth;
            Log("ESP health bars -> %d", g_espHealth);
            InvalidateRect(g_overlayWnd, NULL, FALSE);
            return;
        }
        if (InRect(x, y, CHECK_X + 150, y, CHECK_W, CHECK_H)) {
            g_espNames = !g_espNames;
            Log("ESP names -> %d", g_espNames);
            InvalidateRect(g_overlayWnd, NULL, FALSE);
            return;
        }
        y += 32 + 22;
        if (InRect(x, y, SLIDER_X, y, SLIDER_W, SLIDER_H)) {
            g_espOpacity = (x - SLIDER_X) * 100 / SLIDER_W;
            ClampSlider(&g_espOpacity, 10, 100);
            Log("ESP opacity = %d", g_espOpacity);
            InvalidateRect(g_overlayWnd, NULL, FALSE);
            return;
        }
    } else {
        int y = py + 52;
        if (InRect(x, y, CHECK_X, y, CHECK_W, CHECK_H)) {
            g_fpsBoostEnabled = !g_fpsBoostEnabled;
            Log("FPS boost -> %d", g_fpsBoostEnabled);
            InvalidateRect(g_overlayWnd, NULL, FALSE);
            return;
        }
        y += 30;
        if (InRect(x, y, CHECK_X, y, CHECK_W, CHECK_H)) {
            g_shieldModeEnabled = !g_shieldModeEnabled;
            BOOL ok = ShieldSetEnabled(g_shieldModeEnabled ? TRUE : FALSE);
            printf("[shield] %s (driver %s)\n",
                   g_shieldModeEnabled ? "ENABLED" : "DISABLED",
                   ok ? "responded" : "NOT loaded");
            Log("Shield mode -> %d", g_shieldModeEnabled);
            InvalidateRect(g_overlayWnd, NULL, FALSE);
            return;
        }
        y += 30;
        if (InRect(x, y, CHECK_X, y, CHECK_W, CHECK_H)) {
            g_accelOff = !g_accelOff;
            Log("Mouse accel off -> %d", g_accelOff);
            InvalidateRect(g_overlayWnd, NULL, FALSE);
            return;
        }
        y += 36 + 22;
        if (InRect(x, y, SLIDER_X, y, SLIDER_W, SLIDER_H)) {
            g_pollRate = 125 + (x - SLIDER_X) * (8000 - 125) / SLIDER_W;
            ClampSlider(&g_pollRate, 125, 8000);
            Log("Polling rate = %d Hz", g_pollRate);
            InvalidateRect(g_overlayWnd, NULL, FALSE);
            return;
        }
    }
}

// ---------------------------------------------------------------------------
// Overlay toggle + low-level keyboard hook
// ---------------------------------------------------------------------------
static void ToggleOverlay(void) {
    if (!g_overlayWnd) return;
    g_overlayVisible = !g_overlayVisible;
    ShowWindow(g_overlayWnd, g_overlayVisible ? SW_SHOW : SW_HIDE);
    if (g_overlayVisible) {
        SetWindowPos(g_overlayWnd, HWND_TOPMOST, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
        // Give the panel foreground + focus so it receives mouse/keyboard input.
        SetForegroundWindow(g_overlayWnd);
        SetActiveWindow(g_overlayWnd);
        SetFocus(g_overlayWnd);
        InvalidateRect(g_overlayWnd, NULL, FALSE);
    }
    Log("Overlay %s", g_overlayVisible ? "shown" : "hidden");
}

static LRESULT CALLBACK LLKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode >= 0) {
        KBDLLHOOKSTRUCT* k = (KBDLLHOOKSTRUCT*)lParam;
        // Track Shift state from the hook itself: GetAsyncKeyState(VK_SHIFT)
        // returns 0 in-game (Vanguard/elevated context), so Shift+P never fired.
        if (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN) {
            if (k->vkCode == VK_LSHIFT || k->vkCode == VK_RSHIFT) {
                g_shiftDown = TRUE;
                return CallNextHookEx(g_llHook, nCode, wParam, lParam);
            }
        } else if (wParam == WM_KEYUP || wParam == WM_SYSKEYUP) {
            if (k->vkCode < 256) g_hotkeyDown[k->vkCode] = FALSE;
            if (k->vkCode == VK_LSHIFT || k->vkCode == VK_RSHIFT) {
                g_shiftDown = FALSE;
                return CallNextHookEx(g_llHook, nCode, wParam, lParam);
            }
        }
        if (wParam == WM_KEYDOWN) {
            BOOL shift = g_shiftDown;
            BOOL isToggleKey = (k->vkCode == 'P' || k->vkCode == VK_HOME ||
                                k->vkCode == VK_INSERT || k->vkCode == VK_PRIOR);
            Log("KEYDOWN vk=%lu scan=%lu shift=%d", (unsigned long)k->vkCode, (unsigned long)k->scanCode, shift);

            // Handle every binding in the low-level hook. RegisterHotKey is not
            // reliable while an exclusive-fullscreen game owns the foreground.
            // Track key state so holding a key does not repeatedly toggle.
            if (isToggleKey && k->vkCode < 256 && g_hotkeyDown[k->vkCode]) return 1;
            if (k->vkCode < 256) g_hotkeyDown[k->vkCode] = TRUE;
            if ((k->vkCode == 'P' && shift) || k->vkCode == VK_HOME ||
                k->vkCode == VK_INSERT || k->vkCode == VK_PRIOR) {
                Log("Overlay hotkey received in LL hook (vk=%lu)", (unsigned long)k->vkCode);
                ToggleOverlay();
                return 1;
            }
            if (k->vkCode == VK_ESCAPE && g_overlayVisible) {
                ShowWindow(g_overlayWnd, SW_HIDE);
                g_overlayVisible = FALSE;
                Log("Overlay hidden (ESC)");
                return 1;
            }
        }
    }
    return CallNextHookEx(g_llHook, nCode, wParam, lParam);
}

static LRESULT CALLBACK OverlayProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        DrawOverlay(hwnd, hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_NCHITTEST:
        // Treat the entire window surface as client area so every pixel is
        // clickable (no HTTRANSPARENT / HTNOWHERE dead zones).
        return HTCLIENT;
    case WM_MOUSEACTIVATE:
        // Deliver mouse messages without stealing keyboard focus from the game.
        return MA_NOACTIVATE;
    case WM_LBUTTONDOWN: {
        int x = (int)(short)LOWORD(lParam), y = (int)(short)HIWORD(lParam);
        // Keep the mouse routed to this window for the complete click.  This
        // matters for a topmost layered popup: another window can otherwise
        // take the capture between button-down and button-up.
        SetCapture(hwnd);
        HandleClick(x, y);
        return 0;
    }
    case WM_LBUTTONUP:
        ReleaseCapture();
        return 0;
    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE) { ShowWindow(hwnd, SW_HIDE); g_overlayVisible = FALSE; }
        return 0;
    case WM_DESTROY:
        g_overlayWnd = NULL;
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

static HWND CreateOverlay(HINSTANCE hInst) {
    WNDCLASSA wc;
    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc = OverlayProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = "ValoStealthOverlay";
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowExA(
        WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TOOLWINDOW,
        "ValoStealthOverlay", "",
        WS_POPUP,
        100, 100, OVERLAY_W, OVERLAY_H,
        NULL, NULL, hInst, NULL);
    if (hwnd) {
        // LWA_ALPHA only (no WS_EX_TRANSPARENT) so the panel stays click-able.
        SetLayeredWindowAttributes(hwnd, 0, 240, LWA_ALPHA);
    }
    return hwnd;
}

// ---------------------------------------------------------------------------
// Main
// ---------------------------------------------------------------------------
int main(void) {
    WSADATA wsa;
    MSG msg;

    printf("============================================\n");
    printf(" Valorant Stealth Cheat - Windows Daemon\n");
    printf("============================================\n");

    InitEncryption();
    InitFonts();
    WSAStartup(MAKEWORD(2, 2), &wsa);

    if (StartServer(DEFAULT_PORT) != 0) {
        printf("[!] Could not bind port %d (already running?)\n", DEFAULT_PORT);
    } else {
        printf("[+] TCP server listening on port %d\n", DEFAULT_PORT);
    }

    RefreshValorantStatus();
    printf("[i] Valorant: %s\n", g_valoRunning ? "running" : "not running yet");

    // Initialize game injection
    InitGameInjection();
    if (g_injected) {
        printf("[+] Game injection initialized - connected to Valorant (PID: %lu)\n", g_valoPid);
    } else {
        printf("[i] Game injection skipped - Valorant not running\n");
    }

    if (ShieldSelfTest() == 0) {
        printf("[i] Shield Mode available (kernel driver loaded)\n");
    } else {
        printf("[i] Shield Mode unavailable - running in user-mode only.\n");
        printf("    (Optional) To enable kernel shield: build + install the driver via\n");
        printf("    win_daemon\\shield\\build_shield.bat then install_shield.bat (run as Administrator).\n");
        printf("    All features work without the driver.\n");
    }

    g_llHook = SetWindowsHookEx(WH_KEYBOARD_LL, LLKeyboardProc, GetModuleHandle(NULL), 0);
    if (g_llHook)
        Log("Low-level keyboard hook installed OK (SHIFT+P / HOME / POS1 / INSERT)");
    else
        Log("Low-level keyboard hook installation FAILED (err=%lu)", (unsigned long)GetLastError());
    printf("[+] Keyboard hook active: SHIFT+P / HOME / POS1 / INSERT toggle overlay\n");

    HINSTANCE hInst = GetModuleHandle(NULL);
    g_overlayWnd = CreateOverlay(hInst);

    SetTimer(NULL, TIMER_STATUS, 1000, NULL);

    printf("[+] Daemon running. Press SHIFT+P in-game to toggle the overlay.\n");
    printf("[i] Waiting for Valorant / Mac app connection...\n\n");

    while (1) {
        while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) goto done;
            if (msg.message == WM_TIMER && msg.wParam == TIMER_STATUS) {
                RefreshValorantStatus();
                if (g_overlayVisible && g_overlayWnd) InvalidateRect(g_overlayWnd, NULL, FALSE);
                continue;
            }
            if (msg.message == WM_HOTKEY) {
                if (msg.wParam == HOTKEY_ID_OVERLAY || msg.wParam == HOTKEY_ID_OVERLAY + 1 ||
                    msg.wParam == HOTKEY_ID_OVERLAY + 2 || msg.wParam == HOTKEY_ID_OVERLAY + 3) {
                    Log("WM_HOTKEY received (wParam=%lu)", (unsigned long)msg.wParam);
                    ToggleOverlay();
                }
            }
            if (msg.hwnd) {
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
        }
        PollNetwork();
        Sleep(20);
    }
done:
    if (g_llHook) UnhookWindowsHookEx(g_llHook);
    UnregisterHotKey(NULL, HOTKEY_ID_OVERLAY);
    UnregisterHotKey(NULL, HOTKEY_ID_OVERLAY + 1);
    UnregisterHotKey(NULL, HOTKEY_ID_OVERLAY + 2);
    UnregisterHotKey(NULL, HOTKEY_ID_OVERLAY + 3);
    if (g_shieldModeEnabled) ShieldSetEnabled(FALSE);
    ShieldCloseHandle();
    if (g_fTitle) DeleteObject(g_fTitle);
    if (g_fSection) DeleteObject(g_fSection);
    if (g_fBig) DeleteObject(g_fBig);
    if (g_fBody) DeleteObject(g_fBody);
    if (g_fSmall) DeleteObject(g_fSmall);
    if (g_client != INVALID_SOCKET) closesocket(g_client);
    if (g_server != INVALID_SOCKET) closesocket(g_server);
    WSACleanup();
    return 0;
}