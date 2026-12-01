/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Whole buffer compression and decompression. A P3 image whose layout can
** be written back exactly goes through the image model, anything else
** through the general model; when that does not make it smaller, the
** bytes are stored as they are. The decompressed bytes must match the size
** and the CRC-32 recorded by antman, or nothing is returned.
*/

#include "codec.h"
#include "crc32.h"
#include "lz_model.h"
#include "ppm_codec.h"
#include "ppm_layout.h"
#include "range_coder.h"

static codec_status_t encode_payload(byte_buffer_t *out, const uint8_t *data,
    size_t size, const ppm_layout_t *layout)
{
    range_encoder_t rc;
    codec_status_t status = CODEC_OK;

    rc_encoder_init(&rc, out);
    status = layout != NULL ? ppm_encode(&rc, data, size, layout)
        : lz_encode(&rc, data, size);
    if (status == CODEC_OK && !rc_encoder_finish(&rc))
        status = CODEC_NO_MEMORY;
    return status;
}

/* Incompressible data costs the size of the header, nothing more. */
static codec_status_t store_instead(const uint8_t *data, size_t size,
    container_header_t *header, byte_buffer_t *out)
{
    header->model = MODEL_STORED;
    container_write_header(out->data, header);
    out->size = CONTAINER_HEADER_SIZE;
    return buffer_append(out, data, size) ? CODEC_OK : CODEC_NO_MEMORY;
}

static codec_status_t compress_with(const uint8_t *data, size_t size,
    container_header_t *header, byte_buffer_t *out, const ppm_layout_t *layout)
{
    uint8_t bytes[CONTAINER_HEADER_SIZE];
    codec_status_t status = CODEC_OK;

    header->original_size = (uint32_t)size;
    header->checksum = crc32_compute(data, size);
    container_write_header(bytes, header);
    if (!buffer_reserve(out, CONTAINER_HEADER_SIZE + size / 2)
        || !buffer_append(out, bytes, CONTAINER_HEADER_SIZE))
        return CODEC_NO_MEMORY;
    if (size > 0)
        status = encode_payload(out, data, size, layout);
    if (status == CODEC_OK && out->size > CONTAINER_HEADER_SIZE + size)
        status = store_instead(data, size, header, out);
    return status;
}

/* The image model takes P3 files whose layout can be written back exactly. */
static codec_status_t compress_typed(const uint8_t *data, size_t size,
    container_header_t *header, byte_buffer_t *out)
{
    ppm_layout_t layout;
    ppm_status_t parsed = PPM_NOT_CANONICAL;
    codec_status_t status = CODEC_OK;

    if (header->type == FILE_TYPE_PPM && size > 0)
        parsed = ppm_parse(data, size, &layout);
    if (parsed == PPM_NO_MEMORY)
        return CODEC_NO_MEMORY;
    if (parsed != PPM_OK)
        return compress_with(data, size, header, out, NULL);
    header->model = MODEL_IMAGE;
    status = compress_with(data, size, header, out, &layout);
    ppm_layout_free(&layout);
    return status;
}

codec_status_t codec_compress(const uint8_t *data, size_t size,
    file_type_t type, byte_buffer_t *out, codec_info_t *info)
{
    container_header_t header = {type, MODEL_GENERAL, 0, 0};
    codec_status_t status = CODEC_OK;

    *info = (codec_info_t){type, MODEL_GENERAL, size};
    if (type < FILE_TYPE_TEXT || type > FILE_TYPE_PPM)
        return CODEC_WRONG_TYPE;
    if (size > CODEC_MAX_INPUT_SIZE)
        return CODEC_TOO_LARGE;
    status = compress_typed(data, size, &header, out);
    info->model = header.model;
    if (status != CODEC_OK)
        buffer_free(out);
    return status;
}

static codec_status_t copy_stored(const uint8_t *payload, size_t size,
    const container_header_t *header, byte_buffer_t *out)
{
    if (size < header->original_size)
        return CODEC_TRUNCATED;
    if (size > header->original_size)
        return CODEC_CORRUPTED;
    return buffer_append(out, payload, size) ? CODEC_OK : CODEC_NO_MEMORY;
}

static codec_status_t decode_payload(const uint8_t *payload, size_t size,
    const container_header_t *header, byte_buffer_t *out)
{
    range_decoder_t rc;
    codec_status_t status = CODEC_OK;

    if (header->model == MODEL_STORED || header->original_size == 0)
        return copy_stored(payload, size, header, out);
    if (!rc_decoder_init(&rc, payload, size))
        return size < 5 ? CODEC_TRUNCATED : CODEC_CORRUPTED;
    status = header->model == MODEL_IMAGE
        ? ppm_decode(&rc, header->original_size, out)
        : lz_decode(&rc, out, header->original_size);
    if (rc.overrun)
        return CODEC_TRUNCATED;
    if (status == CODEC_OK && !rc_decoder_finished(&rc))
        return CODEC_CORRUPTED;
    return status;
}

codec_status_t codec_decompress(const uint8_t *data, size_t size,
    file_type_t expected, byte_buffer_t *out, codec_info_t *info)
{
    container_header_t header = {FILE_TYPE_ANY, MODEL_GENERAL, 0, 0};
    codec_status_t status = container_read_header(data, size, &header);

    *info = (codec_info_t){header.type, header.model, header.original_size};
    if (status != CODEC_OK)
        return status;
    if (expected != FILE_TYPE_ANY && header.type != expected)
        return CODEC_WRONG_TYPE;
    if (header.original_size > CODEC_MAX_INPUT_SIZE)
        return CODEC_CORRUPTED;
    status = decode_payload(data + CONTAINER_HEADER_SIZE,
        size - CONTAINER_HEADER_SIZE, &header, out);
    if (status == CODEC_OK && (out->size != header.original_size
        || crc32_compute(out->data, out->size) != header.checksum))
        status = CODEC_CHECKSUM;
    if (status != CODEC_OK)
        buffer_free(out);
    return status;
}

const char *codec_status_message(codec_status_t status)
{
    switch (status) {
    case CODEC_OK:
        return "success";
    case CODEC_NO_MEMORY:
        return "not enough memory";
    case CODEC_TOO_LARGE:
        return "file too large (the limit is 1 GiB)";
    case CODEC_NOT_COMPRESSED:
        return "not a file compressed by antman";
    case CODEC_BAD_VERSION:
        return "made by another version of antman (unknown format version)";
    case CODEC_WRONG_TYPE:
        return "compressed as another type of file";
    case CODEC_TRUNCATED:
        return "truncated: the compressed data stops too early";
    case CODEC_CORRUPTED:
        return "corrupted: the compressed data is damaged";
    case CODEC_CHECKSUM:
        return "checksum mismatch: the compressed data is damaged";
    }
    return "unknown error";
}
