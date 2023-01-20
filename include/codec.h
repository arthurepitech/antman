/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Whole buffer compression and decompression: what antman and giantman run
*/

#ifndef CODEC_H_
    #define CODEC_H_

    #include <stddef.h>
    #include <stdint.h>
    #include "byte_buffer.h"
    #include "codec_status.h"
    #include "container.h"

    #define CODEC_MAX_INPUT_SIZE ((size_t)1 << 30)
    #define CODEC_MAX_COMPRESSED_SIZE (2 * CODEC_MAX_INPUT_SIZE)

typedef struct codec_info_s {
    file_type_t type;
    model_kind_t model;
    size_t original_size;
} codec_info_t;

/* out must be empty; it is left empty when the call fails. */
codec_status_t codec_compress(const uint8_t *data, size_t size,
    file_type_t type, byte_buffer_t *out, codec_info_t *info);
codec_status_t codec_decompress(const uint8_t *data, size_t size,
    file_type_t expected, byte_buffer_t *out, codec_info_t *info);

#endif /* !CODEC_H_ */
