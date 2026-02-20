#include "sha256_impl.h"
#include <openssl/evp.h>
#include <string.h>
#include <stdio.h>

#define SHA256_LEN 32

/**
 * Real SHA-256 (OpenSSL EVP). Produces 64-char hex + null. Link with -lcrypto.
 */
void generate_sha256(const char *input, char *output_hash) {
    unsigned char digest[SHA256_LEN];
    size_t dlen = 0;

    if (!EVP_Q_digest(NULL, "SHA256", NULL, (const void *)input, strlen(input), digest, &dlen)) {
        output_hash[0] = '\0';
        return;
    }
    for (int i = 0; i < (int)dlen; i++)
        sprintf(output_hash + (i * 2), "%02x", digest[i]);
    output_hash[64] = '\0';
}
