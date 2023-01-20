/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Unit tests of the range coder
*/

#include "helpers.h"
#include "range_coder.h"

#define BITS 20000

typedef struct stream_s {
    byte_buffer_t bytes;
    range_encoder_t encoder;
} stream_t;

static void start(stream_t *stream)
{
    buffer_init(&stream->bytes);
    rc_encoder_init(&stream->encoder, &stream->bytes);
}

/* Skewed bits (one in eight is a 1) on two contexts, and plain bits. */
static void encode_sample(stream_t *stream)
{
    rc_prob_t probs[2];
    uint64_t seed = 42;

    rc_probs_init(probs, 2);
    for (int i = 0; i < BITS; i++)
        rc_encode_bit(&stream->encoder, &probs[i & 1],
            next_random(&seed) % 8 == 0);
    rc_encode_direct(&stream->encoder, 0xDEADBEEFu, 32);
    rc_encode_direct(&stream->encoder, 5, 3);
    cr_assert(rc_encoder_finish(&stream->encoder));
}

Test(range_coder, gives_back_every_bit_and_ends_exactly)
{
    stream_t stream;
    range_decoder_t decoder;
    rc_prob_t probs[2];
    uint64_t seed = 42;

    start(&stream);
    encode_sample(&stream);
    rc_probs_init(probs, 2);
    cr_assert(rc_decoder_init(&decoder, stream.bytes.data, stream.bytes.size));
    for (int i = 0; i < BITS; i++)
        cr_assert_eq(rc_decode_bit(&decoder, &probs[i & 1]),
            next_random(&seed) % 8 == 0, "bit %d", i);
    cr_assert_eq(rc_decode_direct(&decoder, 32), 0xDEADBEEFu);
    cr_assert_eq(rc_decode_direct(&decoder, 3), 5);
    cr_assert(rc_decoder_finished(&decoder));
    buffer_free(&stream.bytes);
}

Test(range_coder, compresses_predictable_bits)
{
    stream_t stream;

    start(&stream);
    encode_sample(&stream);
    /* 20000 bits with 1/8 ones carry about 10900 bits of information. */
    cr_assert_lt(stream.bytes.size, 1450);
    buffer_free(&stream.bytes);
}

Test(range_coder, codes_trees_of_bits)
{
    stream_t stream;
    range_decoder_t decoder;
    rc_prob_t encode_probs[256];
    rc_prob_t decode_probs[256];

    start(&stream);
    rc_probs_init(encode_probs, 256);
    rc_probs_init(decode_probs, 256);
    for (uint32_t value = 0; value < 256; value++)
        rc_encode_tree(&stream.encoder, encode_probs, 8, value);
    cr_assert(rc_encoder_finish(&stream.encoder));
    cr_assert(rc_decoder_init(&decoder, stream.bytes.data, stream.bytes.size));
    for (uint32_t value = 0; value < 256; value++)
        cr_assert_eq(rc_decode_tree(&decoder, decode_probs, 8), value);
    cr_assert(rc_decoder_finished(&decoder));
    buffer_free(&stream.bytes);
}

Test(range_coder, refuses_streams_it_did_not_write)
{
    range_decoder_t decoder;
    const uint8_t short_stream[4] = {0, 0, 0, 0};
    const uint8_t bad_start[5] = {1, 0, 0, 0, 0};

    cr_assert_not(rc_decoder_init(&decoder, short_stream, 4));
    cr_assert_not(rc_decoder_init(&decoder, bad_start, 5));
}

Test(range_coder, notices_a_truncated_stream)
{
    stream_t stream;
    range_decoder_t decoder;
    rc_prob_t probs[2];

    start(&stream);
    encode_sample(&stream);
    rc_probs_init(probs, 2);
    cr_assert(rc_decoder_init(&decoder, stream.bytes.data,
        stream.bytes.size / 2));
    for (int i = 0; i < BITS; i++)
        rc_decode_bit(&decoder, &probs[i & 1]);
    cr_assert(decoder.overrun);
    cr_assert_not(rc_decoder_finished(&decoder));
    buffer_free(&stream.bytes);
}

Test(range_coder, notices_trailing_bytes)
{
    stream_t stream;
    range_decoder_t decoder;
    rc_prob_t probs[2];

    start(&stream);
    encode_sample(&stream);
    buffer_push(&stream.bytes, 0);
    rc_probs_init(probs, 2);
    cr_assert(rc_decoder_init(&decoder, stream.bytes.data, stream.bytes.size));
    for (int i = 0; i < BITS; i++)
        rc_decode_bit(&decoder, &probs[i & 1]);
    rc_decode_direct(&decoder, 32);
    rc_decode_direct(&decoder, 3);
    cr_assert_not(rc_decoder_finished(&decoder));
    buffer_free(&stream.bytes);
}
