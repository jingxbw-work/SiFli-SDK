/*
 * SPDX-License-Identifier: Apache-2.0
 * SF32LB57X Hardware HASH_ACC SHA-224/SHA-256 ALT context
 */
#ifndef MBEDTLS_SHA256_ALT_H
#define MBEDTLS_SHA256_ALT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct mbedtls_sha256_context
{
    uint64_t total_bytes;
    uint32_t state[8];
    uint8_t  buffer[64];
    uint8_t  buffered;
    uint8_t  has_state;
    uint8_t  is224;
} mbedtls_sha256_context;

#ifdef __cplusplus
}
#endif

#endif /* MBEDTLS_SHA256_ALT_H */
