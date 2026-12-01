/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Header of a compressed file, written and read byte by byte
*/

#include <stdbool.h>
#include "bytes.h"
#include "container.h"

#define MAGIC "ANT"
#define MAGIC_SIZE 3

static void write_u32(uint8_t *out, uint32_t value)
{
    for (int i = 0; i < 4; i++)
        out[i] = (uint8_t)(value >> (8 * i));
}

static uint32_t read_u32(const uint8_t *in)
{
    uint32_t value = 0;

    for (int i = 3; i >= 0; i--)
        value = (value << 8) | in[i];
    return value;
}

void container_write_header(uint8_t out[CONTAINER_HEADER_SIZE],
    const container_header_t *header)
{
    bytes_copy(out, MAGIC, MAGIC_SIZE);
    out[3] = CONTAINER_VERSION;
    out[4] = (uint8_t)header->type;
    out[5] = (uint8_t)header->model;
    write_u32(out + 6, header->original_size);
    write_u32(out + 10, header->checksum);
}

/* Only a PPM file can have gone through the image model. */
static bool valid_fields(const uint8_t *data)
{
    uint8_t type = data[4];
    uint8_t model = data[5];

    if (type < FILE_TYPE_TEXT || type > FILE_TYPE_PPM || model > MODEL_STORED)
        return false;
    return model != MODEL_IMAGE || type == FILE_TYPE_PPM;
}

codec_status_t container_read_header(const uint8_t *data, size_t size,
    container_header_t *header)
{
    if (size < MAGIC_SIZE || !bytes_equal(data, MAGIC, MAGIC_SIZE))
        return CODEC_NOT_COMPRESSED;
    if (size < MAGIC_SIZE + 1)
        return CODEC_TRUNCATED;
    if (data[3] != CONTAINER_VERSION)
        return CODEC_BAD_VERSION;
    if (size < CONTAINER_HEADER_SIZE)
        return CODEC_TRUNCATED;
    if (!valid_fields(data))
        return CODEC_CORRUPTED;
    header->type = (file_type_t)data[4];
    header->model = (model_kind_t)data[5];
    header->original_size = read_u32(data + 6);
    header->checksum = read_u32(data + 10);
    return CODEC_OK;
}

const char *file_type_name(file_type_t type)
{
    switch (type) {
    case FILE_TYPE_TEXT:
        return "text";
    case FILE_TYPE_HTML:
        return "HTML";
    case FILE_TYPE_PPM:
        return "PPM image";
    default:
        return "any";
    }
}
