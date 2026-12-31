#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>
#include <stddef.h>

// Protocol Magic for handshake
#define PROTOCOL_MAGIC 0x56414C4F  // "VALO"

// Packet Types
#define PKT_TYPE_HANDSHAKE 0
#define PKT_TYPE_ESP_DATA 1
#define PKT_TYPE_AIM_DATA 2
#define PKT_TYPE_SKIN_UNLOCK 3
#define PKT_TYPE_SYSTEM_CMD 4
#define PKT_TYPE_FEEDBACK 5

// ESP Data Structure
typedef struct {
    uint32_t magic;
    uint8_t type;
    uint8_t player_count;
    uint8_t reserved[2];
    struct {
        int32_t x, y, z;
        int32_t health;
        int32_t team;
        char name[32];
        uint8_t visible;
        uint8_t reserved[3];
    } players[16];
} esp_packet_t;

// Aim Data Structure
typedef struct {
    uint32_t magic;
    uint8_t type;
    uint8_t headshot_percent;
    uint8_t smoothing_factor;
    int32_t target_x, target_y;
    int32_t mouse_delta_x, mouse_delta_y;
    uint8_t reserved[4];
} aim_packet_t;

// Skin Unlock Data
typedef struct {
    uint32_t magic;
    uint8_t type;
    uint32_t skin_id;
    uint8_t unlock_all;
    uint8_t reserved[3];
    char skin_name[64];
} skin_packet_t;

// System Command Data
typedef struct {
    uint32_t magic;
    uint8_t type;
    uint8_t command;  // 0=FPS Boost, 1=Mouse Config, 2=Shield Toggle
    uint8_t reserved[3];
    uint32_t value;
} system_packet_t;

// Feedback Data
typedef struct {
    uint32_t magic;
    uint8_t type;
    int32_t fps;
    int32_t latency;
    uint8_t reserved[4];
} feedback_packet_t;

// Encryption (AES-256)
typedef struct {
    uint8_t key[32];
    uint8_t iv[16];
} aes_context_t;

#endif // PROTOCOL_H
