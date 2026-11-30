/*
 * SPDX-License-Identifier: Apache-2.0
 * SF32LB57X Hardware HASH_ACC SHA-1 implementation for mbedTLS
 */
#if !defined(MBEDTLS_CONFIG_FILE)
#include "mbedtls/config.h"
#else
#include MBEDTLS_CONFIG_FILE
#endif

#if defined(MBEDTLS_SHA1_C) && defined(MBEDTLS_SHA1_ALT)

#include "mbedtls/sha1.h"
#include "mbedtls/platform_util.h"

#include <string.h>
#include <rtthread.h>
#include "bf0_hal.h"
#include "drv_aes.h"

static uint8_t s_sha1_bounce[512] __attribute__((aligned(32)));

static inline int sha1_addr_dma_direct(const uint8_t *p)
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

static int sha1_hw_compress(mbedtls_sha1_context *ctx, const uint8_t *data, size_t nblocks)
{
    HAL_StatusTypeDef st = HAL_OK;

    if (nblocks == 0)
        return 0;

    drv_aes_lock();

    if (sha1_addr_dma_direct(data))
    {
        size_t bytes = nblocks * 64U;
        if (HAL_HASH_init(ctx->has_state ? ctx->state : NULL, HASH_ALGO_SHA1, 0) != 0)
        {
            drv_aes_unlock();
            return MBEDTLS_ERR_SHA1_HW_ACCEL_FAILED;
        }
        st = HAL_HASH_run((uint8_t *)data, (int)bytes, 0);
        if (st == HAL_OK)
        {
            HAL_HASH_result((uint8_t *)ctx->state);
            ctx->has_state = 1;
        }
    }
    else
    {
        size_t rem_blocks = nblocks;
        const uint8_t *src = data;
        while (rem_blocks > 0 && st == HAL_OK)
        {
            size_t chunk_blocks = rem_blocks > (sizeof(s_sha1_bounce) / 64U)
                                      ? (sizeof(s_sha1_bounce) / 64U)
                                      : rem_blocks;
            size_t chunk_bytes = chunk_blocks * 64U;
            memcpy(s_sha1_bounce, src, chunk_bytes);
            if (HAL_HASH_init(ctx->has_state ? ctx->state : NULL, HASH_ALGO_SHA1, 0) != 0)
            {
                st = HAL_ERROR;
                break;
            }
            st = HAL_HASH_run(s_sha1_bounce, (int)chunk_bytes, 0);
            if (st == HAL_OK)
            {
                HAL_HASH_result((uint8_t *)ctx->state);
                ctx->has_state = 1;
            }
            src += chunk_bytes;
            rem_blocks -= chunk_blocks;
        }
    }

    drv_aes_unlock();
    return (st == HAL_OK) ? 0 : MBEDTLS_ERR_SHA1_HW_ACCEL_FAILED;
}

void mbedtls_sha1_init(mbedtls_sha1_context *ctx)
{
    if (!ctx)
        return;
    memset(ctx, 0, sizeof(*ctx));
}

void mbedtls_sha1_free(mbedtls_sha1_context *ctx)
{
    if (!ctx)
        return;
    mbedtls_platform_zeroize(ctx, sizeof(*ctx));
}

void mbedtls_sha1_clone(mbedtls_sha1_context *dst, const mbedtls_sha1_context *src)
{
    if (!dst || !src)
        return;
    *dst = *src;
}

int mbedtls_sha1_starts_ret(mbedtls_sha1_context *ctx)
{
    if (!ctx)
        return MBEDTLS_ERR_SHA1_BAD_INPUT_DATA;
    memset(ctx, 0, sizeof(*ctx));
    return 0;
}

#if !defined(MBEDTLS_DEPRECATED_REMOVED)
void mbedtls_sha1_starts(mbedtls_sha1_context *ctx)
{
    (void)mbedtls_sha1_starts_ret(ctx);
}
#endif

int mbedtls_internal_sha1_process(mbedtls_sha1_context *ctx, const unsigned char data[64])
{
    if (!ctx || !data)
        return MBEDTLS_ERR_SHA1_BAD_INPUT_DATA;
    return sha1_hw_compress(ctx, data, 1);
}

#if !defined(MBEDTLS_DEPRECATED_REMOVED)
void mbedtls_sha1_process(mbedtls_sha1_context *ctx, const unsigned char data[64])
{
    (void)mbedtls_internal_sha1_process(ctx, data);
}
#endif

int mbedtls_sha1_update_ret(mbedtls_sha1_context *ctx, const unsigned char *input, size_t ilen)
{
    int ret;

    if (!ctx)
        return MBEDTLS_ERR_SHA1_BAD_INPUT_DATA;
    if (ilen == 0)
        return 0;
    if (!input)
        return MBEDTLS_ERR_SHA1_BAD_INPUT_DATA;

    ctx->total_bytes += (uint64_t)ilen;

    if (ctx->buffered > 0)
    {
        size_t fill = 64U - ctx->buffered;
        if (ilen < fill)
        {
            memcpy(ctx->buffer + ctx->buffered, input, ilen);
            ctx->buffered = (uint8_t)(ctx->buffered + ilen);
            return 0;
        }
        memcpy(ctx->buffer + ctx->buffered, input, fill);
        ret = sha1_hw_compress(ctx, ctx->buffer, 1);
        if (ret != 0)
            return ret;
        input += fill;
        ilen -= fill;
        ctx->buffered = 0;
    }

    size_t nblocks = ilen >> 6;
    if (nblocks > 0)
    {
        ret = sha1_hw_compress(ctx, input, nblocks);
        if (ret != 0)
            return ret;
        size_t consumed = nblocks << 6;
        input += consumed;
        ilen -= consumed;
    }

    if (ilen > 0)
    {
        memcpy(ctx->buffer, input, ilen);
        ctx->buffered = (uint8_t)ilen;
    }
    return 0;
}

#if !defined(MBEDTLS_DEPRECATED_REMOVED)
void mbedtls_sha1_update(mbedtls_sha1_context *ctx, const unsigned char *input, size_t ilen)
{
    (void)mbedtls_sha1_update_ret(ctx, input, ilen);
}
#endif

int mbedtls_sha1_finish_ret(mbedtls_sha1_context *ctx, unsigned char output[20])
{
    uint8_t pad[128];
    size_t pad_blocks;
    uint64_t total_bits;
    int ret;

    if (!ctx || !output)
        return MBEDTLS_ERR_SHA1_BAD_INPUT_DATA;

    memset(pad, 0, sizeof(pad));
    if (ctx->buffered > 0)
        memcpy(pad, ctx->buffer, ctx->buffered);
    pad[ctx->buffered] = 0x80U;

    pad_blocks = (ctx->buffered < 56U) ? 1U : 2U;
    total_bits = ctx->total_bytes << 3;
    size_t len_off = pad_blocks * 64U - 8U;
    for (int i = 0; i < 8; i++)
        pad[len_off + (size_t)i] = (uint8_t)(total_bits >> (56 - i * 8));

    ret = sha1_hw_compress(ctx, pad, pad_blocks);
    mbedtls_platform_zeroize(pad, sizeof(pad));
    if (ret != 0)
        return ret;

    memcpy(output, ctx->state, 20U);
    return 0;
}

#if !defined(MBEDTLS_DEPRECATED_REMOVED)
void mbedtls_sha1_finish(mbedtls_sha1_context *ctx, unsigned char output[20])
{
    (void)mbedtls_sha1_finish_ret(ctx, output);
}
#endif

#endif /* MBEDTLS_SHA1_C && MBEDTLS_SHA1_ALT */
