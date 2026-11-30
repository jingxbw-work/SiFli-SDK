/*
 * SPDX-License-Identifier: Apache-2.0
 * SF32LB57X Hardware AES_ACC implementation for mbedTLS
 */
#if !defined(MBEDTLS_CONFIG_FILE)
#include "mbedtls/config.h"
#else
#include MBEDTLS_CONFIG_FILE
#endif

#if defined(MBEDTLS_AES_C) && defined(MBEDTLS_AES_ALT)

#include "mbedtls/aes.h"
#include "mbedtls/platform_util.h"

#include <string.h>
#include <rtthread.h>
#include "bf0_hal.h"
#include "drv_aes.h"

/* Aligned non-cacheable L1 SRAM bounce buffers for small/unaligned/ITCM I/O. */
static uint8_t s_aes_in_buf[512] __attribute__((aligned(32)));
static uint8_t s_aes_out_buf[512] __attribute__((aligned(32)));

static inline int aes_in_direct_ok(const uint8_t *p)
{
    uint32_t addr = (uint32_t)(uintptr_t)p;
    if ((addr & 3U) != 0U)
        return 0;
    if (HPSYS_RAM_IN_ITCM(addr))
        return 0;
    if (!HCPU_IS_SRAM_ADDR(addr) && !IS_DCACHED_RAM(addr))
        return 0;
    return 1;
}

static inline int aes_out_direct_ok(const uint8_t *p, size_t len)
{
    uint32_t addr = (uint32_t)(uintptr_t)p;
    if ((addr & 3U) != 0U)
        return 0;
    if (HPSYS_RAM_IN_ITCM(addr))
        return 0;
    if (!HCPU_IS_SRAM_ADDR(addr) && !IS_DCACHED_RAM(addr))
        return 0;
    /* In Write-Back PSRAM, only DMA directly into 32B cacheline-aligned regions
     * so D-Cache invalidation never discards adjacent dirty variables. */
    if (IS_DCACHED_RAM(addr))
    {
        if ((addr & 31U) != 0U || (len & 31U) != 0U)
            return 0;
    }
    return 1;
}

static void ctr_add_be128(unsigned char counter[16], uint64_t blocks)
{
    uint64_t carry = blocks;
    for (int i = 15; i >= 0 && carry > 0; i--)
    {
        uint64_t sum = (uint64_t)counter[i] + (carry & 0xFFU);
        counter[i] = (unsigned char)(sum & 0xFFU);
        carry = (carry >> 8) + (sum >> 8);
    }
}

static int aes_hw_run_blocks(const mbedtls_aes_context *ctx, uint32_t hw_mode,
                             uint8_t enc, const uint8_t *iv_bytes,
                             const uint8_t *input, uint8_t *output, size_t len)
{
    uint32_t iv_aligned[4];
    uint32_t *iv_ptr = NULL;
    HAL_StatusTypeDef st = HAL_OK;

    if (len == 0)
        return 0;
    if (ctx->key_size != 16U && ctx->key_size != 24U && ctx->key_size != 32U)
        return MBEDTLS_ERR_AES_INVALID_KEY_LENGTH;

    if (iv_bytes != NULL)
    {
        memcpy(iv_aligned, iv_bytes, 16U);
        iv_ptr = iv_aligned;
    }

    drv_aes_lock();

    if (len >= 64U && aes_in_direct_ok(input) && aes_out_direct_ok(output, len))
    {
        if (HAL_AES_init((uint32_t *)ctx->key, ctx->key_size, iv_ptr, hw_mode) != 0)
        {
            drv_aes_unlock();
            return MBEDTLS_ERR_AES_HW_ACCEL_FAILED;
        }
        st = HAL_AES_run(enc, (uint8_t *)input, output, (int)len);
    }
    else
    {
        size_t offset = 0;
        uint8_t chunk_iv[16];
        if (iv_bytes != NULL)
            memcpy(chunk_iv, iv_bytes, 16U);

        while (offset < len && st == HAL_OK)
        {
            size_t chunk = len - offset;
            if (chunk > sizeof(s_aes_in_buf))
                chunk = sizeof(s_aes_in_buf);

            memcpy(s_aes_in_buf, input + offset, chunk);
            if (iv_bytes != NULL)
            {
                memcpy(iv_aligned, chunk_iv, 16U);
                iv_ptr = iv_aligned;
            }
            if (HAL_AES_init((uint32_t *)ctx->key, ctx->key_size, iv_ptr, hw_mode) != 0)
            {
                st = HAL_ERROR;
                break;
            }
            st = HAL_AES_run(enc, s_aes_in_buf, s_aes_out_buf, (int)chunk);
            if (st != HAL_OK)
                break;

            if (hw_mode == AES_MODE_CBC)
            {
                if (enc == AES_ENC)
                    memcpy(chunk_iv, s_aes_out_buf + chunk - 16U, 16U);
                else
                    memcpy(chunk_iv, s_aes_in_buf + chunk - 16U, 16U);
            }
            else if (hw_mode == AES_MODE_CTR)
            {
                ctr_add_be128(chunk_iv, chunk >> 4);
            }

            memcpy(output + offset, s_aes_out_buf, chunk);
            offset += chunk;
        }
        mbedtls_platform_zeroize(chunk_iv, sizeof(chunk_iv));
    }

    drv_aes_unlock();
    mbedtls_platform_zeroize(iv_aligned, sizeof(iv_aligned));
    return (st == HAL_OK) ? 0 : MBEDTLS_ERR_AES_HW_ACCEL_FAILED;
}

void mbedtls_aes_init(mbedtls_aes_context *ctx)
{
    if (!ctx)
        return;
    memset(ctx, 0, sizeof(*ctx));
}

void mbedtls_aes_free(mbedtls_aes_context *ctx)
{
    if (!ctx)
        return;
    mbedtls_platform_zeroize(ctx, sizeof(*ctx));
}

int mbedtls_aes_setkey_enc(mbedtls_aes_context *ctx, const unsigned char *key,
                           unsigned int keybits)
{
    if (!ctx || !key)
        return MBEDTLS_ERR_AES_BAD_INPUT_DATA;
    if (keybits != 128U && keybits != 192U && keybits != 256U)
        return MBEDTLS_ERR_AES_INVALID_KEY_LENGTH;
    ctx->key_size = (uint8_t)(keybits >> 3);
    memcpy(ctx->key, key, ctx->key_size);
    return 0;
}

int mbedtls_aes_setkey_dec(mbedtls_aes_context *ctx, const unsigned char *key,
                           unsigned int keybits)
{
    return mbedtls_aes_setkey_enc(ctx, key, keybits);
}

int mbedtls_internal_aes_encrypt(mbedtls_aes_context *ctx,
                                 const unsigned char input[16],
                                 unsigned char output[16])
{
    return mbedtls_aes_crypt_ecb(ctx, MBEDTLS_AES_ENCRYPT, input, output);
}

int mbedtls_internal_aes_decrypt(mbedtls_aes_context *ctx,
                                 const unsigned char input[16],
                                 unsigned char output[16])
{
    return mbedtls_aes_crypt_ecb(ctx, MBEDTLS_AES_DECRYPT, input, output);
}

#if !defined(MBEDTLS_DEPRECATED_REMOVED)
void mbedtls_aes_encrypt(mbedtls_aes_context *ctx,
                         const unsigned char input[16],
                         unsigned char output[16])
{
    (void)mbedtls_internal_aes_encrypt(ctx, input, output);
}

void mbedtls_aes_decrypt(mbedtls_aes_context *ctx,
                         const unsigned char input[16],
                         unsigned char output[16])
{
    (void)mbedtls_internal_aes_decrypt(ctx, input, output);
}
#endif

int mbedtls_aes_crypt_ecb(mbedtls_aes_context *ctx, int mode,
                          const unsigned char input[16],
                          unsigned char output[16])
{
    if (!ctx || !input || !output)
        return MBEDTLS_ERR_AES_BAD_INPUT_DATA;
    if (mode != MBEDTLS_AES_ENCRYPT && mode != MBEDTLS_AES_DECRYPT)
        return MBEDTLS_ERR_AES_BAD_INPUT_DATA;
    return aes_hw_run_blocks(ctx, AES_MODE_ECB,
                             (mode == MBEDTLS_AES_ENCRYPT) ? AES_ENC : AES_DEC,
                             NULL, input, output, 16U);
}

#if defined(MBEDTLS_CIPHER_MODE_CBC)
int mbedtls_aes_crypt_cbc(mbedtls_aes_context *ctx, int mode, size_t length,
                          unsigned char iv[16],
                          const unsigned char *input,
                          unsigned char *output)
{
    uint8_t next_iv[16];
    int ret;

    if (!ctx || !iv || !input || !output)
        return MBEDTLS_ERR_AES_BAD_INPUT_DATA;
    if (mode != MBEDTLS_AES_ENCRYPT && mode != MBEDTLS_AES_DECRYPT)
        return MBEDTLS_ERR_AES_BAD_INPUT_DATA;
    if ((length & 15U) != 0U)
        return MBEDTLS_ERR_AES_INVALID_INPUT_LENGTH;
    if (length == 0U)
        return 0;

    if (mode == MBEDTLS_AES_DECRYPT)
        memcpy(next_iv, input + length - 16U, 16U);

    ret = aes_hw_run_blocks(ctx, AES_MODE_CBC,
                            (mode == MBEDTLS_AES_ENCRYPT) ? AES_ENC : AES_DEC,
                            iv, input, output, length);
    if (ret != 0)
        return ret;

    if (mode == MBEDTLS_AES_ENCRYPT)
        memcpy(iv, output + length - 16U, 16U);
    else
        memcpy(iv, next_iv, 16U);

    mbedtls_platform_zeroize(next_iv, sizeof(next_iv));
    return 0;
}
#endif /* MBEDTLS_CIPHER_MODE_CBC */

#if defined(MBEDTLS_CIPHER_MODE_CFB)
int mbedtls_aes_crypt_cfb128(mbedtls_aes_context *ctx, int mode, size_t length,
                             size_t *iv_off, unsigned char iv[16],
                             const unsigned char *input, unsigned char *output)
{
    int ret;
    size_t n;

    if (!ctx || !iv_off || !iv || !input || !output)
        return MBEDTLS_ERR_AES_BAD_INPUT_DATA;
    if (mode != MBEDTLS_AES_ENCRYPT && mode != MBEDTLS_AES_DECRYPT)
        return MBEDTLS_ERR_AES_BAD_INPUT_DATA;

    n = *iv_off;
    if (n > 15U)
        return MBEDTLS_ERR_AES_BAD_INPUT_DATA;

    while (length--)
    {
        if (n == 0U)
        {
            ret = mbedtls_aes_crypt_ecb(ctx, MBEDTLS_AES_ENCRYPT, iv, iv);
            if (ret != 0)
                return ret;
        }
        if (mode == MBEDTLS_AES_DECRYPT)
        {
            unsigned char c = *input++;
            *output++ = (unsigned char)(c ^ iv[n]);
            iv[n] = c;
        }
        else
        {
            iv[n] = *output++ = (unsigned char)(iv[n] ^ *input++);
        }
        n = (n + 1U) & 0x0FU;
    }

    *iv_off = n;
    return 0;
}

int mbedtls_aes_crypt_cfb8(mbedtls_aes_context *ctx, int mode, size_t length,
                           unsigned char iv[16],
                           const unsigned char *input, unsigned char *output)
{
    unsigned char ov[17];
    int ret;

    if (!ctx || !iv || !input || !output)
        return MBEDTLS_ERR_AES_BAD_INPUT_DATA;
    if (mode != MBEDTLS_AES_ENCRYPT && mode != MBEDTLS_AES_DECRYPT)
        return MBEDTLS_ERR_AES_BAD_INPUT_DATA;

    while (length--)
    {
        memcpy(ov, iv, 16U);
        ret = mbedtls_aes_crypt_ecb(ctx, MBEDTLS_AES_ENCRYPT, iv, iv);
        if (ret != 0)
            return ret;
        if (mode == MBEDTLS_AES_DECRYPT)
            ov[16] = *input;
        unsigned char c = *output++ = (unsigned char)(iv[0] ^ *input++);
        if (mode == MBEDTLS_AES_ENCRYPT)
            ov[16] = c;
        memcpy(iv, ov + 1, 16U);
    }
    return 0;
}
#endif /* MBEDTLS_CIPHER_MODE_CFB */

#if defined(MBEDTLS_CIPHER_MODE_OFB)
int mbedtls_aes_crypt_ofb(mbedtls_aes_context *ctx, size_t length,
                          size_t *iv_off, unsigned char iv[16],
                          const unsigned char *input, unsigned char *output)
{
    int ret;
    size_t n;

    if (!ctx || !iv_off || !iv || !input || !output)
        return MBEDTLS_ERR_AES_BAD_INPUT_DATA;
    n = *iv_off;
    if (n > 15U)
        return MBEDTLS_ERR_AES_BAD_INPUT_DATA;

    while (length--)
    {
        if (n == 0U)
        {
            ret = mbedtls_aes_crypt_ecb(ctx, MBEDTLS_AES_ENCRYPT, iv, iv);
            if (ret != 0)
                return ret;
        }
        *output++ = (unsigned char)(*input++ ^ iv[n]);
        n = (n + 1U) & 0x0FU;
    }

    *iv_off = n;
    return 0;
}
#endif /* MBEDTLS_CIPHER_MODE_OFB */

#if defined(MBEDTLS_CIPHER_MODE_CTR)
int mbedtls_aes_crypt_ctr(mbedtls_aes_context *ctx, size_t length,
                          size_t *nc_off,
                          unsigned char nonce_counter[16],
                          unsigned char stream_block[16],
                          const unsigned char *input,
                          unsigned char *output)
{
    int ret;
    size_t n;

    if (!ctx || !nc_off || !nonce_counter || !stream_block || !input || !output)
        return MBEDTLS_ERR_AES_BAD_INPUT_DATA;
    n = *nc_off;
    if (n > 15U)
        return MBEDTLS_ERR_AES_BAD_INPUT_DATA;

    /* Drain leftover keystream bytes from a previous partial block. */
    while (length > 0U && n != 0U)
    {
        *output++ = (unsigned char)(*input++ ^ stream_block[n]);
        n = (n + 1U) & 0x0FU;
        length--;
    }

    /* Hardware-accelerate all full 16-byte blocks in one DMA pass. */
    size_t full_len = length & ~(size_t)15U;
    if (full_len > 0U)
    {
        ret = aes_hw_run_blocks(ctx, AES_MODE_CTR, AES_ENC, nonce_counter,
                                input, output, full_len);
        if (ret != 0)
            return ret;
        ctr_add_be128(nonce_counter, full_len >> 4);
        input += full_len;
        output += full_len;
        length -= full_len;
    }

    /* Handle any trailing 1..15 bytes with one ECB keystream block. */
    if (length > 0U)
    {
        ret = mbedtls_aes_crypt_ecb(ctx, MBEDTLS_AES_ENCRYPT, nonce_counter, stream_block);
        if (ret != 0)
            return ret;
        ctr_add_be128(nonce_counter, 1U);
        while (length > 0U)
        {
            *output++ = (unsigned char)(*input++ ^ stream_block[n]);
            n++;
            length--;
        }
    }

    *nc_off = n;
    return 0;
}
#endif /* MBEDTLS_CIPHER_MODE_CTR */

#endif /* MBEDTLS_AES_C && MBEDTLS_AES_ALT */
