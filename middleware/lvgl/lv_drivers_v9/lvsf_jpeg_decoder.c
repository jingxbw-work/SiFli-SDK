/*
 * SPDX-FileCopyrightText: 2026 SiFli Technologies(Nanjing) Co., Ltd
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/*********************
 *      INCLUDES
 *********************/

#include "../../draw/lv_image_decoder_private.h"
#include "../../../lvgl.h"
#if (1 == LV_USE_DRAW_EPIC) && defined(LV_USE_SIFLI_JPEGD)

#include "../../misc/lv_fs_private.h"
#include "drv_epic.h"
#include <string.h>

/*********************
 *      DEFINES
 *********************/

#define DECODER_NAME    "SFJPGD"

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 *  STATIC PROTOTYPES
 **********************/
static lv_result_t decoder_info(lv_image_decoder_t *decoder, lv_image_decoder_dsc_t *dsc, lv_image_header_t *header);
static lv_result_t decoder_open(lv_image_decoder_t *decoder, lv_image_decoder_dsc_t *dsc);
static void decoder_close(lv_image_decoder_t *decoder, lv_image_decoder_dsc_t *dsc);
static int is_jpg(const uint8_t *raw_data, size_t len);

/**********************
 *  STATIC VARIABLES
 **********************/

/**********************
 *      MACROS
 **********************/

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

void lvsf_jpegd_init(void)
{
    lv_image_decoder_t *dec = lv_image_decoder_create();
    lv_image_decoder_set_info_cb(dec, decoder_info);
    lv_image_decoder_set_open_cb(dec, decoder_open);
    lv_image_decoder_set_close_cb(dec, decoder_close);

    dec->name = DECODER_NAME;
}

void lvsf_jpegd_deinit(void)
{
    lv_image_decoder_t *dec = NULL;
    while ((dec = lv_image_decoder_get_next(dec)) != NULL)
    {
        if (dec->info_cb == decoder_info)
        {
            lv_image_decoder_delete(dec);
            break;
        }
    }
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

static lv_result_t decoder_info(lv_image_decoder_t *decoder, lv_image_decoder_dsc_t *dsc, lv_image_header_t *header)
{
    LV_UNUSED(decoder);

    const void *src = dsc->src;
    lv_image_src_t src_type = dsc->src_type;

    if (src_type == LV_IMAGE_SRC_VARIABLE)
    {
        const lv_image_dsc_t *img_dsc = src;
        uint8_t *raw_data = (uint8_t *)img_dsc->data;
        const uint32_t raw_data_size = img_dsc->data_size;

        if (is_jpg(raw_data, raw_data_size) == true)
        {
            lv_memcpy(header, &img_dsc->header, sizeof(lv_image_header_t));
            header->flags |= LV_IMAGE_FLAGS_JPEG;
            return LV_RESULT_OK;
        }
    }
    else if (src_type == LV_IMAGE_SRC_FILE)
    {
        const char *fn = src;
        const char *ext = lv_fs_get_ext(fn);
        if ((lv_strcmp(ext, "jpg") == 0) || (lv_strcmp(ext, "jpeg") == 0))
        {


            //TODO: read the image header to get width and height
            return LV_RESULT_INVALID;
        }
    }
    return LV_RESULT_INVALID;
}

/**
 * Decode a JPG image and return the decoded data.
 * @param decoder pointer to the decoder
 * @param dsc     pointer to the decoder descriptor
 * @return LV_RESULT_OK: no error; LV_RESULT_INVALID: can't open the image
 */
static lv_result_t decoder_open(lv_image_decoder_t *decoder, lv_image_decoder_dsc_t *dsc)
{
    LV_UNUSED(decoder);
    if (dsc->src_type == LV_IMAGE_SRC_VARIABLE)
    {
        const lv_image_dsc_t *img_dsc = dsc->src;
        if (is_jpg(img_dsc->data, img_dsc->data_size) == true)
        {
            //Return the compressed data directly
            LV_ASSERT(!dsc->decoded);
            dsc->decoded = lv_malloc(sizeof(lv_draw_buf_t));
            if (dsc->decoded == NULL)
            {
                return LV_RESULT_INVALID;
            }
            lv_draw_buf_t *decoded = (lv_draw_buf_t *)dsc->decoded;
            decoded->data = (uint8_t *)img_dsc->data;
            decoded->header = img_dsc->header;
            decoded->header.flags |= LV_IMAGE_FLAGS_JPEG;
            decoded->data_size = img_dsc->data_size;
            decoded->unaligned_data = decoded->data;
            decoded->handlers = lv_draw_buf_get_handlers();

            return LV_RESULT_OK;
        }
    }
    else if (dsc->src_type == LV_IMAGE_SRC_FILE)
    {
        const char *fn = dsc->src;
        if ((lv_strcmp(lv_fs_get_ext(fn), "jpg") == 0) || (lv_strcmp(lv_fs_get_ext(fn), "jpeg") == 0))
        {
            //TODO: Implement file reading and decoding logic
            return LV_RESULT_INVALID;
        }
    }

    return LV_RESULT_INVALID;
}

/**
 * Free the allocated resources
 * @param decoder pointer to the decoder where this function belongs
 * @param dsc pointer to a descriptor which describes this decoding session
 */
static void decoder_close(lv_image_decoder_t *decoder, lv_image_decoder_dsc_t *dsc)
{
    LV_UNUSED(decoder);
    if (dsc->decoded) lv_free((void *)dsc->decoded);
}

static int is_jpg(const uint8_t *raw_data, size_t len)
{
    if (!raw_data || len < 4 || raw_data[0] != 0xFF || raw_data[1] != 0xD8 || raw_data[2] != 0xFF)
        return false;

    /* Parse JPEG markers to accept both JFIF and EXIF baseline 4:2:0 JPEGs
     * while rejecting progressive/unsupported SOFs or widths exceeding EPIC JPEGD work buf. */
    size_t pos = 2;
    while (pos + 1 < len)
    {
        if (raw_data[pos] != 0xFF) return false;
        while (pos < len && raw_data[pos] == 0xFF) ++pos;
        if (pos >= len) return false;
        uint8_t marker = raw_data[pos++];
        if (marker == 0xD9 || marker == 0xDA) return false; /* EOI or SOS before SOF0 */
        if (marker == 0x01 || (marker >= 0xD0 && marker <= 0xD8)) continue;
        if (pos + 2 > len) return false;
        uint16_t seg_len = ((uint16_t)raw_data[pos] << 8) | raw_data[pos + 1];
        if (seg_len < 2 || pos + seg_len > len) return false;

        if (marker == 0xC0) /* SOF0: Baseline DCT */
        {
            if (seg_len < 17) return false;
            uint8_t precision = raw_data[pos + 2];
            uint16_t h = ((uint16_t)raw_data[pos + 3] << 8) | raw_data[pos + 4];
            uint16_t w = ((uint16_t)raw_data[pos + 5] << 8) | raw_data[pos + 6];
            uint8_t ncomp = raw_data[pos + 7];
            if (precision != 8 || !w || !h || ncomp != 3) return false;
            /* Require YCbCr 4:2:0 sampling factors: Y=2x2, Cb=1x1, Cr=1x1 */
            if (raw_data[pos + 9] != 0x22 || raw_data[pos + 12] != 0x11 || raw_data[pos + 15] != 0x11)
                return false;
#ifdef HAL_JPEGD_MODULE_ENABLED
            EPIC_HandleTypeDef *hepic = drv_get_epic_handle();
            if (hepic && hepic->jpegd_work_buf_size > 0)
            {
                JPEGD_DecodeConfigTypeDef cfg = {0};
                cfg.output_mode = HAL_JPEGD_OUTPUT_EPIC;
                cfg.width = w;
                cfg.height = h;
                int need = HAL_JPEGD_GetBufferSize(NULL, &cfg);
                if (need <= 0 || (uint32_t)need > hepic->jpegd_work_buf_size)
                    return false;
            }
#endif
            return true;
        }
        /* Reject progressive (0xC2) and other non-baseline SOF markers */
        if (marker >= 0xC1 && marker <= 0xCF && marker != 0xC4 && marker != 0xC8 && marker != 0xCC)
            return false;
        pos += seg_len;
    }
    return false;
}

#endif /*LV_USE_DRAW_EPIC*/
