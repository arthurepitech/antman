/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Helpers shared by the unit tests
*/

#ifndef TEST_HELPERS_H_
    #define TEST_HELPERS_H_

    #include <criterion/criterion.h>
    #include <stdlib.h>
    #include <string.h>
    #include "codec.h"

/* xorshift64: the same sequence on every machine, so a failure replays. */
static inline uint64_t next_random(uint64_t *state)
{
    *state ^= *state << 13;
    *state ^= *state >> 7;
    *state ^= *state << 17;
    return *state;
}

static inline uint8_t *random_bytes(size_t size, uint64_t seed)
{
    uint8_t *bytes = malloc(size > 0 ? size : 1);

    cr_assert_not_null(bytes);
    for (size_t i = 0; i < size; i++)
        bytes[i] = (uint8_t)next_random(&seed);
    return bytes;
}

static inline byte_buffer_t compress_or_fail(const void *data, size_t size,
    file_type_t type)
{
    byte_buffer_t out;
    codec_info_t info;

    buffer_init(&out);
    cr_assert_eq(codec_compress(data, size, type, &out, &info), CODEC_OK);
    return out;
}

/* Compresses, decompresses, and checks that every byte came back. */
static inline model_kind_t assert_round_trip(const void *data, size_t size,
    file_type_t type)
{
    byte_buffer_t packed = compress_or_fail(data, size, type);
    byte_buffer_t unpacked;
    codec_info_t info;

    buffer_init(&unpacked);
    cr_assert_eq(codec_decompress(packed.data, packed.size, type, &unpacked,
        &info), CODEC_OK, "type %d, %zu bytes", (int)type, size);
    cr_assert_eq(unpacked.size, size);
    cr_assert(size == 0 || memcmp(unpacked.data, data, size) == 0);
    buffer_free(&packed);
    buffer_free(&unpacked);
    return info.model;
}

static inline codec_status_t decompress_status(const uint8_t *data,
    size_t size, file_type_t type)
{
    byte_buffer_t out;
    codec_info_t info;
    codec_status_t status = CODEC_OK;

    buffer_init(&out);
    status = codec_decompress(data, size, type, &out, &info);
    if (status != CODEC_OK)
        cr_assert_eq(out.size, 0, "a failed decompression returns nothing");
    buffer_free(&out);
    return status;
}

#endif /* !TEST_HELPERS_H_ */
