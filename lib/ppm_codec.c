/*
** EPITECH PROJECT, 2023
** antman
** File description:
** Image mode. Stream order: header, separators, trailer (each one a 32 bit
** length then general model tokens), then the samples, row by row. The
** decoder rebuilds the text as it goes and never writes past the size
** announced by the container.
*/

#include "bytes.h"
#include "image_model.h"
#include "lz_model.h"
#include "ppm_codec.h"

#define LENGTH_BITS 32

typedef struct ppm_decoder_s {
    range_decoder_t *rc;
    size_t size;
    byte_buffer_t *out;
    byte_buffer_t header;
    byte_buffer_t separators;
    byte_buffer_t trailer;
    size_t next_separator;
} ppm_decoder_t;

static codec_status_t put_part(range_encoder_t *rc, const uint8_t *data,
    size_t size)
{
    rc_encode_direct(rc, (uint32_t)size, LENGTH_BITS);
    return size > 0 ? lz_encode(rc, data, size) : CODEC_OK;
}

codec_status_t ppm_encode(range_encoder_t *rc, const uint8_t *data,
    size_t size, const ppm_layout_t *layout)
{
    const ppm_header_t *header = &layout->header;
    size_t row_samples = (size_t)header->width * IMAGE_CHANNELS;
    image_model_t model;
    codec_status_t status = put_part(rc, data, header->size);

    if (status == CODEC_OK)
        status = put_part(rc, layout->separators.data,
            layout->separators.size);
    if (status == CODEC_OK)
        status = put_part(rc, data + layout->trailer, size - layout->trailer);
    if (status == CODEC_OK)
        status = image_model_init(&model, header->width, header->maxval);
    if (status != CODEC_OK)
        return status;
    for (uint32_t y = 0; y < header->height; y++)
        image_encode_row(&model, rc, layout->samples + y * row_samples);
    image_model_free(&model);
    return CODEC_OK;
}

static codec_status_t get_part(range_decoder_t *rc, byte_buffer_t *part,
    size_t max_size)
{
    size_t size = rc_decode_direct(rc, LENGTH_BITS);

    if (rc->overrun)
        return CODEC_TRUNCATED;
    if (size > max_size)
        return CODEC_CORRUPTED;
    return size > 0 ? lz_decode(rc, part, size) : CODEC_OK;
}

static codec_status_t emit(ppm_decoder_t *decoder, const uint8_t *data,
    size_t size)
{
    if (size > decoder->size - decoder->out->size)
        return CODEC_CORRUPTED;
    return buffer_append(decoder->out, data, size)
        ? CODEC_OK : CODEC_NO_MEMORY;
}

static codec_status_t emit_sample(ppm_decoder_t *decoder, uint16_t sample)
{
    size_t left = decoder->separators.size - decoder->next_separator;
    const uint8_t *start = NULL;
    const uint8_t *end = NULL;
    uint8_t digits[PPM_SAMPLE_DIGITS];
    size_t count = ppm_format_sample(sample, digits);
    codec_status_t status = CODEC_OK;

    if (left == 0)
        return CODEC_CORRUPTED;
    start = decoder->separators.data + decoder->next_separator;
    end = bytes_find(start, 0, left);
    if (end == NULL)
        return CODEC_CORRUPTED;
    status = emit(decoder, start, (size_t)(end - start));
    decoder->next_separator += (size_t)(end - start) + 1;
    return status == CODEC_OK ? emit(decoder, digits, count) : status;
}

static codec_status_t decode_samples(ppm_decoder_t *decoder,
    const ppm_header_t *header)
{
    image_model_t model;
    const uint16_t *row = NULL;
    size_t row_samples = (size_t)header->width * IMAGE_CHANNELS;
    codec_status_t status = image_model_init(&model, header->width,
        header->maxval);

    for (uint32_t y = 0; y < header->height && status == CODEC_OK; y++) {
        status = image_decode_row(&model, decoder->rc, &row);
        for (size_t i = 0; i < row_samples && status == CODEC_OK; i++)
            status = emit_sample(decoder, row[i]);
    }
    image_model_free(&model);
    return status;
}

/* The header is parsed again: it gives the size of the image. */
static codec_status_t decode_layout(ppm_decoder_t *decoder,
    ppm_header_t *header)
{
    codec_status_t status = get_part(decoder->rc, &decoder->header,
        decoder->size);

    if (status != CODEC_OK)
        return status;
    if (!ppm_parse_header(decoder->header.data, decoder->header.size, header)
        || header->size != decoder->header.size
        || header->sample_count > decoder->size / 2)
        return CODEC_CORRUPTED;
    status = get_part(decoder->rc, &decoder->separators,
        decoder->size - header->size);
    if (status == CODEC_OK)
        status = get_part(decoder->rc, &decoder->trailer, decoder->size);
    if (status == CODEC_OK)
        status = emit(decoder, decoder->header.data, decoder->header.size);
    return status;
}

static void decoder_init(ppm_decoder_t *decoder, range_decoder_t *rc,
    size_t size, byte_buffer_t *out)
{
    decoder->rc = rc;
    decoder->size = size;
    decoder->out = out;
    buffer_init(&decoder->header);
    buffer_init(&decoder->separators);
    buffer_init(&decoder->trailer);
    decoder->next_separator = 0;
}

codec_status_t ppm_decode(range_decoder_t *rc, size_t size,
    byte_buffer_t *out)
{
    ppm_decoder_t decoder;
    ppm_header_t header;
    codec_status_t status = CODEC_OK;

    decoder_init(&decoder, rc, size, out);
    status = decode_layout(&decoder, &header);

    if (status == CODEC_OK)
        status = decode_samples(&decoder, &header);
    if (status == CODEC_OK)
        status = emit(&decoder, decoder.trailer.data, decoder.trailer.size);
    if (status == CODEC_OK && (out->size != size
        || decoder.next_separator != decoder.separators.size))
        status = CODEC_CORRUPTED;
    buffer_free(&decoder.header);
    buffer_free(&decoder.separators);
    buffer_free(&decoder.trailer);
    return status;
}
