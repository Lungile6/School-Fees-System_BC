#ifndef SHA256_IMPL_H
#define SHA256_IMPL_H

/**
 * SHA-256 hash (OpenSSL). Fills output_hash with 64-char hex + null.
 * Link with -lcrypto.
 */
void generate_sha256(const char *input, char *output_hash);

#endif
