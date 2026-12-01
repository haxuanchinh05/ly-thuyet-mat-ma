#include "aes128.h"

static const uint8_t SBOX[256] = {
    0x63,0x7c,0x77,0x7b,0xf2,0x6b,0x6f,0xc5,0x30,0x01,0x67,0x2b,0xfe,0xd7,0xab,0x76,
    0xca,0x82,0xc9,0x7d,0xfa,0x59,0x47,0xf0,0xad,0xd4,0xa2,0xaf,0x9c,0xa4,0x72,0xc0,
    0xb7,0xfd,0x93,0x26,0x36,0x3f,0xf7,0xcc,0x34,0xa5,0xe5,0xf1,0x71,0xd8,0x31,0x15,
    0x04,0xc7,0x23,0xc3,0x18,0x96,0x05,0x9a,0x07,0x12,0x80,0xe2,0xeb,0x27,0xb2,0x75,
    0x09,0x83,0x2c,0x1a,0x1b,0x6e,0x5a,0xa0,0x52,0x3b,0xd6,0xb3,0x29,0xe3,0x2f,0x84,
    0x53,0xd1,0x00,0xed,0x20,0xfc,0xb1,0x5b,0x6a,0xcb,0xbe,0x39,0x4a,0x4c,0x58,0xcf,
    0xd0,0xef,0xaa,0xfb,0x43,0x4d,0x33,0x85,0x45,0xf9,0x02,0x7f,0x50,0x3c,0x9f,0xa8,
    0x51,0xa3,0x40,0x8f,0x92,0x9d,0x38,0xf5,0xbc,0xb6,0xda,0x21,0x10,0xff,0xf3,0xd2,
    0xcd,0x0c,0x13,0xec,0x5f,0x97,0x44,0x17,0xc4,0xa7,0x7e,0x3d,0x64,0x5d,0x19,0x73,
    0x60,0x81,0x4f,0xdc,0x22,0x2a,0x90,0x88,0x46,0xee,0xb8,0x14,0xde,0x5e,0x0b,0xdb,
    0xe0,0x32,0x3a,0x0a,0x49,0x06,0x24,0x5c,0xc2,0xd3,0xac,0x62,0x91,0x95,0xe4,0x79,
    0xe7,0xc8,0x37,0x6d,0x8d,0xd5,0x4e,0xa9,0x6c,0x56,0xf4,0xea,0x65,0x7a,0xae,0x08,
    0xba,0x78,0x25,0x2e,0x1c,0xa6,0xb4,0xc6,0xe8,0xdd,0x74,0x1f,0x4b,0xbd,0x8b,0x8a,
    0x70,0x3e,0xb5,0x66,0x48,0x03,0xf6,0x0e,0x61,0x35,0x57,0xb9,0x86,0xc1,0x1d,0x9e,
    0xe1,0xf8,0x98,0x11,0x69,0xd9,0x8e,0x94,0x9b,0x1e,0x87,0xe9,0xce,0x55,0x28,0xdf,
    0x8c,0xa1,0x89,0x0d,0xbf,0xe6,0x42,0x68,0x41,0x99,0x2d,0x0f,0xb0,0x54,0xbb,0x16
};

static const uint8_t RCON[10] = {
    0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x1b, 0x36
};

/* Thay the memcpy de khong can <string.h> */
static void copy_bytes(uint8_t *dst, const uint8_t *src, int len) {
    for (int i = 0; i < len; i++) dst[i] = src[i];
}

static uint8_t xtime(uint8_t x) {
    return (uint8_t)((x << 1) ^ ((x & 0x80U) ? 0x1BU : 0x00U));
}

/* In trang thai dang chuoi Hex 16 byte va ma tran State 4x4 theo cot */
static void print_state(FILE *out, const char *label, const uint8_t s[16]) {
    if (!out) return;
    fprintf(out, "  %-18s: ", label);
    for (int i = 0; i < 16; i++) {
        fprintf(out, "%02X", s[i]);
    }
    fprintf(out, "\n");
    for (int row = 0; row < 4; row++) {
        fprintf(out, "      [ %02X %02X %02X %02X ]\n",
                s[row], s[4 + row], s[8 + row], s[12 + row]);
    }
}

void aes128_key_expansion(const uint8_t key[16], uint8_t round_keys[11][16], FILE *out) {
    uint8_t w[44][4];
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            w[i][j] = key[4 * i + j];
        }
    }

    for (int i = 4; i < 44; i++) {
        uint8_t temp[4];
        copy_bytes(temp, w[i - 1], 4);
        if (i % 4 == 0) {
            uint8_t t = temp[0];
            temp[0] = SBOX[temp[1]] ^ RCON[i / 4 - 1];
            temp[1] = SBOX[temp[2]];
            temp[2] = SBOX[temp[3]];
            temp[3] = SBOX[t];
        }
        for (int j = 0; j < 4; j++) {
            w[i][j] = w[i - 4][j] ^ temp[j];
        }
    }

    for (int r = 0; r < 11; r++) {
        if (out) fprintf(out, "  RoundKey[%2d] (w%-2d..w%-2d): ", r, 4 * r, 4 * r + 3);
        for (int c = 0; c < 4; c++) {
            for (int row = 0; row < 4; row++) {
                round_keys[r][4 * c + row] = w[4 * r + c][row];
                if (out) fprintf(out, "%02X", w[4 * r + c][row]);
            }
            if (out && c < 3) fprintf(out, " ");
        }
        if (out) fprintf(out, "\n");
    }
}

static void sub_bytes(uint8_t state[16]) {
    for (int i = 0; i < 16; i++) state[i] = SBOX[state[i]];
}

static void shift_rows(uint8_t s[16]) {
    uint8_t t;
    t = s[1]; s[1] = s[5]; s[5] = s[9]; s[9] = s[13]; s[13] = t;
    t = s[2]; s[2] = s[10]; s[10] = t;
    t = s[6]; s[6] = s[14]; s[14] = t;
    t = s[15]; s[15] = s[11]; s[11] = s[7]; s[7] = s[3]; s[3] = t;
}

static void mix_columns(uint8_t s[16]) {
    for (int c = 0; c < 4; c++) {
        uint8_t *a = &s[4 * c];
        uint8_t t = a[0] ^ a[1] ^ a[2] ^ a[3];
        uint8_t u = a[0];
        a[0] ^= t ^ xtime(a[0] ^ a[1]);
        a[1] ^= t ^ xtime(a[1] ^ a[2]);
        a[2] ^= t ^ xtime(a[2] ^ a[3]);
        a[3] ^= t ^ xtime(a[3] ^ u);
    }
}

static void add_round_key(uint8_t state[16], const uint8_t rk[16]) {
    for (int i = 0; i < 16; i++) state[i] ^= rk[i];
}

void aes128_encrypt_trace(const uint8_t plaintext[16], const uint8_t key[16],
                          uint8_t ciphertext[16], FILE *out) {
    uint8_t round_keys[11][16];
    uint8_t state[16];
    copy_bytes(state, plaintext, 16);

    fprintf(out, "KIEM DINH CHI TIET TRANG THAI AES-128 (MA TRAN STATE 4x4)\n");
    print_state(out, "Plaintext (P)", plaintext);
    print_state(out, "Key (K)", key);

    fprintf(out, "\nGIAI DOAN 1: MO RONG KHOA (KEY EXPANSION w0..w43)\n");
    aes128_key_expansion(key, round_keys, out);

    fprintf(out, "\nGIAI DOAN 2: VONG KHOI TAO (ROUND 0)\n");
    add_round_key(state, round_keys[0]);
    print_state(out, "After AddRoundKey0", state);

    fprintf(out, "\nGIAI DOAN 3: 10 VONG BIEN DOI CHINH\n");
    for (int r = 1; r <= 10; r++) {
        fprintf(out, "\n[Vong %2d]\n", r);
        sub_bytes(state);
        print_state(out, "After SubBytes", state);

        shift_rows(state);
        print_state(out, "After ShiftRows", state);

        if (r < 10) {
            mix_columns(state);
            print_state(out, "After MixColumns", state);
        }

        add_round_key(state, round_keys[r]);
        print_state(out, "After AddRoundKey", state);
    }

    copy_bytes(ciphertext, state, 16);
    fprintf(out, "\nGIAI DOAN 4: KET QUA BAN MA CUOI CUNG\n");
    print_state(out, "Ciphertext (C)", ciphertext);
}

/* =========================================================================
 * PHAN BO SUNG: GIAI MA NGUOC & CHE DO CBC CHO CHUOI CHIEU DAI BAT KY
 * ========================================================================= */

static const uint8_t INV_SBOX[256] = {
    0x52,0x09,0x6a,0xd5,0x30,0x36,0xa5,0x38,0xbf,0x40,0xa3,0x9e,0x81,0xf3,0xd7,0xfb,
    0x7c,0xe3,0x39,0x82,0x9b,0x2f,0xff,0x87,0x34,0x8e,0x43,0x44,0xc4,0xde,0xe9,0xcb,
    0x54,0x7b,0x94,0x32,0xa6,0xc2,0x23,0x3d,0xee,0x4c,0x95,0x0b,0x42,0xfa,0xc3,0x4e,
    0x08,0x2e,0xa1,0x66,0x28,0xd9,0x24,0xb2,0x76,0x5b,0xa2,0x49,0x6d,0x8b,0xd1,0x25,
    0x72,0xf8,0xf6,0x64,0x86,0x68,0x98,0x16,0xd4,0xa4,0x5c,0xcc,0x5d,0x65,0xb6,0x92,
    0x6c,0x70,0x48,0x50,0xfd,0xed,0xb9,0xda,0x5e,0x15,0x46,0x57,0xa7,0x8d,0x9d,0x84,
    0x90,0xd8,0xab,0x00,0x8c,0xbc,0xd3,0x0a,0xf7,0xe4,0x58,0x05,0xb8,0xb3,0x45,0x06,
    0xd0,0x2c,0x1e,0x8f,0xca,0x3f,0x0f,0x02,0xc1,0xaf,0xbd,0x03,0x01,0x13,0x8a,0x6b,
    0x3a,0x91,0x11,0x41,0x4f,0x67,0xdc,0xea,0x97,0xf2,0xcf,0xce,0xf0,0xb4,0xe6,0x73,
    0x96,0xac,0x74,0x22,0xe7,0xad,0x35,0x85,0xe2,0xf9,0x37,0xe8,0x1c,0x75,0xdf,0x6e,
    0x47,0xf1,0x1a,0x71,0x1d,0x29,0xc5,0x89,0x6f,0xb7,0x62,0x0e,0xaa,0x18,0xbe,0x1b,
    0xfc,0x56,0x3e,0x4b,0xc6,0xd2,0x79,0x20,0x9a,0xdb,0xc0,0xfe,0x78,0xcd,0x5a,0xf4,
    0x1f,0xdd,0xa8,0x33,0x88,0x07,0xc7,0x31,0xb1,0x12,0x10,0x59,0x27,0x80,0xec,0x5f,
    0x60,0x51,0x7f,0xa9,0x19,0xb5,0x4a,0x0d,0x2d,0xe5,0x7a,0x9f,0x93,0xc9,0x9c,0xef,
    0xa0,0xe0,0x3b,0x4d,0xae,0x2a,0xf5,0xb0,0xc8,0xeb,0xbb,0x3c,0x83,0x53,0x99,0x61,
    0x17,0x2b,0x04,0x7e,0xba,0x77,0xd6,0x26,0xe1,0x69,0x14,0x63,0x55,0x21,0x0c,0x7d
};

static void inv_sub_bytes(uint8_t state[16]) {
    for (int i = 0; i < 16; i++) state[i] = INV_SBOX[state[i]];
}

static void inv_shift_rows(uint8_t s[16]) {
    uint8_t t;
    t = s[13]; s[13] = s[9];  s[9]  = s[5];  s[5]  = s[1];  s[1]  = t;
    t = s[2];  s[2]  = s[10]; s[10] = t;
    t = s[6];  s[6]  = s[14]; s[14] = t;
    t = s[3];  s[3]  = s[7];  s[7]  = s[11]; s[11] = s[15]; s[15] = t;
}

static void inv_mix_columns(uint8_t s[16]) {
    for (int c = 0; c < 4; c++) {
        uint8_t a0 = s[4 * c + 0], a1 = s[4 * c + 1];
        uint8_t a2 = s[4 * c + 2], a3 = s[4 * c + 3];

        uint8_t a0_2 = xtime(a0), a0_4 = xtime(a0_2), a0_8 = xtime(a0_4);
        uint8_t a1_2 = xtime(a1), a1_4 = xtime(a1_2), a1_8 = xtime(a1_4);
        uint8_t a2_2 = xtime(a2), a2_4 = xtime(a2_2), a2_8 = xtime(a2_4);
        uint8_t a3_2 = xtime(a3), a3_4 = xtime(a3_2), a3_8 = xtime(a3_4);

        s[4 * c + 0] = (a0_8 ^ a0_4 ^ a0_2) ^ (a1_8 ^ a1_2 ^ a1) ^ (a2_8 ^ a2_4 ^ a2) ^ (a3_8 ^ a3);
        s[4 * c + 1] = (a0_8 ^ a0) ^ (a1_8 ^ a1_4 ^ a1_2) ^ (a2_8 ^ a2_2 ^ a2) ^ (a3_8 ^ a3_4 ^ a3);
        s[4 * c + 2] = (a0_8 ^ a0_4 ^ a0) ^ (a1_8 ^ a1) ^ (a2_8 ^ a2_4 ^ a2_2) ^ (a3_8 ^ a3_2 ^ a3);
        s[4 * c + 3] = (a0_8 ^ a0_2 ^ a0) ^ (a1_8 ^ a1_4 ^ a1) ^ (a2_8 ^ a2) ^ (a3_8 ^ a3_4 ^ a3_2);
    }
}

size_t aes128_cbc_encrypt(const uint8_t *plaintext, size_t pt_len,
                          const uint8_t key[16], const uint8_t iv[16],
                          uint8_t *ciphertext, FILE *out) {
    size_t full_blocks = pt_len / 16;
    size_t rem = pt_len % 16;
    uint8_t pad_len = (uint8_t)(16 - rem);
    size_t num_blocks = full_blocks + 1;

    uint8_t round_keys[11][16];
    if (out) {
        fprintf(out, "=== AES-128-CBC ENCRYPT (%zu bytes -> %zu khoi, dem PKCS#7 +%u bytes) ===\n",
                pt_len, num_blocks, (unsigned int)pad_len);
        print_state(out, "Key (K)", key);
        print_state(out, "Vector IV", iv);
        fprintf(out, "\nGIAI DOAN 1: MO RONG KHOA\n");
    }
    aes128_key_expansion(key, round_keys, out);

    const uint8_t *prev = iv;
    for (size_t b = 0; b < num_blocks; b++) {
        uint8_t state[16];
        for (size_t i = 0; i < 16; i++) {
            uint8_t p_byte = (b * 16 + i < pt_len) ? plaintext[b * 16 + i] : pad_len;
            state[i] = p_byte ^ prev[i];
        }

        if (out) {
            fprintf(out, "\n--- [ENCRYPT - KHOI %zu/%zu] ---\n", b + 1, num_blocks);
            print_state(out, "P[i] XOR Vector", state);
        }

        add_round_key(state, round_keys[0]);
        for (int r = 1; r <= 10; r++) {
            sub_bytes(state);
            shift_rows(state);
            if (r < 10) mix_columns(state);
            add_round_key(state, round_keys[r]);
            if (out) {
                char label[24];
                snprintf(label, sizeof(label), "Round %2d", r);
                print_state(out, label, state);
            }
        }

        copy_bytes(ciphertext + b * 16, state, 16);
        prev = ciphertext + b * 16;
    }
    return num_blocks * 16;
}

size_t aes128_cbc_decrypt(const uint8_t *ciphertext, size_t ct_len,
                          const uint8_t key[16], const uint8_t iv[16],
                          uint8_t *plaintext, FILE *out) {
    if (ct_len == 0 || (ct_len % 16) != 0) return 0;
    size_t num_blocks = ct_len / 16;

    uint8_t round_keys[11][16];
    aes128_key_expansion(key, round_keys, NULL);

    if (out) {
        fprintf(out, "\n=== AES-128-CBC DECRYPT (%zu khoi, InvCipher) ===\n", num_blocks);
        print_state(out, "Key (K)", key);
        print_state(out, "Vector IV", iv);
    }

    const uint8_t *prev = iv;
    for (size_t b = 0; b < num_blocks; b++) {
        uint8_t state[16];
        copy_bytes(state, ciphertext + b * 16, 16);

        if (out) {
            fprintf(out, "\n--- [DECRYPT - KHOI %zu/%zu] ---\n", b + 1, num_blocks);
            print_state(out, "Ciphertext C[i]", state);
        }

        add_round_key(state, round_keys[10]);
        for (int r = 9; r >= 0; r--) {
            inv_shift_rows(state);
            inv_sub_bytes(state);
            add_round_key(state, round_keys[r]);
            if (r > 0) inv_mix_columns(state);
            if (out) {
                char label[24];
                snprintf(label, sizeof(label), "InvRound %2d", 10 - r);
                print_state(out, label, state);
            }
        }

        for (int i = 0; i < 16; i++) {
            plaintext[b * 16 + i] = state[i] ^ prev[i];
        }
        if (out) print_state(out, "=> P[i] (padded)", plaintext + b * 16);
        prev = ciphertext + b * 16;
    }

    uint8_t pad_val = plaintext[ct_len - 1];
    if (pad_val == 0 || pad_val > 16) return 0;
    for (size_t i = 0; i < pad_val; i++) {
        if (plaintext[ct_len - 1 - i] != pad_val) return 0;
    }

    size_t orig_len = ct_len - pad_val;
    plaintext[orig_len] = '\0';
    return orig_len;
}