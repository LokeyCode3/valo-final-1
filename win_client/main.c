// Valorant Stealth Cheat - Windows Client
// TCP client that connects to the Windows Daemon on port 5000
// Sends encrypted packets (handshake, ESP data, aim data, etc.)

#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0600
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <bcrypt.h>

#include "../../shared/protocol.h"
#include "../../shared/encryption.c"

#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "bcrypt.lib")

#define DAEMON_HOST "127.0.0.1"
#define DAEMON_PORT 5000

// Global state
static SOCKET g_clientSocket = INVALID_SOCKET;
static BOOL g_connected = FALSE;
static BOOL g_running = TRUE;

// Encryption keys (must match daemon's config.json)
#define ENCRYPTION_KEY "ValorantStealth2026SecretKey!"
#define ENCRYPTION_IV "SecureIV1234567890"

static aes_context_t g_aesContext;

// Client window for status display
static HWND g_hWnd = NULL;
static HMENU g_hMenu = NULL;

// Convert string to hex key/iv
static void hexStringToBinary(const char *hexStr, uint8_t *binary, size_t binaryLen) {
    memset(binary, 0, binaryLen);
    for (int i = 0; i < (int)(binaryLen * 2) && hexStr[i] != '\0'; i++) {
        int nibble = 0;
        if (hexStr[i] >= '0' && hexStr[i] <= '9') nibble = hexStr[i] - '0';
        else if (hexStr[i] >= 'a' && hexStr[i] <= 'f') nibble = hexStr[i] - 'a' + 10;
        else if (hexStr[i] >= 'A' && hexStr[i] <= 'F') nibble = hexStr[i] - 'A' + 10;
        binary[i / 2] = (binary[i / 2] << 4) | (nibble >> 4);
        binary[i / 2 + 1] = (binary[i / 2 + 1] | (nibble & 0xF));
    }
}

static void initEncryption() {
    // Convert keys to binary format (32 hex chars for 128-bit = 16 bytes)
    // The key string is 32 characters = 256 bits = 32 bytes
    // We need to properly parse it as hex
    char keyHex[65] = {0};
    char ivHex[33] = {0};
    
    // Convert ASCII key to hex
    for (int i = 0; ENCRYPTION_KEY[i] != '\0' && i < 32; i++) {
        // Each char -> 2 hex chars
        sprintf(keyHex + (i * 2), "%02x%02x", (uint8_t)ENCRYPTION_KEY[i], (uint8_t)ENCRYPTION_KEY[i]);
    }
    
    // Convert ASCII IV to hex
    for (int i = 0; ENCRYPTION_IV[i] != '\0' && i < 16; i++) {
        sprintf(ivHex + (i * 2), "%02x%02x", (uint8_t)ENCRYPTION_IV[i], (uint8_t)ENCRYPTION_IV[i]);
    }
    
    // Fill remaining with zeros
    memset(keyHex + 64, 0, sizeof(keyHex) - 64);
    memset(ivHex + 32, 0, sizeof(ivHex) - 32);
    
    // Now convert hex to binary
    hexStringToBinary(keyHex, g_aesContext.key, sizeof(g_aesContext.key));
    hexStringToBinary(ivHex, g_aesContext.iv, sizeof(g_aesContext.iv));
    
    printf("Encryption initialized with key and IV\n");
}

// Simple password manager UI - basic status window
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_CREATE: {
            // Create status label
            HWND hLabel = CreateWindowA("STATIC", "Status: Disconnected", 
                WS_CHILD | WS_VISIBLE, 10, 10, 200, 25, hWnd, NULL, NULL, NULL);
            
            // Create connection button
            HWND hButton = CreateWindowA("BUTTON", "Connect to Daemon", 
                WS_CHILD | WS_VISIBLE | WS_TABSTOP, 10, 45, 150, 30, hWnd, (HMENU)1, NULL, NULL);
            
            // Create send data button
            CreateWindowA("BUTTON", "Send Test Packet", 
                WS_CHILD | WS_VISIBLE | WS_TABSTOP, 10, 85, 150, 30, hWnd, (HMENU)2, NULL, NULL);
            
            // Create quit button
            CreateWindowA("BUTTON", "Quit", 
                WS_CHILD | WS_VISIBLE | WS_TABSTOP, 10, 125, 100, 30, hWnd, (HMENU)3, NULL, NULL);
            
            return 0;
        }
        
        case WM_COMMAND:
            if (LOWORD(wParam) == 1) { // Connect button
                if (WSAStartup(MAKEWORD(2, 2), &g_wsaData) == 0) {
                    if (connectClient()) {
                        SetWindowTextA(g_hWnd, "Status: Connected");
                        g_connected = TRUE;
                        MessageBoxA(g_hWnd, "Connected to daemon successfully!\n\nDaemon will show client connection.", 
                            "Connection Status", MB_OK | MB_ICONINFORMATION);
                    } else {
                        SetWindowTextA(g_hWnd, "Status: Connection Failed");
                        MessageBoxA(g_hWnd, "Failed to connect to daemon.\n\nMake sure:\n"
                            "1. Daemon is running\n"
                            "2. Port 5000 is accessible\n"
                            "3. Firewall allows port 5000", 
                            "Connection Failed", MB_OK | MB_ICONERROR);
                    }
                }
            }
            else if (LOWORD(wParam) == 2) { // Send data button
                if (g_connected) {
                    sendTestDataPacket();
                    MessageBoxA(g_hWnd, "Test packet sent!\n\nDaemon should show received ESP/AIM data.", 
                        "Packet Sent", MB_OK | MB_ICONINFORMATION);
                } else {
                    MessageBoxA(g_hWnd, "Not connected to daemon!", "Error", MB_OK | MB_ICONEXCLAMATION);
                }
            }
            else if (LOWORD(wParam) == 3) { // Quit button
                g_running = FALSE;
                PostQuitMessage(0);
            }
            break;
            
        case WM_DESTROY:
            if (g_clientSocket != INVALID_SOCKET) closesocket(g_clientSocket);
            WSACleanup();
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProc(hWnd, message, wParam, lParam);
}

// Convert int to hex string
static void intToHexStr(int value, char *hexStr, size_t maxLen) {
    sprintf(hexStr, "%08X", value);
}

// Create a simple encrypted packet
static void createHandshakePacket(uint8_t *packet) {
    esp_packet_t *pkt = (esp_packet_t *)packet;
    pkt->magic = PROTOCOL_MAGIC;
    pkt->type = PKT_TYPE_HANDSHAKE;
    pkt->player_count = 0;
    memset(pkt->players, 0, sizeof(pkt->players));
}

// Create test ESP data packet
static void createESPDataPacket(uint8_t *packet) {
    esp_packet_t *pkt = (esp_packet_t *)packet;
    pkt->magic = PROTOCOL_MAGIC;
    pkt->type = PKT_TYPE_ESP_DATA;
    pkt->player_count = 3;
    
    // Simulate 3 players
    for (int i = 0; i < 3; i++) {
        pkt->players[i].x = 1000 + (i * 500);
        pkt->players[i].y = 800 + (i * 300);
        pkt->players[i].z = 0;
        pkt->players[i].health = 100 - (i * 33);
        pkt->players[i].team = (i % 2 == 0) ? 1 : 2; // Team 1 or 2
        snprintf(pkt->players[i].name, sizeof(pkt->players[i].name), "Player%d", i + 1);
        pkt->players[i].visible = TRUE;
    }
}

// Create test aim data packet
static void createAimDataPacket(uint8_t *packet) {
    aim_packet_t *pkt = (aim_packet_t *)packet;
    pkt->magic = PROTOCOL_MAGIC;
    pkt->type = PKT_TYPE_AIM_DATA;
    pkt->headshot_percent = 85;
    pkt->smoothing_factor = 15;
    pkt->target_x = 1200;
    pkt->target_y = 900;
    pkt->mouse_delta_x = 10;
    pkt->mouse_delta_y = 5;
    memset(pkt->reserved, 0, sizeof(pkt->reserved));
}

// Connect to the daemon
static int connectClient() {
    struct addrinfo hints, *servinfo, *p;
    int rv;
    char sname[NI_MAXHOST], sserv[NI_MAXSERV];
    
    snprintf(sname, sizeof(sname), DAEMON_HOST);
    snprintf(sserv, sizeof(sserv), "%d", DAEMON_PORT);
    
    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    
    if ((rv = getaddrinfo(sname, sserv, &hints, &servinfo)) != 0) {
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(rv));
        return -1;
    }
    
    for(p = servinfo; p != NULL; p = p->ai_next) {
        if ((g_clientSocket = socket(p->ai_family, p->ai_socktype, p->ai_protocol)) == -1) {
            continue;
        }
        
        if (connect(g_clientSocket, p->ai_addr, (int)p->ai_addrlen) == -1) {
            closesocket(g_clientSocket);
            g_clientSocket = INVALID_SOCKET;
            continue;
        }
        
        break;
    }
    
    freeaddrinfo(servinfo);
    
    if (g_clientSocket == INVALID_SOCKET) {
        fprintf(stderr, "Failed to connect to %s:%d\n", DAEMON_HOST, DAEMON_PORT);
        return -1;
    }
    
    printf("Connected to %s:%d\n", DAEMON_HOST, DAEMON_PORT);
    return 0;
}

// Send a test packet
static int sendTestDataPacket() {
    uint8_t packet[1024];
    uint8_t encrypted[1024];
    int encryptedLen;
    
    // Create and send handshake first
    createHandshakePacket(packet);
    encryptedLen = encrypt_packet(&g_aesContext, packet, sizeof(esp_packet_t), encrypted);
    
    send(g_clientSocket, encrypted, encryptedLen, 0);
    printf("Sent handshake\n");
    
    // Small delay
    Sleep(100);
    
    // Send ESP data
    createESPDataPacket(packet);
    encryptedLen = encrypt_packet(&g_aesContext, packet, sizeof(esp_packet_t), encrypted);
    
    send(g_clientSocket, encrypted, encryptedLen, 0);
    printf("Sent ESP data packet (3 players)\n");
    
    // Send AIM data
    createAimDataPacket(packet);
    encryptedLen = encrypt_packet(&g_aesContext, packet, sizeof(aim_packet_t), encrypted);
    
    send(g_clientSocket, encrypted, encryptedLen, 0);
    printf("Sent AIM data packet\n");
    
    return 0;
}

// Handle incoming data
static void handleIncomingData() {
    char recvBuffer[4096];
    char displayBuffer[4096];
    uint8_t *recvPtr = (uint8_t *)recvBuffer;
    int recvLen;
    int totalReceived = 0;
    
    while (g_connected && g_running) {
        recvLen = recv(g_clientSocket, recvPtr, sizeof(recvBuffer), 0);
        
        if (recvLen > 0) {
            totalReceived += recvLen;
            printf("Received %d bytes\n", recvLen);
            
            // Decrypt and display
            // Note: This is a simplified decrypt - in production use proper padding handling
            decrypt_packet(&g_aesContext, recvPtr, recvLen, (uint8_t *)displayBuffer);
            
            displayBuffer[recvLen] = '\0';
            printf("Daemon feedback: %s\n", displayBuffer);
        }
        
        Sleep(100);
    }
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    WORD wVersionRequested;
    WSADATA wsaData;
    int error;
    
    // Initialize window
    WNDCLASSEX wc = { sizeof(WNDCLASSEX), CS_HREDRAW | CS_VREDRAW, WndProc, 0L, 0L,
        GetModuleHandle(NULL), NULL, NULL, NULL, NULL,
        L"Valorant Client", NULL };
    
    RegisterClassEx(&wc);
    g_hWnd = CreateWindowExA(0, wc.lpszClassName, 
        "Valorant Stealth Client",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 300, 200,
        NULL, NULL, wc.hInstance, NULL);
    
    if (g_hWnd == NULL) {
        return -1;
    }
    
    g_hMenu = CreateMenu();
    
    ShowWindow(g_hWnd, nCmdShow);
    UpdateWindow(g_hWnd);
    
    // Initialize encryption
    initEncryption();
    
    // Initialize Winsock
    wVersionRequested = MAKEWORD(2, 2);
    error = WSAStartup(wVersionRequested, &wsaData);
    if (error != 0) {
        fprintf(stderr, "Error at WSAStartup: %d\n", error);
        return -1;
    }
    
    // Main message loop
    MSG msg;
    while (g_running) {
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                break;
            }
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        } else {
            // Keep connection alive
            if (g_connected) {
                Sleep(20);
                // Heartbeat check
                if (g_clientSocket != INVALID_SOCKET) {
                    char ping[64] = {0};
                    sprintf(ping, "PING:%d\n", (int)GetTickCount());
                    send(g_clientSocket, ping, strlen(ping), 0);
                }
            }
        }
    }
    
    return 0;
}
