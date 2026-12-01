/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Adaptive binary range coder: every model of the codec talks to it
*/

#ifndef RANGE_CODER_H_
    #define RANGE_CODER_H_

    #include <stdbool.h>
    #include <stddef.h>
    #include <stdint.h>
    #include "byte_buffer.h"

    /* A probability is the chance, out of 2048, that the next bit is 0. */
    #define RC_PROB_BITS 11
    #define RC_PROB_ONE (1u << RC_PROB_BITS)
    #define RC_PROB_INIT (RC_PROB_ONE / 2)

typedef uint16_t rc_prob_t;

typedef struct range_encoder_s {
    byte_buffer_t *out;
    uint64_t low;
    uint32_t range;
    uint8_t cache;
    uint64_t pending;
    bool failed;
} range_encoder_t;

typedef struct range_decoder_s {
    const uint8_t *in;
    size_t size;
    size_t pos;
    uint32_t range;
    uint32_t code;
    bool overrun;
} range_decoder_t;

void rc_probs_init(rc_prob_t *probs, size_t count);

void rc_encoder_init(range_encoder_t *rc, byte_buffer_t *out);
void rc_encode_bit(range_encoder_t *rc, rc_prob_t *prob, unsigned bit);
void rc_encode_direct(range_encoder_t *rc, uint32_t value, unsigned count);
void rc_encode_tree(range_encoder_t *rc, rc_prob_t *probs, unsigned count,
    uint32_t value);
bool rc_encoder_finish(range_encoder_t *rc);

bool rc_decoder_init(range_decoder_t *rc, const uint8_t *in, size_t size);
unsigned rc_decode_bit(range_decoder_t *rc, rc_prob_t *prob);
uint32_t rc_decode_direct(range_decoder_t *rc, unsigned count);
uint32_t rc_decode_tree(range_decoder_t *rc, rc_prob_t *probs,
    unsigned count);
bool rc_decoder_finished(const range_decoder_t *rc);

#endif /* !RANGE_CODER_H_ */
