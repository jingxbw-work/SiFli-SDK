/*
 *  Copyright (C) 2006-2015, ARM Limited, All Rights Reserved
 *  SPDX-License-Identifier: Apache-2.0
 */

#if !defined(MBEDTLS_CONFIG_FILE)
#include "mbedtls/config.h"
#else
#include MBEDTLS_CONFIG_FILE
#endif

#include <sys/types.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#if defined(MBEDTLS_ENTROPY_HARDWARE_ALT)

#include "mbedtls/entropy.h"
#include "mbedtls/platform_util.h"

#if defined(BSP_USING_RTTHREAD) || defined(__RTTHREAD__) || defined(RT_USING_RTTHREAD)
#include <rtthread.h>
#include <rtdevice.h>
#include <rthw.h>
#include "bf0_hal.h"
#endif

#if defined(HAL_RNG_MODULE_ENABLED) && defined(TRNG)

static struct rt_mutex s_trng_lock;
static volatile uint8_t s_trng_lock_ready;

static int trng_lock_acquire(void)
{
    rt_base_t level = rt_hw_interrupt_disable();
    if (!s_trng_lock_ready)
    {
        if (rt_mutex_init(&s_trng_lock, "hwtrng", RT_IPC_FLAG_PRIO) == RT_EOK)
            s_trng_lock_ready = 1;
    }
    uint8_t ready = s_trng_lock_ready;
    rt_hw_interrupt_enable(level);
    if (!ready)
        return -1;
    return rt_mutex_take(&s_trng_lock, RT_WAITING_FOREVER) == RT_EOK ? 0 : -1;
}

int sifli_hw_trng_bytes(unsigned char *output, size_t len)
{
    if (!output)
        return -1;
    if (len == 0)
        return 0;
    if (trng_lock_acquire() != 0)
        return -1;

#ifdef RT_USING_PM
    rt_pm_request(PM_SLEEP_MODE_IDLE);
    rt_pm_hw_device_start();
#endif
#ifdef RCC_MOD_TRNG
    HAL_RCC_EnableModule(RCC_MOD_TRNG);
#endif

    RNG_HandleTypeDef rng;
    memset(&rng, 0, sizeof(rng));
    rng.Instance = TRNG;

    int ok = (HAL_RNG_Init(&rng) == HAL_OK);
    unsigned char *p = output;
    size_t remaining = len;

    while (ok && remaining > 0)
    {
        uint32_t seed = 0;
        uint32_t words[8];
        ok = (HAL_RNG_Generate(&rng, &seed, 1) == HAL_OK) &&
             (HAL_RNG_Generate(&rng, &words[0], 0) == HAL_OK);
        if (ok)
        {
            words[1] = TRNG->RAND_NUM1;
            words[2] = TRNG->RAND_NUM2;
            words[3] = TRNG->RAND_NUM3;
            words[4] = TRNG->RAND_NUM4;
            words[5] = TRNG->RAND_NUM5;
            words[6] = TRNG->RAND_NUM6;
            words[7] = TRNG->RAND_NUM7;
            size_t n = remaining < sizeof(words) ? remaining : sizeof(words);
            memcpy(p, words, n);
            p += n;
            remaining -= n;
        }
        mbedtls_platform_zeroize(&seed, sizeof(seed));
        mbedtls_platform_zeroize(words, sizeof(words));
    }

    HAL_RNG_DeInit(&rng);

#ifdef RT_USING_PM
    rt_pm_hw_device_stop();
    rt_pm_release(PM_SLEEP_MODE_IDLE);
#endif
    rt_mutex_release(&s_trng_lock);

    if (!ok)
    {
        mbedtls_platform_zeroize(output, len);
        return -1;
    }
    return 0;
}

int mbedtls_hardware_poll(void *data, unsigned char *output, size_t len, size_t *olen)
{
    (void)data;
    if (!output || !olen)
        return MBEDTLS_ERR_ENTROPY_SOURCE_FAILED;
    *olen = 0;
    if (sifli_hw_trng_bytes(output, len) != 0)
        return MBEDTLS_ERR_ENTROPY_SOURCE_FAILED;
    *olen = len;
    return 0;
}

#else /* Fallback for platforms without hardware TRNG */

static int os_get_random(unsigned char *buf, size_t len)
{
    size_t i, j;
    unsigned long tmp;

    for (i = 0; i < ((len + 3) & ~3u) / 4; i++)
    {
        tmp = (unsigned long)rand();
        for (j = 0; j < 4; j++)
        {
            if ((i * 4 + j) < len)
                buf[i * 4 + j] = (unsigned char)(tmp >> (j * 8));
            else
                break;
        }
    }
    return 0;
}

int mbedtls_hardware_poll(void *data, unsigned char *output, size_t len, size_t *olen)
{
    (void)data;
    os_get_random(output, len);
    *olen = len;
    return 0;
}

#endif /* HAL_RNG_MODULE_ENABLED && TRNG */
#endif /* MBEDTLS_ENTROPY_HARDWARE_ALT */
