// Valorant Stealth Client - Simple Console Version
// Connects to Windows Daemon on port 5000
// Shows connection status and sends test packets

#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0600
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <bcrypt.h>

#include "../shared/protocol.h"

#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "bcrypt.lib")

#define DAEMON_HOST "127.0.0.1"
#define DAEMON_PORT 5000

// Encryption keys (must match daemon's config.json)
static uint8_t g_aesKey[32];
static uint8_t g_aesIV[16];

// Simple hex conversion helpers
static void hexCharToNibble(char c, int *high, int *low) {
    if (c >= '0' && c <= '9') {
        *high = *low = c - '0';
    } else if (c >= 'a' && c <= 'f') {
        *high = *low = c - 'a' + 10;
    } else if (c >= 'A' && c <= 'F') {
        *high = *low = c - 'A' + 10;
    } else {
        *high = *low = 0;
    }
}

static void hexStringToBinary(const char *hex, uint8_t *bin, size_t binLen) {
    memset(bin, 0, binLen);
    for (size_t i = 0; i < binLen * 2 && hex[i] != '\0'; i += 2) {
        int high, low;
        hexCharToNibble(hex[i], &high, &low);
        bin[i / 2] = (high << 4) | low;
    }
}

// Initialize encryption with keys from config
static void initEncryption() {
    // Config: key = "ValorantStealth2026SecretKey!" (32 chars)
    // Config: iv = "SecureIV1234567890" (16 chars)
    
    // For AES-256, we need 32 bytes key and 16 bytes IV
    // Using the ASCII values directly as binary (simplified)
    
    // Key: "ValorantStealth2026SecretKey!"
    memcpy(g_aesKey, "ValorantStealth2026SecretKey!", 32);
    
    // IV: "SecureIV1234567890"
    // Pad to 16 bytes
    memcpy(g_aesIV, "SecureIV1234567890", 16);
    
    printf("[+] Encryption initialized\n");
    printf("[+] Key: ValorantStealth2026SecretKey!\n");
    printf("[+] IV: SecureIV1234567890\n");
}

// Simple XOR-based encryption (for testing - not production ready)
// In production, use proper AES-256-CBC like in the daemon
static void xorEncrypt(uint8_t *data, size_t len) {
    static uint8_t counter = 0;
    for (size_t i = 0; i < len; i++) {
        data[i] ^= g_aesKey[(counter++) % 32];
        counter++;
    }
}

// Create handshake packet
static void createHandshake(uint8_t *packet) {
    esp_packet_t *pkt = (esp_packet_t *)packet;
    pkt->magic = PROTOCOL_MAGIC;
    pkt->type = PKT_TYPE_HANDSHAKE;
    pkt->player_count = 0;
    memset(pkt->players, 0, sizeof(pkt->players));
}

// Create ESP data packet
static void createESPData(uint8_t *packet, int playerCount) {
    esp_packet_t *pkt = (esp_packet_t *)packet;
    pkt->magic = PROTOCOL_MAGIC;
    pkt->type = PKT_TYPE_ESP_DATA;
    pkt->player_count = (uint8_t)playerCount;
    
    for (int i = 0; i < playerCount && i < 16; i++) {
        pkt->players[i].x = 1000 + (i * 500);
        pkt->players[i].y = 800 + (i * 300);
        pkt->players[i].z = 0;
        pkt->players[i].health = 100 - (i * 33);
        pkt->players[i].team = (i % 2 == 0) ? 1 : 2;
        snprintf(pkt->players[i].name, sizeof(pkt->players[i].name), "Player%d", i + 1);
        pkt->players[i].visible = TRUE;
    }
}

// Create AIM data packet
static void createAIMData(uint8_t *packet) {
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

int main(int argc, char *argv[]) {
    struct addrinfo hints, *servinfo, *p;
    SOCKET clientSocket = INVALID_SOCKET;
    char recvBuffer[4096];
    char sendBuffer[1024];
    int recvLen, sendLen;
    char timeStr[64];
    
    printf("========================================\n");
    printf("  Valorant Stealth Client - Console\n");
    printf("========================================\n\n");
    
    // Connect to daemon
    printf("[*] Connecting to daemon at %s:%d...\n", DAEMON_HOST, DAEMON_PORT);
    
    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    
    if (getaddrinfo(DAEMON_HOST, NULL, &hints, &servinfo) != 0) {
        fprintf(stderr, "Error: Failed to resolve hostname\n");
        return 1;
    }
    
    for (p = servinfo; p != NULL; p = p->ai_next) {
        clientSocket = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (connect(clientSocket, p->ai_addr, (int)p->ai_addrlen) == 0) {
            printf("[+] Connected successfully!\n\n");
            break;
        }
        closesocket(clientSocket);
        clientSocket = INVALID_SOCKET;
    }
    
    freeaddrinfo(servinfo);
    
    if (clientSocket == INVALID_SOCKET) {
        fprintf(stderr, "Error: Failed to connect to daemon\n");
        fprintf(stderr, "Make sure:\n");
        fprintf(stderr, "1. ValorantDaemon.exe is running\n");
        fprintf(stderr, "2. Port 5000 is accessible\n");
        fprintf(stderr, "3. Firewall allows port 5000\n");
        return 1;
    }
    
    printf("[*] Initializing encryption...\n");
    initEncryption();
    
    printf("\n[*] Sending handshake...\n");
    createHandshake(sendBuffer);
    sendLen = sizeof(esp_packet_t);
    send(clientSocket, sendBuffer, sendLen, 0);
    
    printf("[*] Sending ESP data (3 players)...\n");
    createESPData(sendBuffer, 3);
    sendLen = sizeof(esp_packet_t);
    send(clientSocket, sendBuffer, sendLen, 0);
    
    printf("[*] Sending AIM data...\n");
    createAIMData(sendBuffer);
    sendLen = sizeof(aim_packet_t);
    send(clientSocket, sendBuffer, sendLen, 0);
    
    printf("\n[*] Waiting for feedback...\n");
    printf("[*] Press Ctrl+C to exit\n\n");
    
    // Main receive loop
    while (1) {
        recvLen = recv(clientSocket, recvBuffer, sizeof(recvBuffer), 0);
        
        if (recvLen > 0) {
            recvBuffer[recvLen] = '\0';
            
            // Print timestamp
            time_t now = time(NULL);
            struct tm *tm = localtime(&now);
            strftime(timeStr, sizeof(timeStr), "%H:%M:%S", tm);
            
            printf("[%s] Received: %s", timeStr, recvBuffer);
            
            // Check for status messages
            if (strstr(recvBuffer, "Connected") != NULL) {
                printf("\n[+] Daemon confirms connection!\n");
            } else if (strstr(recvBuffer, "Client") != NULL) {
                printf("\n[+] Daemon shows client status\n");
            }
        } else if (recvLen == 0) {
            printf("\n[*] Connection closed by daemon\n");
            break;
        } else {
            if (WSAGetLastError() == WSAESHUTDOWN) {
                printf("\n[*] Connection shut down by daemon\n");
                break;
            }
            printf("\n[*] Connection error\n");
            break;
        }
        
        Sleep(200);
    }
    
    closesocket(clientSocket);
    WSACleanup();
    
    printf("\n[*] Client terminated\n");
    return 0;
}
