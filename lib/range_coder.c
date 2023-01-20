/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Adaptive binary range coder, in the style of LZMA's: the interval
** [low, low + range) narrows on each bit in proportion to its probability,
** and its settled top bytes are written out.
*/

#include "range_coder.h"

#define TOP (1u << 24)
#define MOVE_BITS 5
#define INIT_BYTES 5

void rc_probs_init(rc_prob_t *probs, size_t count)
{
    for (size_t i = 0; i < count; i++)
        probs[i] = RC_PROB_INIT;
}

void rc_encoder_init(range_encoder_t *rc, byte_buffer_t *out)
{
    rc->out = out;
    rc->low = 0;
    rc->range = 0xFFFFFFFFu;
    rc->cache = 0;
    rc->pending = 1;
    rc->failed = false;
}

/*
** Bytes equal to 0xFF are held back while a carry from low could still
** turn them into 0x00 and increment the byte before them.
*/
static void shift_low(range_encoder_t *rc)
{
    uint8_t carry = (uint8_t)(rc->low >> 32);
    uint8_t byte = rc->cache;

    if ((uint32_t)rc->low < 0xFF000000u || carry != 0) {
        do {
            if (!buffer_push(rc->out, (uint8_t)(byte + carry)))
                rc->failed = true;
            byte = 0xFF;
        } while (--rc->pending != 0);
        rc->cache = (uint8_t)(rc->low >> 24);
    }
    rc->pending++;
    rc->low = (rc->low & 0x00FFFFFFu) << 8;
}

void rc_encode_bit(range_encoder_t *rc, rc_prob_t *prob, unsigned bit)
{
    uint32_t bound = (rc->range >> RC_PROB_BITS) * *prob;

    if (bit == 0) {
        rc->range = bound;
        *prob = (rc_prob_t)(*prob + ((RC_PROB_ONE - *prob) >> MOVE_BITS));
    } else {
        rc->low += bound;
        rc->range -= bound;
        *prob = (rc_prob_t)(*prob - (*prob >> MOVE_BITS));
    }
    while (rc->range < TOP) {
        rc->range <<= 8;
        shift_low(rc);
    }
}

/* Bits with a probability of one half, for values that do not repeat. */
void rc_encode_direct(range_encoder_t *rc, uint32_t value, unsigned count)
{
    while (count-- > 0) {
        rc->range >>= 1;
        if ((value >> count) & 1u)
            rc->low += rc->range;
        while (rc->range < TOP) {
            rc->range <<= 8;
            shift_low(rc);
        }
    }
}

/* A value of count bits, most significant first, each with its own context. */
void rc_encode_tree(range_encoder_t *rc, rc_prob_t *probs, unsigned count,
    uint32_t value)
{
    uint32_t node = 1;
    unsigned bit = 0;

    while (count-- > 0) {
        bit = (value >> count) & 1u;
        rc_encode_bit(rc, &probs[node], bit);
        node = (node << 1) | bit;
    }
}

bool rc_encoder_finish(range_encoder_t *rc)
{
    for (int i = 0; i < INIT_BYTES; i++)
        shift_low(rc);
    return !rc->failed;
}

/* Past the end of the input, the decoder reads zeros and remembers it. */
static uint8_t next_byte(range_decoder_t *rc)
{
    if (rc->pos < rc->size) {
        rc->pos++;
        return rc->in[rc->pos - 1];
    }
    rc->overrun = true;
    return 0;
}

/* The encoder always starts with a zero byte: anything else is not ours. */
bool rc_decoder_init(range_decoder_t *rc, const uint8_t *in, size_t size)
{
    rc->in = in;
    rc->size = size;
    rc->pos = 0;
    rc->range = 0xFFFFFFFFu;
    rc->code = 0;
    rc->overrun = false;
    if (size < INIT_BYTES || in[0] != 0)
        return false;
    for (int i = 0; i < INIT_BYTES; i++)
        rc->code = (rc->code << 8) | next_byte(rc);
    return rc->code < rc->range;
}

unsigned rc_decode_bit(range_decoder_t *rc, rc_prob_t *prob)
{
    uint32_t bound = (rc->range >> RC_PROB_BITS) * *prob;
    unsigned bit = 0;

    if (rc->code < bound) {
        rc->range = bound;
        *prob = (rc_prob_t)(*prob + ((RC_PROB_ONE - *prob) >> MOVE_BITS));
    } else {
        rc->code -= bound;
        rc->range -= bound;
        *prob = (rc_prob_t)(*prob - (*prob >> MOVE_BITS));
        bit = 1;
    }
    while (rc->range < TOP) {
        rc->range <<= 8;
        rc->code = (rc->code << 8) | next_byte(rc);
    }
    return bit;
}

uint32_t rc_decode_direct(range_decoder_t *rc, unsigned count)
{
    uint32_t value = 0;
    unsigned bit = 0;

    while (count-- > 0) {
        rc->range >>= 1;
        bit = rc->code >= rc->range;
        if (bit)
            rc->code -= rc->range;
        value = (value << 1) | bit;
        while (rc->range < TOP) {
            rc->range <<= 8;
            rc->code = (rc->code << 8) | next_byte(rc);
        }
    }
    return value;
}

uint32_t rc_decode_tree(range_decoder_t *rc, rc_prob_t *probs, unsigned count)
{
    uint32_t node = 1;

    for (unsigned i = 0; i < count; i++)
        node = (node << 1) | rc_decode_bit(rc, &probs[node]);
    return node - (1u << count);
}

/* A complete stream is consumed exactly, and leaves the decoder at zero. */
bool rc_decoder_finished(const range_decoder_t *rc)
{
    return !rc->overrun && rc->pos == rc->size && rc->code == 0;
}
