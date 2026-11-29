#ifndef DES_H
#define DES_H

#include <stdio.h>
#include <stdint.h>
#include <stddef.h>

void des_key_schedule(uint64_t key, uint64_t subkeys[16], FILE *out);

uint64_t des_encrypt_trace(uint64_t plaintext, uint64_t key, FILE *out);
uint64_t des_decrypt_trace(uint64_t ciphertext, uint64_t key, FILE *out);

size_t des_cbc_encrypt(const uint8_t *plaintext, size_t pt_len,
                       uint64_t key, uint64_t iv,
                       uint8_t *ciphertext, FILE *out);

size_t des_cbc_decrypt(const uint8_t *ciphertext, size_t ct_len,
                       uint64_t key, uint64_t iv,
                       uint8_t *plaintext, FILE *out);

#endif /* DES_H */