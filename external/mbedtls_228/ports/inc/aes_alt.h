/*
 * SPDX-License-Identifier: Apache-2.0
 * SF32LB57X Hardware AES_ACC ALT context
 */
#ifndef MBEDTLS_AES_ALT_H
#define MBEDTLS_AES_ALT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct mbedtls_aes_context
{
    uint32_t key[8];
    uint8_t  key_size;
} mbedtls_aes_context;

#if defined(MBEDTLS_CIPHER_MODE_XTS)
typedef struct mbedtls_aes_xts_context
{
    mbedtls_aes_context crypt;
    mbedtls_aes_context tweak;
} mbedtls_aes_xts_context;
#endif

#ifdef __cplusplus
}
#endif

#endif /* MBEDTLS_AES_ALT_H */
