/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Unit tests of the match finder and of the general model
*/

#include "helpers.h"
#include "lz_model.h"
#include "lz_tokens.h"
#include "match_finder.h"

static void assert_lz_round_trip(const uint8_t *data, size_t size)
{
    byte_buffer_t stream;
    byte_buffer_t back;
    range_encoder_t encoder;
    range_decoder_t decoder;

    buffer_init(&stream);
    buffer_init(&back);
    rc_encoder_init(&encoder, &stream);
    cr_assert_eq(lz_encode(&encoder, data, size), CODEC_OK);
    cr_assert(rc_encoder_finish(&encoder));
    cr_assert(rc_decoder_init(&decoder, stream.data, stream.size));
    cr_assert_eq(lz_decode(&decoder, &back, size), CODEC_OK);
    cr_assert(rc_decoder_finished(&decoder));
    cr_assert_eq(back.size, size);
    cr_assert_eq(memcmp(back.data, data, size), 0);
    buffer_free(&stream);
    buffer_free(&back);
}

/* Builds a stream token by token, to check what the decoder accepts. */
static codec_status_t decode_tokens(void (*write)(range_encoder_t *,
    lz_tokens_t *), size_t size)
{
    byte_buffer_t stream;
    byte_buffer_t back;
    range_encoder_t encoder;
    range_decoder_t decoder;
    lz_tokens_t tokens;
    codec_status_t status = CODEC_OK;

    buffer_init(&stream);
    buffer_init(&back);
    rc_encoder_init(&encoder, &stream);
    lz_tokens_init(&tokens);
    write(&encoder, &tokens);
    cr_assert(rc_encoder_finish(&encoder));
    cr_assert(rc_decoder_init(&decoder, stream.data, stream.size));
    status = lz_decode(&decoder, &back, size);
    buffer_free(&stream);
    buffer_free(&back);
    return status;
}

static void match_before_any_byte(range_encoder_t *rc, lz_tokens_t *tokens)
{
    lz_put_match(rc, tokens, 3, 1);
}

static void match_too_far(range_encoder_t *rc, lz_tokens_t *tokens)
{
    lz_put_literal(rc, tokens, 'a', 0);
    lz_put_match(rc, tokens, 3, 2);
}

static void repeat_before_any_match(range_encoder_t *rc, lz_tokens_t *tokens)
{
    lz_put_literal(rc, tokens, 'a', 0);
    lz_put_rep(rc, tokens, 2);
}

static void match_past_the_end(range_encoder_t *rc, lz_tokens_t *tokens)
{
    lz_put_literal(rc, tokens, 'a', 0);
    lz_put_match(rc, tokens, 10, 1);
}

static void valid_run(range_encoder_t *rc, lz_tokens_t *tokens)
{
    lz_put_literal(rc, tokens, 'a', 0);
    lz_put_match(rc, tokens, 5, 1);
    lz_put_rep(rc, tokens, 4);
}

Test(match_finder, finds_the_longest_earlier_match)
{
    const uint8_t text[] = "abcdeXabcdYabcdeZ";
    match_finder_t finder;
    match_t match;

    cr_assert(match_finder_init(&finder, text, sizeof(text) - 1));
    match = match_finder_find(&finder, 0);
    cr_assert_eq(match.length, 0);
    match = match_finder_find(&finder, 11);
    cr_assert_eq(match.length, 5);
    cr_assert_eq(match.distance, 11);
    match_finder_free(&finder);
}

Test(match_finder, stops_at_the_end_of_the_data)
{
    const uint8_t text[] = "aaaaaaaa";
    match_finder_t finder;
    match_t match;

    cr_assert(match_finder_init(&finder, text, 8));
    match = match_finder_find(&finder, 1);
    cr_assert_eq(match.length, 7);
    cr_assert_eq(match.distance, 1);
    match = match_finder_find(&finder, 6);
    cr_assert_eq(match.length, 0, "fewer than 3 bytes left");
    match = match_finder_find(&finder, 2);
    cr_assert_eq(match.length, 0, "a position already passed");
    match_finder_free(&finder);
}

Test(match_finder, caps_the_match_length)
{
    uint8_t zeros[1000] = {0};
    match_finder_t finder;

    cr_assert(match_finder_init(&finder, zeros, sizeof(zeros)));
    cr_assert_eq(match_finder_find(&finder, 1).length, MATCH_MAX);
    match_finder_free(&finder);
}

Test(lz_model, round_trips_edge_cases)
{
    uint8_t all[256];
    uint8_t zeros[100000] = {0};
    uint8_t *noise = random_bytes(50000, 7);

    for (int i = 0; i < 256; i++)
        all[i] = (uint8_t)i;
    assert_lz_round_trip((const uint8_t *)"x", 1);
    assert_lz_round_trip(all, sizeof(all));
    assert_lz_round_trip(zeros, sizeof(zeros));
    assert_lz_round_trip(noise, 50000);
    assert_lz_round_trip((const uint8_t *)"abcabcabcabcabcabd", 18);
    free(noise);
}

Test(lz_model, shrinks_repetitive_text)
{
    const char *line = "the quick brown fox jumps over the lazy dog. ";
    byte_buffer_t text;
    byte_buffer_t stream;
    range_encoder_t encoder;

    buffer_init(&text);
    buffer_init(&stream);
    for (int i = 0; i < 200; i++)
        buffer_append(&text, (const uint8_t *)line, strlen(line));
    rc_encoder_init(&encoder, &stream);
    lz_encode(&encoder, text.data, text.size);
    rc_encoder_finish(&encoder);
    cr_assert_lt(stream.size, 100, "%zu bytes", stream.size);
    assert_lz_round_trip(text.data, text.size);
    buffer_free(&text);
    buffer_free(&stream);
}

Test(lz_model, refuses_references_outside_the_data)
{
    cr_assert_eq(decode_tokens(match_before_any_byte, 3), CODEC_CORRUPTED);
    cr_assert_eq(decode_tokens(match_too_far, 4), CODEC_CORRUPTED);
    cr_assert_eq(decode_tokens(repeat_before_any_match, 3), CODEC_CORRUPTED);
    cr_assert_eq(decode_tokens(match_past_the_end, 5), CODEC_CORRUPTED);
    cr_assert_eq(decode_tokens(valid_run, 10), CODEC_OK);
}

Test(lz_model, notices_a_stream_that_ends_too_early)
{
    cr_assert_eq(decode_tokens(valid_run, 1000), CODEC_TRUNCATED);
}
