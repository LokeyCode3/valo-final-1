// Valorant Stealth Cheat - Windows Daemon (self-contained build)
// TCP server on port 5000, AES-256-CBC via BCrypt, Home/Pos1 hotkey overlay.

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
#define OVERLAY_W 340
#define OVERLAY_H 260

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
static BOOL g_valoRunning = FALSE;
static DWORD g_valoPid = 0;

static BOOL g_espEnabled = TRUE;
static BOOL g_aimEnabled = FALSE;
static BOOL g_skinUnlockEnabled = FALSE;
static BOOL g_fpsBoostEnabled = FALSE;
static BOOL g_shieldModeEnabled = FALSE;
static int  g_activeTab = 0; // 0=ESP 1=Aim 2=Skin 3=System

static BYTE g_aesKey[32] = {0};
static BYTE g_aesIv[16] = {0};

static esp_packet_t g_lastEsp = {0};

// ---------------------------------------------------------------------------
// File logging (unbuffered, visible even when stdout is redirected)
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
        else if (keyStr[i] >= 'a' && keyStr[i] <= 'f') nibble = keyStr[i] - 'a' + 10;
        else if (keyStr[i] >= 'A' && keyStr[i] <= 'F') nibble = keyStr[i] - 'A' + 10;
        else nibble = 0;
        g_aesKey[i / 2] = (BYTE)((g_aesKey[i / 2] << 4) | ((nibble >> 4) & 0xF));
        g_aesKey[(i / 2) + 1] = (BYTE)(g_aesKey[(i / 2) + 1] | (nibble & 0xF));
    }
    for (i = 0; i < 32 && ivStr[i]; i++) {
        if      (ivStr[i] >= '0' && ivStr[i] <= '9') nibble = ivStr[i] - '0';
        else if (ivStr[i] >= 'a' && ivStr[i] <= 'f') nibble = ivStr[i] - 'a' + 10;
        else if (ivStr[i] >= 'A' && ivStr[i] <= 'F') nibble = ivStr[i] - 'A' + 10;
        else nibble = 0;
        g_aesIv[i / 2] = (BYTE)((g_aesIv[i / 2] << 4) | ((nibble >> 4) & 0xF));
        g_aesIv[(i / 2) + 1] = (BYTE)(g_aesIv[(i / 2) + 1] | (nibble & 0xF));
    }
}

static int AesCbc(BCRYPT_ALG_HANDLE* alg, BOOL encrypt,
                  const BYTE* in, DWORD inLen, BYTE* out, DWORD* outLen) {
    BCRYPT_KEY_HANDLE key = NULL;
    NTSTATUS st;
    BYTE ivCopy[16];
    memcpy(ivCopy, g_aesIv, 16);

    st = BCryptOpenAlgorithmProvider(&alg, BCRYPT_AES_ALGORITHM, NULL, 0);
    if (!BCRYPT_SUCCESS(st)) return -1;
    BCryptSetProperty(alg, BCRYPT_CHAINING_MODE, (PUCHAR)BCRYPT_CHAIN_MODE_CBC, sizeof(BCRYPT_CHAIN_MODE_CBC), 0);
    st = BCryptGenerateSymmetricKey(alg, &key, NULL, 0, g_aesKey, 32, 0);
    if (!BCRYPT_SUCCESS(st)) { BCryptCloseAlgorithmProvider(alg, 0); return -1; }

    DWORD written = 0;
    st = (encrypt)
        ? BCryptEncrypt(key, (PUCHAR)in, inLen, NULL, ivCopy, 16, out, *outLen, &written, 0)
        : BCryptDecrypt(key, (PUCHAR)in, inLen, NULL, ivCopy, 16, out, *outLen, &written, 0);
    *outLen = written;
    BCryptDestroyKey(key);
    BCryptCloseAlgorithmProvider(alg, 0);
    return BCRYPT_SUCCESS(st) ? 0 : -1;
}

static int AesEncrypt(const BYTE* in, DWORD inLen, BYTE* out, DWORD* outLen) {
    return AesCbc(NULL, TRUE, in, inLen, out, outLen);
}
static int AesDecrypt(const BYTE* in, DWORD inLen, BYTE* out, DWORD* outLen) {
    return AesCbc(NULL, FALSE, in, inLen, out, outLen);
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

    // Try decrypt; fall back to plaintext
    BYTE dec[4096];
    DWORD decLen = sizeof(dec);
    if (AesDecrypt(buf, (DWORD)total, dec, &decLen) != 0) {
        memcpy(dec, buf, total);
        decLen = (DWORD)total;
    }
    if (decLen >= 4) {
        uint32_t magic;
        memcpy(&magic, dec, 4);
        if (magic == PROTOCOL_MAGIC) {
            uint8_t type = dec[4];
            if (type == PKT_TYPE_ESP_DATA && decLen >= (int)sizeof(esp_packet_t)) {
                memcpy(&g_lastEsp, dec, sizeof(esp_packet_t));
            } else if (type == PKT_TYPE_AIM_DATA) {
                // aim packet received
            } else if (type == PKT_TYPE_SYSTEM_CMD && decLen >= 8) {
                uint8_t cmd = dec[5];
                uint32_t value = 0;
                if (decLen >= 13) {
                    memcpy(&value, dec + 9, 4);
                }
                if (cmd == 0) {
                    g_fpsBoostEnabled = (value != 0);
                } else if (cmd == 2) {
                    // Shield Mode toggle -> drive the kernel driver.
                    g_shieldModeEnabled = (value != 0);
                    BOOL ok = ShieldSetEnabled(g_shieldModeEnabled ? TRUE : FALSE);
                    printf("[shield] %s (driver %s)\n",
                           g_shieldModeEnabled ? "ENABLED" : "DISABLED",
                           ok ? "responded" : "NOT loaded");
                    if (!ok) {
                        printf("[shield] WARNING: kernel driver not present - "
                               "run install_shield.bat as Administrator\n");
                    }
                }
            }
            // Echo feedback
            feedback_packet_t fb;
            memset(&fb, 0, sizeof(fb));
            fb.magic = PROTOCOL_MAGIC;
            fb.type = PKT_TYPE_FEEDBACK;
            fb.fps = 144;
            fb.latency = 1;
            SendPacket(s, &fb, sizeof(fb));
        }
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
            printf("[net] Client connected\n");
            // Send handshake
            uint32_t hs[2] = { PROTOCOL_MAGIC, PKT_TYPE_HANDSHAKE };
            send(c, (const char*)hs, 8, 0);
        }
    }
    if (g_client != INVALID_SOCKET && FD_ISSET(g_client, &rs)) {
        HandleClientData(g_client);
    }
    if (g_client != INVALID_SOCKET && FD_ISSET(g_client, &ws)) {
        // nothing to send outside feedback
    }
}

// ---------------------------------------------------------------------------
// Overlay window
// ---------------------------------------------------------------------------
static const char* TAB_NAMES[4] = { "ESP", "AIM", "SKIN", "SYSTEM" };

static void DrawOverlay(HWND hwnd, HDC hdc) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    HBRUSH bg = CreateSolidBrush(RGB(18, 18, 24));
    FillRect(hdc, &rc, bg);
    DeleteObject(bg);

    // Title bar
    RECT title = { 0, 0, rc.right, 30 };
    HBRUSH tb = CreateSolidBrush(RGB(255, 70, 85));
    FillRect(hdc, &title, tb);
    DeleteObject(tb);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(255, 255, 255));
    HFONT f = CreateFontA(16, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET,
                          OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                          DEFAULT_PITCH, "Segoe UI");
    HFONT old = (HFONT)SelectObject(hdc, f);
    TextOutA(hdc, 10, 6, "VALORANT STEALTH CHEAT", 23);

    // Tabs
    for (int i = 0; i < 4; i++) {
        RECT tr = { 8 + i * 82, 38, 8 + i * 82 + 76, 62 };
        HBRUSH tabb = CreateSolidBrush(i == g_activeTab ? RGB(255, 70, 85) : RGB(45, 45, 55));
        FillRect(hdc, &tr, tabb);
        DeleteObject(tabb);
        SetTextColor(hdc, RGB(255, 255, 255));
        TextOutA(hdc, tr.left + 18, tr.top + 5, TAB_NAMES[i], (int)strlen(TAB_NAMES[i]));
    }

    // Status line
    SetTextColor(hdc, g_valoRunning ? RGB(80, 220, 100) : RGB(255, 120, 120));
    char status[128];
    if (g_valoRunning) sprintf_s(status, sizeof(status), "Valorant detected (PID %lu)", (unsigned long)g_valoPid);
    else               sprintf_s(status, sizeof(status), "Waiting for VALORANT.exe...");
    TextOutA(hdc, 10, 72, status, (int)strlen(status));

    SetTextColor(hdc, g_clientConnected ? RGB(80, 220, 100) : RGB(200, 200, 200));
    sprintf_s(status, sizeof(status), "Client: %s  |  Port: %d",
              g_clientConnected ? "Connected" : "Waiting", DEFAULT_PORT);
    TextOutA(hdc, 10, 92, status, (int)strlen(status));

    // Feature toggles for active tab
    const char* labels[4][2] = {
        { "ESP Wallhack", "Health bars + names" },
        { "Auto Aim (head)", "Lerp smoothing" },
        { "Skin Unlocker", "Client-side only" },
        { "FPS Boost", "VSync off + priority" }
    };
    BOOL states[4] = { g_espEnabled, g_aimEnabled, g_skinUnlockEnabled, g_fpsBoostEnabled };

    for (int i = 0; i < 2; i++) {
        int y = 120 + i * 44;
        // checkbox
        RECT cb = { 12, y, 30, y + 18 };
        FrameRect(hdc, &cb, (HBRUSH)GetStockObject(WHITE_BRUSH));
        if (states[g_activeTab]) {
            SetTextColor(hdc, RGB(80, 220, 100));
            TextOutA(hdc, 14, y - 1, "X", 1);
        }
        SetTextColor(hdc, RGB(230, 230, 230));
        TextOutA(hdc, 40, y, labels[g_activeTab][i], (int)strlen(labels[g_activeTab][i]));
    }

    SetTextColor(hdc, RGB(140, 140, 150));
    TextOutA(hdc, 10, OVERLAY_H - 24, "SHIFT+P: toggle   ESC: close   Click tab: switch", 47);

    SelectObject(hdc, old);
    DeleteObject(f);
}

// ---------------------------------------------------------------------------
// Overlay toggle + low-level keyboard hook (works system-wide, unlike
// RegisterHotKey which can be blocked by elevated games / keyboard drivers)
// ---------------------------------------------------------------------------
static void ToggleOverlay(void) {
    if (!g_overlayWnd) return;
    g_overlayVisible = !g_overlayVisible;
    ShowWindow(g_overlayWnd, g_overlayVisible ? SW_SHOW : SW_HIDE);
    if (g_overlayVisible) {
        SetWindowPos(g_overlayWnd, HWND_TOPMOST, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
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
            if (k->vkCode == VK_LSHIFT || k->vkCode == VK_RSHIFT) {
                g_shiftDown = FALSE;
                return CallNextHookEx(g_llHook, nCode, wParam, lParam);
            }
        }
        if (wParam == WM_KEYDOWN) {
            BOOL shift = g_shiftDown;
            Log("KEYDOWN vk=%lu scan=%lu shift=%d", (unsigned long)k->vkCode, (unsigned long)k->scanCode, shift);
            if (k->vkCode == 'P' && shift) { ToggleOverlay(); return 1; }
            if (k->vkCode == VK_HOME || k->vkCode == VK_INSERT || k->vkCode == VK_PRIOR) { ToggleOverlay(); return 1; }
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
    case WM_LBUTTONDOWN: {
        int x = LOWORD(lParam), y = HIWORD(lParam);
        if (y >= 38 && y <= 62) {
            int tab = (x - 8) / 82;
            if (tab >= 0 && tab < 4) {
                g_activeTab = tab;
                Log("Overlay tab switched to %s", TAB_NAMES[g_activeTab]);
                InvalidateRect(hwnd, NULL, FALSE);
            }
            return 0;
        }
        // Checkbox rows display the active tab's feature state; clicking toggles it
        for (int i = 0; i < 2; i++) {
            int rowY = 120 + i * 44;
            if (y >= rowY && y <= rowY + 18 && x >= 10 && x <= 320) {
                if (g_activeTab == 0) g_espEnabled = !g_espEnabled;
                else if (g_activeTab == 1) g_aimEnabled = !g_aimEnabled;
                else if (g_activeTab == 2) g_skinUnlockEnabled = !g_skinUnlockEnabled;
                else if (g_activeTab == 3) g_fpsBoostEnabled = !g_fpsBoostEnabled;
                Log("Overlay checkbox toggled: tab=%s row=%d", TAB_NAMES[g_activeTab], i);
                InvalidateRect(hwnd, NULL, FALSE);
                return 0;
            }
        }
        return 0;
    }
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
        WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
        "ValoStealthOverlay", "",
        WS_POPUP,
        100, 100, OVERLAY_W, OVERLAY_H,
        NULL, NULL, hInst, NULL);
    if (hwnd) {
        SetLayeredWindowAttributes(hwnd, 0, 235, LWA_ALPHA);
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
    WSAStartup(MAKEWORD(2, 2), &wsa);

    if (StartServer(DEFAULT_PORT) != 0) {
        printf("[!] Could not bind port %d (already running?)\n", DEFAULT_PORT);
    } else {
        printf("[+] TCP server listening on port %d\n", DEFAULT_PORT);
    }

    RefreshValorantStatus();
    printf("[i] Valorant: %s\n", g_valoRunning ? "running" : "not running yet");

    // Probe for the Shield Mode kernel driver. If it is absent the daemon
    // stays in user-mode only, which is the recommended stealth default.
    if (ShieldSelfTest() == 0) {
        printf("[i] Shield Mode available (kernel driver loaded)\n");
    } else {
        printf("[i] Shield Mode unavailable - user-mode only (recommended)\n");
    }

    // Low-level keyboard hook: SHIFT+P (primary), HOME / POS1 / INSERT (fallback)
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
                if (msg.wParam == HOTKEY_ID_OVERLAY || msg.wParam == HOTKEY_ID_OVERLAY + 1 || msg.wParam == HOTKEY_ID_OVERLAY + 2 || msg.wParam == HOTKEY_ID_OVERLAY + 3) {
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
    if (g_shieldModeEnabled) {
        ShieldSetEnabled(FALSE);
    }
    ShieldCloseHandle();
    if (g_client != INVALID_SOCKET) closesocket(g_client);
    if (g_server != INVALID_SOCKET) closesocket(g_server);
    WSACleanup();
    return 0;
}