#include "des.h"
#include "aes128.h"

#ifdef _WIN32
#include <direct.h>
#define MKDIR(dir) _mkdir(dir)
#else
#include <sys/stat.h>
#define MKDIR(dir) mkdir(dir, 0755)
#endif

#define MAX_LEN 4096

static size_t str_len_pure(const char *s) {
    size_t n = 0;
    while (s[n] != '\0' && n < MAX_LEN) n++;
    return n;
}

static int bytes_eq_pure(const uint8_t *a, const uint8_t *b, size_t n) {
    for (size_t i = 0; i < n; i++) {
        if (a[i] != b[i]) return 0;
    }
    return 1;
}

static void print_hex_pure(FILE *out, const uint8_t *buf, size_t n) {
    for (size_t i = 0; i < n; i++) fprintf(out, "%02X", buf[i]);
}

int main(void) {
    MKDIR("results");

    char input[MAX_LEN];
    printf("Nhap chuoi text chieu dai bat ky:\n> ");
    if (!fgets(input, sizeof(input), stdin)) return 1;

    size_t text_len = str_len_pure(input);
    while (text_len > 0 && (input[text_len - 1] == '\n' || input[text_len - 1] == '\r')) {
        input[--text_len] = '\0';
    }

    /* 1. Kiem dinh 1 khoi chuan DES & AES-128 */
    uint64_t des_key      = 0x0F1571C947D9E859ULL;
    uint64_t des_expected = 0xDA02CE3A89ECAC3BULL;
    FILE *f_des = fopen("results/des_trace.txt", "w");
    uint64_t des_ct = des_encrypt_trace(0x02468ACEECA86420ULL, des_key, f_des ? f_des : stdout);
    if (f_des) fclose(f_des);

    uint8_t aes_pt[16]  = {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0x11,0x11};
    uint8_t aes_key[16] = {0};
    uint8_t aes_ct[16]  = {0};
    uint8_t aes_expected[16] = {
        0x44, 0x27, 0x58, 0xDF, 0x6D, 0xDA, 0x9E, 0xDB,
        0x6B, 0xF1, 0x46, 0x8A, 0x17, 0xB9, 0x3F, 0xE5
    };
    FILE *f_aes = fopen("results/aes_trace.txt", "w");
    aes128_encrypt_trace(aes_pt, aes_key, aes_ct, f_aes ? f_aes : stdout);
    if (f_aes) fclose(f_aes);
    int aes_1block_ok = bytes_eq_pure(aes_ct, aes_expected, 16);

    /* 2. Kiem dinh DES-CBC (2 ham ma hoa & giai ma doc lap) */
    uint64_t des_iv = 0x0123456789ABCDEFULL;
    uint8_t des_cbc_ct[MAX_LEN + 16];
    uint8_t des_cbc_rec[MAX_LEN + 16];

    FILE *f_des_cbc = fopen("results/des_cbc_trace.txt", "w");
    if (f_des_cbc) fprintf(f_des_cbc, "VAN BAN GOC (%zu bytes): \"%s\"\n\n", text_len, input);
    size_t des_ct_len  = des_cbc_encrypt((const uint8_t *)input, text_len, des_key, des_iv, des_cbc_ct, f_des_cbc);
    size_t des_rec_len = des_cbc_decrypt(des_cbc_ct, des_ct_len, des_key, des_iv, des_cbc_rec, f_des_cbc);
    if (f_des_cbc) {
        fprintf(f_des_cbc, "\nBan ro khoi phuc: \"%s\"\n", (char *)des_cbc_rec);
        fclose(f_des_cbc);
    }
    int des_cbc_ok = (des_rec_len == text_len) && bytes_eq_pure((const uint8_t *)input, des_cbc_rec, text_len);

    /* 3. Kiem dinh AES-128-CBC (2 ham ma hoa & giai ma doc lap) */
    uint8_t aes_cbc_key[16] = {0x0F,0x15,0x71,0xC9,0x47,0xD9,0xE8,0x59,0x0C,0xB7,0xAD,0xD6,0xAF,0x7F,0x67,0x98};
    uint8_t aes_cbc_iv[16]  = {0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0A,0x0B,0x0C,0x0D,0x0E,0x0F};
    uint8_t aes_cbc_ct[MAX_LEN + 32];
    uint8_t aes_cbc_rec[MAX_LEN + 32];

    FILE *f_aes_cbc = fopen("results/aes_cbc_trace.txt", "w");
    if (f_aes_cbc) fprintf(f_aes_cbc, "VAN BAN GOC (%zu bytes): \"%s\"\n\n", text_len, input);
    size_t aes_ct_len  = aes128_cbc_encrypt((const uint8_t *)input, text_len, aes_cbc_key, aes_cbc_iv, aes_cbc_ct, f_aes_cbc);
    size_t aes_rec_len = aes128_cbc_decrypt(aes_cbc_ct, aes_ct_len, aes_cbc_key, aes_cbc_iv, aes_cbc_rec, f_aes_cbc);
    if (f_aes_cbc) {
        fprintf(f_aes_cbc, "\nBan ro khoi phuc: \"%s\"\n", (char *)aes_cbc_rec);
        fclose(f_aes_cbc);
    }
    int aes_cbc_ok = (aes_rec_len == text_len) && bytes_eq_pure((const uint8_t *)input, aes_cbc_rec, text_len);

    printf("\n=== KET QUA KIEM DINH ===\n");
    printf("1. DES 1 khoi    : %016llX [%s]\n",
           (unsigned long long)des_ct, (des_ct == des_expected) ? "PASS" : "FAIL");
    printf("2. AES 1 khoi    : "); print_hex_pure(stdout, aes_ct, 16);
    printf(" [%s]\n", aes_1block_ok ? "PASS" : "FAIL");
    printf("3. DES-CBC       : [%s] -> results/des_cbc_trace.txt\n", des_cbc_ok ? "PASS" : "FAIL");
    printf("4. AES-128-CBC   : [%s] -> results/aes_cbc_trace.txt\n", aes_cbc_ok ? "PASS" : "FAIL");

    return (des_ct == des_expected && aes_1block_ok && des_cbc_ok && aes_cbc_ok) ? 0 : 1;
}