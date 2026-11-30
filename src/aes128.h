#ifndef AES128_H
#define AES128_H

#include <stdio.h>
#include <stdint.h>
#include <stddef.h>

void aes128_key_expansion(const uint8_t key[16], uint8_t round_keys[11][16], FILE *out);

void aes128_encrypt_trace(const uint8_t plaintext[16], const uint8_t key[16],
                          uint8_t ciphertext[16], FILE *out);

void aes128_decrypt_trace(const uint8_t ciphertext[16], const uint8_t key[16],
                          uint8_t plaintext[16], FILE *out);

size_t aes128_cbc_encrypt(const uint8_t *plaintext, size_t pt_len,
                          const uint8_t key[16], const uint8_t iv[16],
                          uint8_t *ciphertext, FILE *out);

size_t aes128_cbc_decrypt(const uint8_t *ciphertext, size_t ct_len,
                          const uint8_t key[16], const uint8_t iv[16],
                          uint8_t *plaintext, FILE *out);

#endif /* AES128_H */