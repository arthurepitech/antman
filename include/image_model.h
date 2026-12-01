/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Image model: a pixel is first compared with colours seen around it and
** with the last colours used; when none fits, each sample is predicted
** from its neighbours and only the prediction error is coded. Works one
** row at a time: decoding needs two rows of memory, whatever the size the
** header claims.
*/

#ifndef IMAGE_MODEL_H_
    #define IMAGE_MODEL_H_

    #include <stdint.h>
    #include "codec_status.h"
    #include "range_coder.h"

    #define IMAGE_CHANNELS 3
    #define IMAGE_ACTIVITY_LEVELS 10
    #define IMAGE_ERROR_LEVELS 3
    #define IMAGE_CONTEXTS \
        (IMAGE_CHANNELS * IMAGE_ACTIVITY_LEVELS * IMAGE_ERROR_LEVELS)
    #define IMAGE_MAX_BITS 16
    #define IMAGE_CANDIDATES 5
    #define IMAGE_PATTERNS 16
    #define IMAGE_RECENT_BITS 16
    #define IMAGE_PALETTE_BITS 4
    #define IMAGE_PALETTE (1 << IMAGE_PALETTE_BITS)
    #define IMAGE_OUTCOMES (IMAGE_CANDIDATES + 2)

typedef struct image_model_s {
    uint32_t width;
    uint32_t maxval;
    unsigned value_bits;
    unsigned activity_shift;
    uint32_t y;
    unsigned last_match;
    uint16_t *above;
    uint16_t *row;
    uint16_t *recent;
    unsigned palette_size;
    uint16_t palette[IMAGE_PALETTE][IMAGE_CHANNELS];
    rc_prob_t same[IMAGE_CANDIDATES][IMAGE_PATTERNS][IMAGE_OUTCOMES];
    rc_prob_t in_palette[IMAGE_OUTCOMES];
    rc_prob_t palette_index[IMAGE_PALETTE];
    rc_prob_t magnitude[IMAGE_CONTEXTS][IMAGE_MAX_BITS];
    rc_prob_t mantissa[IMAGE_MAX_BITS + 1][IMAGE_MAX_BITS];
} image_model_t;

codec_status_t image_model_init(image_model_t *model, uint32_t width,
    uint32_t maxval);
void image_model_free(image_model_t *model);
void image_encode_row(image_model_t *model, range_encoder_t *rc,
    const uint16_t *samples);
codec_status_t image_decode_row(image_model_t *model, range_decoder_t *rc,
    const uint16_t **samples);

#endif /* !IMAGE_MODEL_H_ */
