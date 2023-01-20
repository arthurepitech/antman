/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Image model, one pixel at a time:
** 1. Is it the same colour as the pixel on its left, above, above right,
**    above left, or as the pixel that followed the same four neighbours the
**    last time? Drawings and pixel art are mostly answered here.
** 2. If not, is it one of the last 16 colours used (move to front list)?
** 3. If not, each sample is predicted by the median edge detector of LOCO-I
**    (JPEG-LS), plus the error just made on the previous channel, and the
**    error is coded: its number of bits, then the bits themselves.
** Encoder and decoder run the same code: when decoding, the values passed
** to the coder are ignored and the decoded ones come back.
*/

#include <stdlib.h>
#include "bytes.h"
#include "image_model.h"

#define PALETTE_MATCH IMAGE_CANDIDATES
#define NO_MATCH (IMAGE_CANDIDATES + 1)
#define RECENT_STRIDE 4

typedef struct coder_s {
    range_encoder_t *encoder;
    range_decoder_t *decoder;
} coder_t;

typedef struct neighbours_s {
    const uint16_t *west;
    const uint16_t *north;
    const uint16_t *north_west;
    const uint16_t *north_east;
} neighbours_t;

typedef struct candidate_s {
    unsigned id;
    const uint16_t *pixel;
} candidate_t;

typedef struct pixel_context_s {
    uint16_t *pixel;
    neighbours_t around;
    uint16_t *slot;
    candidate_t list[IMAGE_CANDIDATES];
    size_t count;
    unsigned last;
} pixel_context_t;

typedef struct sample_state_s {
    int correction;
    unsigned error_level;
} sample_state_t;

typedef struct prediction_s {
    int value;
    unsigned context;
} prediction_t;

static const uint16_t BLACK[IMAGE_CHANNELS] = {0, 0, 0};

static unsigned code_bit(coder_t *coder, rc_prob_t *prob, unsigned bit)
{
    if (coder->encoder != NULL) {
        rc_encode_bit(coder->encoder, prob, bit);
        return bit;
    }
    return rc_decode_bit(coder->decoder, prob);
}

static uint32_t code_tree(coder_t *coder, rc_prob_t *probs, unsigned count,
    uint32_t value)
{
    uint32_t node = 1;

    for (unsigned i = count; i-- > 0;)
        node = (node << 1) | code_bit(coder, &probs[node],
            (value >> i) & 1u);
    return node - (1u << count);
}

static int magnitude_of(int value)
{
    return value < 0 ? -value : value;
}

static unsigned bit_length(uint32_t value)
{
    unsigned bits = 0;

    while (value > 0) {
        bits++;
        value >>= 1;
    }
    return bits;
}

codec_status_t image_model_init(image_model_t *model, uint32_t width,
    uint32_t maxval)
{
    size_t samples = (size_t)width * IMAGE_CHANNELS;

    model->width = width;
    model->maxval = maxval;
    model->value_bits = bit_length(maxval);
    model->activity_shift = model->value_bits > 8 ? model->value_bits - 8 : 0;
    model->y = 0;
    model->last_match = NO_MATCH;
    model->palette_size = 0;
    model->above = alloc_u16_zeroed(samples);
    model->row = alloc_u16_zeroed(samples);
    model->recent = alloc_u16_zeroed((size_t)RECENT_STRIDE
        << IMAGE_RECENT_BITS);
    if (model->above == NULL || model->row == NULL || model->recent == NULL) {
        image_model_free(model);
        return CODEC_NO_MEMORY;
    }
    for (size_t i = 0; i < IMAGE_CANDIDATES; i++)
        for (size_t j = 0; j < IMAGE_PATTERNS; j++)
            rc_probs_init(model->same[i][j], IMAGE_OUTCOMES);
    rc_probs_init(model->in_palette, IMAGE_OUTCOMES);
    rc_probs_init(model->palette_index, IMAGE_PALETTE);
    for (size_t i = 0; i < IMAGE_CONTEXTS; i++)
        rc_probs_init(model->magnitude[i], IMAGE_MAX_BITS);
    for (size_t i = 0; i <= IMAGE_MAX_BITS; i++)
        rc_probs_init(model->mantissa[i], IMAGE_MAX_BITS);
    return CODEC_OK;
}

void image_model_free(image_model_t *model)
{
    free(model->above);
    free(model->row);
    free(model->recent);
    model->above = NULL;
    model->row = NULL;
    model->recent = NULL;
}

/* Outside the image, a missing neighbour is the one above, or black. */
static neighbours_t neighbours_of(const image_model_t *model, uint32_t x)
{
    bool top = model->y == 0;
    const uint16_t *here = model->above + (size_t)x * IMAGE_CHANNELS;
    neighbours_t around;

    if (x > 0)
        around.west = model->row + (size_t)(x - 1) * IMAGE_CHANNELS;
    else
        around.west = top ? BLACK : here;
    around.north = top ? around.west : here;
    around.north_west = x > 0 && !top ? here - IMAGE_CHANNELS : around.north;
    around.north_east = !top && x + 1 < model->width
        ? here + IMAGE_CHANNELS : around.north;
    return around;
}

static bool same_pixel(const uint16_t *a, const uint16_t *b)
{
    return a[0] == b[0] && a[1] == b[1] && a[2] == b[2];
}

/* The source may be the destination's own slot of the recent table. */
static void copy_pixel(uint16_t *to, const uint16_t *from)
{
    uint16_t red = from[0];
    uint16_t green = from[1];
    uint16_t blue = from[2];

    to[0] = red;
    to[1] = green;
    to[2] = blue;
}

static unsigned equality_pattern(const neighbours_t *around)
{
    return (unsigned)same_pixel(around->west, around->north)
        | (unsigned)same_pixel(around->north, around->north_east) << 1
        | (unsigned)same_pixel(around->west, around->north_west) << 2
        | (unsigned)same_pixel(around->north, around->north_west) << 3;
}

/* Where the colour that followed these four neighbours last time is kept. */
static uint16_t *recent_slot(const image_model_t *model,
    const neighbours_t *around)
{
    const uint16_t *pixels[4] = {around->west, around->north,
        around->north_west, around->north_east};
    uint32_t hash = 2166136261u;

    for (int i = 0; i < 4; i++)
        for (int channel = 0; channel < IMAGE_CHANNELS; channel++)
            hash = (hash ^ pixels[i][channel]) * 16777619u;
    hash ^= hash >> 16;
    return model->recent + RECENT_STRIDE
        * (hash & ((1u << IMAGE_RECENT_BITS) - 1));
}

/* Candidates in a fixed order, each colour once: the decoder sees the same. */
static size_t candidates_of(const neighbours_t *around, const uint16_t *slot,
    candidate_t list[IMAGE_CANDIDATES])
{
    const uint16_t *pixels[IMAGE_CANDIDATES] = {around->west, around->north,
        slot[IMAGE_CHANNELS] != 0 ? slot : NULL, around->north_east,
        around->north_west};
    size_t count = 0;
    bool seen = false;

    for (unsigned id = 0; id < IMAGE_CANDIDATES; id++) {
        seen = pixels[id] == NULL;
        for (size_t i = 0; i < count && !seen; i++)
            seen = same_pixel(list[i].pixel, pixels[id]);
        if (!seen)
            list[count++] = (candidate_t){id, pixels[id]};
    }
    return count;
}

static int median_edge(int left, int up, int up_left)
{
    int low = left < up ? left : up;
    int high = left < up ? up : left;

    if (up_left >= high)
        return low;
    if (up_left <= low)
        return high;
    return left + up - up_left;
}

static prediction_t predict(const image_model_t *model,
    const neighbours_t *around, unsigned channel, sample_state_t state)
{
    int left = around->west[channel];
    int up = around->north[channel];
    int up_left = around->north_west[channel];
    int up_right = around->north_east[channel];
    int value = median_edge(left, up, up_left) + state.correction;
    unsigned activity = (unsigned)(magnitude_of(left - up_left)
        + magnitude_of(up - up_left) + magnitude_of(up - up_right))
        >> model->activity_shift;
    unsigned level = bit_length(activity);

    if (level >= IMAGE_ACTIVITY_LEVELS)
        level = IMAGE_ACTIVITY_LEVELS - 1;
    if (value < 0)
        value = 0;
    if (value > (int)model->maxval)
        value = (int)model->maxval;
    return (prediction_t){value, (channel * IMAGE_ACTIVITY_LEVELS + level)
        * IMAGE_ERROR_LEVELS + state.error_level};
}

static sample_state_t next_state(int error, int correction)
{
    unsigned size = (unsigned)magnitude_of(error);

    return (sample_state_t){correction, size == 0 ? 0 : (size < 3 ? 1 : 2)};
}

/*
** Errors are numbered by distance to the prediction, alternating sides
** (0, +1, -1, +2, -2...), until one side reaches the end of the range of
** sample values: every number up to maxval is then used exactly once.
*/
static uint32_t fold(int error, int predicted, uint32_t maxval)
{
    uint32_t down = (uint32_t)predicted;
    uint32_t up = maxval - down;
    uint32_t near = up < down ? up : down;
    uint32_t size = (uint32_t)magnitude_of(error);

    if (size <= near)
        return error > 0 ? 2 * size - 1 : 2 * size;
    return near + size;
}

static int unfold(uint32_t code, int predicted, uint32_t maxval)
{
    uint32_t down = (uint32_t)predicted;
    uint32_t up = maxval - down;
    uint32_t near = up < down ? up : down;

    if (code <= 2 * near)
        return (code & 1u) ? (int)((code + 1) / 2) : -(int)(code / 2);
    return up > down ? (int)(code - near) : -(int)(code - near);
}

/* The number of bits of the code (unary), then its bits after the first. */
static uint32_t code_value(image_model_t *model, coder_t *coder,
    unsigned context, uint32_t code)
{
    unsigned bits = bit_length(code);
    unsigned count = 0;
    uint32_t value = 1;

    while (count < model->value_bits && code_bit(coder,
        &model->magnitude[context][count], bits > count) == 1)
        count++;
    if (count == 0)
        return 0;
    for (unsigned i = count - 1; i-- > 0;)
        value = (value << 1) | code_bit(coder, &model->mantissa[count][i],
            (code >> i) & 1u);
    return value;
}

static codec_status_t code_samples(image_model_t *model, coder_t *coder,
    const neighbours_t *around, uint16_t *pixel)
{
    sample_state_t state = {0, 0};
    prediction_t prediction;
    uint32_t code = 0;
    int error = 0;

    for (unsigned channel = 0; channel < IMAGE_CHANNELS; channel++) {
        prediction = predict(model, around, channel, state);
        code = coder->encoder == NULL ? 0 : fold((int)pixel[channel]
            - prediction.value, prediction.value, model->maxval);
        code = code_value(model, coder, prediction.context, code);
        if (coder->decoder != NULL) {
            if (code > model->maxval)
                return CODEC_CORRUPTED;
            pixel[channel] = (uint16_t)(prediction.value
                + unfold(code, prediction.value, model->maxval));
        }
        error = (int)pixel[channel] - prediction.value;
        state = next_state(error, channel + 1 < IMAGE_CHANNELS ? error : 0);
    }
    return CODEC_OK;
}

static void code_candidates(image_model_t *model, coder_t *coder,
    pixel_context_t *context)
{
    unsigned pattern = equality_pattern(&context->around);
    const candidate_t *candidate = NULL;

    for (size_t i = 0; i < context->count; i++) {
        candidate = &context->list[i];
        if (code_bit(coder,
            &model->same[candidate->id][pattern][context->last],
            same_pixel(context->pixel, candidate->pixel)) == 1) {
            copy_pixel(context->pixel, candidate->pixel);
            model->last_match = candidate->id;
            return;
        }
    }
}

/* The palette entries that are not candidates already, most recent first. */
static unsigned palette_choices(const image_model_t *model,
    const pixel_context_t *context, unsigned choices[IMAGE_PALETTE])
{
    unsigned count = 0;
    bool taken = false;

    for (unsigned i = 0; i < model->palette_size; i++) {
        taken = false;
        for (size_t j = 0; j < context->count && !taken; j++)
            taken = same_pixel(model->palette[i], context->list[j].pixel);
        if (!taken)
            choices[count++] = i;
    }
    return count;
}

static codec_status_t code_palette(image_model_t *model, coder_t *coder,
    pixel_context_t *context)
{
    unsigned choices[IMAGE_PALETTE];
    unsigned count = palette_choices(model, context, choices);
    unsigned found = count;
    uint32_t index = 0;

    for (unsigned i = 0; i < count && coder->encoder != NULL; i++)
        if (same_pixel(context->pixel, model->palette[choices[i]]))
            found = i;
    if (count == 0 || code_bit(coder, &model->in_palette[context->last],
        found < count) == 0)
        return code_samples(model, coder, &context->around, context->pixel);
    index = code_tree(coder, model->palette_index, IMAGE_PALETTE_BITS, found);
    if (index >= count)
        return CODEC_CORRUPTED;
    copy_pixel(context->pixel, model->palette[choices[index]]);
    model->last_match = PALETTE_MATCH;
    return CODEC_OK;
}

/* Moves the colour to the front of the palette, adding it if needed. */
static void remember_colour(image_model_t *model, const uint16_t *pixel)
{
    unsigned position = 0;

    while (position < model->palette_size
        && !same_pixel(model->palette[position], pixel))
        position++;
    if (position == model->palette_size) {
        if (model->palette_size < IMAGE_PALETTE)
            model->palette_size++;
        position = model->palette_size - 1;
    }
    bytes_move(model->palette[1], model->palette[0],
        position * sizeof(model->palette[0]));
    copy_pixel(model->palette[0], pixel);
}

static codec_status_t code_pixel(image_model_t *model, coder_t *coder,
    uint32_t x)
{
    pixel_context_t context;
    codec_status_t status = CODEC_OK;

    context.pixel = model->row + (size_t)x * IMAGE_CHANNELS;
    context.around = neighbours_of(model, x);
    context.slot = recent_slot(model, &context.around);
    context.count = candidates_of(&context.around, context.slot,
        context.list);
    context.last = model->last_match;
    model->last_match = NO_MATCH;
    code_candidates(model, coder, &context);
    if (model->last_match == NO_MATCH)
        status = code_palette(model, coder, &context);
    if (status != CODEC_OK)
        return status;
    copy_pixel(context.slot, context.pixel);
    context.slot[IMAGE_CHANNELS] = 1;
    remember_colour(model, context.pixel);
    return status;
}

static codec_status_t code_row(image_model_t *model, coder_t *coder)
{
    codec_status_t status = CODEC_OK;
    uint16_t *swap = NULL;

    for (uint32_t x = 0; x < model->width && status == CODEC_OK; x++)
        status = code_pixel(model, coder, x);
    swap = model->above;
    model->above = model->row;
    model->row = swap;
    model->y++;
    return status;
}

void image_encode_row(image_model_t *model, range_encoder_t *rc,
    const uint16_t *samples)
{
    coder_t coder = {rc, NULL};

    bytes_copy(model->row, samples,
        (size_t)model->width * IMAGE_CHANNELS * sizeof(uint16_t));
    code_row(model, &coder);
}

/* *samples points to the decoded row until the next call. */
codec_status_t image_decode_row(image_model_t *model, range_decoder_t *rc,
    const uint16_t **samples)
{
    coder_t coder = {NULL, rc};
    codec_status_t status = code_row(model, &coder);

    if (status == CODEC_OK && rc->overrun)
        status = CODEC_TRUNCATED;
    *samples = model->above;
    return status;
}
