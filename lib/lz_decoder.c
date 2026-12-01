/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Rebuilds the bytes of the general model. Every length and distance read
** from the stream is checked before use: damaged input fails cleanly.
*/

#include <stdlib.h>
#include "lz_model.h"
#include "lz_tokens.h"

static codec_status_t copy_match(byte_buffer_t *out, size_t start,
    size_t end, lz_token_t token)
{
    if (token.distance == 0 || token.distance > out->size - start
        || token.length > end - out->size)
        return CODEC_CORRUPTED;
    if (!buffer_reserve(out, token.length))
        return CODEC_NO_MEMORY;
    for (size_t i = 0; i < token.length; i++) {
        out->data[out->size] = out->data[out->size - token.distance];
        out->size++;
    }
    return CODEC_OK;
}

static codec_status_t decode_tokens(range_decoder_t *rc,
    lz_tokens_t *tokens, byte_buffer_t *out, size_t size)
{
    size_t start = out->size;
    size_t end = start + size;
    uint8_t previous = 0;
    lz_token_t token;
    codec_status_t status = CODEC_OK;

    while (out->size < end && status == CODEC_OK) {
        previous = out->size > start ? out->data[out->size - 1] : 0;
        token = lz_get_token(rc, tokens, previous);
        if (rc->overrun)
            return CODEC_TRUNCATED;
        if (token.kind != TOKEN_LITERAL)
            status = copy_match(out, start, end, token);
        else if (!buffer_push(out, token.byte))
            status = CODEC_NO_MEMORY;
    }
    return status;
}

/* Appends exactly size bytes to out; matches never reach before them. */
codec_status_t lz_decode(range_decoder_t *rc, byte_buffer_t *out,
    size_t size)
{
    lz_tokens_t *tokens = NULL;
    codec_status_t status = CODEC_OK;

    if (size > SIZE_MAX - out->size)
        return CODEC_CORRUPTED;
    tokens = malloc(sizeof(lz_tokens_t));
    if (tokens == NULL)
        return CODEC_NO_MEMORY;
    lz_tokens_init(tokens);
    status = decode_tokens(rc, tokens, out, size);
    free(tokens);
    return status;
}
