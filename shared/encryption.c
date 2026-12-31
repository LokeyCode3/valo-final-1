#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <openssl/evp.h>
#include "protocol.h"

// AES-256 Encryption/Decryption
// Uses EVP interface for cross-platform compatibility

int aes_encrypt(const uint8_t *key, const uint8_t *iv, const uint8_t *plaintext, size_t plaintext_len, uint8_t *ciphertext) {
    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    if (!ctx) return -1;
    
    if (EVP_EncryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key, iv) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return -1;
    }
    
    size_t outlen;
    if (EVP_EncryptUpdate(ctx, ciphertext, &outlen, plaintext, plaintext_len) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return -1;
    }
    
    ciphertext[outlen - 1] = 0; // Null terminate
    size_t total_len = outlen;
    
    if (EVP_EncryptFinal_ex(ctx, ciphertext + &total_len, &outlen) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return -1;
    }
    
    EVP_CIPHER_CTX_free(ctx);
    return total_len;
}

int aes_decrypt(const uint8_t *key, const uint8_t *iv, const uint8_t *ciphertext, size_t ciphertext_len, uint8_t *plaintext) {
    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    if (!ctx) return -1;
    
    if (EVP_DecryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key, iv) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return -1;
    }
    
    size_t outlen;
    if (EVP_DecryptUpdate(ctx, plaintext, &outlen, ciphertext, ciphertext_len) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return -1;
    }
    
    plaintext[outlen - 1] = 0;
    size_t total_len = outlen;
    
    if (EVP_DecryptFinal_ex(ctx, plaintext + &total_len, &outlen) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return -1;
    }
    
    EVP_CIPHER_CTX_free(ctx);
    return total_len;
}

// Initialize AES context with key and IV
void aes_init(aes_context_t *ctx, const char *key_str, const char *iv_str) {
    // Convert hex strings to binary
    memset(ctx->key, 0, sizeof(ctx->key));
    memset(ctx->iv, 0, sizeof(ctx->iv));
    
    // Simple hex to binary conversion (256-bit key = 64 hex chars)
    for (int i = 0; i < 64 && key_str[i] != '\0'; i++) {
        int nibble = 0;
        if (key_str[i] >= '0' && key_str[i] <= '9') nibble = key_str[i] - '0';
        else if (key_str[i] >= 'a' && key_str[i] <= 'f') nibble = key_str[i] - 'a' + 10;
        else if (key_str[i] >= 'A' && key_str[i] <= 'F') nibble = key_str[i] - 'A' + 10;
        ctx->key[i / 2] = (ctx->key[i / 2] << 4) | (nibble >> 4);
        ctx->key[i / 2 + 1] = (ctx->key[i / 2 + 1] | (nibble & 0xF));
    }
    
    // 128-bit IV = 32 hex chars
    for (int i = 0; i < 32 && iv_str[i] != '\0'; i++) {
        int nibble = 0;
        if (iv_str[i] >= '0' && iv_str[i] <= '9') nibble = iv_str[i] - '0';
        else if (iv_str[i] >= 'a' && iv_str[i] <= 'f') nibble = iv_str[i] - 'a' + 10;
        else if (iv_str[i] >= 'A' && iv_str[i] <= 'F') nibble = iv_str[i] - 'A' + 10;
        ctx->iv[i / 2] = (ctx->iv[i / 2] << 4) | (nibble >> 4);
        ctx->iv[i / 2 + 1] = (ctx->iv[i / 2 + 1] | (nibble & 0xF));
    }
}

// Encrypt a packet
int encrypt_packet(const aes_context_t *ctx, const uint8_t *packet, size_t packet_len, uint8_t *encrypted) {
    uint8_t padded[4096];
    size_t padded_len = packet_len + EVP_CIPHER_block_size(EVP_aes_256_cbc()) - 1;
    
    // PKCS7 padding
    int pad = EVP_CIPHER_block_size(EVP_aes_256_cbc()) - (packet_len % EVP_CIPHER_block_size(EVP_aes_256_cbc()));
    for (int i = 0; i < pad; i++) padded[padded_len - pad + i] = pad;
    
    return aes_encrypt(ctx->key, ctx->iv, padded, padded_len, encrypted);
}

// Decrypt a packet
int decrypt_packet(const aes_context_t *ctx, const uint8_t *encrypted, size_t encrypted_len, uint8_t *decrypted) {
    return aes_decrypt(ctx->key, ctx->iv, encrypted, encrypted_len, decrypted);
}
