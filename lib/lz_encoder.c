/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Chooses the tokens of the general model: at each position, a repeat of
** the last distance, a match, or a literal byte
*/

#include <stdlib.h>
#include "lz_model.h"
#include "lz_tokens.h"
#include "match_finder.h"

/* A 3 byte match far away costs more than the 3 literals it replaces. */
#define SHORT_MATCH_MAX_DISTANCE 4096

typedef struct lz_encoder_s {
    range_encoder_t *rc;
    lz_tokens_t *tokens;
    match_finder_t finder;
    const uint8_t *data;
    size_t size;
    size_t pos;
} lz_encoder_t;

static bool worth_it(match_t match)
{
    return match.length > MATCH_MIN || (match.length == MATCH_MIN
        && match.distance <= SHORT_MATCH_MAX_DISTANCE);
}

static size_t rep_length(const lz_encoder_t *encoder)
{
    size_t limit = encoder->size - encoder->pos;

    if (encoder->tokens->rep == 0)
        return 0;
    return match_length(encoder->data, encoder->pos, encoder->tokens->rep,
        limit < REP_MAX ? limit : REP_MAX);
}

static void put_literal(lz_encoder_t *encoder)
{
    uint8_t previous = encoder->pos > 0
        ? encoder->data[encoder->pos - 1] : 0;

    lz_put_literal(encoder->rc, encoder->tokens,
        encoder->data[encoder->pos], previous);
    encoder->pos++;
}

/*
** One step of lazy matching: when the match starting at the next byte is
** longer, this byte goes out as a literal and that match is kept instead.
*/
static match_t put_match_or_literal(lz_encoder_t *encoder, match_t current)
{
    match_t next = match_finder_find(&encoder->finder, encoder->pos + 1);

    if (next.length > current.length && worth_it(next)) {
        put_literal(encoder);
        return next;
    }
    lz_put_match(encoder->rc, encoder->tokens, current.length,
        current.distance);
    encoder->pos += current.length;
    return match_finder_find(&encoder->finder, encoder->pos);
}

/* A repeat is cheaper than a match: it wins unless the match is 2 longer. */
static match_t put_next_token(lz_encoder_t *encoder, match_t current)
{
    size_t repeat = rep_length(encoder);

    if (repeat >= REP_MIN && repeat + 1 >= current.length) {
        lz_put_rep(encoder->rc, encoder->tokens, repeat);
        encoder->pos += repeat;
        return match_finder_find(&encoder->finder, encoder->pos);
    }
    if (worth_it(current))
        return put_match_or_literal(encoder, current);
    put_literal(encoder);
    return match_finder_find(&encoder->finder, encoder->pos);
}

codec_status_t lz_encode(range_encoder_t *rc, const uint8_t *data,
    size_t size)
{
    lz_encoder_t encoder;
    match_t current = {0, 0};

    encoder.rc = rc;
    encoder.data = data;
    encoder.size = size;
    encoder.pos = 0;
    encoder.tokens = malloc(sizeof(lz_tokens_t));
    if (encoder.tokens == NULL)
        return CODEC_NO_MEMORY;
    if (!match_finder_init(&encoder.finder, data, size)) {
        free(encoder.tokens);
        return CODEC_NO_MEMORY;
    }
    lz_tokens_init(encoder.tokens);
    current = match_finder_find(&encoder.finder, 0);
    while (encoder.pos < size)
        current = put_next_token(&encoder, current);
    match_finder_free(&encoder.finder);
    free(encoder.tokens);
    return CODEC_OK;
}
