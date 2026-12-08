/*
 * SPDX-License-Identifier: Apache-2.0
 * SF32LB57X Hardware HASH_ACC SHA-1 ALT context
 */
#ifndef MBEDTLS_SHA1_ALT_H
#define MBEDTLS_SHA1_ALT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct mbedtls_sha1_context
{
    uint64_t total_bytes;
    uint32_t state[5];
    uint8_t  buffer[64];
    uint8_t  buffered;
    uint8_t  has_state;
} mbedtls_sha1_context;

#ifdef __cplusplus
}
#endif

#endif /* MBEDTLS_SHA1_ALT_H */
